! NBMODES-IC8TEM (31/12, voce 915, IC8TEM: «nominativi letti senza dubbi negli ultimi minuti sulla stessa banda: aiuto quando
! richiamano CQ»): in coda alla fase tardiva, sull'audio ripulito. Per ogni stazione dell'elenco che in questo periodo non si e'
! ancora letta si confronta il segnale, dove trasmetteva l'ultima volta, col suo stesso CQ: i 79 toni sono tutti noti, quindi
! basta un segnale piu' debole di quello che serve alla correzione d'errore. L'elenco lo prepara la finestra (NbmRecentCq.hpp).
! Differenza dalla a7: quella guarda solo il periodo di 30 s prima e pesa i bit; qui 5 minuti e tutto il segnale insieme, con la
! fase seguita (nbm_ft8_phase.f90), dopo aver tolto tutte le altre stazioni.
module nbm_ft8_recent_cq
  use nbm_ft8_phase
  use packjt77, only: pack77_state
  use decoder_engine_types, only: ft8_signal_evidence,engine_payload_hypothesis
  implicit none
  private
  integer, parameter, public :: RQ_MAX=60
  type, public :: rq_entry
     character(len=37) :: msg=' '
     real :: freq=0.,dt=0.              ! dt come nelle righe: 0 = inizio nominale a 0,5 s
  end type rq_entry
  type, public :: rq_line
     character(len=37) :: msg=' '
     real :: snr=0.,dt=0.,freq=0.,score=0.
     logical :: limite=.false.
     type(ft8_signal_evidence) :: evidence
  end type rq_line
! score: logaritmo di quanto il CQ noto spiega il segnale meglio di toni qualsiasi
! misure del 31/12 (docs/STUDIO-915-CQ-RECENTI.md): rumore, altre stazioni e nominativi scambiati fino a 14,9; una stazione con
! una lettera diversa e lo stesso locatore, proprio li' e debolissima, fino a 27,5. Fra rq_limit e rq_sure la riga ha «?»
  real, public :: rq_sure=30.,rq_limit=18.
  public :: rq_from_env,rq_load,rq_pass,rq_try,rq_near
contains

! elenco preparato dalla fase tardiva, nella sua cartella; senza NBM_FT8_RECENT non si fa niente
  subroutine rq_from_env(list,n)
    type(rq_entry), intent(out) :: list(RQ_MAX)
    integer, intent(out) :: n
    character(len=80) :: file
    integer :: st
    n=0
    call get_environment_variable('NBM_FT8_RECENT',file,status=st)
    if(st.eq.0 .and. file.ne.' ') call rq_load(file,list,n)
  end subroutine rq_from_env

! in quel punto c'e' gia' una riga trovata qui
  logical function rq_near(lines,n,freq,dt)
    integer, intent(in) :: n
    type(rq_line), intent(in) :: lines(n)
    real, intent(in) :: freq,dt
    rq_near=any(abs(lines(1:n)%freq-freq).lt.4. .and. abs(lines(1:n)%dt-dt).lt.0.2)
  end function rq_near

! una riga per stazione: «hz dt CQ ...»
  subroutine rq_load(file,list,n)
    character(len=*), intent(in) :: file
    type(rq_entry), intent(out) :: list(RQ_MAX)
    integer, intent(out) :: n
    character(len=80) :: line
    type(rq_entry) :: e
    integer :: lu,ios,i1,i2
    n=0
    open(newunit=lu,file=trim(file),status='old',action='read',iostat=ios)
    if(ios.ne.0) return
    do while(n.lt.RQ_MAX)
       read(lu,'(a)',iostat=ios) line
       if(ios.ne.0) exit
       i1=index(line,' ')
       i2=index(line,' CQ ')
       if(i1.lt.2 .or. i2.le.i1) cycle
       read(line(1:i2),*,iostat=ios) e%freq,e%dt
       if(ios.ne.0) cycle
       if(.not.(e%freq.ge.100. .and. e%freq.le.4900. .and. abs(e%dt).le.3.)) cycle
       e%msg=line(i2+1:)
       n=n+1
       list(n)=e
    enddo
    close(lu)
  end subroutine rq_load

  subroutine rq_pass(dd,list,n,known,nknown,sbase,codec,lines,nlines)
    real, intent(inout) :: dd(180000)
    integer, intent(in) :: n,nknown
    type(rq_entry), intent(in) :: list(n)
    character(len=37), intent(in) :: known(*)
    real, intent(in) :: sbase(1920)
    type(pack77_state), pointer, intent(in) :: codec
    type(rq_line), intent(out) :: lines(RQ_MAX)
    integer, intent(out) :: nlines
    type(rq_line) :: r
    logical :: newdat
    integer :: i,j
    nlines=0
    newdat=.true.
    do i=1,n
       if(heard(list(i)%msg)) cycle
       call rq_try(dd,newdat,list(i),sbase,codec,r)
       if(r%score.lt.rq_limit) cycle
       r%limite=r%score.lt.rq_sure
       do j=1,nlines                       ! due stazioni dell'elenco nello stesso punto: resta la migliore
          if(abs(lines(j)%freq-r%freq).lt.4. .and. abs(lines(j)%dt-r%dt).lt.0.2) exit
       enddo
       if(j.le.nlines) then
          if(r%score.gt.lines(j)%score) lines(j)=r
       else
          nlines=nlines+1
          lines(nlines)=r
       endif
    enddo
  contains
