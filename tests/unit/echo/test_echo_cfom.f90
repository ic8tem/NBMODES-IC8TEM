program test_echo_cfom

! NBMODES-IC8TEM voce 27 (F4): collaudo automatico del modo Echo senza radio.
! Un'eco simulata (tono sulla frequenza in cui la radio la riceverebbe, con
! rumore gaussiano e allargamento Doppler) passa per avecho come in
! MainWindow (widgets/mainwindow.cpp, blocco Echo): nDop = Doppler audio
! rimasto (m_fAudioShift), 0 con CFOM.
! Casi:
!   1. CFOM a 10368 MHz: RX = sked + dop00/2, TX = sked - dop00/2, nDop = 0
!      -> eco a 1500 Hz, dfreq ~ 0.
!   2. Own Echo a 10368 MHz: RX = sked + dop00, TX = sked, nDop = 0 -> 1500 Hz.
!   3. Nessuna correzione a 144 MHz: eco a 1500 + dop00, nDop = dop00 -> dfreq ~ 0.
!   4. CFOM con radio a passi di 100 e 10 Hz: le correzioni RX e TX arrotondate
!      al passo (come MainWindow::astroUpdate dopo la voce 27, al piu' vicino
!      anche sui negativi) lasciano un resto di qualche decina di Hz.
!      MainWindow ora lo passa in nDop (Astro::echoAudioOffset): l'eco si trova.
!      Prima passava nDop = 0 e con 100/10 Hz l'eco usciva dalla finestra
!      (stampato per confronto, non controllato).
!   5. Media di 5 periodi a SNR basso: l'eco si trova solo mediando.

  implicit none

  integer, parameter :: ntx=6*4096
  integer*2 id2(ntx+4096)
  integer*4 itone(6)
  integer nclearave,nsum
  real blue(4096),red(4096),fspread_self,fspread_dx
  common/echocom/nclearave,nsum,blue,red
  common/echocom2/fspread_self,fspread_dx

  integer, parameter :: dop00_10g=-9945, dop00_2m=-138
  integer :: nseed, i, rx, tx, k, nqual_one, nqual_avg
  integer, allocatable :: seed(:)
  real :: dfreq, snrdb

  call random_seed(size=nseed)
  allocate(seed(nseed))
  seed=[(2718+31*i, i=1,nseed)]
  call random_seed(put=seed)
  itone=0

  ! 1. CFOM
  rx=dop00_10g/2
  tx=-dop00_10g/2
  call one_echo(1500.0+real(tx+dop00_10g-rx),0,-15.0,4.0,1,1,dfreq,snrdb,k)
  call check(abs(dfreq).le.3.0,'CFOM: eco non a 1500 Hz')
  call check(k.ge.3,'CFOM: qualita'' troppo bassa')
  print '(a,f7.2,a,f6.1,a,i0)', 'CFOM 10 GHz: dfreq=',dfreq,' snr=',snrdb,' nqual=',k

  ! 2. Own Echo
  rx=dop00_10g
  tx=0
  call one_echo(1500.0+real(tx+dop00_10g-rx),dop00_10g-rx,-15.0,4.0,1,1,dfreq,snrdb,k)
  call check(abs(dfreq).le.3.0,'Own Echo: eco non a 1500 Hz')
  call check(k.ge.3,'Own Echo: qualita'' troppo bassa')
  print '(a,f7.2,a,f6.1,a,i0)', 'Own Echo 10 GHz: dfreq=',dfreq,' snr=',snrdb,' nqual=',k

  ! 3. Nessuna correzione, 2 m
  call one_echo(1500.0+real(dop00_2m),dop00_2m,-15.0,1.0,1,1,dfreq,snrdb,k)
  call check(abs(dfreq).le.3.0,'senza correzione: Doppler audio non tolto')
  call check(k.ge.3,'senza correzione: qualita'' troppo bassa')
  print '(a,f7.2,a,f6.1,a,i0)', 'Nessuna correzione 144 MHz: dfreq=',dfreq,' snr=',snrdb,' nqual=',k

  ! 4. CFOM con radio a passi di 100 e di 10 Hz: arrotondamento al piu'
  !    vicino come Astro::roundToStep (voce 27). Resto = TX + dop00 - RX.
  do k=1,2
     if(k.eq.1) then
        rx=nint(real(dop00_10g/2)/100.0)*100
        tx=nint(real(-dop00_10g/2)/100.0)*100
     else
        rx=nint(real(dop00_10g/2)/10.0)*10
        tx=nint(real(-dop00_10g/2)/10.0)*10
     endif
     ! prima della voce 27: nDop = 0 con CFOM (solo stampa, per confronto)
     call one_echo(1500.0+real(tx+dop00_10g-rx),0,-15.0,4.0,1,1,dfreq,snrdb,nqual_one)
     print '(a,i0,a,i0,a,f7.2,a,i0)', 'CFOM passi ',100/(10**(k-1)),' Hz, resto ', &
          tx+dop00_10g-rx,' Hz, nDop=0: dfreq=',dfreq,' nqual=',nqual_one
     ! ora: MainWindow passa il resto in nDop e l'eco torna nella finestra
     call one_echo(1500.0+real(tx+dop00_10g-rx),tx+dop00_10g-rx,-15.0,4.0,1,1,dfreq,snrdb,nqual_avg)
     print '(a,i0,a,f7.2,a,i0)', 'CFOM passi ',100/(10**(k-1)),' Hz, nDop=resto: dfreq=',dfreq, &
          ' nqual=',nqual_avg
     call check(abs(dfreq).le.3.0 .and. nqual_avg.ge.3,'CFOM: eco non trovata col resto in nDop')
  enddo

  ! 5. Media: a -23 dB un periodo solo non basta (nqual 0), cinque si'
  call one_echo(1500.0,0,-23.0,4.0,1,1,dfreq,snrdb,nqual_one)
  call one_echo(1500.0,0,-23.0,4.0,5,5,dfreq,snrdb,nqual_avg)
  print '(a,i0,a,i0,a,f7.2)', 'Media a -23 dB: nqual 1 periodo=',nqual_one, &
       ' 5 periodi=',nqual_avg,' dfreq=',dfreq
  call check(nqual_avg.gt.nqual_one,'la media non migliora la qualita''')
  call check(abs(dfreq).le.3.0,'media: eco non a 1500 Hz')

  print '(a)', 'Echo CFOM collaudo passed'

