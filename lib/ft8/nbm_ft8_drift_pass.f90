! NBMODES-IC8TEM (31/12, voce 763, IC8TEM: «QO-100, prima si stima e si toglie la deriva di frequenza, poi si segue la fase»):
! segnali FT8 che scivolano in frequenza, su tutta la banda. In coda alla fase tardiva, sull'audio già ripulito dai segnali
! letti; rende solo righe nuove. Il recupero di prima (decode_drift) guarda solo vicino alla frequenza RX.
!  1. uno spettro ogni quarto di simbolo, come sync8; i tre blocchi di sincronismo si sommano lungo rette inclinate, una per
!     deriva, da -2 a +2 Hz/s: dentro l'intervallo del recupero di prima (5 di serie, da 2 a 6), mai oltre;
!  2. sui candidati migliori la deriva si toglie dal segnale a 200 Hz, poi si affinano inizio, frequenza e deriva;
!  3. dai toni al messaggio come nella voce 888 (fp_solve), con un margine più alto perché le prove sono di più.
module nbm_ft8_drift_pass
  use nbm_ft8_phase_pass, only: fp_line,fp_solve
  use packjt77, only: pack77_state
  implicit none
  private
  integer, parameter, public :: DP_MAXNEW=30
  ! regole, cambiate solo dal banco
  real, public :: dp_syncmin=1.4,dp_minmargin=9.
  integer, public :: dp_maxcand=40
  integer, public :: dp_ncand=0
  integer, parameter :: NMAX=180000,NSPS=1920,NFFT1=3840,NH1=1920,NSTEP=480,NHSYM=372,JZ=20
  integer, parameter :: NRATE=8                     ! passi di deriva per verso
  real, parameter :: RSTEP=0.25                     ! Hz/s
  integer, parameter :: NLONG=192000,NCD=3200
  integer, parameter :: icos7(0:6)=(/3,1,4,0,6,5,2/)
  public :: dp_pass
contains

  subroutine dp_pass(dd,nfa,nfb,known,nknown,codec,lines,rates,nlines,deadline)
    use, intrinsic :: iso_fortran_env, only: int64
    real, intent(in) :: dd(NMAX)
    integer, intent(in) :: nfa,nfb,nknown
    character(len=37), intent(in) :: known(*)
    type(pack77_state), pointer, intent(in) :: codec
    type(fp_line), intent(out) :: lines(DP_MAXNEW)
    real, intent(out) :: rates(DP_MAXNEW)            ! deriva di ogni riga, Hz/s
    integer, intent(out) :: nlines
    real, intent(in) :: deadline                     ! secondi al massimo; 0 = nessun limite
    real :: cand(4,200),sbase(NH1),f1,t1,rate,xbase,skipf(DP_MAXNEW)
    complex, allocatable :: cx(:)
    complex :: cs(0:7,79)
    type(fp_line) :: r
    logical :: ok,disturbi
    integer :: ic,ncand,i,ia,ib
    integer(int64) :: k0,k1,krate
    call system_clock(k0,krate)
    nlines=0; rates=0.; dp_ncand=0
    call dp_search(dd,nfa,nfb,cand,ncand)
    dp_ncand=ncand
    if(ncand.le.0) return
    ia=nfa; ib=nfb                                   ! copie: get_spectrum_baseline le cambia
    call get_spectrum_baseline(dd,ia,ib,sbase)
    allocate(cx(0:NLONG/2))
    call long_spectrum(dd,cx)
    do ic=1,ncand
       if(nlines.ge.DP_MAXNEW) exit
       if(deadline.gt.0.) then
          call system_clock(k1)
          if(real(k1-k0)/real(krate).gt.deadline) exit
       endif
       f1=cand(1,ic); t1=cand(2,ic); rate=cand(3,ic)
       if(any(abs(skipf(1:nlines)-f1).lt.6.)) cycle      ! lo stesso segnale con un'altra deriva
       xbase=10.0**(0.1*(sbase(min(max(nint(f1/3.125),1),NH1))-40.0))   ! prima di affinare f1: fuori banda sbase vale 0
       call dp_symbols(cx,f1,t1,rate,cs)
       call fp_solve(cs,xbase,codec,.true.,r,ok,disturbi)
       if(.not.ok .or. r%limite .or. r%margin.lt.dp_minmargin) cycle
       do i=1,nknown
          if(known(i).eq.r%msg) ok=.false.
       enddo
       do i=1,nlines
          if(lines(i)%msg.eq.r%msg) ok=.false.
       enddo
       if(.not.ok) cycle
       r%sync=cand(4,ic); r%freq=f1; r%dt=t1
       r%evidence%waveform_start_seconds=t1
       nlines=nlines+1
       lines(nlines)=r
       rates(nlines)=rate
       skipf(nlines)=f1
    enddo
  end subroutine dp_pass

