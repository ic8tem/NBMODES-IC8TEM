module q65_60d_callback

  use q65_decode, only: q65_decoder
  implicit none

  integer :: ndecodes
  real :: dec_freq, dec_dt
  integer :: dec_nsnr
  character(len=37) :: dec_message

contains

  subroutine capture(this,nutc,snr1,nsnr,dt,freq,decoded,idec,nused,ntrperiod,iflagdec)
    class(q65_decoder), intent(inout) :: this
    integer, intent(in) :: nutc,nsnr,idec,nused,ntrperiod,iflagdec
    real, intent(in) :: snr1,dt,freq
    character(len=37), intent(in) :: decoded
    ndecodes=ndecodes+1
    dec_freq=freq
    dec_dt=dt
    dec_nsnr=nsnr
    dec_message=decoded
  end subroutine capture

end module q65_60d_callback

program test_q65_60d_eme

! NBMODES-IC8TEM voce 27 (F4): collaudo automatico Q65-60D senza radio.
! Un periodo da 60 s come lo darebbe la scheda audio (reale, 12000 campioni/s),
! fatto con genq65 (lo stesso generatore della trasmissione), sottomodo D
! (spaziatura 8 x 1,667 Hz), con allargamento Doppler da eco lunare (somma di
! righe a fase casuale, come una Luna che "libra"), resto di Doppler non
! corretto e rumore gaussiano; poi il decoder Q65 vero (q65_decoder%decode,
! la strada di jt9/decoder_engine). Casi:
!   1. -20 dB in 2500 Hz, spread 10 Hz, +37 Hz di resto Doppler: decodifica.
!   2. stesso periodo, spread 40 Hz (10 GHz con Luna lontana dal perigeo): decodifica.
!   3. solo rumore: nessuna decodifica.

  use iso_fortran_env, only: int16
  use q65_60d_callback
  use q65_decode, only: q65_decoder
  use prog_args, only: data_dir,temp_dir
  implicit none

  integer, parameter :: NSAMP=300*12000, NTR=60, NSPS=7200, MODE65=8
  integer(int16), allocatable :: iwave(:)
  type(q65_decoder) :: decoder
  character(len=37) :: msg,msgsent
  character(len=12) :: mycall,hiscall
  character(len=6) :: hisgrid
  integer :: itone(85),i3,n3,nseed,i,nqf(20),navg0
  integer, allocatable :: seed(:)
  logical :: lclearave,single_decode,lagain,lnewdat,lapcqonly

  data_dir='.'
  temp_dir='.'
  mycall=' '
  hiscall=' '
  hisgrid=' '
  nqf=0
  navg0=0
  lclearave=.true.
  single_decode=.true.
  lagain=.false.
  lnewdat=.false.
  lapcqonly=.false.

  call random_seed(size=nseed)
  allocate(seed(nseed))
  seed=[(16180+17*i, i=1,nseed)]
  call random_seed(put=seed)

  msg='K1ABC W9XYZ FN42'
  call genq65(msg,0,msgsent,itone,i3,n3,0)
  if(trim(msgsent).ne.trim(msg)) error stop 'genq65 ha cambiato il messaggio'

  allocate(iwave(NSAMP))

  call make_period(-20.0,10.0,37.0,.true.)
  call run_decode('spread 10 Hz')
  if(ndecodes.ne.1) error stop 'Q65-60D a -20 dB, spread 10 Hz: niente decodifica'
  if(trim(dec_message).ne.trim(msg)) error stop 'Q65-60D: messaggio sbagliato'
  if(abs(dec_freq-1037.0).gt.10.0) error stop 'Q65-60D: frequenza sbagliata'

  call make_period(-20.0,40.0,37.0,.true.)
  call run_decode('spread 40 Hz')
  if(ndecodes.ne.1) error stop 'Q65-60D a -20 dB, spread 40 Hz: niente decodifica'
  if(trim(dec_message).ne.trim(msg)) error stop 'Q65-60D spread 40 Hz: messaggio sbagliato'

  call make_period(-20.0,10.0,37.0,.false.)
  call run_decode('solo rumore')
  if(ndecodes.ne.0) error stop 'Q65-60D: decodifica dal solo rumore'

  call decoder%destroy()
  print '(a)', 'Q65-60D EME collaudo passed'

contains

  real function gauss()
    real :: u1,u2
    call random_number(u1)
    call random_number(u2)
    if(u1.lt.1.e-30) u1=1.e-30
    gauss=sqrt(-2.0*log(u1))*cos(6.2831853*u2)
  end function gauss

  subroutine make_period(snr2500,spread,fdop,with_signal)
    real, intent(in) :: snr2500,spread,fdop
    logical, intent(in) :: with_signal
    integer, parameter :: NL=16
    real :: sigma,amp,u,fk(NL),phk(NL)
    real*8 :: phi,dphi,baud,f0,x,t
    integer :: i,j,k,isym

    sigma=100.0
    amp=sqrt(2.0*sigma**2*2500.0/6000.0*10.0**(0.1*snr2500))
    do j=1,NL
       call random_number(u)
       fk(j)=spread*(u-0.5)
       call random_number(u)
       phk(j)=6.2831853*u
    enddo
    baud=12000.d0/NSPS
    f0=1000.d0+fdop
    iwave=0_int16
    phi=0.d0
    do i=1,NTR*12000
       x=sigma*gauss()
       k=i-12000                       ! segnale da t = 1,0 s
       if(with_signal .and. k.ge.1 .and. k.le.85*NSPS) then
          isym=(k-1)/NSPS+1
          dphi=6.283185307d0*(f0+itone(isym)*baud*MODE65)/12000.d0
          phi=phi+dphi
          t=k/12000.d0
          do j=1,NL
             x=x+amp/sqrt(real(NL))*cos(phi+6.283185307d0*fk(j)*t+phk(j))
          enddo
       endif
       iwave(i)=int(max(-32767.d0,min(32767.d0,x)),int16)
    enddo
  end subroutine make_period

  subroutine run_decode(label)
    character(len=*), intent(in) :: label
    ndecodes=0
    dec_message=' '
    dec_freq=0.
    call decoder%decode(capture,iwave,1,100,NTR,3,1000,150,3,850,1150,lclearave, &
         single_decode,lagain,0,lnewdat,2.5,mycall,hiscall,hisgrid,0,0,.false.,  &
         lapcqonly,navg0,nqf)
    if(ndecodes.gt.0) then
       print '(a,a,a,f7.1,a,f5.2,a,i0,a,a)', 'Q65-60D ',label,': f=',dec_freq,' dt=',dec_dt, &
            ' snr=',dec_nsnr,' ',trim(dec_message)
    else
       print '(a,a,a)', 'Q65-60D ',label,': nessuna decodifica'
    endif
  end subroutine run_decode

end program test_q65_60d_eme