contains

  subroutine check(ok,what)
    logical, intent(in) :: ok
    character(len=*), intent(in) :: what
    if(.not.ok) then
       print '(a)', 'FAIL: '//what
       error stop 1
    endif
  end subroutine check

  real function gauss()
    real :: u1,u2
    call random_number(u1)
    call random_number(u2)
    if(u1.lt.1.e-30) u1=1.e-30
    gauss=sqrt(-2.0*log(u1))*cos(6.2831853*u2)
  end function gauss

! Un'eco a faudio Hz (tono allargato di spread Hz da 8 righe a fase casuale),
! SNR in 2500 Hz; nperiods periodi mediati con navg.
  subroutine one_echo(faudio,ndop,snr2500,spread,nperiods,navg,dfreq,snrdb,nqual)
    real, intent(in) :: faudio,snr2500,spread
    integer, intent(in) :: ndop,nperiods,navg
    real, intent(out) :: dfreq,snrdb
    integer, intent(out) :: nqual
    integer :: ip,i,j,nfrit,nauto,ndf,ndop_total,ndop_audio,navg_in
    real :: f1,width,xlevel,db_err,amp,sigma,t,fk(8),phk(8),u
    real*8 :: x
    logical*1 :: disk_data,echo_call
    character(len=6) :: txcall,rxcall

    sigma=300.0
    amp=sqrt(2.0*sigma**2*2500.0/6000.0*10.0**(0.1*snr2500))
    nclearave=1
    nsum=0
    fspread_self=spread
    fspread_dx=spread
    do ip=1,nperiods
       do j=1,8
          call random_number(u)
          fk(j)=faudio+spread*(u-0.5)
          call random_number(u)
          phk(j)=6.2831853*u
       enddo
       id2=0
       do i=16,ntx
          t=real(i-16)/12000.0
          x=0.d0
          do j=1,8
             x=x+cos(6.283185307d0*fk(j)*t+phk(j))
          enddo
          x=amp*x/sqrt(8.0)+sigma*gauss()
          id2(i)=int(max(-32767.d0,min(32767.d0,x)),2)
       enddo
       ndop_total=ndop
       ndop_audio=ndop
       nfrit=0
       f1=1500.0
       width=spread
       ndf=0                  ! niente Echo Call: decode_echo non sposta i toni
       call save_echo_params(ndop_total,ndop_audio,nfrit,f1,width,ndf,itone,id2,1)
       nauto=1                ! eco propria: allargamento = fspread_self
       navg_in=navg
       nqual=0
       disk_data=.false.
       echo_call=.false.
       txcall='      '
       call avecho(id2,ndop_audio,nfrit,nauto,navg_in,nqual,f1,xlevel,snrdb,db_err, &
            dfreq,width,disk_data,echo_call,txcall,rxcall)
       nclearave=0
    enddo
  end subroutine one_echo

end program test_echo_cfom
