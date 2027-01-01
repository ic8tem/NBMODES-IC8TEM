! IC8TEM-Claude (31/12, voce 895): il dB mostrato dal multithread segue il rapporto vero segnale/rumore in 2500 Hz, come in WSJT-X.
! Prima un segnale a +10 usciva a -3.
program test_nbm_ft8_snr
  use nbm_ft8_snr, only: nbm_snr_baseline,nbm_snr_wsjtx
  use four2a_patience, only: four2a_plans
  implicit none
  integer, parameter :: NMAX=180000,NW=151680
  integer :: itone(79),i,k,livello
  integer, parameter :: ncos(7)=[3,1,4,0,6,5,2]
  real, allocatable :: r0(:),d(:),w(:)
  complex, allocatable :: c1(:),cd0(:)
  real :: a,b,db,ampiezza
  complex :: xj
  logical :: newdat
  integer :: piani
  real :: bordo(5)=[60.,150.,1500.,2850.,4950.]
  type :: blocco
     real, allocatable :: v(:)
  end type blocco
  type(blocco) :: b0(40)

  allocate(r0(NMAX),d(NMAX),w(NW),c1(0:3199),cd0(-800:4000))
  call random_seed(size=k)
  call random_seed(put=[(7*i,i=1,k)])
  do k=1,NMAX,2
     call random_number(a); call random_number(b)
     a=100.*sqrt(-2.*log(1.-a)); r0(k)=a*cos(6.2831853*b); r0(k+1)=a*sin(6.2831853*b)
  enddo
  do k=1,79
     itone(k)=mod(k*k*3+k/5,8)
  enddo
  itone(1:7)=ncos; itone(37:43)=ncos; itone(73:79)=ncos
  call gen_ft8wave(itone,79,1920,2.0,12000.0,1500.0,xj,w,0,NW)
  do livello=-18,12,6
     ampiezza=100.*sqrt(2.*2500./6000.)*10.**(0.05*livello)
     d=r0
     d(6001:6000+NW)=d(6001:6000+NW)+ampiezza*w
     call nbm_snr_baseline(d,200,2800)
     newdat=.true.
     call ft8_downsample(d,newdat,1500.0,c1)
     cd0=0.; cd0(0:3199)=c1
     db=nbm_snr_wsjtx(cd0,100,itone,1500.0,-99.)
     print '(a,i4,a,f7.1)','vero',livello,'  mostrato',db
     if(abs(db-livello).gt.2.5) error stop 'dB lontani dal vero'
  enddo
  ! voce 895, seguito: anche fuori dalla banda (200-2800 Hz) il conto e' quello di WSJT-X, non il numero di prima
  do k=1,size(bordo)
     db=nbm_snr_wsjtx(cd0,100,itone,bordo(k),-99.)
     print '(a,f7.0,a,f7.1)','a',bordo(k),' Hz mostrato',db
     if(abs(db-12.).gt.6.) error stop 'dB sbagliati al bordo'
  enddo
  ! four2a tiene un piano per ogni indirizzo dell'audio: molte passate non ne devono aggiungere. I blocchi spostano la memoria
  piani=four2a_plans
  do i=1,200
     k=mod(i,40)+1
     if(allocated(b0(k)%v)) deallocate(b0(k)%v)
     allocate(b0(k)%v(3842))
     call nbm_snr_baseline(d,200,2800)
  enddo
  print '(a,2i6)','piani',piani,four2a_plans
  if(four2a_plans.ne.piani) error stop 'un piano FFTW in piu'' a ogni chiamata'
  ! audio muto: resta il numero di prima, col minimo
  d=0.
  call nbm_snr_baseline(d,200,2800)
  if(nbm_snr_wsjtx(cd0,100,itone,1500.0,-12.).ne.-12.) error stop 'audio muto'
  if(nbm_snr_wsjtx(cd0,100,itone,1500.0,-40.).ne.-25.) error stop 'minimo'
  print '(a)','ok'
end program test_nbm_ft8_snr