! candidati: frequenza del tono 0 a metà trasmissione, inizio (s dall'inizio dell'audio), deriva, forza; i più forti prima
  subroutine dp_search(dd,nfa,nfb,cand,ncand)
    real, intent(in) :: dd(NMAX)
    integer, intent(in) :: nfa,nfb
    real, intent(out) :: cand(4,200)
    integer, intent(out) :: ncand
    real, allocatable :: s(:,:),t8(:,:)
    real :: num(NH1),den(NH1),nb(NH1,3),db(NH1,3)
    real :: best(NH1),bt(NH1),br(NH1),sc,rate,base,c(4)
    integer :: ia,ib,i,j,m,n,ir,l,is,indx(NH1),iz
    complex :: cx(0:NH1)
    ncand=0
    ia=max(8,nint(nfa/3.125)); ib=min(NH1-24,nint(nfb/3.125))
    iz=ib-ia+1
    if(iz.lt.20) return
    allocate(s(NH1,NHSYM),t8(NH1,NHSYM))
    t8=0.
    do j=1,NHSYM
       cx=0.
       do i=1,NSPS/2
          cx(i-1)=cmplx(dd((j-1)*NSTEP+2*i-1),dd((j-1)*NSTEP+2*i))/300.
       enddo
       call four2a(cx,NFFT1,1,-1,0)
       s(:,j)=real(cx(1:NH1))**2+aimag(cx(1:NH1))**2
       do i=1,NH1-12
          t8(i,j)=s(i,j)+s(i+2,j)+s(i+4,j)+s(i+6,j)+s(i+8,j)+s(i+10,j)+s(i+12,j)
       enddo
    enddo
    best=0.; bt=0.; br=0.
    do ir=-NRATE,NRATE
       if(ir.eq.0) cycle                             ! senza deriva ci ha già pensato la voce 888
       rate=ir*RSTEP
       do l=-JZ,JZ
          nb=0.; db=0.
          do m=0,2
             do n=0,6
                j=13+l+4*(36*m+n)                    ! colonna 13 = 0,48 s
                if(j.lt.1 .or. j.gt.NHSYM) cycle
                is=nint(rate*(36*m+n-39)*0.16/3.125)
                do i=ia,ib
                   nb(i,m+1)=nb(i,m+1)+s(i+is+2*icos7(n),j)
                   db(i,m+1)=db(i,m+1)+t8(i+is,j)
                enddo
             enddo
          enddo
          num=nb(:,1)+nb(:,2)+nb(:,3); den=db(:,1)+db(:,2)+db(:,3)
          do i=ia,ib
             sc=6.*num(i)/max(den(i)-num(i),1.e-20)
             if(sc.gt.best(i)) then
                best(i)=sc; bt(i)=0.48+l*0.04; br(i)=rate
             endif
          enddo
       enddo
    enddo
    call indexx(best(ia:ib),iz,indx)
    base=best(ia-1+indx(max(1,nint(0.4*iz))))
    if(base.le.0.) return
    do i=iz,1,-1
       n=ia-1+indx(i)
       c=[n*3.125,bt(n),br(n),best(n)/base]
       if(c(4).lt.dp_syncmin .or. ncand.ge.min(dp_maxcand,200)) exit
       if(any(abs(cand(1,1:ncand)-c(1)).lt.4. .and. abs(cand(2,1:ncand)-c(2)).lt.0.1)) cycle
       ncand=ncand+1
       cand(:,ncand)=c
    enddo
  end subroutine dp_search

  subroutine long_spectrum(dd,cx)
    real, intent(in) :: dd(NMAX)
    complex, intent(out) :: cx(0:NLONG/2)
    integer :: i
    cx=0.
    do i=1,NMAX/2
       cx(i-1)=cmplx(dd(2*i-1),dd(2*i))
    enddo
    call four2a(cx,NLONG,1,-1,0)
  end subroutine long_spectrum

