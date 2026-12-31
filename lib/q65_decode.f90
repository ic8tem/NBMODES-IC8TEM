module q65_decode

  use q65_workspace, only: q65_workspace_type
  use ft8_decode, only: ft8apset
  use q65, only: q65_state,q65_work,legacy_work,q65_select,q65_initialize_state,q65_release_state,q65_hist2, &
       q65_top_hz,q65_above_cut,q65_blank_outside
  use q65_codec
  use packjt77, only: pack77_state,initialize_pack77_state,reset_pack77_state
  use types, only: q3list
  use q65_callers, only: Q65_MAX_CALLERS,q65_record_caller,q65_expire_callers
  use, intrinsic :: iso_c_binding

  private
  public :: q65_decoder,q65_options,q65_decode_callback,q65_diagnostic_callback
  public :: nsnr0,nfreq0,xdt0,msg0,cq0

  type q65_options
    integer :: utc=0,period=60,submode=0,receive_frequency=1500,tolerance=1000
    integer :: low_frequency=200,high_frequency=4000,effort=1,max_drift=0,qso_progress=0,contest=0,now=0
    logical :: repeat=.false.,single_decode=.false.,average=.false.,auto_clear=.false.
    logical :: eme=.false.,pileup=.false.,ap_cq_only=.false.
! IC8TEM-Claude (22/12, voce 564): finestre strette multiple, prima e dopo la decodifica normale (decode_windows)
    logical :: windows=.false.
    logical :: bessel=.false.                   ! voce 716: metrica di Bessel prima dei modelli con evanescenza
    integer :: window_budget_ms=0               ! tempo massimo dall'inizio, decodifica normale compresa; 0 = senza limite
    integer :: window_half_hz=0,window_step_hz=0    ! 0 = dalla tabella q65_window_plan.h
    integer(c_int64_t) :: window_start=0        ! system_clock all'inizio della decodifica; 0 = adesso
    integer :: window_spent_ms=0                ! tempo gia' speso nelle finestre dal passaggio prima (NB2)
    integer :: searches_after=0                 ! decodifiche dello stesso periodo che vengono dopo questa (NB2)
    character(len=12) :: mycall='',hiscall=''
    character(len=6) :: hisgrid=''
  end type

  integer nsnr0,nfreq0
  real xdt0
  character msg0*37,cq0*3

! IC8TEM-Claude (22/12, voce 564): righe gia' date in questo periodo (niente doppioni, e il loro segnale si toglie)
  type :: q65_seen
     character(len=37) :: message=' '
     integer :: dat4(13)=0
     real :: f0=0.,dt=0.
     integer :: width=0                        ! passi di frequenza occupati a ogni lato di un tono
     logical :: averaged=.false.               ! uscito dalla media: nel periodo da solo non si vede, la banda e' libera
     logical :: crowded=.false.                ! proprio sulla stessa frequenza c'e' anche qualcun altro
     real :: rest=0.                           ! quanto e' forte quel qualcun altro (q65_remove_signal)
     real :: snr=-99.                          ! dB, come nella riga
     real :: rival=0.                          ! il sincronismo piu' forte rimasto sulla sua banda, a segnali letti tolti
  end type
! Letto dalla media prima della decodifica normale, ma in questo periodo non si vede: forse la stazione adesso dice altro.
! Si scrive alla fine, se intanto non e' stata letta; chi e' in QSO con me gia' prima della ricerca sulla media
! (release_held)
  type :: q65_held
     type(q65_seen) :: what
     real :: snr1=0.
     integer :: snr=0,nused=1
  end type
! Righe date nei periodi scorsi: se la stessa esce ancora dalla media, nello stesso posto e quando adesso li' non c'e'
! niente, e' il segnale di allora e non si ripete (already_given)
  type :: q65_given
     character(len=37) :: message=' '
     real :: f0=0.
     integer :: sequence=0,period=0
  end type
  integer, parameter :: MAXSEEN=100,MAXHELD=50,MAXGIVEN=200,MAXCELL=12

  type :: q65_decoder
     type(q65_workspace_type) :: workspace
     type(q65_state), pointer :: state=>null()
     type(pack77_state), pointer :: knowledge=>null()
     type(c_ptr) :: codec=c_null_ptr
     integer(c_int64_t) :: input_id=0
     integer :: period=0,submode=-1,caller_count=0,now=0
     logical :: engine_active=.false.,consumed=.false.
     integer :: windows_done=0,windows_skipped=0,windows_ms=0     ! voce 564: per il registro
     integer :: windows_strong(0:1)=0          ! finestre col sincronismo forte dopo il giro con la lista (periodo, media)
     integer :: normal_ms=0                    ! quanto e' durata l'ultima decodifica normale, senza le finestre
     logical, allocatable :: listed(:,:)       ! passi di frequenza dove la lista e' gia' stata provata (periodo, media)
     integer :: seen_count=0,tried_count=0,held_count=0
     type(q65_seen) :: seen(MAXSEEN)
     type(q65_held) :: held(MAXHELD)
     integer :: half_hz=0                      ! mezza larghezza delle finestre di questo periodo
     integer :: cell_count=0                   ! i sincronismi piu' forti dentro RX +- F Tol, per surely_listed
     integer :: cell_bin(MAXCELL)=0,cell_lag(MAXCELL)=0
     real :: tried(MAXSEEN)=0.
     real :: owed(MAXSEEN)=0.                  ! frequenze che la decodifica normale lascia al secondo giro: lo fa anche
     integer :: owed_count=0                   ! a tempo finito, perche' a finestre spente si provano sempre
     integer :: whole_periods(0:1)=0           ! periodi nella media a finestre spente: Auto Clear Avg la azzera tutta, ma
                                               ! solo per una riga che uscirebbe anche allora
     type(q65_given) :: given(MAXGIVEN)
     integer :: given_last=0
     integer :: period_number(0:1)=0           ! periodi decodificati finora, pari e dispari
     type(q65_options) :: window_options
     integer(c_int64_t) :: window_clock=0
     type(q3list), allocatable :: callers(:)
     procedure(q65_diagnostic_callback), pointer, nopass :: diagnostic=>null()
     procedure(q65_decode_callback), pointer :: callback=>null()
   contains

     procedure :: decode
     procedure :: decode_pcm
     procedure :: initialize
     procedure :: release_input
     procedure :: clear_averages
     procedure :: reset
     procedure :: destroy
     procedure :: set_callers
     procedure :: get_callers
     procedure :: get_curves
     final :: finalize
  end type q65_decoder

  abstract interface
     subroutine q65_diagnostic_callback(line)
       character(len=*), intent(in) :: line
     end subroutine

     subroutine q65_decode_callback (this,nutc,snr1,nsnr,dt,freq,    &
          decoded,idec,nused,ntrperiod,iflagdec)
       import q65_decoder
       implicit none
       class(q65_decoder), intent(inout) :: this
       integer, intent(in) :: nutc
       real, intent(in) :: snr1
       integer, intent(in) :: nsnr
       real, intent(in) :: dt
       real, intent(in) :: freq
       character(len=37), intent(in) :: decoded
       integer, intent(in) :: idec
       integer, intent(in) :: nused
       integer, intent(in) :: ntrperiod
       integer, intent(in) :: iflagdec  !Recovered spare 78th bit (see genq65/q65_ap)
     end subroutine q65_decode_callback
  end interface

