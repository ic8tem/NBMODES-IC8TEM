! SPDX-License-Identifier: GPL-3.0-or-later
! Provenienza (voce 467): il pulsante NB2 della riga «Segnale» prende nome e modo di trovare gli impulsi dal noise blanker NB2 di
! WDSP (Warren Pratt, NR0V, GPLv2 o successiva), solo come idea; il secondo passaggio «con e senza» e' un'idea di MSHV-IC8TEM
! (IC8TEM, su MSHV di LZ2HV); la riparazione a predizione lineare segue mshv/HvDecoderMs/hvmsknoise.h (da UHSDR, Michael Wild,
! DL2FW, GPLv3). Il codice e' scritto per NBMODES. Vedi docs/PROVENIENZA.md.
! NBMODES-IC8TEM (voce 370, IC8TEM: «prova la proposta 1 su FT4 e Q65», «le altre 1 2 3 5 compila», 12/12):
! noise blanker NB2 «con e senza» comune a FT8, FT4 e Q65. Stessa idea e stessa soglia del passaggio FT8
! (lib/ft8_decode.f90, decode_blanked, D4): i blocchi da 16 campioni (1,3 ms) con valore efficace oltre 5 volte
! il riferimento sono impulsi; il blocco e il successivo si sostituiscono in una COPIA dell'audio; un secondo
! passaggio di decodifica sulla copia aggiunge solo i messaggi nuovi. Senza impulsi non si fa niente.
!
! Riempimento del buco (proposta 2): 0 azzera (come prima), 1 interpola in linea retta fra i campioni buoni,
! 2 predizione lineare avanti e indietro (LPC, come hvmsknoise.h di MSK144) con dissolvenza incrociata
! (nelle prove FT8 la linea retta ha dato quanto l'LPC, a meno costo: di serie nel passaggio FT8 e' 1).
! Riferimento (proposta 3): 0 mediana dei blocchi su tutto il periodo (come prima), 1 mediana locale su +-0,17 s
! (segue il rumore che cambia) e tetto di durata: una sequenza di piu' di 8 blocchi (10 ms) non e' un impulso e
! non si tocca. Se i blocchi colpiti sono piu' di un terzo non e' un disturbo impulsivo: niente passaggio.
! Per le prove le variabili d'ambiente NBM_BLANK_FILL e NBM_BLANK_REF cambiano i valori di serie.
module nbm_blank
  use, intrinsic :: iso_c_binding, only: c_int16_t
  use prog_args, only: temp_dir
  implicit none
  private
  public :: nbm_blank_enabled,nbm_blank_opt,nbm_blank_real,nbm_blank_inplace,nbm_blank_copy

  integer, parameter :: NBLK=16               !campioni per blocco: 1,3 ms a 12 kHz
  real, parameter :: THRESH=5.0               !volte il riferimento
  integer, parameter :: SEG=64                !blocchi per segmento del riferimento locale
  integer, parameter :: HALFW=128             !mezza finestra del riferimento locale, in blocchi (0,17 s)
  integer, parameter :: RUNMAX=8              !blocchi di seguito oltre i quali non e' un impulso (10 ms)
  integer, parameter :: LORD=16               !ordine LPC
  integer, parameter :: LCTX=192              !campioni di contesto per l'LPC (16 ms)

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

  ! valore intero di una variabile d'ambiente (solo per le prove), def se manca o non e' un numero
  integer function nbm_blank_opt(name,def)
    character(len=*), intent(in) :: name
    integer, intent(in) :: def
    character(len=16) :: v
    integer :: st,ios,k
    nbm_blank_opt=def
    v=' '
    call get_environment_variable(name,v,status=st)
    if(st.ne.0) return
    read(v,*,iostat=ios) k
    if(ios.eq.0) nbm_blank_opt=k
  end function nbm_blank_opt

  ! Cerca gli impulsi in x(1:n) (audio a 12 kHz) e li ripara in loco. ifill: 0 azzera, 1 linea retta, 2 LPC.
  ! iref: 0 riferimento globale, 1 locale con tetto di durata. nblanked = blocchi colpiti; se sono nessuno
  ! oppure troppi (> 1/3 dei blocchi) x resta com'era e nblanked torna 0 (con troppi: -1).
  subroutine nbm_blank_real(x,n,ifill,iref,nblanked)
    real, intent(inout) :: x(*)
    integer, intent(in) :: n,ifill,iref
    integer, intent(out) :: nblanked
    real, allocatable :: brms(:),srt(:),ref(:)
    logical, allocatable :: hit(:)
    integer, allocatable :: r0(:),r1(:)
    integer :: nb,ib,k,s,w0,w1,m,nrun,i0,i1,jn
    real :: med,gmed
    nblanked=0
    nb=n/NBLK
    if(nb.lt.30) return
    allocate(brms(nb),srt(nb),ref(nb),hit(nb))
    do ib=1,nb
       brms(ib)=sqrt(sum(x((ib-1)*NBLK+1:ib*NBLK)**2)/NBLK)
    enddo
    srt=brms
    call shell(nb,srt)
    gmed=srt(nb/2)
    if(gmed.le.0.0) then
       deallocate(brms,srt,ref,hit)
       return
    endif
    if(iref.eq.0) then
       ref=gmed
    else
       do s=1,nb,SEG
          w0=max(1,s+SEG/2-HALFW)
          w1=min(nb,s+SEG/2+HALFW)
          m=w1-w0+1
          srt(1:m)=brms(w0:w1)
          call shell(m,srt)
          med=srt(max(1,m/2))
          ref(s:min(nb,s+SEG-1))=max(med,0.25*gmed)
       enddo
    endif
    hit=brms.gt.THRESH*ref
    if(iref.ne.0) then                       !tetto di durata
       ib=1
       do while(ib.le.nb)
          if(.not.hit(ib)) then
             ib=ib+1
             cycle
          endif
          k=ib
          do
             ib=ib+1
             if(ib.gt.nb) exit
             if(.not.hit(ib)) exit
          enddo
          if(ib-k.gt.RUNMAX) hit(k:ib-1)=.false.
       enddo
    endif
    nblanked=count(hit)
    if(nblanked.eq.0) then
       deallocate(brms,srt,ref,hit)
       return
    endif
    if(nblanked.gt.nb/3) then
       nblanked=-1
       deallocate(brms,srt,ref,hit)
       return
    endif
    ! intervalli da sostituire: il blocco colpito e il successivo; intervalli che si toccano si fondono
    allocate(r0(nb),r1(nb))
    nrun=0
    do ib=1,nb
       if(.not.hit(ib)) cycle
       i0=(ib-1)*NBLK+1
       i1=min(n,(ib+1)*NBLK)
       if(nrun.gt.0) then
          if(i0.le.r1(nrun)+1) then
             r1(nrun)=max(r1(nrun),i1)
             cycle
          endif
       endif
       nrun=nrun+1
       r0(nrun)=i0
       r1(nrun)=i1
    enddo
    do k=1,nrun
       jn=n+1
       if(k.lt.nrun) jn=r0(k+1)
       select case(ifill)
       case(1)
          call fill_linear(x,n,r0(k),r1(k))
       case(2)
          call fill_lpc(x,n,r0(k),r1(k),jn)
       case default
          x(r0(k):r1(k))=0.0
       end select
    enddo
    deallocate(brms,srt,ref,hit,r0,r1)
  end subroutine nbm_blank_real

  ! linea retta fra l'ultimo campione buono prima e il primo dopo
  subroutine fill_linear(x,n,i0,i1)
    real, intent(inout) :: x(*)
    integer, intent(in) :: n,i0,i1
    real :: xl,xr
    integer :: k
    xl=0.0
    xr=0.0
    if(i0.gt.1) xl=x(i0-1)
    if(i1.lt.n) xr=x(i1+1)
    do k=i0,i1
       x(k)=xl+(xr-xl)*real(k-i0+1)/real(i1-i0+2)
    enddo
  end subroutine fill_linear

  ! coefficienti LPC (autocorrelazione, Levinson-Durbin, ordine LORD) di c(1:nc); ok=.false. se non servono
  subroutine lpc_coef(c,nc,a,ok)
    real, intent(in) :: c(*)
    integer, intent(in) :: nc
    real(8), intent(out) :: a(0:LORD)
    logical, intent(out) :: ok
    real(8) :: r(0:LORD),tmp(0:LORD),alfa,acc,kk
    integer :: l,t,mm,u
    ok=.false.
    a=0.0d0
    a(0)=1.0d0
    do l=0,LORD
       acc=0.0d0
       do t=1,nc-l
          acc=acc+real(c(t),8)*real(c(t+l),8)
       enddo
       r(l)=acc
    enddo
    if(.not.(r(0).gt.0.0d0)) return
    r(0)=r(0)*1.0001d0                       !un po' di rumore bianco: tiene stabile il filtro
    alfa=r(0)
    do mm=1,LORD
       acc=0.0d0
       do u=1,mm-1
          acc=acc+a(u)*r(mm-u)
       enddo
       kk=-(r(mm)+acc)/alfa
       tmp(1:mm-1)=a(1:mm-1)+kk*a(mm-1:1:-1)
       a(1:mm-1)=tmp(1:mm-1)
       a(mm)=kk
       alfa=alfa*(1.0d0-kk*kk)
       if(.not.(alfa.gt.0.0d0)) return
    enddo
    ok=.true.
  end subroutine lpc_coef

  ! Predizione lineare avanti (dal contesto prima del buco) e indietro (dal contesto dopo), mescolate con una
  ! dissolvenza incrociata lineare. jn = primo campione del buco seguente (il contesto dopo non lo include: li'
  ! c'e' ancora un impulso). Senza contesto sufficiente da una parte o dall'altra: linea retta.
  subroutine fill_lpc(x,n,i0,i1,jn)
    real, intent(inout) :: x(*)
    integer, intent(in) :: n,i0,i1,jn
    real(8) :: af(0:LORD),ab(0:LORD),acc,w
    real, allocatable :: fw(:),bw(:)
    real :: lim
    logical :: okf,okb
    integer :: nbef,naft,ng,q,j,k
    ng=i1-i0+1
    nbef=min(LCTX,i0-1)
    naft=min(LCTX,jn-1-i1)
    naft=min(naft,n-i1)
    if(nbef.lt.4*LORD .or. naft.lt.4*LORD) then
       call fill_linear(x,n,i0,i1)
       return
    endif
    call lpc_coef(x(i0-nbef:i0-1),nbef,af,okf)
    call lpc_coef(x(i1+1:i1+naft),naft,ab,okb)
    if(.not.(okf .and. okb)) then
       call fill_linear(x,n,i0,i1)
       return
    endif
    lim=3.0*max(maxval(abs(x(i0-nbef:i0-1))),maxval(abs(x(i1+1:i1+naft))))
    allocate(fw(-LORD+1:ng),bw(1:ng+LORD))
    do k=-LORD+1,0
       fw(k)=x(i0-1+k)
    enddo
    do q=1,ng                               !avanti
       acc=0.0d0
       do j=1,LORD
          acc=acc-af(j)*real(fw(q-j),8)
       enddo
       fw(q)=real(max(-lim,min(lim,real(acc))))
    enddo
    do k=1,LORD
       bw(ng+k)=x(i1+k)
    enddo
    do q=ng,1,-1                            !indietro
       acc=0.0d0
       do j=1,LORD
          acc=acc-ab(j)*real(bw(q+j),8)
       enddo
       bw(q)=real(max(-lim,min(lim,real(acc))))
    enddo
    do q=1,ng
       w=real(q,8)/real(ng+1,8)
       x(i0+q-1)=real((1.0d0-w)*real(fw(q),8)+w*real(bw(q),8))
    enddo
    deallocate(fw,bw)
  end subroutine fill_lpc

  ! come nbm_blank_real su audio a 16 bit (FT4, Q65): valori di serie 0 (azzera) e 0 (riferimento globale)
  subroutine nbm_blank_inplace(x,n,nblanked)
    integer(c_int16_t), intent(inout) :: x(*)
    integer, intent(in) :: n
    integer, intent(out) :: nblanked
    real, allocatable :: w(:)
    integer :: i
    nblanked=0
    if(n/NBLK.lt.30) return
    allocate(w(n))
    w=real(x(1:n))
    call nbm_blank_real(w,n,nbm_blank_opt('NBM_BLANK_FILL',0),nbm_blank_opt('NBM_BLANK_REF',0),nblanked)
    if(nblanked.gt.0) then
       do i=1,n
          x(i)=int(max(-32767.0,min(32767.0,anint(w(i)))),c_int16_t)
       enddo
    endif
    deallocate(w)
  end subroutine nbm_blank_inplace

  ! Copia di x(1:ntot) in y (di chi chiama: riusata di periodo in periodo, allocata al primo uso) e riparazione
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