! toglie la deriva a 200 campioni al secondo, affina inizio, frequenza e deriva, e rende i toni di ogni simbolo.
! Come ft8_downsample, ma con 2,5 toni in più per lato: a 2 Hz/s il segnale si sposta di 12,6 Hz dall'inizio alla fine
  subroutine dp_symbols(cx,f1,t1,rate,cs)
    complex, intent(in) :: cx(0:NLONG/2)
    real, intent(inout) :: f1,t1,rate
    complex, intent(out) :: cs(0:7,79)
    real, parameter :: BAUD=6.25,DF=0.0625
    complex :: c0(0:NCD-1),c1(0:NCD-1),csymb(32),ctwk(32)
    real :: twopi,smax,sync,phi,r0,tc,rbest,fbest,w
    integer :: i,k,i0,ib,it,ibest,j,ir,ifr,i1
    twopi=8.0*atan(1.0)
    i0=nint(f1/DF)
    ib=max(1,i0-nint(4.0*BAUD/DF)); it=min(NLONG/2,i0+nint(11.0*BAUD/DF))
    c0=0.
    do i=ib,it
       w=min(i-ib,it-i)/100.
       if(w.lt.1.) c0(modulo(i-i0,NCD))=cx(i)*0.5*(1.-cos(0.5*twopi*w))
       if(w.ge.1.) c0(modulo(i-i0,NCD))=cx(i)
    enddo
    call four2a(c0,NCD,1,1,1)
    c0=c0/sqrt(real(NLONG)*NCD)
    f1=i0*DF
    tc=t1+79*0.08
    r0=rate
    ctwk=(1.,0.)
    call chirp(r0,c1)
    ibest=nint(t1*200.); i1=ibest; smax=-1.
    do i=i1-10,i1+10
       call sync8d(c1,i,ctwk,0,sync)
       if(sync.gt.smax) then
          smax=sync; ibest=i
       endif
    enddo
    smax=-1.; rbest=r0; fbest=0.
    do ir=-3,3
       if(abs(r0+0.0625*ir).gt.NRATE*RSTEP) cycle       ! mai oltre l'intervallo di serie
       call chirp(r0+0.0625*ir,c1)
       do ifr=-5,5
          do i=1,32
             phi=twopi*0.5*ifr*(i-1)*0.005
             ctwk(i)=cmplx(cos(phi),sin(phi))
          enddo
          call sync8d(c1,ibest,ctwk,1,sync)
          if(sync.gt.smax) then
             smax=sync; rbest=r0+0.0625*ir; fbest=0.5*ifr
          endif
       enddo
    enddo
    rate=rbest
    call chirp(rate,c1)
    do i=0,NCD-1
       phi=-twopi*mod(fbest*i*0.005,1.0)
       c1(i)=c1(i)*cmplx(cos(phi),sin(phi))
    enddo
    f1=f1+fbest
    ctwk=(1.,0.); smax=-1.; j=ibest
    do i=j-4,j+4
       call sync8d(c1,i,ctwk,0,sync)
       if(sync.gt.smax) then
          smax=sync; ibest=i
       endif
    enddo
    t1=(ibest-1)*0.005                               ! come fp_try
    cs=(0.,0.)
    do k=1,79
       i=ibest+(k-1)*32
       csymb=(0.,0.)
       if(i.ge.0 .and. i+31.le.2811) csymb=c1(i:i+31)
       call four2a(csymb,32,1,-1,1)
       cs(0:7,k)=csymb(1:8)/1e3
    enddo
  contains
    subroutine chirp(d,c)
      real, intent(in) :: d
      complex, intent(out) :: c(0:NCD-1)
      real :: t,ph
      integer :: q
      do q=0,NCD-1
         t=q*0.005-tc
         ph=-0.5*twopi*mod(d*t*t,2.0)
         c(q)=c0(q)*cmplx(cos(ph),sin(ph))
      enddo
    end subroutine chirp
  end subroutine dp_symbols
end module nbm_ft8_drift_pass