contains

  subroutine initialize(this)
    class(q65_decoder), target, intent(inout) :: this
    if(.not.associated(this%state)) then
       allocate(this%state)
       call q65_initialize_state(this%state)
    endif
    if(.not.associated(this%knowledge)) then
       allocate(this%knowledge)
       call initialize_pack77_state(this%knowledge)
    endif
    if(.not.allocated(this%callers)) allocate(this%callers(Q65_MAX_CALLERS))
  end subroutine

  subroutine release_input(this)
    class(q65_decoder), target, intent(inout) :: this
    this%input_id=0
    this%consumed=.false.
    if(.not.associated(this%state)) return
    this%state%spectra_valid=.false.
    this%state%analytic_valid=.false.
    this%state%full_valid=.false.
  end subroutine

  subroutine clear_averages(this)
    class(q65_decoder), target, intent(inout) :: this
    if(.not.associated(this%state)) return
    if(associated(this%state%s1a)) this%state%s1a=0.
    if(associated(this%state%ccf2_avg)) this%state%ccf2_avg=0.
    this%state%navg=0
  end subroutine

  subroutine reset(this)
    class(q65_decoder), target, intent(inout) :: this
    call this%release_input()
    call this%clear_averages()
    this%caller_count=0
    this%period=0
    this%submode=-1
    this%given(:)%message=' '
    if(associated(this%state)) then
       this%state%nhist=0
       this%state%curve_dt=0.
       this%state%curve_average_count=0
       if(associated(this%state%ccf2)) this%state%ccf2=0.
    endif
    if(associated(this%knowledge)) call reset_pack77_state(this%knowledge)
  end subroutine

  subroutine destroy(this)
    class(q65_decoder), target, intent(inout) :: this
    if(associated(this%state)) then
       if(associated(q65_work,this%state)) call q65_select(legacy_work)
       call q65_release_state(this%state)
       deallocate(this%state)
       nullify(this%state)
    endif
    if(associated(this%knowledge)) deallocate(this%knowledge)
    nullify(this%knowledge)
    if(c_associated(this%codec)) call q65_codec_destroy(this%codec)
    this%codec=c_null_ptr
    nullify(this%callback,this%diagnostic)
    if(allocated(this%callers)) deallocate(this%callers)
    call this%workspace%destroy()
    this%input_id=0
    this%consumed=.false.
    this%period=0
    this%submode=-1
    this%caller_count=0
    this%engine_active=.false.
  end subroutine

  subroutine finalize(this)
    type(q65_decoder), intent(inout) :: this
    call this%destroy()
  end subroutine

  subroutine set_callers(this,callers,count)
    class(q65_decoder), target, intent(inout) :: this
    type(q3list), intent(in) :: callers(:)
    integer, intent(in) :: count
    call this%initialize()
    this%caller_count=max(0,min(count,size(callers),Q65_MAX_CALLERS))
    this%callers(:this%caller_count)=callers(:this%caller_count)
  end subroutine

  subroutine get_callers(this,callers,count)
    class(q65_decoder), intent(in) :: this
    type(q3list), intent(out) :: callers(:)
    integer, intent(out) :: count
    integer n
    count=this%caller_count
    n=min(count,size(callers))
    if(n>0) callers(:n)=this%callers(:n)
  end subroutine

  subroutine get_curves(this,even,odd,spacing,offset,instant,averaged,count,render_count)
    class(q65_decoder), intent(in) :: this
    integer, intent(out) :: even,odd,count
    integer, optional, intent(out) :: render_count
    real, intent(out) :: spacing,offset
    real, intent(out) :: instant(:),averaged(:)
    integer n
    if(present(render_count)) render_count=0
    even=0
    odd=0
    count=0
    spacing=0.
    offset=0.
    if(.not.associated(this%state)) return
    if(present(render_count)) render_count=this%state%curve_average_count
    even=this%state%navg(0)
    odd=this%state%navg(1)
    spacing=this%state%df
    offset=this%state%curve_dt
    if(.not.associated(this%state%ccf2)) return
    count=size(this%state%ccf2)
    n=min(count,size(instant),size(averaged))
    instant(:n)=this%state%ccf2(:n)
    averaged(:n)=this%state%ccf2_avg(:n)
  end subroutine

  subroutine decode_pcm(this,callback,samples,sample_count,options,input_id,status)
    class(q65_decoder), target, intent(inout) :: this
    procedure(q65_decode_callback) :: callback
    integer(c_int16_t), contiguous, intent(in) :: samples(:)
    integer, intent(in) :: sample_count
    type(q65_options), intent(in) :: options
    integer(c_int64_t), intent(in) :: input_id
    integer, intent(out) :: status
    integer depth,nqf(20),retry(20),navg0,i,npts,nfq,ntol,nqd
    integer(c_int64_t) tick,tick0,rate
    logical fresh,clear,again,single,follow
    character(len=12) mycall,hiscall
    character(len=6) hisgrid
    status=-1
    npts=options%period*12000
    ! Engine input preparation supplies a full period with an internally padded tail.
    if(sample_count<1.or.sample_count>npts.or.size(samples)<npts) return
    call this%initialize()
    if(.not.c_associated(this%codec)) this%codec=q65_codec_create()
    if(.not.c_associated(this%codec)) return
    if(this%period/=options%period.or.this%submode/=options%submode) then
       call this%release_input()
       call this%clear_averages()
       this%period=options%period
       this%submode=options%submode
       this%normal_ms=0
    endif
    if(this%input_id/=input_id) call this%release_input()
    this%input_id=input_id
    fresh=.not.this%consumed.and..not.options%repeat
    this%now=options%now
    call use_windows(this,options)
    this%state%bessel_on=options%bessel                                     ! voce 716
    if(options%contest==1) call q65_expire_callers(this%callers,this%caller_count,this%now)
    this%engine_active=.true.
    call select_q65_codec(this%codec)
    depth=options%effort
    if(options%average) depth=ior(depth,16)
    if(options%auto_clear) depth=ior(depth,128)
    clear=.false.
    again=options%repeat
    single=options%single_decode
    nqd=1
    nfq=options%receive_frequency
    ntol=options%tolerance
    mycall=options%mycall
    hiscall=options%hiscall
    hisgrid=options%hisgrid
    call system_clock(tick0)
    ! Legacy Q65 tests only emedelay > 0; its magnitude does not set the search window.
    call decode(this,callback,samples,nqd,options%utc,options%period,options%submode,nfq, &
         ntol,depth,options%low_frequency,options%high_frequency,clear,single,again,options%max_drift, &
         fresh,merge(2.5,0.,options%eme),mycall,hiscall,hisgrid,options%qso_progress,options%contest, &
         options%pileup,options%ap_cq_only,navg0,nqf)
    this%consumed=.true.
    retry=nqf
    follow=second_follows(this,0)
    if(.not.options%repeat.and.options%contest==1.and.options%period==60.and.options%submode==0) then
       do i=1,20
          if(retry(i)==0) cycle
          if(follow.and.already_listed(this,retry(i),options%average)) then     ! voce 564: ci pensano le finestre
             call leave_to_windows(this,real(retry(i)))
             cycle
          endif
          hiscall=options%hiscall
          hisgrid=options%hisgrid
          fresh=.false.
          again=.true.
          single=.true.
          depth=ior(depth,3)
          nfq=retry(i)
          ntol=5
          nqd=1
          call decode(this,callback,samples,nqd,options%utc,options%period,options%submode,nfq, &
               ntol,depth,options%low_frequency,options%high_frequency,clear,single,again,options%max_drift, &
               fresh,merge(2.5,0.,options%eme),mycall,hiscall,hisgrid,options%qso_progress,options%contest, &
               options%pileup,options%ap_cq_only,navg0,nqf)
       enddo
    endif
    ! voce 564: secondo giro delle finestre, senza lista (il primo e' dentro decode, prima della ricerca normale)
    if(this%state%windows) then
       call system_clock(tick,rate)
       this%normal_ms=max(0,int((1000*(tick-tick0))/max(1_c_int64_t,rate))-this%windows_ms)
       call decode_windows(this,callback,samples,.false.)
       call release_held(this,.false.)
    else if(.not.options%repeat) then
       this%whole_periods=this%state%navg
    endif
    status=q65_codec_status()
    call select_q65_codec(c_null_ptr)
    call q65_select(legacy_work)
    this%engine_active=.false.
  end subroutine

  subroutine use_windows(this,options)
! IC8TEM-Claude (22/12, voce 564): accende le finestre per questo periodo, o le spegne. «Single decode» e la ripetizione
! chiesta a mano guardano una frequenza sola: li' niente finestre. Con le finestre la media ha un conto dei periodi
! per ogni frequenza; spente si torna al conto unico, e se una parte della banda era stata pulita da sola la media
! riparte da capo.
    use q65_windows, only: q65_window_plan
    class(q65_decoder), target, intent(inout) :: this
    type(q65_options), intent(in) :: options
    logical on,uneven
    integer i,step
    on=options%windows
    this%window_options=options
    this%half_hz=options%window_half_hz
    if(this%half_hz<=0) call q65_window_plan(options%period,options%submode,this%half_hz,step)
    this%window_clock=options%window_start
    if(this%window_clock==0) call system_clock(this%window_clock)
    this%seen_count=0
    this%tried_count=0
    this%owed_count=0
    this%held_count=0
    this%windows_done=0
    this%windows_skipped=0
    this%windows_ms=0
    if(allocated(this%listed)) this%listed=.false.
    if(options%repeat) then
       this%state%windows=.false.               ! la media non si tocca: resta com'era
       return
    endif
    this%state%windows=on.and..not.options%single_decode
    if(on.or..not.allocated(this%state%bin_weight)) return
    uneven=.false.
    do i=0,1
       if(this%state%navg(i)>0.and.any(this%state%bin_weight(:,i)/=this%state%navg(i))) uneven=.true.
    enddo
    if(uneven) call this%clear_averages()
    deallocate(this%state%bin_weight,this%state%bin_count)
  end subroutine

  subroutine emit_diagnostic(this,line)
    use prog_args, only: data_dir
    class(q65_decoder), target, intent(inout) :: this
    character(len=*), intent(in) :: line
    integer ios
    if(associated(this%diagnostic)) then
       call this%diagnostic(trim(line))
    else if(.not.this%engine_active) then
       open(22,file=trim(data_dir)//'/q65_decodes.txt',status='unknown',position='append',iostat=ios)
       if(ios==0) then
          write(22,'(a)') trim(line)
          close(22)
       endif
    endif
  end subroutine

  subroutine decode(this,callback,iwave,nqd0,nutc,ntrperiod,nsubmode,nfqso,  &
       ntol,ndepth,nfa0,nfb0,lclearave,single_decode,lagain,max_drift0,      &
       lnewdat0,emedelay,mycall,hiscall,hisgrid,nQSOprogress,ncontest,       &
       lq65pileup,lapcqonly,navg0,nqf)

! Top-level routine that organizes the decoding of Q65 signals
! Input:  iwave            Raw data, i*2
!         nutc             UTC for time-tagging the decode
!         ntrperiod        T/R sequence length (s)
!         nsubmode         Tone-spacing indicator, 0-4 for A-E
!         nfqso            Target signal frequency (Hz)
!         ntol             Search range around nfqso (Hz)
!         ndepth           Optional decoding level
!         lclearave        Flag to clear the message-averaging arrays
!         emedelay         Sync search extended to cover EME delays
!         nQSOprogress     Auto-sequencing state for the present QSO
!         ncontest         Supported contest type
!         lq65pileup       Q65 Pileup AP flag policy
!         lapcqonly        Flag to use AP only for CQ calls
! Output: sent to the callback routine for display to user

    use timer_module, only: timer
    use packjt77
    use, intrinsic :: iso_c_binding
    use q65                               !Shared variables
    use prog_args
    use types
    use q65_callers, only: Q65_MAX_CALLERS,q65_load_callers,q65_expire_callers
 
    parameter (NMAX=300*12000)  !Max TRperiod is 300 s

    class(q65_decoder), target, intent(inout) :: this

    procedure(q65_decode_callback) :: callback
    character(len=12) :: mycall, hiscall  !Used for AP decoding
    character(len=6) :: hisgrid
    character*37 decoded                  !Decoded message
    character*37 decodes(1000)   !NBMODES: era 100 (fix 7)
    character*77 c77
    character*78 c78
    character*6 cutc
    character c6*6,c4*4,cmode*4
    character*80 fmt
    integer(c_int16_t), intent(in) :: iwave(*)
    real xdtdecodes(1000)
    real f0decodes(1000)
    integer dat4(13)                      !Decoded message as 12 6-bit integers
    integer nqf(20)
    integer nahead                    !voce 564: righe gia' lette dalle finestre
    logical later,looped              !voce 564: le finestre faranno in tempo il secondo giro; candidati gia' provati
    logical masked(MAXSEEN)           !voce 564: a finestre spente questa riga sarebbe gia' uscita, e copre la sua banda
    logical surely                    !voce 564: anche la lista della ricerca normale avrebbe risposto di sicuro
    logical aside
    real fstrong                      !voce 564: sincronismo piu' forte ancora da provare, o provato e non letto; -1 = no
    real single(20,3)                 !voce 717: sincronismi di questo periodo, prima della media
    real cand(40,3)                   !voce 717: sincronismi da provare: questo periodo e media, in ordine di frequenza
    logical cand_now(40)              !voce 717: e' di questo periodo?
    logical from_average(1000)        !voce 717: riga uscita dalla media
    real failed(100,2)                !voce 717: tentativi gia' falliti in questo periodo (frequenza, DT)
    integer nsingle,nall,nfailed
    real drift_now,drift_average      !voce 717: deriva misurata su questo periodo e sulla media
    integer stageno                       !Added by W3SZ
    integer time,history_status
    integer iflagdec                      !Recovered spare 78th bit
    logical lclearave,lnewdat0,lq65pileup,lapcqonly,unpk77_success
    logical single_decode,lagain
    complex, pointer :: c00(:)
    character(len=512) :: diagnostic_line
    type(q3list), pointer :: callers(:)
    integer :: effort,display_utc


    call this%initialize()
    call q65_select(this%state)
    this%state%legacy_output=.not.this%engine_active
    if(this%engine_active) then
       this%state%knowledge=>this%knowledge
    else
       nullify(this%state%knowledge)
       this%state%spectra_valid=.false.
       this%state%analytic_valid=.false.
       this%state%full_valid=.false.
    endif
    callers=>this%callers
    nqf=0
    effort=ndepth
! IC8TEM-Claude (11/12, voce 194): senza media (bit 16) il decoder non tiene l'array s1a (2 x iz x jz)
    this%state%avg_on=iand(effort,16).ne.0
    display_utc=nutc
    if(this%engine_active.and.ntrperiod>=60) display_utc=nutc/100

! Start by setting some parameters and allocating storage for large arrays
    call sec0(0,tdecode)
    stageno=0
    ndecodes=0
    this%state%list_done=.false.
    decodes=' '
    f0decodes=0.
    xdtdecodes=0.
    nfa=nfa0
    nfb=nfb0
    nqd=nqd0
    lnewdat=lnewdat0
    max_drift=max_drift0
    idec=-1
    idf=0
    idt=0
    nrc=-2
    mode_q65=2**nsubmode
    npts=ntrperiod*12000
    nfft1=ntrperiod*12000
    nfft2=ntrperiod*6000
    npasses=1
    nhist2=this%caller_count
    history_status=0
    if(lagain) effort=ior(effort,3)       !Use 'Deep' for manual Q65 decodes
    if(this%engine_active) then
       this%knowledge%dxcall13=hiscall
       this%knowledge%mycall13=mycall
    else
       dxcall13=hiscall
       mycall13=mycall
    endif
    if(ncontest.eq.1.and..not.this%engine_active) then
! NA VHF, WW-Digi, or ARRL Digi Contest
       call q65_load_callers(trim(data_dir)//'/tsil.3q',callers,nhist2,history_status)
       if(history_status.eq.0) call q65_expire_callers(callers,nhist2,time())
    endif

! Determine the T/R sequence: iseq=0 (even), or iseq=1 (odd)
    n=nutc
    if(.not.this%engine_active.and.ntrperiod.ge.60.and.nutc.le.2359) n=100*n
    write(cutc,'(i6.6)') n
    read(cutc,'(3i2)') ih,im,is
    nsec=3600*ih + 60*im + is
    iseq=mod(nsec/ntrperiod,2)

    if(lclearave) call q65_clravg


    if(lagain) then
       call q65_hist(nfqso,dxcall=hiscall,dxgrid=hisgrid)
    endif

    nsps=1800
    if(ntrperiod.eq.30) then
       nsps=3600
    else if(ntrperiod.eq.60) then
       nsps=7200
    else if(ntrperiod.eq.120) then
       nsps=16000
    else if(ntrperiod.eq.300) then
       nsps=41472
    endif

    baud=12000.0/nsps
! IC8TEM-Claude (11/12, voce 194): bordo alto degli array grandi del Q65 (q65_dec0): bordo del waterfall (nfb)
! o RX+F Tol, piu' il segnale (64 bin sotto, 64*(2+modo) sopra, fino a x4 con i bin uniti), la deriva e 100 Hz;
! a passi di 1000 Hz, cosi' piccoli cambi del waterfall non ripartono la media. Le chiamate per i candidati
! (f0 fino a nfb, o a nfqso+ntol con la deriva) restano sotto questo bordo. Con la media in corso il bordo
! non scende: spostare l'RX o il waterfall non deve buttare via i periodi gia' sommati.
! Anche nelle ripetute sugli stessi dati (lagain, es. i tentativi del contest con F Tol 5) non scende:
! si rifarebbero gli spettri per niente.
    top=q65_top_hz(max(nfb0,nfqso+ntol),ntol,mode_q65,baud)
    if((this%state%avg_on .and. .not.lclearave .and. maxval(navg).gt.0) .or. lagain) top=max(top,this%state%top_hz)
    this%state%top_hz=top
    this%callback => callback
    nFadingModel=1

!    ibwa=max(1,int(1.8*log(baud*mode_q65)) + 5)
!### This needs work!
    ibwa=1                          !Q65-60A
    if(mode_q65.eq.2) ibwa=3        !Q65-60B
    if(mode_q65.eq.4) ibwa=8        !Q65-60C
    if(mode_q65.eq.8) ibwa=8        !Q65-60D
    if(mode_q65.eq.16) ibwa=8       !Q65-60E
!###

!    ibwb=min(15,ibwa+4)
    ibwb=min(15,ibwa+6)
! IC8TEM-Claude (24/12, voce 777): il 120F mancava qui sopra e provava solo le larghezze del sottomodo A (2-45 Hz). Si
! aggiungono quelle di C, D ed E senza togliere le sue: misurato col simulatore, 15 file, largo 300 Hz a -21 dB da 0 a 9,
! largo 150 Hz a -23 dB da 6 a 12, stretto come prima (partire da 8 perdeva: 1 Hz a -26 dB da 12 a 4)
    if(mode_q65.eq.32) ibwb=14      !Q65-120F
    maxiters=40
    if(iand(effort,3).eq.2) maxiters=60
    if(iand(effort,3).eq.3) then
       ibwa=max(1,ibwa-2)
       ibwb=min(15,ibwb+2)
       maxiters=100
    endif
! IC8TEM-Claude (29/12, voce 822): C, D ed E qui sopra a profondita' 1 provano solo 131 e 227 Hz, e un segnale quasi fermo si perde.
! Nel secondo giro di QMAP si provano solo le strette (15, 26 e 45 Hz), sui segnali che il giro normale non ha letto
    if(this%state%narrow_only .and. mode_q65.ge.4 .and. mode_q65.le.16) then
       ibwa=5
       ibwb=7
    endif

! Generate codewords for full-AP list decoding
    if(ichar(hiscall(1:1)).eq.0) hiscall=' '
    if(ichar(hisgrid(1:1)).eq.0) hisgrid=' '
    ncw=0
    if(nqd.eq.1 .or. lagain .or. ncontest.eq.1) then
       if(ncontest.eq.1) then
          call q65_set_list2(mycall,hiscall,hisgrid,callers,nhist2,   &
               codewords,ncw)
       else
          call q65_set_list(mycall,hiscall,hisgrid,codewords,ncw)
       endif
    endif
    ! IC8TEM-Claude (23/12, voce 730, da WSJT-X 25422ef70): qui si codificava un messaggio vuoto dentro codewords(:,1), e il
    ! primo candidato della lista full-AP andava perso. Il codec si prepara da solo alla prima decodifica
    nused=1
    iavg=0

! W3SZ patch: Initialize AP params here, rather than afer the call to ana64().
    call ft8apset(mycall,hiscall,ncontest,apsym0,aph10,this%state%knowledge) ! Generate ap symbols
    where(apsym0.eq.-1) apsym0=0
    npasses=2
    if(nQSOprogress.eq.5) npasses=3

! IC8TEM-Claude (22/12, voce 564): finestre strette multiple accese: spettri e media, poi subito il giro con la lista
! su tutta la banda; la ricerca normale qui sotto salta chi e' gia' stato letto
    if(this%state%windows .and. .not.lagain) then
       this%state%spectra_only=.true.
       call q65_dec0(iavg,iwave,ntrperiod,nfqso,ntol,lclearave,  &
            emedelay,xdt,f0,snr1,width,dat4,snr2,idec,stageno)
       this%state%spectra_only=.false.
       if(lnewdat0) then
          this%whole_periods(iseq)=min(navg(iseq),this%whole_periods(iseq)+1)
          this%period_number(iseq)=this%period_number(iseq)+1
       endif
       call timer('q65_wind',0)
       call decode_windows(this,callback,iwave,.true.)
       call timer('q65_wind',1)
       nhist2=this%caller_count                !un nominativo nuovo letto adesso resta nell'elenco
    endif
    nahead=0
    later=.false.
    looped=.false.
    surely=.false.
    fstrong=-1.
    masked=.false.
    nsingle=0
    nall=-1
    nfailed=0
    from_average=.false.
    if(this%state%windows) then
! Quello che sta sulla banda di un segnale letto dalle finestre lo provano loro nel secondo giro, a segnale tolto. Se per
! il secondo giro non c'e' tempo la ricerca normale fa le stesse prove che farebbe a finestre spente (covered)
       later=second_follows(this,this%normal_ms)
       nahead=this%seen_count
       ndecodes=nahead
       decodes(1:ndecodes)=this%seen(1:ndecodes)%message
       f0decodes(1:ndecodes)=this%seen(1:ndecodes)%f0
       xdtdecodes(1:ndecodes)=this%seen(1:ndecodes)%dt
       if(this%state%list_done(0)) then
          i=surely_listed(this,nahead,nfqso,ntol)
          surely=i.gt.0
          if(surely) call read_today(i)
          if(i.lt.0) this%state%list_done(0)=.false.
       endif
! IC8TEM-Claude (25/12, voce 784): non e' sicuro che la ricerca normale con la lista avrebbe risposto, e per il secondo giro non
! c'e' tempo: si lascia fare a lei, che costa poco e se risponde si ferma li', come a finestre spente. Prima si passava dritti ai
! tentativi senza lista, che durano secondi: su un PC lento la decodifica finiva a 7-8 s, con 3,6 disponibili (voce 781)
       if(.not.surely .and. .not.later) this%state%list_done(0)=.false.
    endif

    call timer('q65_dec0',0)
! Call top-level routine in q65 module: establish sync and try for a
! q3 or q0 decode.
    call q65_dec0(iavg,iwave,ntrperiod,nfqso,ntol,lclearave,  &
         emedelay,xdt,f0,snr1,width,dat4,snr2,idec,stageno)
    call timer('q65_dec0',1)

    if(idec.ge.0) then
       dtdec=xdt                    !We have a q3 or q0 decode at nfqso
       f0dec=f0
       go to 100
    endif

    if(ncontest.eq.1 .and. lagain .and. iand(effort,16).eq.16) go to 50
    if(ncontest.eq.1 .and. lagain .and. iand(effort,16).eq.0) go to 100
! voce 564: la lista ha gia' risposto alle finestre. Come quando risponde qui sopra: subito agli altri sincronismi. Se pero'
! la ricerca normale con la lista forse non avrebbe risposto, il sincronismo piu' forte si prova per primo, come allora
    if(this%state%list_done(0)) then
       if(surely .or. any(abs(this%seen(1:nahead)%f0-f0).le.(0.5*mode_q65+1.1)*df .and. &
            .not.this%seen(1:nahead)%averaged)) go to 110
       fstrong=f0
       if(later) go to 110
    endif

! Prepare for a single-period decode with iaptype = 0, 1, 2, or 4
    jpk0=(xdt+1.0)*6000                      !Index of nominal start of signal
    if(ntrperiod.le.30) jpk0=(xdt+0.5)*6000  !For shortest sequences
    if(jpk0.lt.0) jpk0=0
    call q65_analytic(iwave,npts,q65_above_cut(f0))
    c00=>this%state%analytic          !Convert to complex c00() at 6000 Sa/s
    if(q65_above_cut(f0)) c00=>this%state%analytic_full      !voce 780: un tono sta sopra i 3000 Hz
    if(lapcqonly) npasses=1
    iaptype=0
    call note_attempt(this,f0)
    f0try=f0
    xdttry=xdt
    do ipass=0,npasses                  !Loop over AP passes
       apmask=0                         !Try first with no AP information
       apsymbols=0
       if(ipass.ge.1) then
          ! Subsequent passes use AP information appropiate for nQSOprogress
          call q65_ap(nQSOprogress,ipass,ncontest,lq65pileup,lapcqonly,iaptype, &
               apsym0,apmask1,apsymbols1)
          write(c78,1050) apmask1
1050      format(78i1)
          read(c78,1060) apmask
1060      format(13b6.6)
          write(c78,1050) apsymbols1
          read(c78,1060) apsymbols
       endif

       call timer('q65loop1',0)
       call q65_loops(this%workspace,c00,npts/2,nsps/2,nsubmode,effort,jpk0,   &
            xdt,f0,iaptype,xdt1,f1,snr2,dat4,idec)
       call timer('q65loop1',1)
       if(idec.ge.0) then
          dtdec=xdt1
          f0dec=f1
          go to 100       !Successful decode, we're done
       endif
    enddo  ! ipass
    call note_failed(f0try,xdttry)

    if(fstrong.ge.0.) go to 100       !voce 564: la lista ha gia' risposto, prima della media gli altri di questo periodo
    if(iand(effort,16).eq.0 .or. periods_near(this,nfqso,ntol).lt.2) go to 100
! voce 564: qui a finestre spente Auto Clear Avg avrebbe appena azzerato la media: prima i sincronismi di questo periodo
    if(this%state%windows .and. .not.lagain .and. this%whole_periods(iseq).lt.2) go to 100

! There was no single-transmission decode. Try for an average 'q3n' decode.
! IC8TEM-Claude (23/12, voce 717): la ricerca sulla media riscrive la lista dei sincronismi (candidates). Quelli di questo
! periodo si mettono da parte e si provano comunque: chi c'e' solo adesso, o si e' spostato, nella media si perde. Difetto di
! WSJT-X, segnalato da OZ9AAR
50  nsingle=min(ncand,size(single,1))
    single(1:nsingle,:)=candidates(1:nsingle,:)
    drift_now=drift
    iavg=1
    this%state%singles_done=looped
    if(this%state%windows .and. .not.lagain) then
! voce 564: messaggi della media messi da parte dalle finestre: chi e' in QSO con me si scrive subito
       this%caller_count=nhist2
       i=this%seen_count
       call release_held(this,.true.)
       nhist2=this%caller_count
       do i=i+1,this%seen_count
          ndecodes=min(ndecodes+1,1000)
          decodes(ndecodes)=this%seen(i)%message
          f0decodes(ndecodes)=-1.e6
       enddo
       if(looped .and. this%whole_periods(iseq).lt.2) go to 900     !a finestre spente la media sarebbe stata appena azzerata
       if(this%state%list_done(1) .or. periods_near(this,nfqso,ntol).lt.2) then
! Le finestre hanno gia' trovato con la lista qualcuno vicino a RX, adesso o nella media, oppure li' la media e' stata appena
! pulita: ci si ferma qui, come a finestre spente (da questa media potrebbe uscire un messaggio vecchio)
          if(later .and. looped) go to 900
          if(.not.later) then              !la lista non si rifa': il sincronismo piu' forte della media, poi gli altri
             if(periods_near(this,nfqso,ntol).ge.2) iavg=2
             call q65_dec0(iavg,iwave,ntrperiod,nfqso,ntol,lclearave,  &
                  emedelay,xdt,f0,snr1,width,dat4,snr2,idec,stageno)
             if(idec.ge.0) then
                dtdec=xdt
                f0dec=f0
                nused=q65_periods_at(f0)
             endif
          endif
          go to 110
       endif
    endif
    call timer('list_avg',0)
! Call top-level routine in q65 module: establish sync and try for a q3
! decode, this time using the cumulative 's1a' symbol spectra.
    call q65_dec0(iavg,iwave,ntrperiod,nfqso,ntol,lclearave,  &
         emedelay,xdt,f0,snr1,width,dat4,snr2,idec,stageno)
    call timer('list_avg',1)

    if(idec.ge.0) then
       dtdec=xdt               !We have a list-decode result from averaged data
       f0dec=f0
       nused=q65_periods_at(f0)
       go to 100
    endif

! There was no 'q3n' decode.  Try for a 'q[0124]n' decode.
! Call top-level routine in q65 module: establish sync and try for a q[012]n
! decode, this time using the cumulative 's1a' symbol spectra.

    call timer('q65_avg ',0)
    iavg=2
    call q65_dec0(iavg,iwave,ntrperiod,nfqso,ntol,lclearave,  &
         emedelay,xdt,f0,snr1,width,dat4,snr2,idec,stageno)
    call timer('q65_avg ',1)
    if(idec.ge.0) then
       dtdec=xdt                          !We have a q[012]n result
       f0dec=f0
       nused=q65_periods_at(f0)
    endif

100 if(idec.lt.0 .and. max_drift.eq.50) then
       stageno = 5
       call timer('q65_dec0',0)
       ! Call top-level routine in q65 module: establish sync and try for a
       ! q3 or q0 decode.
       call q65_dec0(iavg,iwave,ntrperiod,nfqso,ntol,lclearave,  &
            emedelay,xdt,f0,snr1,width,dat4,snr2,idec,stageno)
       call timer('q65_dec0',1)
       if(idec.ge.0) then
          dtdec=xdt             !We have a q[012]n result
          f0dec=f0
       endif
    endif                       ! if(idec.lt.0)

110 decoded='                                     '
    if(idec.ge.0) then
! idec Meaning
! ------------------------------------------------------
! -1:  No decode
!  0:  Decode without AP information
!  1:  Decode with AP for "CQ        ?   ?"
!  2:  Decode with AP for "MyCall    ?   ?"
!  3:  Decode with AP for "MyCall DxCall ?"

! Unpack decoded message for display to user
       iflagdec=iand(dat4(13),1)     !Recover the spare 78th bit before it's shifted away
       write(c77,1000) dat4(1:12),dat4(13)/2
1000   format(12b6.6,b5.5)
       call q65_unpack(c77,1,decoded,unpk77_success) !Unpack to get decoded
       idupe=0
       do i=1,ndecodes
          if(decodes(i).ne.decoded) cycle
          idupe=1
          if(i.le.nahead .and. iavg.eq.0) call read_today(i)              !voce 564
       enddo
! voce 564: dalla media esce un messaggio di prima di chi in questo periodo e' gia' stato letto
       if(iavg.ge.1 .and. this%state%windows) then
          if(sender_heard(this,decoded)) idupe=1
       endif
       if(idupe.eq.0 .and. unpk77_success) then
          ndecodes=min(ndecodes+1,1000)
          decodes(ndecodes)=decoded
          f0decodes(ndecodes)=f0dec
          xdtdecodes(ndecodes)=dtdec
          from_average(ndecodes)=iavg.ge.1                                !voce 717
          call q65_snr(dat4,dtdec,f0dec,mode_q65,snr2)
          nsnr=nint(snr2)
          call this%callback(nutc,snr1,nsnr,dtdec,f0dec,decoded,    &
               idec,nused,ntrperiod,iflagdec)
          if(ncontest.eq.1) then
             call record_caller(this,nint(f0dec),decoded,callers,nhist2,history_status.eq.0)
          else
             call q65_hist(nint(f0dec),msg0=decoded)
          endif
          if(iand(effort,128).ne.0 .and. .not.lagain .and.      &
               int(abs(f0dec-nfqso)).le.ntol ) then                       !AutoClrAvg
             call clear_average_of(this,decoded,dat4,f0dec,dtdec,mode_q65/2+1)
             this%whole_periods(iseq)=0
          endif
          call note_decode(this,decoded,dat4,f0dec,dtdec,snr2,iavg.ge.1)
          call sec0(1,tdecode)
          if(associated(this%diagnostic).or..not.this%engine_active) then
! Save decoding parameters to q65_decoded.dat, for later analysis.
             write(cmode,'(i3)') ntrperiod
             cmode(4:4)=char(ichar('A')+nsubmode)
             c6=hiscall(1:6)
             if(c6.eq.'      ') c6='<b>   '
             c4=hisgrid(1:4)
             if(c4.eq.'    ') c4='<b> '
             fmt='(i6.4,1x,a4,i5,4i2,8i3,i4,f6.2,f7.1,f6.1,f7.1,f6.2,'//   &
                  '1x,a6,1x,a6,1x,a4,1x,a)'
             if(ntrperiod.le.30) fmt(5:5)='6'
             if(idec.eq.3) nrc=0
             write(diagnostic_line,fmt) display_utc,cmode,nfqso,nQSOprogress,idec,idfbest,idtbest, &
                  ibwa,ibwb,ibw,ndistbest,nused,icand,ncand,nrc,effort,xdt,    &
                  f0,snr2,plog,tdecode,mycall(1:6),c6,c4,trim(decoded)
             call emit_diagnostic(this,diagnostic_line)
          endif
       endif
    endif
    navg0=1000*navg(0) + navg(1)
    if(single_decode .or. lagain) go to 900
    if(later .and. looped) go to 900              !voce 564: ai sincronismi della media pensano le finestre dopo
    if(this%state%list_done(0) .and. .not.looped) then
! voce 564: il sincronismo provato per primo copre la sua banda solo dal suo posto in ordine di frequenza, come gli altri
       if(idec.ge.0) fstrong=-1.
       nahead=min(ndecodes,MAXSEEN)
    endif

    call merge_candidates()                       !voce 717
    drift_average=drift
    do icand=1,nall
! Prepare for single-period candidate decodes with iaptype = 0, 1, 2, or 4
       snr1=cand(icand,1)
       xdt= cand(icand,2)
       f0 = cand(icand,3)
       if(nsingle.gt.0) drift=merge(drift_now,drift_average,cand_now(icand))      !voce 717
       if(ncontest.ne.-1 .and. max_drift.eq.0 .and. &
            any(failed(1:nfailed,1).eq.f0 .and. failed(1:nfailed,2).eq.xdt)) go to 800     !voce 717
       if(abs(f0-fstrong).lt.0.01 .and. .not.later .and. .not.looped) go to 800    !voce 564: appena provato, uguale
       do i=1,ndecodes
          fdiff=f0-f0decodes(i)
          if(fdiff.gt.-baud*mode_q65 .and. fdiff.lt.65*baud*mode_q65) then
             if(hidden(i,f0,cand_now(icand))) go to 800                   !voce 564, 717
          endif
       enddo
       aside=.false.
       do i=1,merge(min(ndecodes,MAXSEEN),0,later)    !voce 564: sulla banda di un segnale letto ci pensano le finestre
          fdiff=f0-f0decodes(i)
          if(fdiff.le.-baud*mode_q65 .or. fdiff.ge.65*baud*mode_q65 .or. this%seen(i)%averaged) cycle
          if(abs(fdiff).gt.(0.5*mode_q65+1.1)*df) aside=.true.
       enddo
       if(aside) then
          call leave_to_windows(this,f0)
          go to 800
       endif

!###  TEST REGION
       if(ncontest.eq.-1) then
          call timer('q65_dec0',0)
! Call top-level routine in q65 module: establish sync and try for a
! q3 or q0 decode.
          call q65_dec0(iavg,iwave,ntrperiod,nint(f0),ntol,lclearave,  &
               emedelay,xdt,f0,snr1,width,dat4,snr2,idec,stageno)
          call timer('q65_dec0',1)
          if(idec.ge.0) then
             dtdec=xdt                    !We have a q3 or q0 decode at f0
             f0dec=f0
             go to 200
          endif
       endif
!###
       jpk0=(xdt+1.0)*6000                   !Index of nominal start of signal
       if(ntrperiod.le.30) jpk0=(xdt+0.5)*6000  !For shortest sequences
       if(jpk0.lt.0) jpk0=0
       call q65_analytic(iwave,npts,q65_above_cut(f0))
    c00=>this%state%analytic       !Convert to complex c00() at 6000 Sa/s
       if(q65_above_cut(f0)) c00=>this%state%analytic_full      !voce 780: un tono sta sopra i 3000 Hz
       call ft8apset(mycall,hiscall,ncontest,apsym0,aph10,this%state%knowledge) ! Generate ap symbols
       where(apsym0.eq.-1) apsym0=0

       npasses=2
       if(nQSOprogress.eq.5) npasses=3
       if(lapcqonly) npasses=1
       iaptype=0
       call note_attempt(this,f0)
       f0try=f0
       xdttry=xdt
       do ipass=0,npasses                  !Loop over AP passes
!          write(*,3001) nutc,icand,ipass,f0,xdt,snr1
!3001      format('a',i5.4,2i3,3f7.1)
          apmask=0                         !Try first with no AP information
          apsymbols=0
          if(ipass.ge.1) then
          ! Subsequent passes use AP information appropiate for nQSOprogress
             call q65_ap(nQSOprogress,ipass,ncontest,lq65pileup,lapcqonly,iaptype, &
                  apsym0,apmask1,apsymbols1)
             write(c78,1050) apmask1
             read(c78,1060) apmask
             write(c78,1050) apsymbols1
             read(c78,1060) apsymbols
          endif

          call timer('q65loop2',0)
          call q65_loops(this%workspace,c00,npts/2,nsps/2,nsubmode,effort,jpk0,   &
               xdt,f0,iaptype,xdt1,f1,snr2,dat4,idec)
          call timer('q65loop2',1)
!          write(*,3001) '=e',nfqso,ntol,ndepth,xdt,f0,idec
          if(idec.ge.0) then
             dtdec=xdt1
             f0dec=f1
             go to 200       !Successful decode, we're done
          endif
       enddo  ! ipass
       call note_failed(f0try,xdttry)

200    decoded='                                     '
       if(idec.ge.0) then
! Unpack decoded message for display to user
          iflagdec=iand(dat4(13),1)  !Recover the spare 78th bit before it's shifted away
          write(c77,1000) dat4(1:12),dat4(13)/2
          call q65_unpack(c77,1,decoded,unpk77_success) !Unpack to get decoded
          idupe=0
          do i=1,ndecodes
             if(decodes(i).ne.decoded) cycle
             idupe=1
             if(i.le.nahead) call read_today(i)                           !voce 564
          enddo
          if(idupe.eq.0 .and. unpk77_success) then
             ndecodes=min(ndecodes+1,1000)
             decodes(ndecodes)=decoded
             f0decodes(ndecodes)=f0dec
             call q65_snr(dat4,dtdec,f0dec,mode_q65,snr2)
             nsnr=nint(snr2)
             call this%callback(nutc,snr1,nsnr,dtdec,f0dec,decoded,    &
                  idec,nused,ntrperiod,iflagdec)
             if(ncontest.eq.1) then
                call record_caller(this,nint(f0dec),decoded,callers,nhist2,history_status.eq.0)
             else
                call q65_hist(nint(f0dec),msg0=decoded)
             endif
             if(iand(effort,128).ne.0 .and. .not.lagain .and.      &
                  int(abs(f0dec-nfqso)).le.ntol ) then                    !AutoClrAvg
                call clear_average_of(this,decoded,dat4,f0dec,dtdec,mode_q65/2+1)
                this%whole_periods(iseq)=0
             endif
             call note_decode(this,decoded,dat4,f0dec,dtdec,snr2,.false.)
             call sec0(1,tdecode)
             if(associated(this%diagnostic).or..not.this%engine_active) then
! Save decoding parameters to q65_decoded.dat, for later analysis.
                write(cmode,'(i3)') ntrperiod
                cmode(4:4)=char(ichar('A')+nsubmode)
                c6=hiscall(1:6)
                if(c6.eq.'      ') c6='<b>   '
                c4=hisgrid(1:4)
                if(c4.eq.'    ') c4='<b> '
                fmt='(i6.4,1x,a4,i5,4i2,8i3,i4,f6.2,f7.1,f6.1,f7.1,f6.2,'//   &
                     '1x,a6,1x,a6,1x,a4,1x,a)'
                if(ntrperiod.le.30) fmt(5:5)='6'
                if(idec.eq.3) nrc=0
                write(diagnostic_line,fmt) display_utc,cmode,nfqso,nQSOprogress,idec,idfbest,    &
                     idtbest,ibwa,ibwb,ibw,ndistbest,nused,icand,nall,nrc,  &
                     effort,xdt,f0,snr2,plog,tdecode,mycall(1:6),c6,c4,      &
                     trim(decoded)
                call emit_diagnostic(this,diagnostic_line)
             endif
          endif
       endif
800    continue
    enddo  ! icand
! voce 564: il sincronismo piu' forte, se qui sopra non e' toccato a lui, lo provano le finestre
    if(later .and. .not.looped .and. fstrong.ge.0.) then
       if(.not.any(abs(this%tried(1:this%tried_count)-fstrong).lt.0.6*df)) call leave_to_windows(this,fstrong)
    endif
    looped=.true.
    if(later) later=second_follows(this,0)     !voce 564: se nel frattempo il tempo e' finito, la media si guarda qui sotto
    if(iavg.eq.0 .and. iand(effort,16).ne.0) then
       if(periods_near(this,nfqso,ntol).ge.2) go to 50
       if(this%state%windows .and. this%whole_periods(iseq).ge.2) go to 50     !voce 564: pulita solo li', altrove la media c'e'
    endif

900 if(ncontest.ne.1 .or. lagain) go to 999
    if(ntrperiod.ne.60 .or. nsubmode.ne.0) go to 999

! This is first time here, and we're running Q65-60A in NA VHF Contest mode.
! Return a list of potential sync frequencies at which to try q3 decoding.

    k=0
    nqf=0
    bw=baud*mode_q65*65
    if(nall.lt.0) call merge_candidates()         !voce 717
    do ipass=1,2                                  !voce 717: prima quelli di questo periodo, il posto e' per 20
    do i=1,nall
       if(cand_now(i).neqv.ipass.eq.1) cycle
       f0 = cand(i,3)
       do j=1,ndecodes          ! Already decoded one at or near this frequency?
          fj=f0decodes(j)
          if(f0.gt.fj-5.0 .and. f0.lt.fj+bw+5.0) then
             if(hidden(j,f0,cand_now(i))) go to 990                       !voce 564, 717
          endif
       enddo
       if(k.ge.size(nqf)) exit                                            !voce 717
       k=k+1
       nqf(k)=nint(f0)
990    continue
    enddo
    enddo

999 this%caller_count=nhist2
    return

  contains

    logical function hidden(k,f,now)
! IC8TEM-Claude (22/12, voce 564): il sincronismo a f, che sta sulla banda della riga k, si salta? Una riga letta dalle
! finestre: vedi covered. Una riga di adesso copre sempre la sua banda, a meno che a finestre spente non sarebbe uscita,
! perche' coperta lei stessa da un sincronismo piu' in basso, che qui e' rimasto alle finestre
      integer, intent(in) :: k
      real, intent(in) :: f
      logical, intent(in) :: now               ! voce 717: sincronismo di questo periodo. Una riga della media non lo copre: in
      if(k.le.nahead) then                     ! questo periodo i suoi toni non si vedono, li' sopra c'e' un altro
         hidden=covered(this,k,f,later,masked(k))
      else
         hidden=abs(f-f0decodes(k)).le.(0.5*mode_q65+1.1)*df
         if(.not.hidden .and. now .and. from_average(k)) return
         if(.not.hidden) hidden=.not.any(f0decodes(k)-this%owed(1:this%owed_count).gt.-baud*mode_q65 .and. &
              f0decodes(k)-this%owed(1:this%owed_count).lt.65*baud*mode_q65)
      endif
    end function

    subroutine merge_candidates()
! IC8TEM-Claude (23/12, voce 717): i sincronismi da provare, in ordine di frequenza (il primo tono di un segnale viene prima
! dei suoi dati): quelli di questo periodo, se la media li ha appena sostituiti, e quelli della media. Un doppio vale una volta
      integer m,n
      nall=min(ncand,20)
      cand(1:nall,:)=candidates(1:nall,:)
      cand_now(1:nall)=iavg.eq.0
      do m=1,nsingle
         n=0
         do i=1,nall
            if(cand(i,3).eq.single(m,3) .and. cand(i,2).eq.single(m,2)) n=i
         enddo
         if(n.gt.0) then
            cand_now(n)=.true.
            cycle
         endif
         n=count(cand(1:nall,3).le.single(m,3))
         cand(n+2:nall+1,:)=cand(n+1:nall,:)
         cand_now(n+2:nall+1)=cand_now(n+1:nall)
         cand(n+1,:)=single(m,:)
         cand_now(n+1)=.true.
         nall=nall+1
      enddo
    end subroutine

    subroutine note_failed(f,dt)
! IC8TEM-Claude (23/12, voce 717): sugli stessi campioni, alla stessa frequenza e DT, riprovare darebbe lo stesso niente
      real, intent(in) :: f,dt
      if(nfailed.ge.size(failed,1)) return
      nfailed=nfailed+1
      failed(nfailed,:)=[f,dt]
    end subroutine

    subroutine read_today(k)
! IC8TEM-Claude (22/12, voce 564): la riga k delle finestre sarebbe uscita, a questo punto, anche a finestre spente. Da qui
! copre la sua banda, e Auto Clear Avg avrebbe azzerato la media
      integer, intent(in) :: k
      masked(k)=.true.
      if(iand(effort,128).ne.0 .and. .not.lagain .and. int(abs(f0decodes(k)-nfqso)).le.ntol) this%whole_periods(iseq)=0
    end subroutine

  end subroutine decode


  subroutine note_decode(this,decoded,dat4,f0,dt,snr,averaged)
! IC8TEM-Claude (22/12, voce 564): righe gia' date, in questo periodo e nei prossimi, per le finestre
    use q65, only: iseq
    class(q65_decoder), target, intent(inout) :: this
    character(len=*), intent(in) :: decoded
    integer, intent(in) :: dat4(13)
    real, intent(in) :: f0,dt,snr
    logical, intent(in) :: averaged
    this%given_last=mod(this%given_last,MAXGIVEN)+1
    this%given(this%given_last)=q65_given(decoded,f0,iseq,this%period_number(iseq))
    if(this%seen_count.ge.MAXSEEN) return
    this%seen_count=this%seen_count+1
    this%seen(this%seen_count)=q65_seen(decoded,dat4,f0,dt,0,averaged,snr=snr)
  end subroutine

  logical function already_given(this,message,f0)
! IC8TEM-Claude (22/12, voce 564): riga gia' data nei periodi scorsi, che la media puo' ricordare ancora (costante di tempo
! 4 periodi: dopo 8 ne resta un decimo). Sulla frequenza del QSO si ripete, come a finestre spente
    use q65, only: df,mode_q65,iseq
    class(q65_decoder), intent(in) :: this
    character(len=*), intent(in) :: message
    real, intent(in) :: f0
    integer i
    already_given=.false.
    if(abs(f0-this%window_options%receive_frequency).le.this%half_hz+2.0) return
    do i=1,MAXGIVEN
       if(this%given(i)%message.ne.message .or. this%given(i)%sequence.ne.iseq) cycle
       if(this%period_number(iseq)-this%given(i)%period.gt.8) cycle
       if(abs(this%given(i)%f0-f0).le.(mode_q65+2)*df) already_given=.true.
    enddo
  end function

  subroutine release_held(this,mine_only)
! IC8TEM-Claude (22/12, voce 564): scrive i messaggi letti dalla media che in questo periodo non si vedevano, se la
! stazione non e' stata letta adesso con un altro messaggio. mine_only = solo la frequenza RX e il DX del QSO
    class(q65_decoder), target, intent(inout) :: this
    logical, intent(in) :: mine_only
    type(q65_held) :: one
    character(len=13) :: who
    integer i,kept
    kept=0
    do i=1,this%held_count
       one=this%held(i)
       who=message_sender(one%what%message)
       if(mine_only .and. abs(one%what%f0-this%window_options%receive_frequency).gt.this%half_hz+2.0 .and. &
            (who.eq.' ' .or. who.ne.this%window_options%hiscall)) then
          kept=kept+1
          this%held(kept)=one
          cycle
       endif
       if(any(this%seen(1:this%seen_count)%message.eq.one%what%message)) cycle
       if(sender_heard(this,one%what%message)) cycle
       call write_averaged(this,one)
    enddo
    this%held_count=kept
  end subroutine

  subroutine write_averaged(this,one)
! IC8TEM-Claude (22/12, voce 564): riga uscita dalla media prima della decodifica normale
    use q65, only: q65_hist
    class(q65_decoder), target, intent(inout) :: this
    type(q65_held), intent(in) :: one
    associate(x=>one%what,o=>this%window_options)
      this%state%bessel=.false.                 !voce 716: le finestre strette non usano la metrica di Bessel
      call this%callback(o%utc,one%snr1,one%snr,x%dt,x%f0,x%message,3,one%nused,o%period,iand(x%dat4(13),1))
      call note_decode(this,x%message,x%dat4,x%f0,x%dt,real(one%snr),.true.)
      this%seen(this%seen_count)%width=x%width
      if(o%contest.eq.1) then
         call record_caller(this,nint(x%f0),x%message,this%callers,this%caller_count,.false.)
      else
         call q65_hist(nint(x%f0),msg0=x%message)
      endif
      if(o%auto_clear .and. o%average) call clear_average_of(this,x%message,x%dat4,x%f0,x%dt,x%width)
    end associate
  end subroutine

  function message_sender(text) result(call1)
! IC8TEM-Claude (22/12, voce 564): chi trasmette: la seconda parola, o quella dopo CQ (CQ DX, CQ TEST, CQ 290...), senza
! le parentesi dei nominativi lunghi; vuoto se non si sa («<...>»)
    character(len=*), intent(in) :: text
    character(len=13) :: call1
    integer a,b,m
    call1=' '
    a=index(text,' ')
    if(a.le.1) return
    do m=1,2
       b=index(text(a+1:),' ')+a
       if(b.le.a+1) exit
       call1=text(a+1:b-1)
       if(text(1:3).ne.'CQ ') exit
       if(scan(trim(call1),'0123456789').gt.0 .and. verify(trim(call1),'0123456789').gt.0) exit
       a=b
    enddo
    if(call1(1:1).ne.'<') return
    b=index(call1,'>')
    if(b.le.2 .or. index(call1,'...').gt.0) then
       call1=' '
    else
       call1=call1(2:b-1)
    endif
  end function

  logical function sender_heard(this,text)
! IC8TEM-Claude (22/12, voce 564): la stazione che manda questo messaggio e' gia' stata letta in questo periodo
    class(q65_decoder), intent(in) :: this
    character(len=*), intent(in) :: text
    sender_heard=call_heard(this,message_sender(text))
  end function

  logical function call_heard(this,call1)
    class(q65_decoder), intent(in) :: this
    character(len=*), intent(in) :: call1
    integer i
    call_heard=.false.
    if(call1.eq.' ') return
    do i=1,this%seen_count
       if(message_sender(this%seen(i)%message).eq.call1) call_heard=.true.
    enddo
  end function

  subroutine note_attempt(this,f0)
! IC8TEM-Claude (22/12, voce 564): frequenze gia' provate senza la lista: le finestre non rifanno lo stesso lavoro
    class(q65_decoder), target, intent(inout) :: this
    real, intent(in) :: f0
    if(this%tried_count.ge.MAXSEEN) return
    this%tried_count=this%tried_count+1
    this%tried(this%tried_count)=f0
  end subroutine

  subroutine leave_to_windows(this,f0)
! IC8TEM-Claude (22/12, voce 564): la decodifica normale non prova qui perche' ci pensa il secondo giro
    class(q65_decoder), intent(inout) :: this
    real, intent(in) :: f0
    if(this%owed_count.ge.MAXSEEN) return
    if(any(abs(this%owed(1:this%owed_count)-f0).lt.0.1)) return
    this%owed_count=this%owed_count+1
    this%owed(this%owed_count)=f0
  end subroutine

  logical function covered(this,i,f0,later,masked)
! IC8TEM-Claude (22/12, voce 564): la ricerca normale salta il sincronismo che ha trovato a f0, sulla banda della riga i
! che le finestre hanno gia' letto? Un messaggio uscito dalla media non copre niente: la stazione adesso puo' dire altro.
!  masked = a finestre spente la riga sarebbe gia' uscita a questo punto (la lista su RX, o un sincronismo piu' forte): da
!  li' in poi copre la sua banda, come sempre.
!  later = dopo ci pensano le finestre: sulla frequenza esatta della riga non si riprova, a meno che li' ci sia anche un
!  altro. Se invece manca il tempo si riprova, come a finestre spente: se esce la stessa riga diventa masked.
    use q65, only: df,mode_q65
    class(q65_decoder), intent(in) :: this
    integer, intent(in) :: i
    real, intent(in) :: f0
    logical, intent(in) :: later
    logical, intent(inout) :: masked
    logical :: here
    covered=.false.
    if(this%seen(i)%averaged) return
    here=abs(f0-this%seen(i)%f0).le.(0.5*mode_q65+1.1)*df
    if(here .and. later) then
       covered=.not.this%seen(i)%crowded
! Si legge di sicuro anche senza la lista? La soglia del Q65 e' un tono di circa 2,6 volte il rumore di un passo
       if(stands_out(this,i,3.0,0.)) masked=.true.
    else
       covered=masked
    endif
  end function

  real function tone_level(this,i)
! IC8TEM-Claude (22/12, voce 564): energia di un tono della riga i, in volte il rumore di un passo di frequenza; meno se il
! segnale e' allargato (width: q65_remove_signal)
    use q65, only: mode_q65,nsps
    class(q65_decoder), intent(in) :: this
    integer, intent(in) :: i
    tone_level=0.
    if(this%seen(i)%averaged) return
    tone_level=10.0**(0.1*this%seen(i)%snr)*2500.0*nsps/12000.0/(2*max(0,this%seen(i)%width-max(1,mode_q65/2)-1)+1)
  end function

  logical function stands_out(this,i,least,others)
! IC8TEM-Claude (22/12, voce 564): la riga i e' forte almeno least (mezzo dB in piu' a ogni sottomodo) e stacca di 1,4 volte,
! rumore compreso, chi disturba la sua decodifica: others, i sincronismi rimasti sulla sua banda e le righe che ci stanno
    use q65, only: mode_q65,df
    class(q65_decoder), intent(in) :: this
    integer, intent(in) :: i
    real, intent(in) :: least,others
    real x,other
    integer k
    x=tone_level(this,i)
    other=max(others,this%seen(i)%rival)
    do k=1,this%seen_count
       if(k.ne.i .and. abs(this%seen(k)%f0-this%seen(i)%f0).le.65*mode_q65*df) other=max(other,tone_level(this,k))
    enddo
    stands_out=x.ge.least*mode_q65**0.166 .and. 1.0+x.ge.1.4*(1.0+other)
  end function

  integer function surely_listed(this,n,nfqso,ntol)
! IC8TEM-Claude (22/12, voce 564): quale delle prime n righe, lette con la lista, avrebbe letto anche la ricerca normale con
! la lista su RX +- F Tol; 0 = forse nessuna, -1 = un messaggio che le finestre non hanno dato: allora la fa lei.
! E' la stessa ricerca (q65_ccf_85, poi q65_dec_q3) con tutti i messaggi della lista, ma nelle sole celle che contano: i
! sincronismi piu' forti e le righe lette. Li' il messaggio migliore deve staccare il secondo di 1,1 volte, qui di 1,15
    use q65
    class(q65_decoder), intent(in) :: this
    integer, intent(in) :: n,nfqso,ntol
    integer, parameter :: NEAR_BIN(5)=[0,-1,1,0,0],NEAR_LAG(5)=[0,0,0,-1,1]
    character(len=37) :: decoded
    real, allocatable :: best(:),s3(:,:)
    integer, allocatable :: best_bin(:),best_lag(:)
    real energy(0:64,85),x,first,second,snr2
    integer data_symbol(63),bins(MAXCELL+MAXSEEN),lags(MAXCELL+MAXSEEN)
    integer i,j,k,m,w,ii,jj,ncell,ibin,ilag,low,idec,dat(13),LL
    surely_listed=0
    if(n.eq.0 .or. ncw.le.0) return
    i0=nint(nfqso/df)
    low=int(200.0/df)
    ncell=this%cell_count
    bins(1:ncell)=this%cell_bin(1:ncell)
    lags(1:ncell)=this%cell_lag(1:ncell)
    do i=1,n
       if(this%seen(i)%averaged) cycle
       ibin=nint(this%seen(i)%f0/df)
       ilag=nint(this%seen(i)%dt/dtstep)
       if(any(bins(1:ncell).eq.ibin .and. lags(1:ncell).eq.ilag)) cycle
       ncell=ncell+1
       bins(ncell)=ibin
       lags(ncell)=ilag
    enddo
    k=0
    do m=1,85
       if(any(isync.eq.m)) cycle
       k=k+1
       data_symbol(k)=m
    enddo
    allocate(best(ncw),best_bin(ncw),best_lag(ncw))
    best=0.
    do i=1,ncell
       do j=1,size(NEAR_BIN)
          ibin=bins(i)+NEAR_BIN(j)
          ilag=lags(i)+NEAR_LAG(j)
          if(abs(ibin-i0).gt.int(ntol/df) .or. ilag.lt.lag1 .or. ilag.gt.lag2) cycle
          energy=0.
          do m=1,85
             jj=j0+NSTEP*(m-1)+1+ilag
             if(jj.lt.1 .or. jj.gt.jz0) cycle
             do k=0,64
                ii=ibin+mode_q65*k
                if(ii.ge.low .and. ii.le.iz0) energy(k,m)=q65_work%prepared(ii,jj)
             enddo
          enddo
          do w=1,ncw
             x=sum(energy(0,isync))
             do k=1,63
                x=x+energy(codewords(k,w)+1,data_symbol(k))
             enddo
             if(x.le.best(w)) cycle
             best(w)=x
             best_bin(w)=ibin
             best_lag(w)=ilag
          enddo
       enddo
    enddo
    w=maxloc(best,1)
    first=best(w)
    if(first.le.0.) return
    best(w)=0.
    second=maxval(best)
    if(first.lt.1.15*second) return
    LL=64*(2+mode_q65)
    allocate(s3(-64:LL-65,63))
    s3=0.
    idec=-1
    call q65_dec_q3(q65_work%prepared,iz0,jz0,s3,LL,best_bin(w)-i0,best_lag(w),snr2,dat,idec,decoded)
    if(idec.lt.0) return
    surely_listed=-1
    do i=1,n
       if(.not.this%seen(i)%averaged .and. all(dat.eq.this%seen(i)%dat4)) surely_listed=i
    enddo
  end function

  integer function periods_near(this,nfqso,ntol)
! IC8TEM-Claude (22/12, voce 564): periodi nella media attorno a RX. Con le finestre ogni frequenza ha il suo conto: dove
! si e' appena pulito non c'e' ancora niente da cercare
    use q65, only: df,navg,iseq
    class(q65_decoder), intent(in) :: this
    integer, intent(in) :: nfqso,ntol
    integer i1,i2
    periods_near=navg(iseq)
    if(.not.this%state%windows .or. .not.allocated(this%state%bin_count)) return
    i2=min(size(this%state%bin_count,1),nint((nfqso+ntol)/df))
    i1=max(1,min(i2,nint((nfqso-ntol)/df)))
    if(i2.ge.i1) periods_near=maxval(this%state%bin_count(i1:i2,iseq))
  end function

  logical function list_answered(this)
! IC8TEM-Claude (22/12, voce 564): la lista delle finestre ha trovato qualcuno dentro RX +- F Tol, adesso o nella media? Se
! no la decodifica normale prova anche la sua, che ha un'altra soglia: chi si legge a finestre spente si legge anche cosi'
    class(q65_decoder), intent(in) :: this
    integer i
    list_answered=.false.
    associate(o=>this%window_options)
      do i=1,this%seen_count
         if(abs(this%seen(i)%f0-o%receive_frequency).le.o%tolerance) list_answered=.true.
      enddo
      do i=1,this%held_count
         if(abs(this%held(i)%what%f0-o%receive_frequency).le.o%tolerance) list_answered=.true.
      enddo
    end associate
  end function

  logical function already_listed(this,f,average)
! IC8TEM-Claude (22/12, voce 564): a questa frequenza le finestre hanno gia' provato tutta la lista
    use q65, only: df
    class(q65_decoder), intent(in) :: this
    integer, intent(in) :: f
    logical, intent(in) :: average
    integer i
    already_listed=.false.
    if(.not.this%state%windows .or. .not.allocated(this%listed)) return
    i=max(1,min(size(this%listed,1),nint(f/df)))
    already_listed=this%listed(i,0) .and. (this%listed(i,1) .or. .not.average)
  end function

  integer function windows_clock_ms(this)
! IC8TEM-Claude (22/12, voce 564): millisecondi dall'inizio della decodifica di questo periodo
    class(q65_decoder), intent(in) :: this
    integer(c_int64_t) now,rate
    call system_clock(now,rate)
    windows_clock_ms=int((1000*(now-this%window_clock))/max(1_c_int64_t,rate))
  end function

  logical function second_follows(this,ahead_ms)
! IC8TEM-Claude (22/12, voce 564): dopo altri ahead_ms il secondo giro delle finestre avra' ancora il suo tempo (almeno un
! quarto di quello concesso)? Se no il suo lavoro lo fa la decodifica normale, come a finestre spente
    class(q65_decoder), intent(in) :: this
    integer, intent(in) :: ahead_ms
    integer budget
    second_follows=this%state%windows
    budget=this%window_options%window_budget_ms
    if(.not.second_follows .or. budget.le.0) return
    second_follows=windows_clock_ms(this)+ahead_ms+this%window_options%searches_after*this%normal_ms.lt.budget-budget/4
  end function

  subroutine clear_average_of(this,message,dat4,f0,dt,width)
