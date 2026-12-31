! NBMODES-IC8TEM (31/12, voci 861 e 911): FT4, passaggio a fase seguita per i segnali deboli, dal decoder intero e con rumore a
! seme fisso.
! - segnali a -18 dB: con la decodifica profonda ne legge almeno 7 su 10, a frequenza e ritardo giusti;
! - la decodifica normale (ndepth=2) non lo usa e ne legge meno;
! - solo rumore: nessuna riga; - un segnale forte esce una volta sola.
module prova_ft4
  implicit none
  integer :: nl=0
  character(len=37) :: righe(50)
  real :: freq(50),dt(50)
contains
  subroutine raccogli(this,sync,snr,dtx,f,decoded,nap,qual,evidence)
    use ft4_decode
    use decoder_engine_types, only: ft4_signal_evidence
    class(ft4_decoder), intent(inout) :: this
    real, intent(in) :: sync,dtx,f,qual
    integer, intent(in) :: snr,nap
    character(len=37), intent(in) :: decoded
    type(ft4_signal_evidence), intent(in) :: evidence
    if(.not.this%ap_ready .or. evidence%has_tones.ne.1 .or. snr.lt.-21 .or. nap.lt.0 .or. qual.gt.1. .or. sync.lt.0.) &
         error stop 'dati della riga'
    nl=nl+1
    righe(nl)=decoded; freq(nl)=f; dt(nl)=dtx
  end subroutine raccogli
end module prova_ft4

program test_nbm_ft4_phase
  use prova_ft4
  use ft4_decode
  use ft4_codec, only: genft4_for_state
  use packjt77, only: pack77_state
  implicit none
  integer, parameter :: NMAX=21*3456,NW=105*576
  type(pack77_state) :: stato
  type(ft4_decoder) :: dec
  character(len=37) :: msgs(4),sent
  real :: dd(NMAX),wave(NW),f
  complex :: xjunk(NW)
  integer*2 :: iw(NMAX)
  integer*1 :: bits(77)
  integer, allocatable :: seed(:)
  integer :: tone(103),i,ok,fals,okn
  call random_seed(size=i); allocate(seed(i)); seed=861; call random_seed(put=seed)
  msgs=[character(len=37) :: 'CQ IC8TEM JN70','K1ABC W9XYZ EN37','DL1ABC IK0NHT -15','F5NZ LA8ENA RR73']
  ok=0; okn=0; fals=0
  do i=1,10
     f=500.+230.7*i
     call segnale(-18.)
     call leggi(3); call conta(ok)
     call leggi(2); call conta(okn)
  enddo
  print *,'letti a -18 dB:',ok,'su 10; decodifica normale',okn,'; falsi',fals
  if(ok.lt.7 .or. ok.le.okn .or. fals.ne.0) error stop 'segnali deboli'
  do i=1,10
     call rumore()
     iw=nint(dd)
     call leggi(3)
     if(nl.ne.0) error stop 'riga inventata dal rumore'
  enddo
  call segnale(-5.)
  call leggi(3)
  if(nl.ne.1) error stop 'segnale forte: una riga sola'
  print *,'tutto giusto'
contains
  subroutine segnale(snr)
    real, intent(in) :: snr
    integer :: n0
    call rumore()
    call genft4_for_state(stato,msgs(mod(i,4)+1),0,sent,bits,tone)
    call gen_ft4wave(tone,103,576,12000.0,f,xjunk,wave,0,NW)
    n0=6000-576
    dd(n0+1:n0+NW)=dd(n0+1:n0+NW)+100.*sqrt(2.*2500./6000.*10.**(0.1*snr))*wave
    iw=nint(dd)
  end subroutine segnale
  subroutine leggi(ndepth)
    integer, intent(in) :: ndepth
    nl=0
    call dec%decode(raccogli,iw,0,1500,200,4000,ndepth,.false.,0,'IC8TEM      ','            ',stato)
  end subroutine leggi
  subroutine conta(n)
    integer, intent(inout) :: n
    integer :: j
    do j=1,nl
       if(righe(j).eq.sent .and. abs(freq(j)-f).lt.3. .and. abs(dt(j)).lt.0.05) then
          n=n+1
       else
          fals=fals+1
       endif
    enddo
  end subroutine conta
  subroutine rumore()
    integer :: k
    real :: u,v
    do k=1,NMAX,2
       call random_number(u); call random_number(v)
       u=100.*sqrt(-2.*log(1.-u))
       dd(k)=u*cos(6.2831853*v); dd(k+1)=u*sin(6.2831853*v)
    enddo
  end subroutine rumore
end program test_nbm_ft4_phase
