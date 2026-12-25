program test_echo_snr_strong

! NBMODES-IC8TEM voce 778 (25/12): l'SNR dell'Echo deve essere giusto anche con
! echi forti. Echi simulati passano per avecho come in MainWindow e il valore
! si confronta con la potenza messa davvero nel segnale. Prima della voce 778
! un'eco stretta leggeva circa -1 dB a 0 dB, -6 a +10 e -10 a +15.
!   1. echi da -6 a +15 dB, larghi 0, 15 e 100 Hz: errore entro 1 dB.
!   2. Echo Call (sei toni diversi): errore entro 1 dB.
!   3. radio con filtro stretto (100 Hz): non deve leggere troppo alto.
!      Se taglia proprio dove si misura il rumore, il guadagno ha un limite.
!   4. sotto -12 dB echo_snr_strong non tocca il valore di echo_snr.
!   5. larghezze estreme e rumore nullo: valori finiti, niente uscite dai limiti.

  use, intrinsic :: ieee_arithmetic
  implicit none

  integer, parameter :: ntx=6*4096, nper=5
  integer*2 id2(ntx+4096)
  integer nclearave,nsum
  real blue(4096),red(4096),fspread_self,fspread_dx
  common/echocom/nclearave,nsum,blue,red
  common/echocom2/fspread_self,fspread_dx

  integer, parameter :: nsnr=5
  real, parameter :: snrs(nsnr)=(/-6.0,0.0,6.0,10.0,15.0/)
  real, parameter :: widths(3)=(/0.0,15.0,100.0/)
  integer, allocatable :: seed(:)
  integer :: n,i,j
  real :: err,snrdb,sb(4096),sw(4096)

  call random_seed(size=n)
  allocate(seed(n))
  seed=[(778+31*i, i=1,n)]
  call random_seed(put=seed)

  do j=1,3
     do i=1,nsnr
        call one_echo(snrs(i),widths(j),0,0.0,err)
        print '(a,f6.1,a,f6.1,a,f6.2)','larghezza',widths(j),' SNR',snrs(i),' errore',err
        call check(abs(err).lt.1.0,'eco forte: SNR sbagliato')
     enddo
  enddo

  do i=1,nsnr
     call one_echo(snrs(i),4.0,20,0.0,err)
     print '(a,f6.1,a,f6.2)','Echo Call SNR',snrs(i),' errore',err
     call check(abs(err).lt.1.0,'Echo Call: SNR sbagliato')
  enddo

  do i=2,4
     call one_echo(snrs(i),15.0,0,100.0,err)
     print '(a,f6.1,a,f6.2)','filtro 100 Hz SNR',snrs(i),' errore',err
     call check(abs(err).lt.1.0,'filtro stretto: SNR sbagliato')
  enddo

! Spettro con un'eco: sopra -12 dB il valore cambia, sotto resta identico.
  sb=1.0
  sb(2040:2056)=200.0
  sb(2057:2100)=2.0          !Perdita accanto all'eco, che la finestra toglie
  sw=1.0
  snrdb=-12.0
  call echo_snr_strong(sb,sw,10.0,snrdb)
  call check(snrdb.eq.-12.0,'eco debole: il valore non deve cambiare')
  snrdb=-6.0
  call echo_snr_strong(sb,sw,10.0,snrdb)
  call check(abs(snrdb+6.0).gt.0.01,'eco forte: il valore deve cambiare')
  sw=0.0
  snrdb=-6.0
  call echo_snr_strong(sb,sw,10.0,snrdb)
  call check(snrdb.eq.-6.0,'rumore nullo: il valore non deve cambiare')

! Filtro che taglia a 60 righe (22 Hz) dall'eco: senza limite leggerebbe +3 dB.
  sb=0.01
  sb(2048-60:2048+60)=1.0
  sw=sb
  sb(2048)=sb(2048)+1706.0    !Eco a -6 dB
  snrdb=-6.0
  call echo_snr_strong(sb,sw,10.0,snrdb)
  print '(a,f6.2)','filtro sul rumore: letto',snrdb
  call check(snrdb.lt.-1.0,'filtro sul rumore: SNR troppo alto')

  do i=1,7
     call one_echo(10.0,real(100*i),0,0.0,err)
     call check(ieee_is_finite(err),'larghezza estrema: valore non finito')
  enddo

  print '(a)','Echo strong SNR test passed'