! «Auto Clear Avg» dopo una decodifica. Con le finestre (voce 564) la pulizia vale solo per il segnale letto. Per il
! corrispondente, o chi sta sulla frequenza RX, si azzera tutta la sua banda: il prossimo messaggio riparte da un periodo
! solo, come a finestre spente. Per gli altri si tolgono i loro toni e basta: la media di chi gli sta sopra va avanti
    use q65, only: q65_clravg,q65_clear_band,q65_clear_signal,df,dtstep,mode_q65
    class(q65_decoder), intent(inout) :: this
    character(len=*), intent(in) :: message
    integer, intent(in) :: dat4(13),width
    real, intent(in) :: f0,dt
    if(.not.q65_work%windows) then
       call q65_clravg
    else if(abs(f0-this%window_options%receive_frequency).le.this%half_hz+2.0 .or. (this%window_options%hiscall.ne.' ' &
         .and. message_sender(message).eq.this%window_options%hiscall)) then
       call q65_clear_band(nint(f0/df)-2*mode_q65-3,nint(f0/df)+67*mode_q65+3)
    else
       call q65_clear_signal(dat4,nint(f0/df),nint(dt/dtstep),max(1,mode_q65/2,width))
    endif
  end subroutine

  subroutine decode_windows(this,callback,iwave,with_list)

