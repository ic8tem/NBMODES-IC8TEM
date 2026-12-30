! NBMODES-IC8TEM (30/12, voci 888, 909, 911): passaggio a fase seguita su segnali fatti qui, con rumore a seme fisso.
! - segnali deboli a -21 dB: deve leggerne quasi tutti, a frequenza, ritardo e messaggio giusti;
! - solo rumore: nessuna riga; - un messaggio gia' noto non si ripete; - senza tempo non fa niente.
program test_nbm_ft8_phase
  use nbm_ft8_phase_pass
  use packjt77, only: pack77_state
  use ft8_codec_context, only: get_ft8_codec_state
  implicit none
  integer, parameter :: NMAX=180000,NW=79*1920
  type(pack77_state), pointer :: codec
  type(fp_line) :: lines(FP_MAXNEW)
  character(len=37) :: known(1),msgs(4),sent
  real, allocatable :: dd(:),wave(:)
  complex :: xjunk
  integer :: itone(79),i3,n3,i,j,nl,ok,fals
  integer*1 :: bits(77)
  integer, allocatable :: seed(:)
  real :: f,amp
  allocate(dd(NMAX),wave(NW))
  codec => get_ft8_codec_state()
  call random_seed(size=i); allocate(seed(i)); seed=888; call random_seed(put=seed)
  msgs=[character(len=37) :: 'CQ IC8TEM JN70','K1ABC W9XYZ EN37','DL1ABC IK0NHT -15','F5NZ LA8ENA RR73']
  known=' '
  ok=0; fals=0
  do i=1,8
     call noise()
     f=600.+271.3*i
     i3=-1; n3=-1
     call genft8(msgs(mod(i,4)+1),i3,n3,sent,bits,itone)
     call gen_ft8wave(itone,79,1920,2.0,12000.0,f,xjunk,wave,0,NW)
     amp=100.*sqrt(2.*2500./6000.*10.**(-2.1))
     dd(6001:6000+NW)=dd(6001:6000+NW)+amp*wave
     call fp_pass(dd,200,4000,1500,known,0,codec,lines,nl,0.)
     do j=1,nl
        if(lines(j)%msg.eq.sent .and. abs(lines(j)%freq-f).lt.2. .and. abs(lines(j)%dt-0.5).lt.0.05) then
           ok=ok+1
        else
           fals=fals+1
        endif
     enddo
  enddo
  print *,'letti',ok,'su 8, falsi',fals
  if(ok.lt.5 .or. fals.ne.0) error stop 'segnali deboli'
  do i=1,6
     call noise()
     call fp_pass(dd,200,4000,1500,known,0,codec,lines,nl,0.)
     if(nl.ne.0) error stop 'riga inventata dal rumore'
  enddo
  call noise()
  dd(6001:6000+NW)=dd(6001:6000+NW)+4.*amp*wave
  known(1)=sent
  call fp_pass(dd,200,4000,1500,known,1,codec,lines,nl,0.)
  if(nl.ne.0) error stop 'riga gia nota ripetuta'
  call fp_pass(dd,200,4000,1500,known,0,codec,lines,nl,1.e-6)
  if(nl.ne.0) error stop 'tempo finito non rispettato'
  print *,'tutto giusto'
contains
  subroutine noise()
    integer :: k
    real :: u,v
    do k=1,NMAX,2
       call random_number(u); call random_number(v)
       u=100.*sqrt(-2.*log(1.-u))
       dd(k)=u*cos(6.2831853*v); dd(k+1)=u*sin(6.2831853*v)
    enddo
  end subroutine noise
end program test_nbm_ft8_phase
