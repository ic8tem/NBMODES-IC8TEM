! NBMODES-IC8TEM (30/12, voci 888, 909, 911 e 763): il giro del passaggio a fase seguita (lib/ft8/nbm_ft8_phase.f90) sui
! candidati rimasti dopo la beta8. Lavora sull'audio già ripulito e rende solo righe nuove: quelle di prima non cambiano mai.
module nbm_ft8_phase_pass
  use nbm_ft8_phase
  use packjt77, only: pack77_state
  use decoder_engine_types, only: ft8_signal_evidence,engine_payload_decoded
  implicit none
  private
  integer, parameter, public :: FP_MAXNEW=60
  type, public :: fp_line
     character(len=37) :: msg=' '
     real :: snr=0.,dt=0.,freq=0.,sync=0.,margin=0.,snrs=0.
     integer :: nhard=0,round=0,iw=0,itone(79)=0,nsync=0
     logical :: limite=.false.              ! voce 910: al limite, si mostra con «?»
     type(ft8_signal_evidence) :: evidence
  end type fp_line
  ! regole, cambiate solo dal banco
  real, public :: fp_syncmin=1.3,fp_minmargin=5.,fp_back=0.7
  real, public :: fp_limmargin=0.           ! voce 910: da qui a fp_minmargin la riga e' al limite
  integer, parameter :: MAXLIM=20
  integer, public :: fp_minnsync=6,fp_rounds=3,fp_osd=2,fp_maxcand=1000,fp_keff=77,fp_ndeep=2
  integer, public :: fp_maxunsat=37         ! voce 912: controlli di parita' ancora sbagliati (su 83) oltre cui si lascia perdere
  integer, public :: fp_ncand=0,fp_ntry=0,fp_nstop=0
  public :: fp_pass
contains

  subroutine fp_pass(dd,nfa,nfb,nfqso,known,nknown,codec,lines,nlines,deadline)
    use, intrinsic :: iso_fortran_env, only: int64
    real, intent(inout) :: dd(180000)
    integer, intent(in) :: nfa,nfb,nfqso,nknown
    character(len=37), intent(in) :: known(*)
    type(pack77_state), pointer, intent(in) :: codec
    type(fp_line), intent(out) :: lines(FP_MAXNEW)
    integer, intent(out) :: nlines
    real, intent(in) :: deadline              ! secondi di lavoro al massimo; 0 = nessun limite
    integer, parameter :: NH1=1920
    real :: sbase(NH1),cand(3,1000),f1,xdt,xbase
    type(fp_line) :: r,lim(MAXLIM)
    logical :: newdat,ok,disturbi,rifare(1000)
    integer :: ic,ncand,i,maxc,it,nlim
    integer(int64) :: t0,t1,rate
    call system_clock(t0,rate)
    nlines=0; nlim=0
    maxc=1000
    call sync8(dd,180000,nfa,nfb,fp_syncmin,nfqso,maxc,cand,ncand,sbase)
    newdat=.true.
    fp_ncand=ncand; fp_ntry=0; fp_nstop=0
! voce 913: primo giro coi pezzi disturbati che contano meno; poi, se resta tempo, quelli disturbati non letti si riprovano
! coi pesi normali
    rifare=.false.
    do it=1,2
       do ic=1,min(ncand,fp_maxcand)
          if(nlines.ge.FP_MAXNEW) exit
          if(it.eq.2 .and. .not.rifare(ic)) cycle
          if(deadline.gt.0.) then
             call system_clock(t1)
             if(real(t1-t0)/real(rate).gt.deadline) exit
          endif
          f1=cand(1,ic); xdt=cand(2,ic)
          xbase=10.0**(0.1*(sbase(min(max(nint(f1/3.125),1),NH1))-40.0))
          call fp_try(dd,newdat,f1,xdt,xbase,codec,it.eq.1,r,ok,disturbi)
          rifare(ic)=disturbi .and. .not.ok
          r%sync=cand(3,ic)
          if(.not.ok) then
             if(r%limite) call tieni(r)
             cycle
          endif
          do i=1,nknown
             if(known(i).eq.r%msg) ok=.false.
          enddo
          do i=1,nlines
             if(lines(i)%msg.eq.r%msg) ok=.false.
          enddo
          if(.not.ok) cycle
          nlines=nlines+1
          lines(nlines)=r
          call subtractft8(dd,r%itone,r%freq,r%dt,.true.)
          newdat=.true.
       enddo
    enddo