! IC8TEM-Claude (22/12, voce 564, ex 175/195 e proposta Q4): ascolto a finestre strette multiple. Ogni finestra ha il
! suo sincronismo e i suoi tentativi; spettri e media sono quelli gia' calcolati, uno per tutte.
!  with_list vero, PRIMA della decodifica normale (costa poco e chi e' gia' noto riceve subito la risposta):
!    ogni finestra confronta i messaggi della lista con le sue celle; si tenta la decodifica solo se l'energia e' sopra
!    la soglia, piu' bassa vicino alla frequenza di un chiamante noto.
!  with_list falso, DOPO la decodifica normale: le finestre col sincronismo forte provano senza lista (chi chiama per
!    la prima volta), comprese quelle che la decodifica normale salta perche' coperte da un segnale gia' letto.
!  Un segnale letto si toglie dagli spettri: chi gli sta sotto o accanto torna visibile.
!  Con la media accesa si rifa' lo stesso sulla media.
! Ordine: frequenza del QSO, chiamanti dal piu' recente, poi le finestre dal sincronismo piu' forte. Quando il tempo
! finisce le ultime si saltano e il registro lo dice. Nel giro con la lista non si saltano mai quelle dei corrispondenti
! noti, che costano pochissimo, e quelle su RX +- F Tol: se li' trovano qualcuno prendono il posto della ricerca con la
! lista della decodifica normale, che costa di piu'.

    use packjt77
    use q65
    use q65_windows
    implicit none
    class(q65_decoder), target, intent(inout) :: this
    procedure(q65_decode_callback) :: callback
    integer(c_int16_t), intent(in) :: iwave(*)
    logical, intent(in) :: with_list

    type :: window
       integer :: first=0,last=0,centre=0      ! bin
       integer :: word1=0,word2=-1             ! messaggi della lista da provare qui
       logical :: near=.false.                 ! attorno a un corrispondente noto
       logical :: must=.false.                 ! dentro RX +- F Tol: con la lista si fa anche a tempo finito
       real :: need=0.                         ! certezza minima (neper) per dare per buono un messaggio
       character(len=6) :: call=' '
       real :: sync=0.
       integer :: bin=0,lag=0,jshift=0         ! per i tentativi senza lista: picco, e quanto e' forte affinato
       real :: fine=-1.,fbin=0.
    end type
    type(window), allocatable :: win(:)
    type(window) :: chosen
    integer, allocatable :: order(:)
    logical, allocatable :: use_bin(:),done(:)
    real, allocatable :: map(:,:),s3(:,:),gain(:)
    real :: table(0:63,63)
    integer, parameter :: MAXFAIL=64
    integer :: fail_bin(MAXFAIL),fail_lag(MAXFAIL),nfail
    real :: ave,rms,z,peak,dbin,looks
    integer :: iz,jz,LL,half,step,flow,fhigh,ia,ib,ngrid,nspecial,nwin,nsubmode,nfade
    integer :: i,j,k,n,w,iphase,ic,lag,iw,ihalf,nfree,idec,nused,iflagdec,dat(13),word(63)
    integer :: limit_ms,used_ms,whole_ms,after_ms,irx1,irx2,ipass,iaptype
    logical :: ok,good,average,counts,late,limited,must,tested,paid(MAXSEEN)
    character(len=37) :: decoded
    character(len=77) :: c77
    character(len=78) :: c78
    type(q65_options), pointer :: options
    real, parameter :: ZCELL=2.0               ! sincronismo minimo di una cella per confrontare la lista
    real, parameter :: ZNEAR=5.0,ZFAR=6.0      ! energia minima (85 simboli) per tentare: vicino a un noto, altrove
