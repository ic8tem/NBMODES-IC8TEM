! IC8TEM-Claude (31/12, voce 890): due segnali forti sovrapposti (12 Hz), letti col tempo a 2 ms dal vero, coprono un terzo
! segnale. La sottrazione insieme deve lasciare molto meno resto di quella una alla volta, e non toccare il terzo segnale.
program test_nbm_ft8_clean
  use nbm_ft8_clean, only: clean_signals
  implicit none
  integer, parameter :: NMAX=180000,NW=151680
  integer :: itone(79,2),weak(79),i,k,n0
  integer, parameter :: ncos(7)=[3,1,4,0,6,5,2]
  real, allocatable :: a(:),b(:),w(:),only(:),x(:)
  complex, allocatable :: c(:)
  real :: f1(2),dt(2),r,e0,ea,eb,ew,fade
  character(len=60) :: s

  allocate(a(NMAX),b(NMAX),only(NMAX),w(NW),c(NW),x(NW))
  r=0.5
  do k=1,2
     call tones(itone(:,k))
  enddo
  call tones(weak)
  a=0.; only=0.
  do k=1,2
     call gen_ft8wave(itone(1,k),79,1920,2.0,12000.0,1000.2+12.*k,c,w,0,NW)
     n0=6000+900*k+24                              ! 24 campioni = 2 ms che la lettura non vede
     do i=1,NW
        fade=1.+0.4*sin(6.2832*i/12000./(4.+k))    ! evanescenza lenta
        a(n0+i)=a(n0+i)+3000.*fade*w(i)
     enddo
     f1(k)=1000.+12.*k
     dt(k)=(6000+900*k)/12000.
  enddo
  e0=sum(a**2)
  call gen_ft8wave(weak,79,1920,2.0,12000.0,1300.0,c,w,0,NW)
  only(7001:7000+NW)=60.*w                         ! 34 dB sotto, lontano: deve restare
  ew=sum(only**2)
  a=a+only
  b=a
  do k=1,2
     call subtractft8(b,itone(1,k),f1(k),dt(k),.false.)
  enddo
  call clean_signals(a,2,itone,f1,dt,3)
  ea=sum((a-only)**2); eb=sum((b-only)**2)
  write(s,'(2f9.1)') 10.*log10(eb/e0),10.*log10(ea/e0)
  print '(a)','resto dB (una alla volta, insieme):'//trim(s)
  if(ea.gt.0.1*eb) error stop 'la sottrazione insieme non toglie 10 dB in piu'''
  if(ea.gt.0.0025*e0) error stop 'resto troppo forte'
  if(any(a.ne.a)) error stop 'NaN'
  ! segnale che comincia prima dell'audio, e nessun segnale: niente fuori dai limiti
  dt(1)=-0.9; dt(2)=3.4
  call clean_signals(a,2,itone,f1,dt,3)
  b=a
  call clean_signals(a,0,itone,f1,dt,3)
  if(any(a.ne.b)) error stop 'senza segnali l''audio e'' cambiato'
  if(ew.le.0.) error stop 'prova sbagliata'
  print '(a)','ok'
contains
  subroutine tones(it)
    integer, intent(out) :: it(79)
    integer :: j
    do j=1,79
       r=mod(r*7.137+0.3719,1.0)
       it(j)=int(8.*r)
    enddo
    it(1:7)=ncos; it(37:43)=ncos; it(73:79)=ncos
  end subroutine tones
end program test_nbm_ft8_clean
