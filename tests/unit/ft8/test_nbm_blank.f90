! SPDX-License-Identifier: GPL-3.0-or-later
! NBMODES-IC8TEM (voce 370, 12/12): prova di lib/nbm_blank.f90, il noise blanker NB2 comune a FT8, FT4 e Q65.
! Rumore e impulsi sono sintetici e deterministici (generatore congruenziale), niente file.
program test_nbm_blank
  use, intrinsic :: iso_c_binding, only: c_int16_t
  use prog_args, only: temp_dir
  use nbm_blank, only: nbm_blank_enabled,nbm_blank_opt,nbm_blank_real,nbm_blank_inplace,nbm_blank_copy
  implicit none

  integer, parameter :: N=24000            !2 s a 12 kHz, 1500 blocchi da 16 campioni
  integer(8) :: seed=12345_8

  call test_no_impulses()
  call test_zero_fill()
  call test_linear_fill()
  call test_lpc_beats_zero_and_linear()
  call test_too_many_blocks()
  call test_duration_cap()
  call test_local_reference()
  call test_int16_wrappers()
  call test_enabled_switch()
  print *,'test_nbm_blank: tutto a posto'

contains

  real function uni()
    seed=mod(seed*1103515245_8+12345_8,2147483648_8)
    uni=real(seed)/2147483648.0
  end function uni

  ! rumore quasi gaussiano con valore efficace sigma0 -> sigma1 (rampa lineare)
  subroutine make_noise(x,sigma0,sigma1)
    real, intent(out) :: x(N)
    real, intent(in) :: sigma0,sigma1
    integer :: i
    real :: s
    do i=1,N
       s=sigma0+(sigma1-sigma0)*real(i-1)/real(N-1)
       x(i)=s*(uni()+uni()+uni()+uni()-2.0)*1.7320508
    enddo
  end subroutine make_noise

  ! impulso di 6 campioni che decade (scintilla)
  subroutine add_impulse(x,p,amp)
    real, intent(inout) :: x(N)
    integer, intent(in) :: p
    real, intent(in) :: amp
    integer :: k
    do k=0,5
       x(p+k)=x(p+k)+amp*(1.0-0.1*real(k))*real(1-2*mod(k,2))
    enddo
  end subroutine add_impulse

  subroutine require(ok,msg)
    logical, intent(in) :: ok
    character(len=*), intent(in) :: msg
    if(.not.ok) then
       print *,'FALLITO: ',msg
       error stop 1
    endif
  end subroutine require

  ! campioni fuori da +-guard dagli inizi degli impulsi in pos(:) uguali all'originale
  logical function untouched_far(x,x0,pos,guard)
    real, intent(in) :: x(N),x0(N)
    integer, intent(in) :: pos(:),guard
    integer :: i
    logical :: near
    untouched_far=.true.
    do i=1,N
       near=any(abs(i-pos).le.guard)
       if(.not.near .and. x(i).ne.x0(i)) untouched_far=.false.
    enddo
  end function untouched_far

  ! senza impulsi non cambia niente, in tutti i modi
  subroutine test_no_impulses()
    real, save :: x0(N),x(N)
    integer :: nbl,ifill,iref
    call make_noise(x0,100.0,100.0)
    do ifill=0,2
       do iref=0,1
          x=x0
          call nbm_blank_real(x,N,ifill,iref,nbl)
          call require(nbl.eq.0,'senza impulsi nblanked deve essere 0')
          call require(all(x.eq.x0),'senza impulsi l''audio non deve cambiare')
       enddo
    enddo
  end subroutine test_no_impulses

  ! azzeramento: il blocco colpito e il successivo a zero, il resto intatto
  subroutine test_zero_fill()
    real, save :: x0(N),x(N)
    integer :: nbl,pos(3),k
    pos=[3001,9001,15001]
    call make_noise(x0,100.0,100.0)
    do k=1,3
       call add_impulse(x0,pos(k),20000.0)
    enddo
    x=x0
    call nbm_blank_real(x,N,0,0,nbl)
    call require(nbl.eq.3,'tre impulsi: nblanked deve essere 3')
    do k=1,3
       call require(all(x(pos(k)-8:pos(k)+23).eq.0.0),'blocco colpito e successivo azzerati')
    enddo
    call require(untouched_far(x,x0,pos,60),'fuori dagli impulsi l''audio non cambia')
  end subroutine test_zero_fill

  ! linea retta: i campioni sostituiti stanno sulla retta fra l'ultimo buono prima e il primo dopo
  subroutine test_linear_fill()
    real, save :: x0(N),x(N)
    real :: expect
    integer :: nbl,pos(3),k,i,i0,i1
    pos=[3001,9001,15001]
    call make_noise(x0,100.0,100.0)
    do k=1,3
       call add_impulse(x0,pos(k),20000.0)
    enddo
    x=x0
    call nbm_blank_real(x,N,1,0,nbl)
    call require(nbl.eq.3,'linea retta: nblanked deve essere 3')
    do k=1,3
       i0=((pos(k)-1)/16)*16+1              !inizio del blocco colpito
       i1=i0+31                             !fino alla fine del blocco successivo
       do i=i0,i1
          expect=x0(i0-1)+(x0(i1+1)-x0(i0-1))*real(i-i0+1)/real(i1-i0+2)
          call require(abs(x(i)-expect).lt.1.0e-2,'campione non sulla retta')
       enddo
    enddo
    call require(untouched_far(x,x0,pos,60),'fuori dagli impulsi l''audio non cambia')
  end subroutine test_linear_fill

  ! un tono continuo: l'LPC lo ricostruisce molto meglio dell'azzeramento e della linea retta
  subroutine test_lpc_beats_zero_and_linear()
    real, save :: clean(N),x0(N),x(N)
    real :: e(0:2)
    real, parameter :: PI=3.14159265
    integer :: nbl,ifill,i,i0,i1,p
    p=12001
    i0=((p-1)/16)*16+1
    i1=i0+31
    do i=1,N
       clean(i)=1000.0*sin(2.0*PI*1000.0*real(i)/12000.0)+20.0*(uni()+uni()+uni()+uni()-2.0)*1.7320508
    enddo
    x0=clean
    call add_impulse(x0,p,20000.0)
    do ifill=0,2
       x=x0
       call nbm_blank_real(x,N,ifill,0,nbl)
       call require(nbl.eq.1,'un impulso: nblanked deve essere 1')
       e(ifill)=sqrt(sum((x(i0:i1)-clean(i0:i1))**2)/real(i1-i0+1))
    enddo
    print '(a,3f9.1)','errore efficace (zero, retta, LPC): ',e(0),e(1),e(2)
    call require(e(2).lt.0.5*e(0),'l''LPC deve fare meno della meta'' dell''errore dell''azzeramento')
    call require(e(2).lt.0.5*e(1),'l''LPC deve fare meno della meta'' dell''errore della linea retta')
    call require(maxval(abs(x)).lt.5000.0,'l''impulso non deve restare')
  end subroutine test_lpc_beats_zero_and_linear

  ! piu' di un terzo dei blocchi colpiti non e' un disturbo impulsivo: niente, nblanked = -1
  subroutine test_too_many_blocks()
    real, save :: x0(N),x(N)
    integer :: nbl,ib
    call make_noise(x0,100.0,100.0)
    do ib=2,N/16,2
       x0((ib-1)*16+1:ib*16)=x0((ib-1)*16+1:ib*16)*100.0
    enddo
    x=x0
    call nbm_blank_real(x,N,0,0,nbl)
    call require(nbl.eq.-1,'meta'' dei blocchi alti: nblanked deve essere -1')
    call require(all(x.eq.x0),'con troppi blocchi l''audio non cambia')
  end subroutine test_too_many_blocks

  ! tetto di durata: 12 blocchi di seguito non sono un impulso (riferimento locale), 8 si'
  subroutine test_duration_cap()
    real, save :: x0(N),x(N)
    integer :: nbl
    call make_noise(x0,100.0,100.0)
    x0(399*16+1:411*16)=x0(399*16+1:411*16)*100.0      !12 blocchi (400..411)
    x0(799*16+1:807*16)=x0(799*16+1:807*16)*100.0      !8 blocchi (800..807)
    x=x0
    call nbm_blank_real(x,N,0,0,nbl)
    call require(nbl.eq.20,'riferimento globale: 20 blocchi colpiti')
    call require(all(x(399*16+1:412*16).eq.0.0),'riferimento globale: la sequenza lunga si azzera')
    x=x0
    call nbm_blank_real(x,N,0,1,nbl)
    call require(nbl.eq.8,'riferimento locale: solo la sequenza di 8 blocchi')
    call require(all(x(799*16+1:808*16).eq.0.0),'la sequenza di 8 blocchi si azzera')
    call require(all(x(399*16+1:412*16).eq.x0(399*16+1:412*16)),'la sequenza di 12 blocchi non si tocca')
  end subroutine test_duration_cap

  ! rumore che cresce di 10 volte: un impulso nel tratto quieto sfugge alla mediana globale, non a quella locale
  subroutine test_local_reference()
    real, save :: x0(N),x(N)
    integer :: nbl
    call make_noise(x0,100.0,1000.0)
    call add_impulse(x0,1601,4000.0)
    x=x0
    call nbm_blank_real(x,N,0,0,nbl)
    call require(nbl.eq.0,'riferimento globale: l''impulso nel tratto quieto non si vede')
    call require(all(x.eq.x0),'riferimento globale: audio invariato')
    x=x0
    call nbm_blank_real(x,N,0,1,nbl)
    call require(nbl.eq.1,'riferimento locale: l''impulso si vede')
    call require(all(x(1601:1606).eq.0.0),'riferimento locale: impulso azzerato')
  end subroutine test_local_reference

  ! audio a 16 bit (FT4, Q65): la copia e' riparata, l'originale no
  subroutine test_int16_wrappers()
    real, save :: x0(N)
    integer(c_int16_t), save :: iw(N)
    integer(c_int16_t), allocatable :: y(:)
    integer :: nbl
    call make_noise(x0,100.0,100.0)
    iw=int(x0,c_int16_t)
    call require(.not.nbm_blank_copy(iw,N,N,y,nbl),'senza impulsi la copia non serve')
    call require(nbl.eq.0,'senza impulsi nblanked 0')
    call add_impulse(x0,5001,20000.0)
    iw=int(x0,c_int16_t)
    call require(nbm_blank_copy(iw,N,N,y,nbl),'con un impulso la copia e'' pronta')
    call require(nbl.eq.1,'un impulso: nblanked 1')
    call require(all(y(5001:5006).eq.0_c_int16_t),'copia: impulso azzerato')
    call require(all(iw.eq.int(x0,c_int16_t)),'l''originale non si tocca')
    call require(.not.nbm_blank_copy(iw,N,N+1,y,nbl),'n oltre la lunghezza: niente')
    iw(7001:7006)=int(20000,c_int16_t)
    call nbm_blank_inplace(iw,N,nbl)
    call require(nbl.ge.1,'inplace: impulso trovato')
    call require(all(iw(7001:7006).eq.0_c_int16_t),'inplace: impulso azzerato')
  end subroutine test_int16_wrappers

  ! interruttore: quarto numero di nbm_drift.cfg
  subroutine test_enabled_switch()
    integer :: lu
    temp_dir='.'
    open(newunit=lu,file='./nbm_drift.cfg',status='replace',action='write')
    write(lu,'(a)') '0 2.0 50000000 1'
    close(lu)
    call require(nbm_blank_enabled(),'quarto numero 1: NB2 acceso')
    open(newunit=lu,file='./nbm_drift.cfg',status='replace',action='write')
    write(lu,'(a)') '0 2.0 50000000 0'
    close(lu)
    call require(.not.nbm_blank_enabled(),'quarto numero 0: NB2 spento')
    open(newunit=lu,file='./nbm_drift.cfg',status='replace',action='write')
    write(lu,'(a)') '1 2.0 50000000'
    close(lu)
    call require(.not.nbm_blank_enabled(),'senza il quarto numero: NB2 spento')
    open(newunit=lu,file='./nbm_drift.cfg',status='old',action='write')
    close(lu,status='delete')
    call require(.not.nbm_blank_enabled(),'senza file: NB2 spento')
    call require(nbm_blank_opt('NBM_BLANK_VARIABILE_CHE_NON_ESISTE',7).eq.7,'variabile assente: valore di serie')
  end subroutine test_enabled_switch

end program test_nbm_blank