! voce 910: le righe al limite in fondo, segnate, e solo se in quel punto non si e' letto altro. Non si tolgono dall'audio
    do ic=1,nlim
       if(nlines.ge.FP_MAXNEW) exit
       ok=.true.
       do i=1,nlines
          if(lines(i)%limite) cycle
          if(lines(i)%msg.eq.lim(ic)%msg .or. (abs(lines(i)%freq-lim(ic)%freq).lt.4. .and.           &
               abs(lines(i)%dt-lim(ic)%dt).lt.0.2)) ok=.false.
       enddo
       if(.not.ok) cycle
       nlines=nlines+1
       lines(nlines)=lim(ic)
    enddo
  contains
    subroutine tieni(x)
      type(fp_line), intent(in) :: x
      integer :: j
      do j=1,nknown
         if(known(j).eq.x%msg) return
      enddo
      do j=1,nlim
         if(lim(j)%msg.eq.x%msg .or. abs(lim(j)%freq-x%freq).lt.4.) then
            if(x%margin.gt.lim(j)%margin) lim(j)=x
            return
         endif
      enddo
      if(nlim.ge.MAXLIM) return
      nlim=nlim+1
      lim(nlim)=x
    end subroutine tieni
  end subroutine fp_pass

! un candidato: allineamento come nella beta8 (ft8b), poi i giri fra fase e correzione d'errore
  subroutine fp_try(dd,newdat,f1,xdt,xbase,codec,pesa,r,ok,disturbi)
    use packjt77, only: unpack77_for_state
    real, intent(in) :: dd(180000),xbase
    logical, intent(inout) :: newdat
    real, intent(inout) :: f1,xdt
    type(pack77_state), pointer, intent(in) :: codec
    type(fp_line), intent(out) :: r
    logical, intent(in) :: pesa
    logical, intent(out) :: ok,disturbi
    integer, parameter :: NP2=2812
    integer, parameter :: icos7(0:6)=(/3,1,4,0,6,5,2/)
    complex :: cd0(0:3199),ctwk(32),csymb(32),cs(0:7,79)
    real :: a(5),twopi,dt2,fs2,smax,sync,delf,delfbest,phi,p(0:7),llr(174),pr(174),q(174),dmin,xsig,xnoi,arg
    integer :: i0,ibest,idt,ifr,i,k,b,nsync,ip(1),ir,ntype,nhard,n3,i3,j0
    integer*1 :: apmask(174),cw(174),m91(91),m77(77)
    character(len=77) :: c77
    character(len=37) :: msg
    type(fp_signal), save :: s
    type(fp_line) :: rl
    logical :: good
    ok=.false.; disturbi=.false.
    twopi=8.0*atan(1.0); fs2=200.0; dt2=1.0/fs2
    ctwk=(1.,0.)
    call ft8_downsample(dd,newdat,f1,cd0)
    i0=nint((xdt+0.5)*fs2); smax=0.; ibest=i0
    do idt=i0-10,i0+10
       call sync8d(cd0,idt,ctwk,0,sync)
       if(sync.gt.smax) then
          smax=sync; ibest=idt
       endif
    enddo
    smax=0.; delfbest=0.
    do ifr=-5,5
       delf=ifr*0.5; phi=0.
       do i=1,32
          ctwk(i)=cmplx(cos(phi),sin(phi)); phi=mod(phi+twopi*delf*dt2,twopi)
       enddo
       call sync8d(cd0,ibest,ctwk,1,sync)
       if(sync.gt.smax) then
          smax=sync; delfbest=delf
       endif
    enddo
    f1=f1+delfbest
    call ft8_downsample(dd,.false.,f1,cd0)
    smax=0.; j0=ibest
    do idt=-4,4
       call sync8d(cd0,j0+idt,ctwk,0,sync)
       if(sync.gt.smax) then
          smax=sync; ibest=j0+idt
       endif
    enddo
    xdt=(ibest-1)*dt2
    do k=1,79
       i=ibest+(k-1)*32
       csymb=(0.,0.)
       if(i.ge.0 .and. i+31.le.NP2-1) csymb=cd0(i:i+31)
       call four2a(csymb,32,1,-1,1)
       cs(0:7,k)=csymb(1:8)/1e3
    enddo
    nsync=0
    do b=0,2
       do k=1,7
          p=abs(cs(:,36*b+k)); ip=maxloc(p)
          if(ip(1)-1.eq.icos7(k-1)) nsync=nsync+1
       enddo
    enddo
    if(nsync.lt.fp_minnsync) return
    fp_ntry=fp_ntry+1
    call fp_prepare(cs,s,pesa,disturbi)
    pr=0.; apmask=0; good=.false.
    do ir=1,fp_rounds
       call fp_bits(s,pr,llr,ir.le.2)
       call decode174_91(llr+pr,fp_keff,fp_osd,fp_ndeep,apmask,m91,cw,ntype,nhard,dmin)
       if(nhard.ge.0 .and. nhard.le.48 .and. any(cw.ne.0)) then
          m77=m91(1:77)
          write(c77,'(77i1)') m77
          read(c77(72:74),'(b3)') n3
          read(c77(75:77),'(b3)') i3
          if(.not.(i3.gt.5 .or. (i3.eq.0 .and. (n3.gt.6 .or. n3.eq.2)))) then
             call unpack77_for_state(codec,c77,1,msg,good)
             if(good .and. (index(msg,'/R').gt.0 .or. msg(1:4).eq.'TU; ') .and. i3.ge.1 .and. i3.le.3) good=.false.
          endif
          if(good) then
             call get_ft8_tones_from_77bits(m77,r%itone)
             r%margin=fp_margin(s,r%itone)
             good=r%margin.ge.fp_minmargin
             ! telemetria, testo libero e contest: rari, e il rumore li sceglie spesso
             if(.not.(i3.eq.1 .or. i3.eq.2 .or. i3.eq.4)) good=r%margin.ge.fp_minmargin+10.
             if(.not.good .and. i3.eq.1 .and. r%margin.ge.fp_limmargin) then     ! voce 910: la migliore al limite
                if(.not.rl%limite .or. r%margin.gt.rl%margin) then
                   rl=r; rl%limite=.true.; rl%msg=msg; rl%nhard=nhard; rl%round=ir
                   rl%evidence%payload77=m77
                endif
             endif
          endif
          if(good) exit
       endif
       if(ir.lt.fp_rounds) then
          call extrinsic(llr+pr,q)