! Certezza minima in neper (q65_word_evidence). Sul rumore un messaggio sbagliato supera x con probabilita'
! exp(-x) x prove fatte: prove = exp(5,5) per una finestra con 10 parole (misurato su 1083 finestre), exp(10,3) x parole
! su tutta la banda (2500 Hz x 6,5 s). MARGIN=ln(40000): fra periodo solo e media un falso ogni 10000 periodi circa.
    real, parameter :: MARGIN=10.6,SURE_NEAR=5.5+MARGIN,SURE_FAR=10.3+MARGIN
    real, parameter :: ODDS=7.0                ! quanto deve battere gli altri messaggi che gli somigliano (1 errore su 1000)
    real, parameter :: ZCROWD=7.0              ! sincronismo rimasto dove si e' tolto un segnale: li' ce n'e' un altro
    real, parameter :: ZFREE=5.5,ZCOARSE=4.0   ! sincronismo minimo per tentare senza lista: affinato, negli spettri
    integer, parameter :: MAXFREE=8            ! tentativi senza lista, piu' quelli lasciati dalla decodifica normale (owed)

    options=>this%window_options
    if(with_list .and. ncw.lt.2) return        ! senza lista (nessun DX, nessun chiamante) lavora solo il secondo giro
    if(.not.associated(s1) .or. iz0.le.0 .or. jz0.le.0) return
    if(.not.allocated(q65_work%prepared) .or. .not.q65_work%spectra_valid) return
    iz=iz0
    jz=jz0
    if(any(shape(q65_work%prepared).ne.[iz,jz])) return
    used_ms=windows_clock_ms(this)
    half=this%half_hz
    if(half.le.0) return
    step=options%window_step_hz
    if(step.le.0) step=max(1,(8*half)/5)       ! come nella tabella (q65_window_plan.h)
