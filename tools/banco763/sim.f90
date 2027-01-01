! Voce 763: periodi FT8 simulati con deriva lineare di frequenza (QO-100). Compilare con fa-sim.sh.
!   sim <cartella> <nperiodi> <nsegnali per periodo> <snr dB> <deriva Hz/s | misto> <allargamento Hz> <seme>
! deriva: la frequenza e' quella nominale a meta' trasmissione; il segno si alterna fra i segnali; misto (o 99) = a caso 0.1 0.5 1 2.
! allargamento: 0 = fase stabile; >0 = Rayleigh come in watterson.f90; <0 = cammina solo la fase, riga larga |x| Hz (a -3 dB).
! snr <= -90 = solo rumore. Lo stesso seme da' gli stessi messaggi, frequenze, tempi e rumore: i gruppi si confrontano alla pari.
! Scrive nella cartella 270101_hhmmss.wav e verita.txt (file|messaggio|freq|dt|snr|deriva). La cartella deve esistere.
program sim763
  use wavhdr
  implicit none
  integer, parameter :: NMAX=180000,NW=79*1920,MAXC=120000
  real(8), parameter :: PI=3.14159265358979324d0
  character(len=*), parameter :: SH='C:/NBMODES-IC8TEM/share/wsjtx/'
  character(len=400) :: dir,arg
  character(len=200) :: line
  character(len=17) :: fname
  character(len=37) :: msg,sent
  character(len=6), allocatable :: known(:),calls(:)
  character(len=4), allocatable :: grids(:)
  character(len=6) :: c1,c2
  character(len=4) :: g2
  integer :: nper,nsig,iseed,nk,nc,ios,i,j,k,ip,is,i3,n3,itone(79),n0,nseed,kind_,isec,u
  integer(kind=1) :: bits(77)
  integer(kind=2), allocatable :: iw(:)
  real, allocatable :: wave(:),junk(:)
  complex, allocatable :: c(:),fad(:)
  integer, allocatable :: seed(:)
  real :: snr,drift,spread,amp,f0,dt,w,d,rates(4)=[0.1,0.5,1.,2.],r(8)
  real(8) :: t,ph
  logical :: mixed
  type(hdr) :: h

  if(command_argument_count().ne.7) then
     print '(a)','uso: sim <cartella> <nperiodi> <nsegnali> <snr dB> <deriva Hz/s|misto> <allargamento Hz> <seme>'
     error stop 2
  endif
  call get_command_argument(1,dir)
  call get_command_argument(2,arg); read(arg,*) nper
  call get_command_argument(3,arg); read(arg,*) nsig
  call get_command_argument(4,arg); read(arg,*) snr
  call get_command_argument(5,arg); mixed=arg.eq.'misto'
  drift=99.
  if(.not.mixed) read(arg,*) drift
  mixed=drift.eq.99.
  call get_command_argument(6,arg); read(arg,*) spread
  call get_command_argument(7,arg); read(arg,*) iseed
  if(snr.le.-90.) nsig=0
  if(nper.lt.1 .or. nper.gt.5760 .or. nsig.lt.0 .or. nsig.gt.20) error stop 'periodi 1-5760, segnali 0-20'
  call random_seed(size=nseed)
  allocate(seed(nseed)); seed=[(iseed*7919+i*104729,i=1,nseed)]
  call random_seed(put=seed)
  allocate(wave(NMAX),junk(NW),c(NW),fad(NW),iw(NMAX))
  if(nsig.gt.0) call load_calls()

  open(newunit=u,file=trim(dir)//'/verita.txt',status='replace',action='write')
  amp=sqrt(2.*2500./6000.)*10.**(0.05*snr)
  do ip=1,nper
     isec=15*(ip-1)
     write(fname,'(a7,3i2.2,a4)') '270101_',isec/3600,mod(isec/60,60),mod(isec,60),'.wav'
     wave=0.
     w=2450./max(nsig,1)                             ! f0 fra 300 e 2750: il segnale e' largo 50 Hz
     do is=1,nsig
        do                                           ! messaggio che si impacchetta senza cambiare
           call random_number(r)
           i=1+int(r(1)*nc); j=1+int(r(2)*nc)
           c1=calls(min(i,nc)); c2=calls(min(j,nc)); g2=grids(min(j,nc))
           if(c1.eq.c2) cycle
           kind_=int(3.*r(3))
           select case(kind_)
           case(0); msg='CQ '//trim(c2)//' '//g2
           case(1); msg=trim(c1)//' '//trim(c2)//' '//g2
           case default
              k=-24+int(34.*r(4))
              write(arg,'(sp,i3.2)') k
              if(r(5).lt.0.5) arg='R'//arg
              msg=trim(c1)//' '//trim(c2)//' '//arg(1:4)
           end select
           call genft8(msg,i3,n3,sent,bits,itone)
           if(sent.eq.msg .and. i3.eq.1) exit
        enddo
        f0=300.+w*(is-0.5)+(r(6)-0.5)*min(w-120.,60.)
        if(w.lt.120.) error stop 'troppi segnali'
        dt=-0.3+0.8*r(7)
        d=drift
        if(mixed) then
           d=rates(1+int(4.*r(8)))
           call random_number(r(8))
           if(r(8).lt.0.5) d=-d
        else if(mod(is+ip,2).eq.1) then
           d=-d
        endif
        if(d.eq.0.) d=0.                             ! niente -0.0
        call gen_ft8wave(itone,79,1920,2.0,12000.0,f0,c,junk,1,NW)
        do i=1,NW
           t=(i-1)/12000.d0-NW/24000.d0
           ph=PI*d*t*t
           c(i)=c(i)*cmplx(cos(ph),sin(ph))
        enddo
        if(spread.ne.0.) then
           call fading(fad,spread)
           c=c*fad
        endif
        n0=nint((0.5+dt)*12000.)
        wave(n0+1:n0+NW)=wave(n0+1:n0+NW)+amp*aimag(c)
        write(u,'(a,"|",a,"|",f0.1,"|",f0.2,"|",f0.1,"|",f0.2)') fname,trim(msg),f0,dt,snr,d
     enddo
     do i=1,NMAX
        wave(i)=100.*(wave(i)+gauss())
     enddo
     iw=nint(max(-32767.,min(32767.,wave)),2)
     h=default_header(12000,NMAX)
     open(10,file=trim(dir)//'/'//fname,status='replace',access='stream',form='unformatted')
     write(10) h,iw
     close(10)
  enddo
  close(u)
  print '(i0,a,i0,a)',nper,' periodi, ',nper*nsig,' segnali in '//trim(dir)

contains

  real function gauss()
    real, save :: g
    logical, save :: have=.false.
    real :: a(2)
    if(have) then
       gauss=g; have=.false.; return
    endif
    call random_number(a)
    a(1)=sqrt(-2.*log(1.-a(1))); a(2)=2.*real(PI)*a(2)
    gauss=a(1)*cos(a(2)); g=a(1)*sin(a(2)); have=.true.
  end function gauss

! x>0: rumore gaussiano complesso con spettro di ampiezza exp(-(f/x)**2), potenza media 1 sul segnale (watterson, un raggio).
! x<0: fase che cammina a caso, varianza 2*pi*|x| al secondo.
  subroutine fading(z,x)
    complex, intent(out) :: z(NW)
    real, intent(in) :: x
    integer, parameter :: ND=120                     ! un punto ogni 10 ms, poi in linea retta
    integer :: m,mm,np,q
    complex :: p(0:NW/ND)
    complex(8) :: a,s
    real(8) :: phi
    np=NW/ND
    if(x.lt.0.) then
       phi=0.d0
       do i=1,NW
          z(i)=cmplx(cos(phi),sin(phi))
          phi=phi+sqrt(2.d0*PI*abs(x)/12000.d0)*gauss()
       enddo
       return
    endif
    p=0.
    mm=int(7.07*x*15.)                               ! righe ogni 1/15 Hz, come una FFT da 15 s
    do m=-mm,mm
       a=cmplx(gauss(),gauss())*exp(-(m/(15.*x))**2)
       do q=0,np
          s=a*exp(cmplx(0.d0,2.d0*PI*m*q*ND/180000.d0,8))
          p(q)=p(q)+cmplx(s)
       enddo
    enddo
    do i=1,NW
       q=(i-1)/ND
       z(i)=p(q)+(p(q+1)-p(q))*(real(i-1-q*ND)/ND)
    enddo
    z=z/sqrt(sum(real(z)**2+aimag(z)**2)/NW)
  end subroutine fading

! nominativi sia in ALLCALL7 (sentiti in FT8) sia in CALL3 (col locatore)
  subroutine load_calls()
    integer :: lo,hi,m,l
    character(len=6) :: a
    allocate(known(MAXC),calls(MAXC),grids(MAXC))
    nk=0; nc=0
    open(11,file=SH//'ALLCALL7.TXT',status='old',action='read')
    do
       read(11,'(a)',iostat=ios) line
       if(ios.ne.0) exit
       l=index(line,',')-1
       if(line(1:2).eq.'//' .or. l.lt.4 .or. l.gt.6 .or. nk.ge.MAXC) cycle
       if(nk.gt.0) then
          if(llt(line(1:l),known(nk))) error stop 'ALLCALL7 non in ordine'
       endif
       nk=nk+1; known(nk)=line(1:l)
    enddo
    close(11)
    open(11,file=SH//'CALL3.TXT',status='old',action='read')
    do
       read(11,'(a)',iostat=ios) line
       if(ios.ne.0) exit
       l=index(line,',')-1
       if(line(1:2).eq.'//' .or. l.lt.4 .or. l.gt.6 .or. nc.ge.MAXC) cycle
       if(index(line(1:l),'/').gt.0) cycle
       if(verify(line(l+2:l+3),'ABCDEFGHIJKLMNOPQR').ne.0 .or. verify(line(l+4:l+5),'0123456789').ne.0) cycle
       a=line(1:l); lo=1; hi=nk
       do while(lo.lt.hi)
          m=(lo+hi)/2
          if(llt(known(m),a)) then
             lo=m+1
          else
             hi=m
          endif
       enddo
       if(known(lo).ne.a) cycle
       nc=nc+1; calls(nc)=a; grids(nc)=line(l+2:l+5)
    enddo
    close(11)
    if(nc.lt.1000) error stop 'pochi nominativi'
  end subroutine load_calls
end program sim763