contains

  subroutine check(ok,what)
    logical, intent(in) :: ok
    character(len=*), intent(in) :: what
    if(.not.ok) then
       print '(a)','FAIL: '//what
       error stop 1
    endif
  end subroutine check

  real function gauss()
    real :: u1,u2
    call random_number(u1)
    call random_number(u2)
    gauss=sqrt(-2.0*log(max(u1,1.e-30)))*cos(6.2831853*u2)
  end function gauss

! Eco a 1500 Hz fatta di 8 righe dentro +-width/2; err = letto - vero, in dB.
! ndf > 0: Echo Call con sei caratteri. filt > 0: rumore solo dentro il filtro.
  subroutine one_echo(snr2500,width,ndf,filt,err)
    real, intent(in) :: snr2500,width,filt
    integer, intent(in) :: ndf
    real, intent(out) :: err
    integer, parameter :: nf=32768
    complex :: cn(0:nf/2)
    real :: noise(nf+2)
    equivalence (noise,cn)
    integer :: ip,i,j,nfrit,nauto,nqual,ndop,ndopa,navg,itone(6),ndfa
    real :: f1,w,xlevel,snrdb,db_err,dfreq,amp,sigma,u,f,fk(8),phk(8)
    real*8 :: x,ph,psig
    logical*1 :: disk_data,echo_call
    character(len=6) :: txcall,rxcall

    sigma=100.0
    amp=sigma*sqrt(2.0*2500.0/6000.0*10.0**(0.1*snr2500))
    itone=0
    if(ndf.gt.0) itone=(/12,18,13,30,15,23/)
    nclearave=1
    nsum=0
    psig=0.d0
    do ip=1,nper
       do j=1,8
          call random_number(u)
          fk(j)=width*(u-0.5)
          call random_number(u)
          phk(j)=6.2831853*u
       enddo
       noise=0.0
       do i=1,nf
          noise(i)=sigma*gauss()
       enddo
       if(filt.gt.0.0) then
          call four2a(noise,nf,1,-1,0)
          do i=0,nf/2
             f=i*12000.0/nf
             cn(i)=cn(i)/nf/sqrt(1.0+(abs(f-1500.0)/(0.5*filt))**16)
          enddo
          call four2a(noise,nf,1,1,-1)
       endif
       id2=0
       ph=0.d0
       do i=16,ntx
          ph=ph+6.283185307179586d0*(1500.0+itone((i-1)/4096+1)*ndf)/12000.d0
          x=0.d0
          do j=1,8
             x=x+cos(ph+6.283185307179586d0*fk(j)*i/12000.d0+phk(j))
          enddo
          x=amp*x/sqrt(8.0)
          if(width.le.0.0) x=amp*cos(ph)
          psig=psig+x*x
          id2(i)=int(nint(max(-32767.d0,min(32767.d0,x+noise(i)))),2)
       enddo
       ndop=0
       ndopa=0
       nfrit=0
       f1=1500.0
       w=width
       ndfa=ndf
       call save_echo_params(ndop,ndopa,nfrit,f1,w,ndfa,itone,id2,1)
       nauto=0
       navg=nper
       nqual=0
       fspread_self=width
       fspread_dx=width
       disk_data=.true.              !I toni sono gia' in id2
       echo_call=ndf.gt.0
       txcall='      '
       call avecho(id2,ndopa,nfrit,nauto,navg,nqual,f1,xlevel,snrdb,db_err, &
            dfreq,w,disk_data,echo_call,txcall,rxcall)
       nclearave=0
    enddo
    psig=psig/(real(nper)*(ntx-15))
    err=snrdb-10.0*log10(real(psig)/(sigma**2*2500.0/6000.0))
    call check(nqual.eq.10,'eco forte: qualita'' sotto 10')
    call check(abs(dfreq).le.0.5*width+3.0,'eco forte: frequenza sbagliata')
  end subroutine one_echo

end program test_echo_snr_strong