! Per il registro ogni finestra conta una volta per il periodo solo e una per la media: nel giro con la lista, o qui se
! non c'e'. Se poi al secondo giro manca il tempo, quelle col sincronismo forte rimaste da provare passano fra le saltate
    counts=with_list .or. ncw.lt.2
    if(counts) this%windows_strong=0
    average=options%average .and. associated(s1a) .and. navg(iseq).ge.2 .and. allocated(q65_work%bin_count)
    if(average) average=size(q65_work%bin_count,1).ge.iz

    nsubmode=options%submode
    LL=64*(2+mode_q65)
    nfade=q65_fade_mode
    if(nfade.lt.0 .or. nfade.gt.1) nfade=1

! Tempo. Primo giro: meta' di quello concesso e al massimo 1,5 s, lasciando alla decodifica normale che viene dopo quanto
! e' durata l'ultima volta, cosi' la risposta a un nominativo nuovo non tarda (se da sola e' gia' oltre, chi e' gia' noto
! si legge comunque prima). Secondo giro: quello che resta. Con NB2 dopo c'e' ancora una decodifica normale.
    limited=options%window_budget_ms.gt.0
    after_ms=options%searches_after*this%normal_ms
    whole_ms=options%window_budget_ms-after_ms
    if(with_list) then
       after_ms=after_ms+this%normal_ms
       whole_ms=used_ms+max(0,min(options%window_budget_ms/2,33*options%period,1500)-options%window_spent_ms)
       if(2*after_ms.lt.3*options%window_budget_ms) whole_ms=min(whole_ms,options%window_budget_ms-after_ms)
    endif