! la stazione si e' gia' letta in questo periodo, con questo CQ o con un altro messaggio: non sta chiamando CQ una seconda volta
    logical function heard(msg)
      character(len=37), intent(in) :: msg
      character(len=13) :: c
      integer :: k
      heard=.true.
      c=caller(msg)
      if(c.eq.' ') return
      do k=1,nknown
         if(known(k).eq.msg) return
         if(caller(known(k)).eq.c) return
      enddo
      heard=.false.
    end function heard
  end subroutine rq_pass

! chi trasmette: seconda parola, terza dopo «CQ DX» e simili
  function caller(msg) result(c)
    character(len=37), intent(in) :: msg
    character(len=13) :: c
    integer :: i1,i2,i3
    c=' '
    i1=index(msg,' ')
    if(i1.lt.2) return
    i2=i1+index(msg(i1+1:),' ')
    if(i2.le.i1+1) return
    if(msg(1:3).eq.'CQ ' .and. i2-i1-1.le.4 .and. verify(msg(i1+1:i2-1),'ABCDEFGHIJKLMNOPQRSTUVWXYZ').eq.0) then
       i3=i2+index(msg(i2+1:),' ')
       if(i3.gt.i2+1) c=msg(i2+1:i3-1)
    else
       c=msg(i1+1:i2-1)
    endif
    if(c(1:1).eq.'<') c=c(2:max(2,index(c,'>')-1))
  end function caller

  subroutine rq_try(dd,newdat,e,sbase,codec,r)
    use ft8_codec_context, only: genft8_for_state
    real, intent(inout) :: dd(180000)
    logical, intent(inout) :: newdat
    type(rq_entry), intent(in) :: e
    real, intent(in) :: sbase(1920)
    type(pack77_state), pointer, intent(in) :: codec
    type(rq_line), intent(out) :: r
    integer, parameter :: NP2=2812,NF=6,NT=24
    complex, save :: w(32,0:7,-NF:NF),rot(-NF:NF)
    logical, save :: first=.true.
    complex :: cd0(0:3199),c(79),cs(0:7,79),csymb(32)
    real :: best,x,f1,twopi,xsig,xbase,arg
    integer :: itone(79),i3,n3,i,k,m,idt,ibest,fbest,i0,ifr,istep,ilo,ihi
    integer*1 :: bits(77)
    character(len=37) :: sent
    type(fp_signal), save :: s
    logical :: disturbi
    r%score=-1.e9
    i3=-1; n3=-1
    call genft8_for_state(codec,e%msg,i3,n3,sent,bits,itone)
    if(sent.ne.e%msg) return
    twopi=8.0*atan(1.0)
    f1=e%freq
    call ft8_downsample(dd,newdat,f1,cd0)
    do ifr=-NF,NF
       if(.not.first) exit
       rot(ifr)=cexp(cmplx(0.,-twopi*0.5*ifr*0.16))
       do i=0,7
          do k=1,32
             w(k,i,ifr)=cexp(cmplx(0.,-twopi*(6.25*i+0.5*ifr)*(k-1)/200.))
          enddo
       enddo
    enddo
    first=.false.
! inizio e frequenza: tutti i 79 toni, a gruppi di 3 simboli in fase. Prima ogni 20 ms, poi ogni 5
    i0=nint((e%dt+0.5)*200.)
    best=-1.; ibest=i0; fbest=0
    do m=1,2
       istep=merge(4,1,m.eq.1)
       ilo=merge(i0-NT,ibest-3,m.eq.1); ihi=merge(i0+NT,ibest+3,m.eq.1)
       do idt=ilo,ihi,istep
          do ifr=-NF,NF
             if(m.eq.2 .and. abs(ifr-fbest).gt.1) cycle
             do k=1,79
                i=idt+(k-1)*32
                c(k)=0.
                if(i.ge.0 .and. i+31.le.NP2-1) c(k)=sum(cd0(i:i+31)*w(:,itone(k),ifr))
             enddo
             x=0.
             do k=1,77
                x=x+abs(c(k)+rot(ifr)*(c(k+1)+rot(ifr)*c(k+2)))**2
             enddo
             if(x.gt.best) then
                best=x; ibest=idt; r%freq=ifr
             endif
          enddo
       enddo
       fbest=nint(r%freq)
    enddo
    f1=e%freq+0.5*fbest
    call ft8_downsample(dd,.false.,f1,cd0)
    do k=1,79
       i=ibest+(k-1)*32
       csymb=(0.,0.)
       if(i.ge.0 .and. i+31.le.NP2-1) csymb=cd0(i:i+31)
       call four2a(csymb,32,1,-1,1)
       cs(0:7,k)=csymb(1:8)/1e3
    enddo
    call fp_prepare(cs,s,.true.,disturbi)
    r%score=fp_margin(s,itone)+77*log(2.0)
    r%msg=sent; r%freq=f1; r%dt=(ibest-1)/200.
    xsig=0.
    do i=1,79
       xsig=xsig+abs(cs(itone(i),i)*1e3)**2
    enddo
    xbase=10.0**(0.1*(sbase(min(max(nint(f1/3.125),1),1920))-40.0))
    r%snr=0.001
    arg=xsig/xbase/3.0e6-1.0
    if(arg.gt.0.1) r%snr=arg
    r%snr=max(10.0*log10(r%snr)-27.0,-25.0)
    r%evidence%payload77=bits
    r%evidence%tones=int(itone,kind(r%evidence%tones))
    r%evidence%payload_origin=engine_payload_hypothesis
    r%evidence%has_tones=1
    r%evidence%has_waveform_start=1
    r%evidence%waveform_start_seconds=r%dt
    r%evidence%method=7
  end subroutine rq_try
end module nbm_ft8_recent_cq