! voce 912 (31/12, IC8TEM: «si ferma prima se è inutile»): troppi controlli ancora sbagliati, non si leggera' piu'
          if(unsat(llr+pr+q/fp_back).gt.fp_maxunsat) then
             fp_nstop=fp_nstop+1
             exit
          endif
          pr=q
       endif
    enddo
    if(good) then
       r%msg=msg; r%nhard=nhard; r%round=ir
       r%evidence%payload77=m77
    else if(rl%limite) then
       r=rl
    else
       return
    endif
    xsig=0.; xnoi=0.
    do i=1,79
       xsig=xsig+abs(cs(r%itone(i),i)*1e3)**2
       xnoi=xnoi+abs(cs(mod(r%itone(i)+4,7),i)*1e3)**2
    enddo
    r%snr=0.001
    arg=xsig/xbase/3.0e6-1.0
    if(arg.gt.0.1) r%snr=arg
    r%snr=max(10.0*log10(r%snr)-27.0,-25.0)
    r%dt=xdt; r%freq=f1; r%iw=s%best_w; r%nsync=nsync; r%snrs=s%snr
    r%evidence%tones=int(r%itone,kind(r%evidence%tones))
    r%evidence%payload_origin=engine_payload_decoded
    r%evidence%has_tones=1
    r%evidence%has_waveform_start=1
    r%evidence%waveform_start_seconds=xdt
    r%evidence%method=0
    ok=good
  end subroutine fp_try

! controlli di parita' non soddisfatti, 0..83
  integer function unsat(z)
    real, intent(in) :: z(174)
    integer, parameter :: N=174,M=83
    integer :: Mn(3,N),Nm(7,M),nrw(M),ncw,j
    include 'ldpc_174_91_c_parity.f90'
    unsat=0
    do j=1,M
       if(mod(count(z(Nm(1:nrw(j),j)).gt.0.),2).ne.0) unsat=unsat+1
    enddo
  end function unsat

! qualche giro della correzione: pr = quello che i controlli di parita' aggiungono al valore ricevuto
  subroutine extrinsic(llr,pr)
    real, intent(in) :: llr(174)
    real, intent(out) :: pr(174)
    integer, parameter :: N=174,M=83
    integer :: Mn(3,N),Nm(7,M),nrw(M),nslot(7,M),ncw,it
    real :: tov(3,N),zn(N)
    integer*1 :: ap(N)
    include 'ldpc_174_91_c_parity.f90'
    ap=0; tov=0.
    call nbm_bp174_slots(Mn,Nm,nrw,nslot)
    do it=1,6
       call nbm_bp174_bits(llr,ap,tov,zn)
       call nbm_bp174_checks(Nm,nrw,nslot,zn,tov)
    enddo
    call nbm_bp174_bits(llr,ap,tov,zn)
    pr=fp_back*(zn-llr)
  end subroutine extrinsic
end module nbm_ft8_phase_pass