! Finestre: prima quella del QSO, poi i chiamanti dal piu' recente, poi la griglia su tutta la banda della cascata
! (e su RX +- F Tol, se esce da li': la ricerca normale con la lista non si rifa')
    flow=max(100,min(options%low_frequency,options%receive_frequency-options%tolerance))
    fhigh=min(4900,max(options%high_frequency,options%receive_frequency+options%tolerance))
    if(fhigh.le.flow+2*half) return
    ngrid=1+max(0,(fhigh-flow-2*half+step-1)/step)
    allocate(win(1+this%caller_count+ngrid),order(1+this%caller_count+ngrid),done(1+this%caller_count+ngrid))
    dbin=1.0/df
    ihalf=max(1,ceiling(half*dbin))
    nspecial=0
    if(options%receive_frequency.ge.100 .and. options%receive_frequency.le.4900) then
       nspecial=1
       win(1)%centre=nint(options%receive_frequency*dbin)
       win(1)%near=.true.
       if(options%contest.eq.1) then           ! il corrispondente: suo posto nella lista, o in fondo se non c'era
          k=0
          do j=1,this%caller_count
             if(this%callers(j)%call.eq.options%hiscall(1:6) .and. options%hiscall.ne.' ') k=j
          enddo
          if(k.eq.0 .and. ncw.gt.1+10*this%caller_count) k=this%caller_count+1
          if(k.gt.0) then
             win(1)%word1=10*k-8
             win(1)%word2=min(ncw,10*k+1)
          endif
       else
          win(1)%word1=2                       ! la parola 1 e' tutta zeri: ci scrive sopra decode, quando prepara il codec
          win(1)%word2=ncw
       endif
    endif
    if(options%contest.eq.1 .and. with_list) then
       done(1:this%caller_count)=.false.
       do n=1,this%caller_count
          k=0
          do j=1,this%caller_count
             if(done(j)) cycle
             if(k.eq.0) k=j
             if(this%callers(j)%nsec.gt.this%callers(k)%nsec) k=j
          enddo
          done(k)=.true.
          if(this%callers(k)%nfreq.lt.flow .or. this%callers(k)%nfreq.gt.fhigh) cycle
          nspecial=nspecial+1
          win(nspecial)%centre=nint(this%callers(k)%nfreq*dbin)
          win(nspecial)%near=.true.
          win(nspecial)%call=this%callers(k)%call
          win(nspecial)%word1=10*k-8
          win(nspecial)%word2=min(ncw,10*k+1)
       enddo
    endif
    nwin=nspecial+ngrid
    do n=1,ngrid
       win(nspecial+n)%centre=nint((flow+half+(n-1)*step)*dbin)
       win(nspecial+n)%word1=2
       win(nspecial+n)%word2=ncw
    enddo
    win(1:nspecial)%need=SURE_NEAR+log(real(max(1,nspecial)))
    if(nspecial.gt.0) win(1)%need=win(1)%need+log(max(1.0,(win(1)%word2-win(1)%word1+1)/10.0))
    win(nspecial+1:nwin)%need=SURE_FAR+log(max(2.0,real(ncw)))    ! piu' parole e tutta la banda = piu' prove
    win(1:nwin)%first=max(1,win(1:nwin)%centre-ihalf)
    win(1:nwin)%last=win(1:nwin)%centre+ihalf
    win(nspecial+1)%first=min(win(nspecial+1)%first,ceiling(flow*dbin))    ! i bordi esatti della banda
    win(nwin)%last=max(win(nwin)%last,int(fhigh*dbin))
    win(1:nwin)%last=min(iz-65*mode_q65,win(1:nwin)%last)
    irx1=max(ceiling(100.0*dbin),nint(options%receive_frequency*dbin)-int(options%tolerance*dbin))    ! come q65_ccf_85
    irx2=min(int(4900.0*dbin),iz-65*mode_q65,nint(options%receive_frequency*dbin)+int(options%tolerance*dbin))
    win(1:nwin)%must=win(1:nwin)%first.le.irx2 .and. win(1:nwin)%last.ge.irx1
    ia=minval(win(1:nwin)%first)
    ib=maxval(win(1:nwin)%last)
    if(ib.le.ia) return
    allocate(use_bin(iz),gain(iz),map(ia:ib,lag1:lag2),s3(-64:LL-65,63))
    if(with_list) then
       if(allocated(this%listed)) then
          if(size(this%listed,1).ne.iz) deallocate(this%listed)
       endif
       if(.not.allocated(this%listed)) allocate(this%listed(iz,0:1))
       this%listed(:,0)=.false.
       this%listed(:,1)=.not.average
    endif

    do iphase=0,1
       if(iphase.eq.1 .and. .not.average) exit
       limit_ms=whole_ms
       if(iphase.eq.0 .and. average) limit_ms=used_ms+(3*(whole_ms-used_ms))/5     ! un po' di tempo resta per la media
       paid=.false.                            ! sulla media la decodifica normale riprova i sincronismi solo nel Pile-up 60A
       if(iphase.eq.1) paid=options%contest.ne.1 .or. options%period.ne.60 .or. options%submode.ne.0
       if(over() .and. .not.with_list .and. (this%owed_count.eq.0 .or. paid(1))) then
          if(counts) then
             this%windows_skipped=this%windows_skipped+ngrid
          else
             call skipped(this%windows_strong(iphase))
          endif
          cycle
       endif
       if(iphase.eq.0) then
          use_bin=.true.
          gain=1.0
          call q65_flatten(q65_work%prepared,iz,jz,use_bin,s1,ok)
       else
          use_bin=q65_work%bin_count(1:iz,iseq).ge.2      ! dove si e' appena pulito la media non c'e'
          if(.not.any(use_bin(ia:ib))) then
             if(with_list) this%listed(:,1)=.true.
             exit
          endif
          call q65_flatten(s1a(:,:,iseq),iz,jz,use_bin,s1,ok)
          call q65_average_gain(q65_work%bin_count(1:iz,iseq),iz,gain)
          do j=1,jz
             where(use_bin)
                s1(:,j)=1.0+gain*(s1(:,j)-1.0)
             elsewhere
                s1(:,j)=1.0
             end where
          enddo
       endif
       if(.not.ok) exit
       do i=1,this%seen_count
          if(iphase.eq.0 .and. this%seen(i)%averaged) cycle          ! in questo periodo forse trasmette altro
          call remove(this%seen(i)%dat4,nint(this%seen(i)%f0/df),nint(this%seen(i)%dt/dtstep),.false.,k,z)
          if(iphase.eq.0) this%seen(i)%width=k
       enddo
       if(iphase.eq.1) then                    ! quelli messi da parte: nella media ci sono
          do i=1,this%held_count
             call remove(this%held(i)%what%dat4,nint(this%held(i)%what%f0/df),nint(this%held(i)%what%dt/dtstep),.false.,k,z)
          enddo
       endif
       call q65_sync_map(s1,iz,jz,ia,ib,ia,ib,lag1,lag2,j0,map)
       call q65_map_level(map,size(map),ave,rms)
       if(rms.le.0.) exit
       looks=max(1.0,22.0*(1.0+22.0/63.0)/rms**2)

       do w=1,nwin
          order(w)=w
          call q65_window_peak(map,ia,ib,lag1,lag2,win(w)%first,win(w)%last,mode_q65,ic,lag,peak)
          win(w)%sync=(peak-ave)/rms
          win(w)%bin=ic
          win(w)%lag=lag
          win(w)%fine=-1.
          done(w)=.false.
          if(iphase.eq.1) done(w)=.not.use_bin(win(w)%centre)
       enddo
       call by_strength(order(nspecial+1:nwin))
       nfail=0
       if(with_list) then
          do n=1,nwin
             w=order(n)
             if(done(w)) cycle
             if(w.gt.nspecial .and. .not.win(w)%must) then
                if(over()) cycle
             endif
             if(win(w)%call.ne.' ') then
                if(call_heard(this,win(w)%call)) cycle
             endif
             do i=1,5
                call q65_window_list(s1,iz,jz,map,ia,ib,lag1,lag2,j0,win(w)%first,win(w)%last,mode_q65,codewords, &
                     win(w)%word1,win(w)%word2,ave,rms,ZCELL,ic,lag,iw,z)
                if(z.lt.merge(ZNEAR,ZFAR,win(w)%near)) exit
                call try_list(w,ic,lag,good)
                if(.not.good) exit
             enddo
             done(w)=.true.
             if(w.gt.nspecial) this%windows_done=this%windows_done+1
          enddo
          this%windows_skipped=this%windows_skipped+count(.not.done(nspecial+1:nwin))
          do w=nspecial+1,nwin
             if(.not.done(w)) cycle
             this%listed(win(w)%first:win(w)%last,iphase)=.true.
             if(iphase.eq.1) then
                if(.not.use_bin(win(w)%centre)) cycle
             endif
             call q65_window_peak(map,ia,ib,lag1,lag2,win(w)%first,win(w)%last,mode_q65,ic,lag,peak)
             if(peak-ave.ge.ZCOARSE*rms) this%windows_strong(iphase)=this%windows_strong(iphase)+1
          enddo
          if(irx2.ge.irx1) q65_work%list_done(iphase)=all(this%listed(irx1:irx2,iphase)) .and. list_answered(this)
          if(iphase.eq.0) then
             this%cell_count=0                  ! i sincronismi piu' forti, com'erano prima di togliere i segnali letti
             do n=nspecial+1,nwin
                w=order(n)
                if(win(w)%sync.lt.ZCOARSE .or. win(w)%bin.lt.irx1 .or. win(w)%bin.gt.irx2) cycle
                k=this%cell_count
                if(k.ge.MAXCELL) exit
                if(any(abs(this%cell_bin(1:k)-win(w)%bin).le.1 .and. abs(this%cell_lag(1:k)-win(w)%lag).le.1)) cycle
                this%cell_count=k+1
                this%cell_bin(k+1)=win(w)%bin
                this%cell_lag(k+1)=win(w)%lag
             enddo
! Chi chiama proprio sulla frequenza di uno gia' letto lo prova la ricerca normale
             do i=1,this%seen_count
                k=nint(this%seen(i)%f0/df)
                n=max(ia,k-65*mode_q65)
                j=min(ib,k+65*mode_q65)
                if(j.ge.n) this%seen(i)%rival=(maxval(map(n:j,:))-ave)/22.0
                n=nint(0.5*mode_q65+1.1)
                this%seen(i)%crowded=this%seen(i)%rest.ge.Q65_REST
                if(k+n.lt.ia .or. k-n.gt.ib) cycle
                if(maxval(map(max(ia,k-n):min(ib,k+n),:))-ave.ge.ZCROWD*rms) this%seen(i)%crowded=.true.
             enddo
          endif
       else
          late=.false.
          nfree=0
          do i=1,3*nwin                        ! di solito esce molto prima
             k=0
             do w=1,nwin
                if(done(w) .or. win(w)%sync.lt.ZCOARSE) cycle
                if(.not.late) late=over()
                if(late) exit
                if(nfree.ge.MAXFREE .and. .not.owed(win(w)%bin)) cycle
                if(win(w)%fine.lt.0.) call refine(win(w))
                if(win(w)%fine.lt.ZFREE) cycle
                if(k.eq.0) k=w
                if(k.le.nspecial) exit                         ! la frequenza del QSO per prima
                if(win(w)%fine.gt.win(k)%fine) k=w
             enddo
             if(k.eq.0 .or. late) exit
             must=owed(win(k)%bin)
             tested=already_tried(win(k)%bin)
             if((tested .and. .not.must) .or. failed(win(k)%bin,win(k)%lag)) then
                done(k)=.true.
                cycle
             endif
             if(.not.must) nfree=nfree+1
             good=.false.
             chosen=win(k)                     ! copia: togliere un segnale letto cambia i picchi delle finestre
             if(.not.tested) call try_free(chosen,.false.,must,good)
             if(must .and. .not.good) call try_free(chosen,.true.,must,good)
             if(must) call pay(chosen%bin)
             if(.not.good) done(k)=.true.
          enddo
          do i=1,this%owed_count               ! le prove che la decodifica normale farebbe si fanno sempre
             if(paid(i)) cycle
             call around(this%owed(i),chosen)
             call pay(chosen%bin)
             paid(i)=.true.
             if(failed(chosen%bin,chosen%lag)) cycle
             good=.false.
             if(.not.already_tried(chosen%bin)) call try_free(chosen,.false.,.true.,good)
             if(.not.good) call try_free(chosen,.true.,.true.,good)
          enddo
          if(counts) this%windows_done=this%windows_done+ngrid
          if(late) call skipped(count(.not.done(nspecial+1:nwin) .and. win(nspecial+1:nwin)%sync.ge.ZCOARSE &
               .and. (win(nspecial+1:nwin)%fine.lt.0. .or. win(nspecial+1:nwin)%fine.ge.ZFREE)))
       endif
    enddo
    this%windows_ms=this%windows_ms+windows_clock_ms(this)-used_ms

  contains

    logical function over()
      over=.false.
      if(limited) over=windows_clock_ms(this).ge.limit_ms
    end function

    subroutine skipped(howmany)
! Finestre gia' contate fra le fatte che non si finiscono: manca il tempo
      integer, intent(in) :: howmany
      integer :: a
      a=max(0,min(howmany,this%windows_done))
      this%windows_done=this%windows_done-a
      this%windows_skipped=this%windows_skipped+a
    end subroutine

    logical function first_of(a,b)
      integer, intent(in) :: a,b
      first_of=win(a)%sync.ge.win(b)%sync
      if(win(a)%must.neqv.win(b)%must) first_of=win(a)%must
    end function

    subroutine by_strength(list)
      integer, intent(inout) :: list(:)
      integer :: a,b,keep
      do a=2,size(list)
         keep=list(a)
         b=a-1
         do while(b.ge.1)
            if(first_of(list(b),keep)) exit
            list(b+1)=list(b)
            b=b-1
         enddo
         list(b+1)=keep
      enddo
    end subroutine

    logical function owed(ibin)
! Qui la decodifica normale avrebbe fatto un altro tentativo, e l'ha lasciato alle finestre (F Tol 5 Hz, come la sua)
      integer, intent(in) :: ibin
      owed=any(abs(ibin*df-this%owed(1:this%owed_count)).le.5.0+0.5*df .and. .not.paid(1:this%owed_count))
    end function

    subroutine pay(ibin)
      integer, intent(in) :: ibin
      where(abs(ibin*df-this%owed(1:this%owed_count)).le.5.0+0.5*df) paid(1:this%owed_count)=.true.
    end subroutine

    subroutine around(f,x)
! Il sincronismo piu' forte entro 5 Hz da f
      real, intent(in) :: f
      type(window), intent(out) :: x
      integer :: a,b,where_is(2)
      a=max(ia,min(ib,nint((f-5.0)*dbin)))
      b=max(a,min(ib,nint((f+5.0)*dbin)))
      where_is=maxloc(map(a:b,:))
      x%bin=a+where_is(1)-1
      x%lag=lag1+where_is(2)-1
      x%sync=(map(x%bin,x%lag)-ave)/rms
      call refine(x)
    end subroutine

    logical function already_tried(ibin)
! Nel periodo solo: la decodifica normale ha gia' provato qui, e nessun segnale tolto copriva questa finestra
      integer, intent(in) :: ibin
      integer :: a
      real :: d
      already_tried=.false.
      if(iphase.eq.1) return
      do a=1,this%seen_count
         if(this%seen(a)%averaged) cycle
         d=ibin-this%seen(a)%f0/df
         if(d.gt.-67.0*mode_q65 .and. d.lt.67.0*mode_q65) return
      enddo
      do a=1,this%tried_count
         if(abs(ibin-this%tried(a)/df).le.1.5) already_tried=.true.
      enddo
    end function

    logical function failed(ibin,ilag)
! Due finestre vicine si sovrappongono: la cella che non ha dato niente in una non si riprova nell'altra
      integer, intent(in) :: ibin,ilag
      failed=any(fail_bin(1:nfail).eq.ibin .and. fail_lag(1:nfail).eq.ilag)
      if(failed) return
      if(nfail.eq.MAXFAIL) nfail=0
      nfail=nfail+1
      fail_bin(nfail)=ibin
      fail_lag(nfail)=ilag
    end function

    subroutine remove(dat4,ibin,ilag,update,width,rest)
! Toglie un segnale letto dagli spettri di lavoro e, se la mappa c'e' gia', la rifa' dove e' cambiata
      integer, intent(in) :: dat4(13),ibin,ilag
      logical, intent(in) :: update
      integer, intent(out) :: width
      real, intent(out) :: rest
      integer :: a,b,n,nb
      call q65_enc(dat4,word)
      a=ibin
      b=max(lag1,min(lag2,ilag))
      call q65_align_signal(s1,iz,jz,lag1,lag2,j0,mode_q65,word,a,b)
      call q65_remove_signal(s1,iz,jz,a,b,j0,mode_q65,word,nb,rest)
      width=nb
      if(.not.update) return
      call q65_sync_map(s1,iz,jz,a-nb,a+65*mode_q65+nb,ia,ib,lag1,lag2,j0,map)
