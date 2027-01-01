module ft8_decode
  use packjt77, only: pack77_state
  use nbm_srcstat, only: nbm_src_note   ! IC8TEM-Claude (6/12): benchmark dei decoder (passate 1-3)
  use nbm_plaus, only: nbm_plaus_ok     ! IC8TEM-Claude (16/12): righe false di b8 in aggiunta
  use nbm_ft8_phase_pass, only: fp_pass,fp_line,FP_MAXNEW   ! voce 888
  use nbm_ft8_clean, only: clean_signals   ! voce 890
  use nbm_ft8_drift_pass, only: dp_pass,DP_MAXNEW   ! voce 763
  use nbm_ft8_dxlist, only: dx_pass,dx_result               ! voce 914
  use nbm_ft8_recent_cq, only: rq_from_env,rq_pass,rq_near,rq_entry,rq_line,RQ_MAX   ! voce 915
  use nbm_blank, only: nbm_blank_real   ! voce 370: impulsi azzerati o riparati, comune a FT8, FT4 e Q65
  use decoder_engine_types, only: ft8_signal_evidence

  integer, parameter, private :: MAX_EARLY=200,NPTS=15*12000,NSAVED_TONES=79
  ! IC8TEM-Claude (12/12, registro di IU1DOF e revisione): tempo limite dei passaggi NB2 e della prova SuperFox
  ! misurato dall'inizio del periodo decodificato (nutc hhmmss, orologio corretto della GUI) e non dall'ora del PC
  ! modulo 15: (a) con la correzione dell'orologio (voce 2, fino a +-3 s) i periodi seguono l'ora corretta;
  ! (b) una finale MTD rinviata, che parte nel periodo dopo, ha un nutc vecchio e risulta in ritardo.
  ! Impostati dal kernel FT8 prima di NB2; nbm_tl_nutc<0 = non noto (si torna all'ora del PC modulo 15).
  integer :: nbm_tl_nutc=-1
  real*8 :: nbm_tl_corr=0.d0          ! correzione dell'orologio in s (ora corretta = ora del PC - correzione)

  parameter (MAXFOX=1000)
  character*12 c2fox(MAXFOX)
  character*4  g2fox(MAXFOX)
  integer nsnrfox(MAXFOX)
  integer nfreqfox(MAXFOX)
  integer n30fox(MAXFOX)
  integer n30z
  integer nfox

  type :: ft8_decoder
     procedure(ft8_decode_callback), pointer :: callback
     type(pack77_state), pointer :: knowledge => null()
     real, allocatable :: dd(:),dd1(:)
     integer :: nutc0=-1,ndec_early=0
     logical :: audio_ready=.false.
     integer, allocatable :: itone_save(:,:)
     real, allocatable :: f1_save(:),xdt_save(:)
     logical, allocatable :: lsubtracted(:)
     character(len=37), allocatable :: allmessages(:)
     integer, allocatable :: allsnrs(:)
     ! IC8TEM-Claude (15/12, IC8TEM: «WSJT-X b8 in aggiunta», autoadattivo): quando il kernel fa girare b8 dopo
     ! il multithread, known_extra sono le righe gia' emesse nel periodo (non si ripetono) ed extra_deadline e'
     ! l'eta' del periodo (nbm_period_age, s) oltre la quale b8 smette; 0 = nessun limite (b8 normale).
     integer :: nknown_extra=0
     character(len=37), allocatable :: known_extra(:)
     real*8 :: extra_deadline=0.d0
     logical :: extra_stopped=.false.
     logical :: extra_only_a7=.false.    ! voce 889: niente candidati, solo la a7 e solo se spiega bene l'audio
     logical :: extra_mode=.false.       ! b8 in aggiunta: decodifica finale senza le anticipate di b8
     integer :: nall_extra=0             ! righe trovate da b8 nell'ultima decodifica (allmessages)
     ! IC8TEM-Claude (16/12, voce 439, revisione 2.1/2.6): periodo (hhmmss) delle righe nella tabella a7 corrente
     ! (k=1) per pari/dispari, e se nel giro in corso si fa il blocco a7 (solo nel primo giro di b8)
     integer :: a7_nutc1(0:1)=-1
     logical :: extra_a7=.true.
     ! IC8TEM-Claude (22/12, voce 577): casella «AP storico»: il blocco a7 riprova i nominativi sentiti nel periodo pari
     ! o dispari prima, come FT8SD nel multithread. Spenta, non si fa (la tabella a7 si riempie lo stesso)
     logical :: heard_history=.true.
   contains
     procedure :: initialize => initialize_ft8_decoder
     procedure :: decode
     procedure :: decode_drift
     procedure :: decode_blanked
     procedure :: reset => reset_ft8_decoder
     procedure :: release_input => release_ft8_input
     procedure :: extra_begin
  end type ft8_decoder

  private :: initialize_ft8_decoder

  abstract interface
     subroutine ft8_decode_callback (this,sync,snr,dt,freq,decoded,nap,qual,evidence)
       import ft8_decoder,ft8_signal_evidence
       implicit none
       class(ft8_decoder), intent(inout) :: this
       real, intent(in) :: sync
       integer, intent(in) :: snr
       real, intent(in) :: dt
       real, intent(in) :: freq
       character(len=37), intent(in) :: decoded
       integer, intent(in) :: nap 
       real, intent(in) :: qual 
       type(ft8_signal_evidence), intent(in), optional :: evidence
     end subroutine ft8_decode_callback
  end interface

  interface
     subroutine ft8apset(mycall12,hiscall12,ncontest,apsym,aph10,knowledge)
       import pack77_state
       character(len=12) :: mycall12,hiscall12
       integer :: ncontest,apsym(58),aph10(10)
       type(pack77_state), target, optional, intent(inout) :: knowledge
     end subroutine
     subroutine ft8b(dd0,newdat,nQSOProgress,nfqso,nftx,ndepth,nzhsym,lapon, &
          lapcqonly,napwid,lsubtract,nagain,ncontest,imetric,iaptype,mycall12,hiscall12, &
          f1,xdt,xbase,apsym,aph10,nharderrors,dmin,nbadcrc,ipass, &
          msg37,xsnr,itone,knowledge,evidence)
       import pack77_state,ft8_signal_evidence
       real :: dd0(15*12000),f1,xdt,xbase,dmin,xsnr
       logical :: newdat,lapon,lapcqonly,lsubtract,nagain
       integer :: nQSOProgress,nfqso,nftx,ndepth,nzhsym,napwid,ncontest,imetric
       integer :: iaptype,apsym(58),aph10(10),nharderrors,nbadcrc,ipass,itone(79)
       character(len=12) :: mycall12,hiscall12
       character(len=37) :: msg37
       type(pack77_state), target, optional, intent(inout) :: knowledge
       type(ft8_signal_evidence), optional, intent(out) :: evidence
     end subroutine
     subroutine ft8_a8d(dd,mycall,dxcall,dxgrid,f1a,xdt,fbest,xsnr,plog,msgbest, &
          progress_generation,knowledge,evidence,worker_count)
       import pack77_state,ft8_signal_evidence
       real :: dd(15*12000),f1a,xdt,fbest,xsnr,plog
       character(len=12) :: mycall,dxcall
       character(len=6) :: dxgrid
       character(len=37) :: msgbest
       integer :: progress_generation
       integer, intent(in), optional :: worker_count
       type(pack77_state), target, optional, intent(inout) :: knowledge
       type(ft8_signal_evidence), optional, intent(out) :: evidence
     end subroutine
  end interface

contains

  subroutine initialize_ft8_decoder(this)
    class(ft8_decoder), intent(inout) :: this
    if(.not.allocated(this%dd)) allocate(this%dd(NPTS),source=0.)
    if(.not.allocated(this%dd1)) allocate(this%dd1(NPTS),source=0.)
    if(.not.allocated(this%itone_save)) allocate(this%itone_save(NSAVED_TONES,MAX_EARLY),source=0)
    if(.not.allocated(this%f1_save)) allocate(this%f1_save(MAX_EARLY),source=0.)
    if(.not.allocated(this%xdt_save)) allocate(this%xdt_save(MAX_EARLY),source=0.)
    if(.not.allocated(this%lsubtracted)) allocate(this%lsubtracted(MAX_EARLY),source=.false.)
    if(.not.allocated(this%allmessages)) allocate(this%allmessages(MAX_EARLY),source=repeat(' ',37))
    if(.not.allocated(this%allsnrs)) allocate(this%allsnrs(MAX_EARLY),source=0)
  end subroutine initialize_ft8_decoder

  subroutine reset_ft8_decoder(this)
    class(ft8_decoder), intent(inout) :: this
    call this%release_input()
    this%nutc0=-1
  end subroutine reset_ft8_decoder

  subroutine release_ft8_input(this)
    class(ft8_decoder), intent(inout) :: this
    call this%initialize()
    this%dd=0.
    this%dd1=0.
    this%ndec_early=0
    this%audio_ready=.false.
    this%itone_save=0
    this%f1_save=0.
    this%xdt_save=0.
    this%lsubtracted=.false.
    this%allmessages=''
    this%allsnrs=0
  end subroutine release_ft8_input

  subroutine decode(this,callback,iwave,nQSOProgress,nfqso,nftx,newdat,  &
       nutc,nfa,nfb,nzhsym,ndepth,emedelay,ncontest,nagain,lft8apon,     &
       ltry_a8,lapcqonly,napwid,mycall12,hiscall12,hisgrid,ldiskdat)
    use iso_c_binding, only: c_bool, c_int
    use timer_module, only: timer
    use ft8_a7
    use ft8_codec_context, only: get_ft8_codec_state

    include 'ft8/ft8_params.f90'

    class(ft8_decoder), intent(inout) :: this
    procedure(ft8_decode_callback) :: callback
    parameter (MAXCAND=1000)
    real*8 tsec,tseq
    real sbase(NH1)
    real candidate(3,MAXCAND)
    logical, intent(in) :: lft8apon,lapcqonly,nagain
    logical newdat,lsubtract,ldupe,lrefinedt,ltry_a8,lplaus
    logical*1 ldiskdat
    logical la8
    character*12 mycall12,hiscall12,call_1,call_2
    character*6 hisgrid
    character*4 grid4
    integer*2 iwave(NPTS)
    integer apsym2(58),aph10(10)
    character datetime*13,msg37*37
    character*12 ctime
    integer itone(NN)
    type(ft8_signal_evidence) :: evidence
    type(pack77_state), pointer :: codec
    type(fp_line), allocatable :: fpl(:)   ! voce 888
    integer :: nfpl,ndx                    ! ndx, dxr: voce 914
    type(dx_result) :: dxr
    type(rq_entry), allocatable :: rqe(:)   ! voce 915
    type(rq_line), allocatable :: rql(:)
    integer :: nrqe,nrql
    integer, parameter :: NCLEAN=120       ! voce 890
    character(len=37), allocatable :: shown(:),sure(:),apmsg(:)   ! gia' a video: al limite, sicure, a7 e a8
    logical :: lclean
    type(fp_line), allocatable :: dpl(:)   ! voce 763
    real, allocatable :: dprate(:)
    integer :: ndpl
    integer(kind=8) :: kck0,kck1,krate
    real :: tleft
    real, allocatable :: dd_p2(:)          ! IC8TEM-Claude (9/12, voce 1): residuo all'inizio della passata 2
    allocate(apmsg(0))
    call this%initialize()
    associate(dd=>this%dd,dd1=>this%dd1,nutc0=>this%nutc0, &
         ndec_early=>this%ndec_early,itone_save=>this%itone_save, &
         f1_save=>this%f1_save,xdt_save=>this%xdt_save, &
         lsubtracted=>this%lsubtracted,allmessages=>this%allmessages, &
         allsnrs=>this%allsnrs)
    this%callback => callback
    codec => this%knowledge
    if(.not.associated(codec)) codec => get_ft8_codec_state()
    write(datetime,1001) nutc        !### TEMPORARY ###
1001 format("000000_",i6.6)

    la8=.true.
    if(nzhsym .eq. 41 .or. this%extra_mode) jseq=mod(nutc/5,2)   ! b8 in aggiunta: non c'e' la 41
    if(nutc0.eq.-1) then
       msg0=' '
       dt0=0.
       f0=0.
    endif

! Added 41==nzhsym to force a reset if the same wav file is processed twice or
! more in a row, in which case nutc.eq.nutc0 and ndec(jseq,1) doesn't get reset
! IC8TEM-Claude (16/12, voce 439, revisione 2.6): in b8 in aggiunta la rotazione la fa extra_begin, una volta per
! periodo e solo se la tabella e' del periodo di 30 s prima
    if(.not.this%extra_mode .and. (nzhsym==41 .or. (nutc.ne.nutc0))) then
! New UTC.  Move previously saved 'a7' data from k=1 to k=0
       iz=ndec(jseq,1)
       dt0(1:iz,jseq,0)  = dt0(1:iz,jseq,1)
       f0(1:iz,jseq,0)   = f0(1:iz,jseq,1)
       msg0(1:iz,jseq,0) = msg0(1:iz,jseq,1)

       ndec(jseq,0)=iz
       ndec(jseq,1)=0
       nutc0=nutc
       dt0(:,jseq,1)=0.
       f0(:,jseq,1)=0.
    endif

    if(ndepth.eq.1 .and. nzhsym.lt.50) then
       ndec_early=0
       return
    endif
    if(ndepth.eq.1 .and. nzhsym.eq.50) then
       dd=iwave
       this%audio_ready=.true.
    endif
    call ft8apset(mycall12,hiscall12,ncontest,apsym2,aph10,codec)

    if(nzhsym.le.47) then
       dd=iwave
       dd1=dd
       this%audio_ready=.true.
    endif
    if(nzhsym.eq.50 .and. .not.this%audio_ready) then
       dd=iwave
       this%audio_ready=.true.
    endif

    if(nzhsym.eq.41) then
       ndecodes=0
       allmessages='                                     '
       allsnrs=0
    else
       ndecodes=ndec_early
    endif

    if(nzhsym.eq.47 .and. ndec_early.eq.0) then
       dd1=dd
       go to 800
    endif

    if(nzhsym.eq.47 .and. ndec_early.ge.1) then
       lsubtracted=.false.
       lrefinedt=.true.
       if(ndepth.le.2) lrefinedt=.false.
       call timer('sub_ft8b',0)
       do i=1,ndec_early
          if(xdt_save(i)-0.5.lt.0.396) then
             call subtractft8(dd,itone_save(1,i),f1_save(i),xdt_save(i),  &
                  lrefinedt)
             lsubtracted(i)=.true.
          endif
          call timestamp(tsec,tseq,ctime)
          if(.not.ldiskdat .and. tseq.ge.14.3d0) then !Bail out before done
             call timer('sub_ft8b',1)
             dd1=dd
             go to 800
          endif
       enddo
       call timer('sub_ft8b',1)
       dd1=dd
       go to 900
    endif

    if(nzhsym.eq.50 .and. ndec_early.ge.1 .and. .not.nagain) then
       n=47*3456
       dd(1:n)=dd1(1:n)
       dd(n+1:)=iwave(n+1:)
       call timer('sub_ft8c',0)
       do i=1,ndec_early
          if(lsubtracted(i)) cycle
          call subtractft8(dd,itone_save(1,i),f1_save(i),xdt_save(i),.true.)
       enddo
       call timer('sub_ft8c',1)
    endif

    ifa=nfa
    ifb=nfb
    if(nzhsym.eq.50 .and. nagain) then
       dd=iwave
       ifa=nfqso-20
       ifb=nfqso+20
    endif

! For now:
! ndepth=1: 1 pass, bp  
! ndepth=2: subtraction, 3 passes, bp+osd (no subtract refinement) 
! ndepth=3: subtraction, 3 passes, bp+osd
! IC8TEM-Claude (9/12, voce 1 «FT8 piu' leggero»): la passata 3 usa la stessa metrica (imetric=2) e la
! stessa soglia della passata 2. Se la passata 2 non ha sottratto nulla il residuo dd e' identico e la
! passata 3 darebbe le stesse righe: si salta. Banco in docs/COMMIT-MANCANTI.md, voce 1.
    npass=3
    imetric=1
    sync=0.                                ! con zero candidati la a7 lo passa lo stesso (voce 889)
    if(ndepth.eq.1) npass=2
    if(this%extra_only_a7) npass=1
    do ipass=1,npass
      newdat=.true.
      syncmin=1.3
      if(ndepth.le.2) syncmin=2.1
!      if(nzhsym.eq.41) syncmin=2.0
      if(ipass.eq.1) then
        lsubtract=.true.
        imetric=1
      elseif(ipass.eq.2) then
        n2=ndecodes
        imetric=2
!        if(ndecodes.eq.0) imetric=2 
        lsubtract=.true.
      elseif(ipass.eq.3) then
        imetric=2
!        if((ndecodes-n2).eq.0) cycle
        if(ndecodes.eq.0) cycle
        lsubtract=.true. 
      endif 
      if(ipass.eq.3 .and. allocated(dd_p2)) then
         if(all(dd.eq.dd_p2)) exit             ! voce 1: la passata 2 non ha sottratto nulla
      endif
      if(ipass.eq.2 .and. npass.ge.3) dd_p2=dd
      call timer('sync8   ',0)
      maxc=MAXCAND
      call sync8(dd,NPTS,ifa,ifb,syncmin,nfqso,maxc,candidate,ncand,sbase)
      call timer('sync8   ',1)
      if(this%extra_only_a7) ncand=0         ! sync8 serve comunque: misura il rumore per i dB della a7
      do icand=1,ncand
        sync=candidate(3,icand)
        f1=candidate(1,icand)
        xdt=candidate(2,icand)
        xbase=10.0**(0.1*(sbase(nint(f1/3.125))-40.0))
        msg37='                                     '
        call timer('ft8b    ',0)
        call ft8b(dd,newdat,nQSOProgress,nfqso,nftx,ndepth,nzhsym,lft8apon,  &
             lapcqonly,napwid,lsubtract,nagain,ncontest,imetric,iaptype,mycall12,   &
             hiscall12,f1,xdt,xbase,apsym2,aph10,nharderrors,dmin,          &
             nbadcrc,iappass,msg37,xsnr,itone,codec,evidence)
        call timer('ft8b    ',1)
        nsnr=nint(xsnr)
        xdt=xdt-0.5
        hd=nharderrors+dmin
        if(nbadcrc.eq.0) then
           ldupe=.false.
           do id=1,ndecodes
              if(msg37.eq.allmessages(id)) ldupe=.true.
           enddo
           if(.not.ldupe) then
              if(ndecodes.ge.MAX_EARLY) then
                cycle
              endif
              ndecodes=ndecodes+1
              allmessages(ndecodes)=msg37
              allsnrs(ndecodes)=nsnr
              f1_save(ndecodes)=f1
              xdt_save(ndecodes)=xdt+0.5
              itone_save(1:NN,ndecodes)=itone
           endif
           if(.not.ldupe .and. associated(this%callback)) then
              qual=1.0-(nharderrors+dmin)/60.0 ! scale qual to [0.0,1.0]
              if(emedelay.ne.0) xdt=xdt+2.0
              ! IC8TEM-Claude (15/12, b8 in aggiunta): una riga gia' emessa dal multithread non si ripete, ma entra
              ! lo stesso nella tabella a7, che al periodo dopo serve a cercare il seguito del QSO.
              ! IC8TEM-Claude (16/12, voce 439, revisione 2.7): le righe gia' note sono gia' nella tabella a7 (extra_begin
              ! ci mette quelle del multithread, il giro 1 le sue): non si salvano due volte
              ! IC8TEM-Claude (16/12, IC8TEM: «si aggiungi contro righe false»): in aggiunta al multithread una
              ! riga nuova non plausibile (nominativo fuori da cty.dat, locatore a piu' di 4500 km dal paese, P5)
              ! si scarta del tutto: niente uscita, niente tabella a7, quindi niente storia FT8SD (lib/nbm_plaus.f90)
              ! IC8TEM-Claude (17/12, voce 460, verifica 451 R2-8): niente «cycle» per la riga non plausibile, che
              ! saltava il controllo del tempo di b8 in aggiunta qui sotto
              if(.not.extra_known(this,msg37)) then
                 lplaus=.true.
                 if(this%extra_mode) lplaus=nbm_plaus_ok(msg37)
                 if(lplaus) then
                    call this%callback(sync,nsnr,xdt,f1,msg37,iaptype,qual,evidence)
                    call nbm_src_note(min(ipass,3))   ! IC8TEM-Claude (6/12): passata 1, 2 o 3 di WSJT-X beta8
                    call ft8_a7_save(jseq,xdt,f1,msg37)  !Enter decode in table
                 endif
              else if(.not.this%extra_mode) then
                 call ft8_a7_save(jseq,xdt,f1,msg37)  !Enter decode in table
              endif
           endif
        endif
        call timestamp(tsec,tseq,ctime)
        if(.not.ldiskdat .and. nzhsym.eq.41 .and.                        &
             tseq.ge.13.4d0) go to 800                 !Bail out before done
        if(this%extra_deadline.gt.0.d0) then         ! b8 in aggiunta: tempo finito, si ferma qui
           if(nbm_period_age().ge.this%extra_deadline) then
              this%extra_stopped=.true.
              go to 800
           endif
        endif
      enddo  ! icand
   enddo  ! ipass

800 ndec_early=0
   this%nall_extra=ndecodes
   if(nzhsym.lt.50) ndec_early=ndecodes
   
900 continue

   if(lft8apon .and. this%heard_history .and. ncontest.ne.6 .and. ncontest.ne.7 .and. nzhsym.eq.50 .and. &
        ndec(jseq,0).ge.1 .and. .not.this%extra_stopped .and.                        &
        (.not.this%extra_mode .or. this%extra_a7)) then
      newdat=.true.
      do i=1,ndec(jseq,0)
         ! IC8TEM-Claude (16/12, voce 439, revisione 2.3): anche qui il limite di tempo di b8 in aggiunta
         if(this%extra_deadline.gt.0.d0) then
            if(nbm_period_age().ge.this%extra_deadline) then
               this%extra_stopped=.true.
               exit
            endif
         endif
         if(f0(i,jseq,0).eq.-99.0) exit
         if(f0(i,jseq,0).eq.-98.0) cycle
         if(index(msg0(i,jseq,0),'<').ge.1) cycle      !### Temporary ###
         msg37=msg0(i,jseq,0)
         i1=index(msg37,' ')
         i2=index(msg37(i1+1:),' ') + i1
         call_1=msg37(1:i1-1)
         call_2=msg37(i1+1:i2-1)
         grid4=msg37(i2+1:i2+4)
         if(grid4.eq.'RR73' .or. index(grid4,'+').gt.0 .or.                      &
              index(grid4,'-').gt.0) grid4='    '         
         xdt=dt0(i,jseq,0)
         f1=f0(i,jseq,0)
         if(this%extra_only_a7 .and. (f1.lt.ifa .or. f1.gt.ifb)) cycle   ! li' il fondo non e' misurato: dB gonfiati
         xbase=10.0**(0.1*(sbase(max(1,nint(f1/3.125)))-40.0))
         msg37='                                     '
         call timer('ft8_a7d ',0)
         call ft8_a7d(dd,newdat,call_1,call_2,grid4,xdt,f1,xbase,nharderrors,   &
              dmin,msg37,xsnr,codec,evidence)
         call timer('ft8_a7d ',1)

         if(this%extra_only_a7 .and. .not.a7_solid(nharderrors)) cycle   ! voce 889
         if(nharderrors.ge.0) then
            if(associated(this%callback)) then
               nsnr=xsnr
               iaptype=7
               qual=1.0
               if(index(msg37,trim(hiscall12)).gt.0) la8=.false.
               if(.not.extra_known(this,msg37)) then
                  if(this%extra_mode) then
                     if(.not.nbm_plaus_ok(msg37)) cycle   ! IC8TEM-Claude (16/12): come sopra
                  endif
                  call this%callback(sync,nsnr,xdt,f1,msg37,iaptype,qual,evidence)
                  apmsg=[character(len=37) :: apmsg,msg37]   ! voce 890
                  call ft8_a7_save(jseq,xdt,f1,msg37)  !Enter decode in table
               else if(.not.this%extra_mode) then
                  call ft8_a7_save(jseq,xdt,f1,msg37)  !Enter decode in table
               endif
            endif
         endif
      enddo
   endif

   if(lft8apon .and. ncontest.ne.6 .and. ncontest.ne.7 .and. nzhsym.eq.50 .and.  &
        la8 .and. len(trim(hiscall12)).ge.3 .and. len(trim(hisgrid)).ge.4 .and.  &   
        ltry_a8) then   
! Try for an a8 decode at nfqso
      f1=nfqso
      call timer('ft8_a8d ',0)
      call ft8_a8d(dd,mycall12,hiscall12,hisgrid,f1,xdt,fbest,xsnr,plog,msg37,0,codec,evidence)
      call timer('ft8_a8d ',1)

      if(msg37(1:1).ne.' ') then
         if(associated(this%callback)) then
            sync=10.0  !### ???
            nsnr=nint(xsnr)
            iaptype=8
            qual=1.0
            if(plog.lt.-147.0) qual=0.16
            call this%callback(sync,nsnr,xdt,fbest,msg37,iaptype,qual,evidence)
            call ft8_a7_save(jseq,xdt,f1,msg37)  !Enter decode in the a7 table
            apmsg=[character(len=37) :: apmsg,msg37]   ! voce 890
            la8=.false.                          ! voce 914: il DX e' gia' letto
         endif
      endif
   endif

   ! IC8TEM-Claude (30/12, voci 888, 909 e 911): in coda a tutto, sull'audio ripulito, il passaggio a fase seguita. Solo righe
   ! nuove: quelle di sopra sono gia' uscite. Lo accende la fase tardiva sui PC veloci (NBM_FT8_PHASE = secondi al massimo)
   if(nzhsym.eq.50 .and. .not.nagain .and. .not.this%extra_mode .and. ndepth.ge.3 .and.                 &
        ncontest.ne.6 .and. ncontest.ne.7 .and. nbm_phase_seconds().gt.0.) then
      allocate(fpl(FP_MAXNEW))
      call system_clock(kck0,krate)          ! voce 890
      call timer('ft8phase',0)
      call fp_pass(dd,nfa,nfb,nfqso,allmessages,ndecodes,codec,fpl,nfpl,nbm_phase_seconds(),apsym2(1:27))
      call timer('ft8phase',1)
      ! voce 914: il DX in QSO confrontato con le sue risposte possibili (sigla a0); ndx 2 = sicura, 1 = al limite
      ndx=0
      if(lft8apon .and. la8) call dx_pass(dd,nfqso,mycall12,hiscall12,                                  &
           [allmessages(1:ndecodes),pack(fpl(1:nfpl)%msg,.not.fpl(1:nfpl)%limite)],                    &
           [f1_save(1:ndecodes),pack(fpl(1:nfpl)%freq,.not.fpl(1:nfpl)%limite)],codec,dxr,ndx)
      ! voce 915: chi chiamava CQ da poco; dopo la fase seguita, sull'audio piu' pulito. Non va mai nella memoria della a7
      allocate(rqe(RQ_MAX),rql(RQ_MAX))
      call rq_from_env(rqe,nrqe)
      call rq_pass(dd,rqe,nrqe,[allmessages(1:ndecodes),pack(fpl(1:nfpl)%msg,.not.fpl(1:nfpl)%limite),      &
           pack([dxr%msg],[ndx.eq.2])],ndecodes+count(.not.fpl(1:nfpl)%limite)+merge(1,0,ndx.eq.2),    &
           sbase,codec,rql,nrql)
      ! unione di 914 e 915 (31/12): il DX letto dalla 914 non si cerca piu' come CQ; una sua riga al limite dove si legge un CQ
      ! recente non esce, altrimenti lo stesso segnale darebbe due messaggi diversi
      if(ndx.eq.1) then
         if(rq_near(rql,nrql,dxr%freq,dxr%dt)) ndx=0
      endif
      do i=1,nrql
         if(.not.associated(this%callback)) exit
         xdt=rql(i)%dt-0.5
         if(emedelay.ne.0) xdt=xdt+2.0
         call this%callback(10.0,nint(rql(i)%snr),xdt,rql(i)%freq,rql(i)%msg,7,merge(-99.0,1.0,rql(i)%limite),rql(i)%evidence)
      enddo
      do i=1,nfpl
         if(.not.associated(this%callback)) exit
         if(ndx.gt.0 .and. fpl(i)%limite .and. fpl(i)%msg.eq.dxr%msg) cycle
         if(fpl(i)%limite .and. rq_near(rql,nrql,fpl(i)%freq,fpl(i)%dt)) cycle   ! voce 915
         xdt=fpl(i)%dt-0.5
         if(emedelay.ne.0) xdt=xdt+2.0
         ! voce 910: -99 = riga al limite, «?» nella riga (decoder_callbacks.f90); non entra nella memoria della a7
         call this%callback(fpl(i)%sync,nint(fpl(i)%snr),xdt,fpl(i)%freq,fpl(i)%msg,0,                 &
              merge(-99.0,1.0,fpl(i)%limite),fpl(i)%evidence)
         if(.not.fpl(i)%limite) call ft8_a7_save(jseq,xdt,fpl(i)%freq,fpl(i)%msg)
      enddo
      if(ndx.gt.0 .and. associated(this%callback)) call this%callback(10.0,nint(dxr%snr),dxr%dt-0.5+       &
           merge(2.0,0.0,emedelay.ne.0),dxr%freq,dxr%msg,20,merge(1.0,-99.0,ndx.eq.2),dxr%evidence)
      ! IC8TEM-Claude (31/12, voce 890, IC8TEM: «segnali sovrapposti: sottrazione più precisa»): l'audio originale si ripulisce da
      ! capo da tutti i segnali letti, stimati di nuovo uno senza gli altri (nbm_ft8_clean), e li' si rifanno un giro normale e la
      ! fase seguita. Escono solo righe nuove: quelle di sopra sono gia' uscite. Il tempo e' quello che resta dei secondi concessi
      ! alla voce 888; oltre NCLEAN segnali (0,6 MB l'uno) non si fa.
      lclean=.true.
      call system_clock(kck1)
      if(nbm_phase_seconds()-real(kck1-kck0)/real(krate).gt.0.5 .and. ndecodes+nfpl.le.NCLEAN .and. associated(this%callback)) then
         call timer('ft8clean',0)
         do i=1,nfpl                          ! anche le righe della fase seguita si tolgono, e non escono due volte
            if(fpl(i)%limite) cycle
            if(any(allmessages(1:ndecodes).eq.fpl(i)%msg)) cycle
            ndecodes=ndecodes+1
            allmessages(ndecodes)=fpl(i)%msg
            f1_save(ndecodes)=fpl(i)%freq
            xdt_save(ndecodes)=fpl(i)%dt
            itone_save(1:NN,ndecodes)=fpl(i)%itone
         enddo
         dd=iwave
         call clean_signals(dd,ndecodes,itone_save,f1_save,xdt_save,2,kck0+int(0.9*nbm_phase_seconds()*real(krate),8),lclean)
         call timer('ft8clean',1)
         ! gia' a video, ma non tolte dall'audio: DX (914), CQ recenti (915), a7 e a8. Una riga al limite letta bene qui esce sicura
         sure=[character(len=37) :: pack([dxr%msg],[ndx.eq.2]),pack(rql(1:nrql)%msg,.not.rql(1:nrql)%limite),apmsg]
         shown=[character(len=37) :: pack(fpl(1:nfpl)%msg,fpl(1:nfpl)%limite),pack([dxr%msg],[ndx.gt.0]),rql(1:nrql)%msg,apmsg]
         call timer('ft8extra',0)
         newdat=.true.
         maxc=MAXCAND
         call sync8(dd,NPTS,ifa,ifb,1.3,nfqso,maxc,candidate,ncand,sbase)
         do icand=1,merge(ncand,0,lclean)     ! tempo finito a meta' pulizia: l'audio non serve
            call system_clock(kck1)
            if(real(kck1-kck0)/real(krate).gt.nbm_phase_seconds()) exit
            sync=candidate(3,icand)
            f1=candidate(1,icand)
            xdt=candidate(2,icand)
            xbase=10.0**(0.1*(sbase(nint(f1/3.125))-40.0))
            msg37='                                     '
            call ft8b(dd,newdat,nQSOProgress,nfqso,nftx,ndepth,nzhsym,lft8apon,  &
                 lapcqonly,napwid,.true.,nagain,ncontest,2,iaptype,mycall12,   &
                 hiscall12,f1,xdt,xbase,apsym2,aph10,nharderrors,dmin,          &
                 nbadcrc,iappass,msg37,xsnr,itone,codec,evidence)
            if(nbadcrc.ne.0 .or. ndecodes.ge.MAX_EARLY) cycle
            if(any(allmessages(1:ndecodes).eq.msg37)) cycle
            ndecodes=ndecodes+1
            allmessages(ndecodes)=msg37
            f1_save(ndecodes)=f1
            xdt_save(ndecodes)=xdt
            itone_save(1:NN,ndecodes)=itone
            if(any(sure.eq.msg37)) cycle
            xdt=xdt-0.5
            if(emedelay.ne.0) xdt=xdt+2.0
            call this%callback(sync,nint(xsnr),xdt,f1,msg37,iaptype,1.0-(nharderrors+dmin)/60.0,evidence)
            call ft8_a7_save(jseq,xdt,f1,msg37)
         enddo
         call timer('ft8extra',1)
         call system_clock(kck1)
         tleft=nbm_phase_seconds()-real(kck1-kck0)/real(krate)
         if(lclean .and. tleft.gt.0.05) then
            call timer('ft8phas2',0)
            call fp_pass(dd,nfa,nfb,nfqso,allmessages,ndecodes,codec,fpl,nfpl,tleft,apsym2(1:27))
            call timer('ft8phas2',1)
            do i=1,nfpl
               if(any(sure.eq.fpl(i)%msg)) cycle
               if(fpl(i)%limite) then            ! dubbia: mai due volte, ne' sopra un segnale gia' letto dalle voci 914 e 915
                  if(any(shown.eq.fpl(i)%msg) .or. rq_near(rql,nrql,fpl(i)%freq,fpl(i)%dt)) cycle
                  if(ndx.gt.0 .and. abs(dxr%freq-fpl(i)%freq).lt.4. .and. abs(dxr%dt-fpl(i)%dt).lt.0.2) cycle
               endif
               xdt=fpl(i)%dt-0.5
               if(emedelay.ne.0) xdt=xdt+2.0
               call this%callback(fpl(i)%sync,nint(fpl(i)%snr),xdt,fpl(i)%freq,fpl(i)%msg,0,              &
                    merge(-99.0,1.0,fpl(i)%limite),fpl(i)%evidence)
               if(.not.fpl(i)%limite) call ft8_a7_save(jseq,xdt,fpl(i)%freq,fpl(i)%msg)
            enddo
         endif
      endif
      ! IC8TEM-Claude (31/12, voce 763, QO-100): per ultimo, i segnali che scivolano in frequenza, su tutta la banda. Solo se la
      ! finestra lo chiede (da 144 MHz, casella «Recupero drift») e solo nel tempo che resta dei secondi della voce 888. Righe
      ! nuove con la sigla «d», come il recupero vicino alla frequenza RX; non entrano nella memoria della a7
      call system_clock(kck1)
      tleft=nbm_phase_seconds()-real(kck1-kck0)/real(krate)
      if(nbm_drift_wanted() .and. lclean .and. tleft.gt.0.1 .and. associated(this%callback)) then
         allocate(dpl(DP_MAXNEW),dprate(DP_MAXNEW))
         shown=[character(len=37) :: allmessages(1:ndecodes),pack(fpl(1:nfpl)%msg,.not.fpl(1:nfpl)%limite),               &
              pack([dxr%msg],[ndx.eq.2]),pack(rql(1:nrql)%msg,.not.rql(1:nrql)%limite),apmsg]
         call timer('ft8drftw',0)
         call dp_pass(dd,nfa,nfb,shown,size(shown),codec,dpl,dprate,ndpl,tleft)
         call timer('ft8drftw',1)
         do i=1,ndpl
            xdt=dpl(i)%dt-0.5
            if(emedelay.ne.0) xdt=xdt+2.0
            call this%callback(dpl(i)%sync,nint(dpl(i)%snr),xdt,dpl(i)%freq,dpl(i)%msg,10,1.0,dpl(i)%evidence)
         enddo
      endif
   endif

   end associate
   return
end subroutine decode

! IC8TEM-Claude (30/12, voce 888): secondi al massimo per il passaggio a fase seguita, 0 = spento (di serie)
real function nbm_phase_seconds()
  real, save :: sec=-1.
  character(len=16) :: ev
  integer :: st,ios
  if(sec.lt.0.) then
     sec=0.
     call get_environment_variable('NBM_FT8_PHASE',ev,status=st)
     if(st.eq.0) then
        read(ev,*,iostat=ios) sec
        if(ios.ne.0 .or. .not.(sec.ge.0. .and. sec.le.60.)) sec=0.
     endif
  endif
  nbm_phase_seconds=sec
end function nbm_phase_seconds

! voce 763: la finestra chiede il recupero della deriva su tutta la banda (NBM_FT8_DRIFT=1), spento di serie
logical function nbm_drift_wanted()
  character(len=4) :: ev
  integer :: st
  call get_environment_variable('NBM_FT8_DRIFT',ev,status=st)
  nbm_drift_wanted=st.eq.0 .and. ev.eq.'1'
end function nbm_drift_wanted

! IC8TEM-Claude (16/12, voce 439, revisione 2.1/2.6/2.7): da chiamare prima dei giri di b8 in aggiunta, con le righe
! gia' emesse nel periodo (multithread, NB2). Ruota la tabella a7 una volta per periodo e solo se la tabella corrente
! e' del periodo di 30 s prima (altrimenti, dopo periodi senza b8, a7 cercava il seguito di QSO di minuti prima); con
! lo stesso periodo di nuovo (riprova da disco) la tabella corrente si rifa' da capo invece di accumulare doppioni.
! Poi ci mette le righe gia' emesse: cosi' ft8_a7_save segna -98 le voci del periodo prima il cui seguito e' gia'
! decodificato, e il blocco a7 non lo cerca di nuovo sul residuo (come in WSJT-X).
subroutine extra_begin(this,nutc,msgs,freqs,dts,n)
  use ft8_a7, only: jseq,ndec,dt0,f0,msg0,ft8_a7_save
  class(ft8_decoder), intent(inout) :: this
  integer, intent(in) :: nutc,n
  character(len=37), intent(in) :: msgs(n)
  real, intent(in) :: freqs(n),dts(n)
  integer :: i,j,iz,nprev,ns,nsprev
  j=mod(nutc/5,2)
  jseq=j
  nprev=this%a7_nutc1(j)
  if(nprev.ne.nutc) then
     ns=3600*(nutc/10000)+60*mod(nutc/100,100)+mod(nutc,100)
     nsprev=-1
     if(nprev.ge.0) nsprev=3600*(nprev/10000)+60*mod(nprev/100,100)+mod(nprev,100)
     if(nsprev.ge.0 .and. mod(ns-nsprev+86400,86400).eq.30) then
        iz=ndec(j,1)
        dt0(1:iz,j,0)=dt0(1:iz,j,1)
        f0(1:iz,j,0)=f0(1:iz,j,1)
        msg0(1:iz,j,0)=msg0(1:iz,j,1)
        ndec(j,0)=iz
     else
        ndec(j,0)=0
     endif
  endif
  ndec(j,1)=0
  dt0(:,j,1)=0.
  f0(:,j,1)=0.
  this%a7_nutc1(j)=nutc
  this%nutc0=nutc
  do i=1,n
     call ft8_a7_save(j,dts(i),freqs(i),msgs(i))
  enddo
end subroutine extra_begin

! IC8TEM-Claude (15/12, b8 in aggiunta): vero se msg e' gia' fra le righe emesse nel periodo da un altro motore.
! I nominativi tra parentesi angolari (<CALL> risolto, <...> no) contano come uguali.
logical function extra_known(this,msg)
  class(ft8_decoder), intent(in) :: this
  character(len=37), intent(in) :: msg
  character(len=37) :: a,b
  integer :: i
  extra_known=.false.
  if(this%nknown_extra.le.0 .or. .not.allocated(this%known_extra)) return
  a=nohash(msg)
  do i=1,min(this%nknown_extra,size(this%known_extra))
     if(this%known_extra(i).eq.msg) then
        extra_known=.true.; return
     endif
     if(index(msg,'<').gt.0 .or. index(this%known_extra(i),'<').gt.0) then
        b=nohash(this%known_extra(i))
        if(a.eq.b) then
           extra_known=.true.; return
        endif
     endif
  enddo
contains
  function nohash(m) result(r)
    character(len=37), intent(in) :: m
    character(len=37) :: r
    integer :: j,k,n
    r=' '; n=0; j=1
    do while(j.le.37)
       if(m(j:j).eq.'<') then
          k=index(m(j:),'>')
          if(k.gt.0 .and. n.lt.35) then
             n=n+1; r(n:n+1)='<>'; n=n+1; j=j+k; cycle
          endif
       endif
       if(n.ge.36) exit
       n=n+1; r(n:n)=m(j:j); j=j+1
    enddo
  end function nohash
end function extra_known


! NBMODES-IC8TEM (D2): recupero dei segnali FT8 con drift lineare (VHF e oltre), come
! MadModem di IZ6NNH: ricerca delle ipotesi (inizio, frequenza, drift) sui soli simboli
! di sincronismo attorno a nfqso, de-chirp dell'audio e decodifica normale (LDPC + CRC).
! La decodifica trovata esce con il segno "d" (nap=10; "aN d", nap=10+N, se trovata con un aiuto a priori, voce 541).
! Gira solo se chiamata dal motore.
  subroutine decode_drift(this,callback,iwave,nQSOProgress,nfqso,nftx,ndepth,ncontest, &
       lft8apon,lapcqonly,napwid,mycall12,hiscall12,maxrate,nfound)
    use iso_c_binding, only: c_int,c_short,c_float
    use ft8_codec_context, only: get_ft8_codec_state
    include 'ft8/ft8_params.f90'
    class(ft8_decoder), intent(inout) :: this
    procedure(ft8_decode_callback) :: callback
    integer*2, intent(in) :: iwave(NPTS)
    integer, intent(in) :: nQSOProgress,nfqso,nftx,ndepth,ncontest,napwid
    logical, intent(in) :: lft8apon,lapcqonly
    character*12, intent(in) :: mycall12,hiscall12
    real, intent(in) :: maxrate
    integer, intent(out) :: nfound
    interface
       function nbm_drift_search(iw,npts,marker,rate,hyp) bind(C,name='nbm_ft8_drift_search') result(n)
         import c_int,c_short,c_float
         integer(c_short), intent(in) :: iw(*)
         integer(c_int), value :: npts
         real(c_float), value :: marker,rate
         real(c_float), intent(out) :: hyp(3,12)
         integer(c_int) :: n
       end function nbm_drift_search
       subroutine nbm_drift_dechirp(ih,out) bind(C,name='nbm_ft8_drift_dechirp')
         import c_int,c_float
         integer(c_int), value :: ih
         real(c_float), intent(out) :: out(*)
       end subroutine nbm_drift_dechirp
    end interface
    parameter (MAXCAND=50)
    real(c_float) :: hyp(3,12)
    real, allocatable :: ddr(:)
    real sbase(NH1),candidate(3,MAXCAND)
    integer apsym2(58),aph10(10),itone(NN)
    character*12 my12,his12
    character*37 msg37
    logical newdat,lsub,lagain
    type(ft8_signal_evidence) :: evidence
    type(pack77_state), pointer :: codec
    integer napd
    integer n,ih,iaptype,nharderrors,nbadcrc,iappass,ncand,maxc,ifa,ifb,nsnr,ncont,nprog,nfq,nft,ndep,napw
    real f1,xdt,xbase,dmin,xsnr,qual,syncmin

    nfound=0
    n=nbm_drift_search(iwave,int(NPTS,c_int),real(nfqso,c_float),real(maxrate,c_float),hyp)
    if(n.le.0) return
    codec => this%knowledge
    if(.not.associated(codec)) codec => get_ft8_codec_state()
    my12=mycall12
    his12=hiscall12
    ncont=ncontest
    call ft8apset(my12,his12,ncont,apsym2,aph10,codec)
    allocate(ddr(NPTS))
    this%callback => callback
    do ih=1,n
       call nbm_drift_dechirp(int(ih-1,c_int),ddr)
       ! fondo di rumore per l'S/N attorno alla frequenza corretta
       ifa=max(100,nint(hyp(2,ih))-200)
       ifb=min(4900,nint(hyp(2,ih))+200)
       maxc=MAXCAND
       syncmin=1.3
       call sync8(ddr,NPTS,ifa,ifb,syncmin,nint(hyp(2,ih)),maxc,candidate,ncand,sbase)
       f1=hyp(2,ih)
       xdt=hyp(1,ih)-0.5          ! ft8b vuole DT (0 = inizio nominale a 0,5 s)
       xbase=10.0**(0.1*(sbase(max(1,nint(f1/3.125)))-40.0))
       newdat=.true.
       lsub=.false.
       lagain=.false.
       nprog=nQSOProgress
       nfq=nint(f1)
       nft=nftx
       ndep=ndepth
       napw=napwid
       msg37=' '
       iaptype=0
       call ft8b(ddr,newdat,nprog,nfq,nft,ndep,50,lft8apon,lapcqonly,napw,lsub,lagain, &
            ncont,1,iaptype,my12,his12,f1,xdt,xbase,apsym2,aph10,nharderrors,dmin,  &
            nbadcrc,iappass,msg37,xsnr,itone,codec,evidence)
       if(nbadcrc.eq.0 .and. msg37(1:1).ne.' ') then
          nsnr=nint(xsnr)
          qual=1.0-(nharderrors+dmin)/60.0
          ! IC8TEM-Claude (19/12, voce 541): trovata con un aiuto a priori (iaptype 1-9 da ft8b) esce «aN d»
          ! (nap 11-19): prima usciva solo «d», che nascondeva la sigla AP al filtro a priori
          napd=10
          if(iaptype.ge.1 .and. iaptype.le.9) napd=10+iaptype
          call this%callback(10.0,nsnr,xdt-0.5,f1,msg37,napd,qual,evidence)
          nfound=1
          exit
       endif
    enddo
    deallocate(ddr)
  end subroutine decode_drift

! Provenienza di NB2 (WDSP, NR0V, solo idea) e di ZAP (WSJT, K1JT): voce 467, vedi lib/nbm_blank.f90 e docs/PROVENIENZA.md.
! NBMODES-IC8TEM (D4): noise blanker NB2 "con e senza" (idea di MSHV-IC8TEM). Gli impulsi
! (blocchi da 1,3 ms oltre 5 volte il valore mediano) vengono azzerati in una copia
! dell'audio, poi un passaggio di decodifica sulla copia aggiunge solo i messaggi nuovi
! (quelli gia' decodificati senza blanker sono in known). nblanked = blocchi azzerati.
! IC8TEM-Claude (12/12, voce 370, IC8TEM: «le altre 1 2 3 5 compila»): ifill/iref scelgono come si sostituisce
! l'impulso (0 azzera, 1 linea retta, 2 LPC) e il riferimento (0 globale, 1 locale con tetto di durata): il primo
! passaggio resta quello di prima (0,0), il passaggio di riparazione gira dopo gli altri motori (nbm_blank.f90).
  subroutine decode_blanked(this,callback,iwave,nQSOProgress,nfqso,nftx,nfa,nfb,ndepth,ncontest, &
       lft8apon,lapcqonly,napwid,mycall12,hiscall12,known,nknown,ifill,iref,nblanked,nfound,lnolimit)
    use ft8_codec_context, only: get_ft8_codec_state
    include 'ft8/ft8_params.f90'
    class(ft8_decoder), intent(inout) :: this
    procedure(ft8_decode_callback) :: callback
    integer*2, intent(in) :: iwave(NPTS)
    integer, intent(in) :: nQSOProgress,nfqso,nftx,nfa,nfb,ndepth,ncontest,napwid,nknown,ifill,iref
    logical, intent(in) :: lft8apon,lapcqonly
    ! IC8TEM-Claude (12/12, revisione delle unioni 1.10.0): lnolimit = file da disco o riprova dell'operatore,
    ! nessun tempo limite; in aria il ciclo si ferma come il passaggio principale (timestamp/tseq, sotto).
    logical, intent(in) :: lnolimit
    character*12, intent(in) :: mycall12,hiscall12
    character*37, intent(in) :: known(*)
    integer, intent(out) :: nblanked,nfound
    parameter (MAXCAND=600)
    real, allocatable :: ddb(:)
    real sbase(NH1),candidate(3,MAXCAND)
    integer apsym2(58),aph10(10),itone(NN)
    character*12 my12,his12
    character*37 msg37,newmsgs(100)
    logical newdat,lsub,lagain,dupe
    type(ft8_signal_evidence) :: evidence
    type(pack77_state), pointer :: codec
    integer i,j,ncand,maxc,icand,iaptype,nharderrors,nbadcrc,iappass,nsnr,ncont,nprog,nfq,nft,ndep,napw,nnew
    real f1,xdt,xbase,dmin,xsnr,qual,sync,syncmin

    nblanked=0
    nfound=0
    allocate(ddb(NPTS))
    ddb=real(iwave)
    call nbm_blank_real(ddb,NPTS,ifill,iref,nblanked)
    if(nblanked.le.0) then
       nblanked=0
       deallocate(ddb)
       return
    endif
    codec => this%knowledge
    if(.not.associated(codec)) codec => get_ft8_codec_state()
    my12=mycall12
    his12=hiscall12
    ncont=ncontest
    call ft8apset(my12,his12,ncont,apsym2,aph10,codec)
    this%callback => callback
    maxc=MAXCAND
    syncmin=1.3
    call sync8(ddb,NPTS,nfa,nfb,syncmin,nfqso,maxc,candidate,ncand,sbase)
    nnew=0
    newdat=.true.
    do icand=1,ncand
       ! IC8TEM-Claude (12/12, revisione delle unioni 1.10.0): con impulsi (recinto elettrico, linea) il ciclo
       ! su 600 candidati con AP e OSD, in un solo thread, costa 1-2 s sui PC a 2 core; ora i passaggi NB2 sono
       ! due (azzeramento e riparazione ft8nb2r) e senza limite sforavano nel periodo di TX dopo, ritardando
       ! risposte e Multi Answer. Ci fermiamo a 1 s dentro il periodo successivo (tseq 16,0: tseq va da 10 a 25,
       ! 15 = confine del periodo), come il passaggio principale fa con 14,3/13,4 nelle passate 47 e 41.
       if(.not.lnolimit) then
          if(nbm_period_age().ge.16.0d0) exit   ! IU1DOF (12/12): dall'inizio del periodo decodificato, orologio corretto
       endif
       sync=candidate(3,icand)
       f1=candidate(1,icand)
       xdt=candidate(2,icand)
       xbase=10.0**(0.1*(sbase(max(1,nint(f1/3.125)))-40.0))
       lsub=.false.
       lagain=.false.
       nprog=nQSOProgress
       nfq=nfqso
       nft=nftx
       ndep=ndepth
       napw=napwid
       msg37=' '
       call ft8b(ddb,newdat,nprog,nfq,nft,ndep,50,lft8apon,lapcqonly,napw,lsub,lagain, &
            ncont,1,iaptype,my12,his12,f1,xdt,xbase,apsym2,aph10,nharderrors,dmin,   &
            nbadcrc,iappass,msg37,xsnr,itone,codec,evidence)
       newdat=.false.
       if(nbadcrc.ne.0 .or. msg37(1:1).eq.' ') cycle
       dupe=.false.
       do i=1,nknown
          if(known(i).eq.msg37) dupe=.true.
       enddo
       do i=1,nnew
          if(newmsgs(i).eq.msg37) dupe=.true.
       enddo
       if(dupe) cycle
       if(nnew.lt.100) then
          nnew=nnew+1
          newmsgs(nnew)=msg37
       endif
       nsnr=nint(xsnr)
       qual=1.0-(nharderrors+dmin)/60.0
       call this%callback(sync,nsnr,xdt-0.5,f1,msg37,iaptype,qual,evidence)
       nfound=nfound+1
    enddo
    deallocate(ddb)
  end subroutine decode_blanked

subroutine timestamp(tsec,tseq,ctime)
  real*8 tsec,tseq
  character*12 ctime
  integer itime(8)
  call date_and_time(values=itime)
  tsec=3600.d0*(itime(5)-itime(4)/60.d0) + 60.d0*itime(6) +      &
       itime(7) + 0.001d0*itime(8)
  tsec=mod(tsec+2*86400.d0,86400.d0)
  tseq=mod(itime(7)+0.001d0*itime(8),15.d0)
  if(tseq.lt.10.d0) tseq=tseq+15.d0
  sec=itime(7)+0.001*itime(8)
  write(ctime,1000) itime(5)-itime(4)/60,itime(6),sec
1000 format(i2.2,':',i2.2,':',f6.3)
  if(ctime(7:7).eq.' ') ctime(7:7)='0'
  return
end subroutine timestamp

! IU1DOF (12/12): secondi trascorsi dall'inizio del periodo decodificato (13,8-14,4 alla partenza della finale
! in orario; 15 = confine del periodo; oltre 15 la finale sta sforando nel periodo dopo).
real*8 function nbm_period_age()
  integer itime(8)
  real*8 tsec,t0
  call date_and_time(values=itime)
  if(nbm_tl_nutc.lt.0) then
     nbm_period_age=mod(itime(7)+0.001d0*itime(8),15.d0)
     if(nbm_period_age.lt.10.d0) nbm_period_age=nbm_period_age+15.d0
     return
  endif
  tsec=3600.d0*(itime(5)-itime(4)/60.d0) + 60.d0*itime(6) + itime(7) + 0.001d0*itime(8) - nbm_tl_corr
  tsec=mod(tsec+2*86400.d0,86400.d0)
  t0=3600.d0*(nbm_tl_nutc/10000) + 60.d0*mod(nbm_tl_nutc/100,100) + mod(nbm_tl_nutc,100)
  nbm_period_age=mod(tsec-t0+2*86400.d0,86400.d0)
  ! Revisione (12/12): una finale ha sempre almeno 13,8 s di audio dopo l'inizio del suo periodo. Se il tick della
  ! GUI arriva dopo il confine (PC lento, tutti i blocchi) nutc e' gia' quello del periodo nuovo e l'eta' vale 0-12:
  ! in realta' la finale e' in ritardo di altrettanto (come la vecchia guardia tseq<12,5)
  if(nbm_period_age.lt.12.5d0) nbm_period_age=nbm_period_age+15.d0
end function nbm_period_age

end module ft8_decode
