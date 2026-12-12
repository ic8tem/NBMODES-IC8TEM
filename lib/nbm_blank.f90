! SPDX-License-Identifier: GPL-3.0-or-later
! NBMODES-IC8TEM (voce 370, IC8TEM: «prova la proposta 1 su FT4 e Q65», 12/12): noise blanker NB2 «con e senza»
! anche per FT4 e Q65. Stessa idea e stessa soglia del passaggio FT8 (lib/ft8_decode.f90, decode_blanked, D4):
! i blocchi da 16 campioni (1,3 ms) con valore efficace oltre 5 volte la mediana dei blocchi sono impulsi e si
! azzerano (il blocco e il successivo) in una COPIA dell'audio; un secondo passaggio di decodifica sulla copia
! aggiunge solo i messaggi nuovi. Senza impulsi non si fa niente: nessun costo di decodifica in piu'.
! Se i blocchi colpiti sono piu' di un terzo non e' un disturbo impulsivo (segnale forte, rumore continuo):
! niente passaggio, come in FT8.
module nbm_blank
  use, intrinsic :: iso_c_binding, only: c_int16_t
  use prog_args, only: temp_dir
  implicit none
  private
  public :: nbm_blank_enabled,nbm_blank_inplace,nbm_blank_copy

  integer, parameter :: NBLK=16               !campioni per blocco: 1,3 ms a 12 kHz
  real, parameter :: THRESH=5.0               !volte la mediana dei blocchi

contains

  ! NB2 acceso nella GUI: quarto numero di nbm_drift.cfg (lo stesso interruttore dell'FT8)
  logical function nbm_blank_enabled()
    integer :: lu,ios,nbm_enable,nbm_nb
    real :: nbm_rate
    integer(8) :: nbm_dial
    logical :: ex
    nbm_blank_enabled=.false.
    inquire(file=trim(temp_dir)//'/nbm_drift.cfg',exist=ex)
    if(.not.ex) return
    open(newunit=lu,file=trim(temp_dir)//'/nbm_drift.cfg',status='old',action='read',iostat=ios)
    if(ios.ne.0) return
    nbm_nb=0
    read(lu,*,iostat=ios) nbm_enable,nbm_rate,nbm_dial,nbm_nb
    if(ios.ne.0) nbm_nb=0
    close(lu)
    nbm_blank_enabled=(nbm_nb.eq.1)
  end function nbm_blank_enabled

  ! Azzera in x(1:n) i blocchi impulsivi. nblanked = blocchi colpiti; se sono nessuno oppure troppi (> 1/3 dei
  ! blocchi), x resta com'era e nblanked torna 0 (con troppi: -1).
  subroutine nbm_blank_inplace(x,n,nblanked)
    integer(c_int16_t), intent(inout) :: x(*)
    integer, intent(in) :: n
    integer, intent(out) :: nblanked
    real, allocatable :: brms(:),srt(:)
    logical, allocatable :: hit(:)
    integer :: nb,ib,i,j,k
    real :: med,acc
    nblanked=0
    nb=n/NBLK
    if(nb.lt.30) return
    allocate(brms(nb),srt(nb),hit(nb))
    do ib=1,nb
       acc=0.0
       do k=(ib-1)*NBLK+1,ib*NBLK
          acc=acc+real(x(k))**2
       enddo
       brms(ib)=sqrt(acc/NBLK)
    enddo
    srt=brms
    call shell(nb,srt)
    med=srt(nb/2)
    if(med.le.0.0) then
       deallocate(brms,srt,hit)
       return
    endif
    hit=brms.gt.THRESH*med
    nblanked=count(hit)
    if(nblanked.eq.0) then
       deallocate(brms,srt,hit)
       return
    endif
    if(nblanked.gt.nb/3) then
       nblanked=-1
       deallocate(brms,srt,hit)
       return
    endif
    do ib=1,nb
       if(.not.hit(ib)) cycle
       i=max(1,(ib-1)*NBLK+1)
       j=min(n,(ib+1)*NBLK)
       x(i:j)=0_c_int16_t
    enddo
    deallocate(brms,srt,hit)
  end subroutine nbm_blank_inplace

  ! Copia di x(1:ntot) in y (di chi chiama: riusata di periodo in periodo, allocata al primo uso) e azzeramento
  ! degli impulsi nei primi n campioni. Torna .true. (e nblanked > 0) solo se la copia e' pronta e diversa
  ! dall'originale.
  logical function nbm_blank_copy(x,ntot,n,y,nblanked)
    integer(c_int16_t), intent(in) :: x(*)
    integer, intent(in) :: ntot,n
    integer(c_int16_t), allocatable, intent(inout) :: y(:)
    integer, intent(out) :: nblanked
    nbm_blank_copy=.false.
    nblanked=0
    if(ntot.lt.1.or.n.lt.1.or.n.gt.ntot) return
    if(allocated(y)) then
       if(size(y).lt.ntot) deallocate(y)
    endif
    if(.not.allocated(y)) allocate(y(ntot))
    y(1:ntot)=x(1:ntot)
    call nbm_blank_inplace(y,n,nblanked)
    nbm_blank_copy=(nblanked.gt.0)
  end function nbm_blank_copy

end module nbm_blank