! Le celle vicine che non avevano dato niente ora si possono riprovare, e i picchi vanno ricercati
      n=0
      do b=1,nfail
         if(abs(fail_bin(b)-a).le.67*mode_q65) cycle
         n=n+1
         fail_bin(n)=fail_bin(b)
         fail_lag(n)=fail_lag(b)
      enddo
      nfail=n
      if(with_list) return
      do b=1,nwin
         if(win(b)%last.lt.a-67*mode_q65 .or. win(b)%first.gt.a+67*mode_q65) cycle
         call q65_window_peak(map,ia,ib,lag1,lag2,win(b)%first,win(b)%last,mode_q65,win(b)%bin,win(b)%lag,win(b)%sync)
         win(b)%sync=(win(b)%sync-ave)/rms
         win(b)%fine=-1.
         done(b)=.false.
         if(iphase.eq.1) done(b)=.not.use_bin(win(b)%centre)
      enddo
    end subroutine

    subroutine refine(x)
! Nel periodo solo si cerca la frequenza vera fra i passi degli spettri; sulla media ci sono solo gli spettri
      type(window), intent(inout) :: x
      real :: gain
      logical :: above
      x%fine=x%sync
      x%fbin=0.
      x%jshift=0
      if(x%bin.le.0) x%fine=0.
      if(x%bin.le.0 .or. iphase.eq.1) return
      above=(x%bin+3)*df.gt.3000.0             ! voce 780: qui conta solo il tono di sincronismo
      call q65_analytic(iwave,options%period*12000,above)
      if(above) then
         call q65_fine_sync(q65_work%analytic_full,options%period*6000,nsps/2,x%bin*df,first_sample(x%lag),gain,x%fbin, &
              x%jshift)
      else
         call q65_fine_sync(q65_work%analytic,options%period*6000,nsps/2,x%bin*df,first_sample(x%lag),gain,x%fbin,x%jshift)
      endif
      x%fine=x%sync*gain
    end subroutine

    integer function first_sample(ilag)
! Primo campione (a 6000 al secondo) di un segnale con questo ritardo negli spettri
      integer, intent(in) :: ilag
      first_sample=nint((ilag*dtstep+merge(0.5,1.0,options%period.le.30))*6000.0)
    end function

    subroutine fine_s3(x,f1,xdt1)
! Energie dei 63 simboli dal segnale nel tempo, come q65_loops, alla frequenza e al tempo affinati; le celle dei segnali
! gia' letti si mettono al livello del rumore
      type(window), intent(in) :: x
      real, intent(in) :: f1,xdt1
      real, parameter :: NOISE=1.958           ! media del rumore quando il 40% delle celle sta sotto 1
      real :: shift(3),base
      integer :: a,np2,ns2
      logical :: above
      np2=options%period*6000
      ns2=nsps/2
      call this%workspace%ensure(np2,LL)
      call this%workspace%prepare_fft(ns2)
      shift=0.
      shift(1)=-f1
      above=q65_above_cut(f1)                  ! voce 780
      call q65_analytic(iwave,2*np2,above)
      if(above) then
         call twkfreq(q65_work%analytic_full,this%workspace%c0,np2,6000.0,shift)
      else
         call twkfreq(q65_work%analytic,this%workspace%c0,np2,6000.0,shift)
      endif
      call spec64(this%workspace%c0,this%workspace%cs,np2,ns2,mode_q65,max(0,first_sample(x%lag)+x%jshift),s3,LL,63, &
           this%workspace%plan)
      if(above) call q65_blank_outside(s3,LL,f1)
      call pctile(s3,LL*63,40,base)
      if(base.le.0.) then
         s3=0.
         return
      endif
      s3=min(20.0,s3/base)
      do a=1,this%seen_count
         if(this%seen(a)%averaged) cycle
         call q65_enc(this%seen(a)%dat4,word)
         call q65_blank_cells(s3,LL,mode_q65,(this%seen(a)%f0-f1)/df,(this%seen(a)%dt-xdt1)*12000.0/nsps,word, &
              max(this%seen(a)%width,mode_q65/2+1),NOISE)
      enddo
      call q65_bzap(s3,LL)
    end subroutine

    subroutine try_list(iwin,ibin,ilag,success)
      integer, intent(in) :: iwin,ibin,ilag
      logical, intent(out) :: success
      real :: edata,esync,sure
      success=.false.
      if(.not.win(iwin)%near) then
         if(failed(ibin,ilag)) return
      endif
      call q65_word_evidence(s1,iz,jz,ibin,ilag,j0,mode_q65,codewords(:,iw),looks,gain,edata,esync,table)
      sure=edata+min(esync,0.6*max(0.0,edata)+1.0)      ! un segnale sconosciuto ha il sincronismo ma non i dati
      if(sure.lt.win(iwin)%need) return
      if(edata-rivals(codewords(:,iw)).lt.ODDS) return
      dat=codewords(1:13,iw)
      idec=3
      call accept(ibin,ilag,ibin*df,ilag*dtstep,success)
    end subroutine

    real function rivals(mine)
! Quanto e' forte, nella stessa cella, tutto quello che somiglia a questo messaggio (q65_shared_evidence): il resto della
! lista, la parte in comune coi messaggi che non si conoscono e i finali che la lista non ha: soli nominativi, RRR, RR73,
! 73 e i rapporti, con e senza R, coi due valori del bit 78
      integer, intent(in) :: mine(63)
      integer, parameter :: NEND=412
      integer, allocatable :: other(:,:)
      integer :: d(13),tail,keep,a,b,c,n
      real :: x(3)
      x(1)=q65_shared_evidence(table,mine)
      x(2)=q65_rival_evidence(table,mine,codewords,ncw)
      x(3)=-1.e30
      d=mine(1:13)
      tail=ior(ior(ishft(d(10),18),ishft(d(11),12)),ior(ishft(d(12),6),d(13)))        ! ultimi 24 bit: ..., R, 15 bit, tipo, bit 78
      if(ibits(tail,1,3).eq.1 .or. ibits(tail,1,3).eq.2) then
         keep=iand(tail,ior(ishft(15,20),14))
         allocate(other(63,NEND))
         n=0
         do a=1,105                            ! 32401 = niente, 32402 RRR, 32403 RR73, 32404 73, poi i rapporti
            do b=0,merge(0,1,a.le.4)
               do c=0,1
                  n=n+1
                  tail=keep+ishft(b,19)+ishft(32400+a,4)+c
                  d(10:13)=[ibits(tail,18,6),ibits(tail,12,6),ibits(tail,6,6),ibits(tail,0,6)]
                  call q65_enc(d,other(:,n))
               enddo
            enddo
         enddo
         x(3)=q65_rival_evidence(table,mine,other,n)
      endif
      rivals=maxval(x)
      rivals=rivals+log(sum(exp(max(-60.0,x-rivals))))
    end function

    subroutine try_free(x,coarse,must,success)
! coarse = energie prese dagli spettri, a passi interi di frequenza e tempo: e' il tentativo in piu' che la decodifica
! normale fa sui sincronismi forti nel Pile-up in 60A, sempre alla profondita' massima. Se no dal segnale nel tempo,
! affinate (nella media ci sono solo gli spettri). must = anche a tempo finito
      type(window), intent(in) :: x
      logical, intent(in) :: coarse,must
      logical, intent(out) :: success
      integer :: b,b1,b2,irc,keep,npasses0
      real :: esnodb,f1,xdt1
      success=.false.
      b1=ibwa
      b2=ibwb
      keep=maxiters
      if(coarse) then
         if(options%contest.ne.1 .or. options%period.ne.60 .or. options%submode.ne.0) return
         if(iphase.eq.1 .and. iand(options%effort,3).eq.3) return        ! nella media sarebbe lo stesso tentativo
         b1=1
         b2=9
         maxiters=100
      endif
      f1=(x%bin+x%fbin)*df
      xdt1=x%lag*dtstep+x%jshift/6000.0
      if(coarse) f1=x%bin*df
      if(coarse) xdt1=x%lag*dtstep
      npasses0=npasses
      if(iphase.eq.0 .and. .not.coarse) then
         call fine_s3(x,f1,xdt1)
      else
         call q65_window_s3(s1,iz,jz,x%bin,x%lag,j0,mode_q65,LL,gain,s3)
      endif
      if(maxval(s3).le.0.) npasses0=-1         ! niente da provare
      iaptype=0
      do ipass=0,npasses0
         apmask=0
         apsymbols=0
         if(ipass.ge.1) then
            apmask1=0
            if(iphase.eq.0 .and. .not.coarse) then
               call q65_ap(options%qso_progress,ipass,options%contest,options%pileup,options%ap_cq_only,iaptype, &
                    apsym0,apmask1,apsymbols1)
            else                               ! come q65_dec_q012
               call q65_ap(0,ipass,0,.false.,.false.,iaptype,apsym0,apmask1,apsymbols1)
            endif
            if(all(apmask1.eq.0)) cycle
            write(c78,'(78i1)') apmask1
            read(c78,'(13b6.6)') apmask
            write(c78,'(78i1)') apsymbols1
            read(c78,'(13b6.6)') apsymbols
         endif
         do b=b1,b2
            call q65_dec2(s3,nsubmode,1.72**b/df,esnodb,irc,dat,decoded)
            if(irc.ge.0) then
               maxiters=keep
               idec=iaptype
               call accept(x%bin,x%lag,f1,xdt1,success)
               return
            endif
            if(.not.must) then
               if(over()) return
            endif
         enddo
      enddo
      maxiters=keep
    end subroutine

    subroutine accept(ibin,ilag,f0,xdt,success)
      integer, intent(in) :: ibin,ilag
      real, intent(in) :: f0,xdt
      logical, intent(out) :: success
      logical :: unpk77_success,new,wait,again
      real :: snr2,snr1,rest,now,before
      integer :: nb,width
      success=.false.
      write(c77,'(12b6.6,b5.5)') dat(1:12),dat(13)/2
      call q65_unpack(c77,1,decoded,unpk77_success)
      if(.not.unpk77_success) return
      new=.not.any(this%seen(1:this%seen_count)%message.eq.decoded)
      again=any(this%held(1:this%held_count)%what%message.eq.decoded)       ! gia' messo da parte (sotto)
      if(again) new=.false.
! Dalla media puo' uscire un messaggio vecchio di chi in questo periodo e' gia' stato letto: vale quello di adesso. Prima
! della decodifica normale non si sa ancora: se nel periodo il messaggio non si vede bene (due messaggi della stessa stazione
! hanno fino a 4 decimi dei simboli uguali: meno di 7 decimi dell'energia nella media) si tiene da parte, e lo scrive
! release_held. Se non si vede e la riga era gia' uscita nei periodi scorsi, la stazione ha smesso: niente
      wait=.false.
      if(iphase.eq.1 .and. new) then
         new=.not.sender_heard(this,decoded)
         call q65_enc(dat,word)
         now=q65_word_level(q65_work%prepared,iz,jz,ibin,ilag,j0,mode_q65,word)
         before=q65_word_level(s1a(:,:,iseq),iz,jz,ibin,ilag,j0,mode_q65,word)
         if(with_list) wait=now.lt.0.7*before
         if(now.lt.0.5*before) then
            if(already_given(this,decoded,f0)) new=.false.
         endif
      endif
      nb=0
      if(new) then
         nused=1
         if(iphase.eq.0) then
            s1=>q65_work%prepared
         else
            nused=q65_periods_at(f0)
            s1=>s1a(:,:,iseq)
         endif
         call q65_snr(dat,xdt,f0,mode_q65,snr2)
         s1=>q65_work%s1
         snr1=(map(max(ia,min(ib,ibin)),ilag)-ave)/rms
         iflagdec=iand(dat(13),1)
         if(wait) then
            if(this%held_count.lt.MAXHELD) then
               this%held_count=this%held_count+1
               this%held(this%held_count)=q65_held(q65_seen(decoded,dat,f0,xdt),snr1,nint(snr2),nused)
            endif
         else
            this%state%bessel=.false.                 !voce 716
            call this%callback(options%utc,snr1,nint(snr2),xdt,f0,decoded,idec,nused,options%period,iflagdec)
            call note_decode(this,decoded,dat,f0,xdt,snr2,iphase.eq.1)
            nb=this%seen_count
            if(options%contest.eq.1) then
               call record_caller(this,nint(f0),decoded,this%callers,this%caller_count,.false.)
            else
               call q65_hist(nint(f0),msg0=decoded)
            endif
         endif
      endif
      call remove(dat,ibin,ilag,.true.,width,rest)
      if(nb.gt.0) then
         this%seen(nb)%width=width
         this%seen(nb)%rest=rest
      endif
      if(new .and. wait) this%held(this%held_count)%what%width=width
      if(options%auto_clear .and. options%average .and. .not.again .and. .not.(new .and. wait)) &
           call clear_average_of(this,decoded,dat,f0,xdt,width)
      success=.true.
    end subroutine

  end subroutine decode_windows

  subroutine record_caller(this,frequency,message,callers,count,persist)
    class(q65_decoder), target, intent(inout) :: this
    integer, intent(in) :: frequency
    character(len=*), intent(in) :: message
    type(q3list), intent(inout) :: callers(Q65_MAX_CALLERS)
    integer, intent(inout) :: count
    logical, intent(in) :: persist
    if(this%engine_active) then
       call q65_record_caller(callers,count,frequency,message,this%now)
    else
       call q65_hist2(frequency,message,callers,count,persist)
    endif
  end subroutine

end module q65_decode
