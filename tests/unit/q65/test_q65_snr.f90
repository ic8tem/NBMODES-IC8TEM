module q65_snr_callback

  use q65_decode, only: q65_decoder
  implicit none

  integer :: ndecodes,dec_nsnr
  logical :: dec_bessel
  character(len=37) :: dec_message

contains

  subroutine capture(this,nutc,snr1,nsnr,dt,freq,decoded,idec,nused,ntrperiod,iflagdec)
    class(q65_decoder), intent(inout) :: this
    integer, intent(in) :: nutc,nsnr,idec,nused,ntrperiod,iflagdec
    real, intent(in) :: snr1,dt,freq
    character(len=37), intent(in) :: decoded
    ndecodes=ndecodes+1
    dec_nsnr=nsnr
    dec_message=decoded
    dec_bessel=this%state%bessel
  end subroutine capture

end module q65_snr_callback

program test_q65_snr

! IC8TEM-Claude (22/12, voce 558, DK5EW: «NBMODES seems SNR not adjusted, dB report much different»).
! Un periodo Q65-60A «EME a 144 MHz» (CQ, DT 2,5 s) con l'audio di una radio in USB: rumore e segnale passati in
! un filtro 300-2700 Hz. Il rapporto deve essere quello vero (+-2 dB) con F Tol 50 e 1000, senza e con il
! nominativo DX. Prima senza DX e con F Tol 1000 un segnale a -20 dB usciva a +2 dB.

  use iso_fortran_env, only: int16
  use q65_snr_callback
  use q65, only: q65_bessel_mode
  use q65_decode, only: q65_decoder,q65_options
  use prog_args, only: data_dir,temp_dir
  implicit none

  integer, parameter :: NSAMP=300*12000, NTR=60, NSPS=7200, NTAP=255
  integer(int16), allocatable :: iwave(:)
  type(q65_decoder) :: decoder
  character(len=37) :: msg,msgsent
  character(len=12) :: mycall,hiscall
  character(len=6) :: hisgrid
  integer :: itone(85),i3,n3,nseed,i,nqf(20),navg0,nfail
  integer, allocatable :: seed(:)
  logical :: lclearave,single_decode,lagain,lnewdat,lapcqonly

  data_dir='.'
  temp_dir='.'
  nqf=0
  navg0=0
  nfail=0
  lclearave=.true.
  single_decode=.false.
  lagain=.false.
  lnewdat=.false.
  lapcqonly=.false.

  call random_seed(size=nseed)
  allocate(seed(nseed))
  seed=[(27182+31*i, i=1,nseed)]
  call random_seed(put=seed)

  msg='CQ HG80BAY'
  call genq65(msg,0,msgsent,itone,i3,n3,0)
  if(trim(msgsent).ne.trim(msg)) error stop 'genq65 ha cambiato il messaggio'
  allocate(iwave(NSAMP))

  call make_period(-20.0)
  call check('senza DX, F Tol 50',50,'            ',-20)
  call check('senza DX, F Tol 1000',1000,'            ',-20)
  call check('DX HG80BAY, F Tol 1000',1000,'HG80BAY     ',-20)
  call make_period(-12.0)
  call check('senza DX, F Tol 1000',1000,'            ',-12)

! Voce 716: con la metrica di Bessel il rapporto resta giusto e la riga porta il segno «(B)»; quella della lista (q3) no
  q65_bessel_mode=1
  call make_period(-20.0)
  call check('Bessel senza DX, F Tol 50',50,'            ',-20,.true.)
  call check('Bessel senza DX, F Tol 1000',1000,'            ',-20,.true.)
  call check('Bessel, DX HG80BAY',50,'HG80BAY     ',-20)
! la scelta del menu passa per le opzioni del motore e vale per quella decodifica
  q65_bessel_mode=0
  call check_option('opzione accesa',.true.)
  call check_option('opzione spenta',.false.)

  call decoder%destroy()
  if(nfail.ne.0) error stop 'Q65: rapporto sbagliato'
  print '(a)', 'Q65 SNR collaudo passed'

