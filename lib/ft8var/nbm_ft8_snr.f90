! IC8TEM-Claude (31/12, voce 895, IC8TEM: «dB uguali a WSJT-X»). Il decoder multithread misura il segnale contro i toni vuoti
! della stessa stazione, simbolo per simbolo: i segnali forti uscivano molto piu' deboli che in WSJT-X (+10 diventava -3) e i
! deboli un po' piu' forti. Qui il conto di WSJT-X (lib/ft8/ft8b.f90): energia dei toni trasmessi sul rumore di fondo della
! banda (get_spectrum_baseline). Cambia solo il numero mostrato: le scelte del decoder usano ancora il loro.
module nbm_ft8_snr
  implicit none
  private
  public :: nbm_snr_baseline,nbm_snr_wsjtx
  real, save :: sbase(1920)=0.

contains

! rumore di fondo dell'audio all'inizio di una passata; la chiama un thread solo, gli altri aspettano
  subroutine nbm_snr_baseline(dd,nfa,nfb)
    real, intent(in) :: dd(180000)
    integer, intent(in) :: nfa,nfb
    integer, parameter :: NFFT1=3840,NH1=NFFT1/2
    real, allocatable, save :: window(:)
    real, allocatable, save :: x(:)     ! sempre lo stesso indirizzo: four2a tiene un piano per indirizzo e a 2100 si ferma
    real, allocatable :: savg(:)
    complex, allocatable :: cx(:)
    integer :: ia,j,n1,n2

! Lo stesso conto di get_spectrum_baseline, senza la sua matrice da 700 kB: qui la pila e' quella di un thread del decoder
    if(.not.allocated(window)) then
       allocate(window(NFFT1))
       window=0.
       call nuttal_window(window,NFFT1)
       window=window/sum(window)*1920*2/300.0
    endif
    if(.not.allocated(x)) allocate(x(NFFT1+2))
    allocate(savg(NH1),cx(0:NH1))
    savg=0.
    do j=1,93
       ia=(j-1)*NH1+1
       if(ia+NFFT1-1.gt.size(dd)) exit
       x(1:NFFT1)=dd(ia:ia+NFFT1-1)*window
       call four2a(x,NFFT1,1,-1,0)
       cx=transfer(x,cx)
       savg=savg+abs(cx(1:NH1))**2
    enddo
    if(all(savg(max(nfa,100)/4:min(nfb,4910)/4).le.0.)) then
       sbase=0.                          ! audio muto
       return
    endif
    call baseline(savg,max(nfa,100),min(nfb,4910),sbase)
! voce 895, seguito: fuori dalla banda (sotto 100 Hz, oltre 4910) il fondo e' 0 e li' tornavano i dB di prima: il piu' vicino
    n1=findloc(sbase.ne.0.,.true.,1)
    if(n1.eq.0) return
    n2=findloc(sbase.ne.0.,.true.,1,back=.true.)
    sbase(1:n1)=sbase(n1)
    sbase(n2:)=sbase(n2)
  end subroutine nbm_snr_baseline

! dB di WSJT-X; cd0: segnale portato a 0 Hz, 200 campioni al secondo, che comincia al campione ibest. dbold se non si puo', col minimo di qui
  real function nbm_snr_wsjtx(cd0,ibest,itone,f1,dbold) result(db)
    complex, intent(in) :: cd0(-800:4000)
    integer, intent(in) :: ibest,itone(79)
    real, intent(in) :: f1,dbold
    complex, save :: tono(0:31,0:7)
    logical, save :: pronto=.false.
    real :: xsig,xbase,arg
    integer :: i,k,i1

!$omp critical(nbm_ft8_snr_init)
    if(.not.pronto) then
       do k=0,7
          do i=0,31
             tono(i,k)=exp(cmplx(0.,-6.2831853*real(mod(i*k,32))/32.))
          enddo
       enddo
       pronto=.true.
    endif
!$omp end critical(nbm_ft8_snr_init)
    db=max(dbold,-25.)
    i=min(max(nint(f1/3.125),1),1920)
    if(sbase(i).eq.0. .or. any(itone.lt.0) .or. any(itone.gt.7)) return
    xsig=0.
    do i=1,79
       i1=ibest+(i-1)*32
       if(i1.lt.-800 .or. i1+31.gt.4000) cycle
       xsig=xsig+abs(sum(cd0(i1:i1+31)*tono(:,itone(i))))**2
    enddo
    xbase=10.0**(0.1*(sbase(min(max(nint(f1/3.125),1),1920))-40.0))
    arg=xsig/xbase/3.0e6-1.0
    db=-25.
    if(arg.gt.0.1) db=max(-25.,10.0*log10(arg)-27.0)
  end function nbm_snr_wsjtx
end module nbm_ft8_snr
