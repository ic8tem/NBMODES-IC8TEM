! SPDX-License-Identifier: GPL-3.0-or-later
! IC8TEM-Claude (30/12, voce 902): MSK144, segnale forte tolto per cercare quello che ci sta sotto.
! Quando mskrtd legge un messaggio, lo si rimodula (genmsk), si allinea, si stima come si muovono la sua ampiezza e la sua fase
! (medie di 12 ms) e lo si sottrae dal blocco. Nel resto si cerca un secondo messaggio, con lo stesso decoder e gli stessi
! controlli. Solo in aggiunta: la riga di oggi e' gia' decisa e non cambia. Nessuna somma fra ping: tutto dentro il blocco.
module nbm_mskunder
  implicit none
  integer, parameter, private :: P=864
! 0 = spenta, di serie (jt9 e prove). L'accende la finestra principale
  integer :: nbm_msk_under=0
! riga trovata dall'ultima chiamata di mskrtd (char(0) in testa = niente). Vale solo col lock di nbm_mskrtd_lock.c tenuto
  character*80 :: nbm_msk_under_line=char(0)
! lo stesso per l'ultima chiamata del tempo reale: la prende il thread dell'interfaccia
  character*80 :: nbm_msk_under_live=char(0)

contains

! toglie da c(n) (segnale analitico) il messaggio msg, frequenza f0 (Hz)
  subroutine nbm_msk_remove(c,n,msg,f0,ok)
    integer, intent(in) :: n
    complex, intent(inout) :: c(n)
    character*37, intent(in) :: msg
    real, intent(in) :: f0
    logical, intent(out) :: ok
    integer, parameter :: W=288,H=72
    complex :: r(P),y(n),u(n),car(n),z,g,turn
    complex*16 :: acc(0:n)
    character*37 :: msgin,sent
    integer :: itone(144),itype,ichk,i,k,s,a,q,best
    real*8 :: ph,twopi
    real :: e,top
    ok=.false.
    msgin=msg
    ichk=0
    itone=0
    itype=-1
    call genmsk_128_90(msgin,ichk,sent,itone,itype)
    if(itype.ne.1 .or. sent.ne.msg) return
    twopi=8.d0*atan(1.d0)
    ph=0.d0
    do i=1,P
       r(i)=cmplx(cos(ph),sin(ph))
       ph=ph+twopi*(itone((i-1)/6+1)-0.5d0)*1000.d0/12000.d0
    enddo
    turn=cmplx(cos(ph),sin(ph))
    do i=1,n
       ph=mod(twopi*f0*(i-1)/12000.d0,twopi)
       car(i)=cmplx(cos(ph),sin(ph))
       y(i)=c(i)*conjg(car(i))
    enddo
! allineamento: somme coerenti di 24 ms, energie sommate
    top=-1.
    best=0
    do s=0,P-1
       e=0.
       do a=0,n-W,W
          z=0.
          do i=a+1,a+W,2
             z=z+y(i)*conjg(r(mod(i-1+s,P)+1))
          enddo
          e=e+real(z)**2+aimag(z)**2
       enddo
       if(e.gt.top) then
          top=e
          best=s
       endif
    enddo
    g=1.
    do i=1,n
       k=mod(i-1+best,P)+1
       if(i.gt.1 .and. k.eq.1) g=g*turn
       car(i)=car(i)*r(k)*g
       u(i)=c(i)*conjg(car(i))
    enddo
    do q=1,2
       acc(0)=0.d0
       do i=1,n
          acc(i)=acc(i-1)+u(i)
       enddo
       do i=1,n
          a=max(0,i-1-H)
          k=min(n,i+H)
          u(i)=cmplx((acc(k)-acc(a))/(k-a))
       enddo
    enddo
    c=c-u*car
    ok=.true.
  end subroutine nbm_msk_remove
end module nbm_mskunder

subroutine nbm_msk_set_under(n)
  use nbm_mskunder
  integer n
  nbm_msk_under=n
end subroutine nbm_msk_set_under

! la riga in piu' dell'ultimo blocco del tempo reale, una volta sola
subroutine nbm_msk_take_under(line)
  use nbm_mskunder
  character*80 line
  line=nbm_msk_under_live
  nbm_msk_under_live=char(0)
end subroutine nbm_msk_take_under