contains

  real function gauss()
    real :: u1,u2
    call random_number(u1)
    call random_number(u2)
    if(u1.lt.1.e-30) u1=1.e-30
    gauss=sqrt(-2.0*log(u1))*cos(6.2831853*u2)
  end function gauss

  subroutine make_period(snr2500)
    real, intent(in) :: snr2500
    real, allocatable :: x(:)
    real :: h(NTAP),w,t,sigma,amp
    real*8 :: phi
    integer :: i,k,isym

    sigma=1000.0
    amp=sqrt(2.0*sigma**2*2500.0/6000.0*10.0**(0.1*snr2500))
    allocate(x(NTR*12000))
    phi=0.d0
    do i=1,NTR*12000
       x(i)=sigma*gauss()
       k=i-42000                       ! 1,0 s nominali + 2,5 s di eco lunare
       if(k.ge.1 .and. k.le.85*NSPS) then
          isym=(k-1)/NSPS+1
          phi=phi+6.283185307d0*(1555.d0+itone(isym)*12000.d0/NSPS)/12000.d0
          x(i)=x(i)+amp*cos(phi)
       endif
    enddo
    do i=1,NTAP                        ! FIR 300-2700 Hz, finestra di Blackman
       t=i-(NTAP+1)/2
       w=0.42-0.5*cos(6.2831853*(i-1)/(NTAP-1))+0.08*cos(12.5663706*(i-1)/(NTAP-1))
       if(t.eq.0.) then
          h(i)=w*2.0*(2700.0-300.0)/12000.0
       else
          h(i)=w*(sin(6.2831853*2700.0/12000.0*t)-sin(6.2831853*300.0/12000.0*t))/(3.14159265*t)
       endif
    enddo
    iwave=0_int16
    do i=NTAP,NTR*12000
       iwave(i-(NTAP-1)/2)=nint(max(-32767.0,min(32767.0,sum(h*x(i-NTAP+1:i))+gauss())),int16)
    enddo
  end subroutine make_period

  subroutine check_option(label,on)
    use iso_c_binding, only: c_int64_t
    character(len=*), intent(in) :: label
    logical, intent(in) :: on
    type(q65_options) :: options
    integer(c_int64_t), save :: id=0
    integer :: status
    options%utc=100
    options%receive_frequency=1555
    options%tolerance=50
    options%high_frequency=3000
    options%effort=3
    options%eme=.true.
    options%bessel=on
    ndecodes=0
    dec_bessel=.not.on
    id=id+1
    call decoder%decode_pcm(capture,iwave,NTR*12000,options,id,status)
    print '(a,a,a,i0,a,l1)', 'Q65-60A Bessel, ',label,': decodifiche ',ndecodes,' segno (B) ',dec_bessel
    if(status.ne.0 .or. ndecodes.lt.1 .or. (dec_bessel.neqv.on)) nfail=nfail+1
  end subroutine check_option

  subroutine check(label,ntol,dxcall,nexpect,bessel)
    logical, intent(in), optional :: bessel
    logical :: want
    character(len=*), intent(in) :: label
    integer, intent(in) :: ntol,nexpect
    character(len=12), intent(in) :: dxcall
    mycall='DK5EW'
    hiscall=dxcall
    hisgrid=' '
    ndecodes=0
    dec_message=' '
    dec_nsnr=-99
    dec_bessel=.false.
    want=.false.
    if(present(bessel)) want=bessel
    call decoder%decode(capture,iwave,1,100,NTR,0,1555,ntol,3,200,3000,lclearave, &
         single_decode,lagain,0,lnewdat,2.5,mycall,hiscall,hisgrid,0,0,.false.,   &
         lapcqonly,navg0,nqf)
    print '(a,a,a,i0,a,i0,a,i0,a,a)', 'Q65-60A ',label,': decodifiche ',ndecodes,' snr ',dec_nsnr, &
         ' (vero ',nexpect,') ',trim(dec_message)//merge(' (B)','    ',dec_bessel)
    if(dec_bessel.neqv.want) nfail=nfail+1
    if(ndecodes.lt.1 .or. trim(dec_message).ne.trim(msg)) nfail=nfail+1
    if(abs(dec_nsnr-nexpect).gt.2) nfail=nfail+1
  end subroutine check

end program test_q65_snr
