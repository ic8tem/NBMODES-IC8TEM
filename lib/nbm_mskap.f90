! SPDX-License-Identifier: GPL-3.0-or-later
! IC8TEM-Claude (30/12, voce 900): MSK144, aiuto coi due nominativi noti (AP, sigla «a2»).
! Col mio nominativo e quello del DX i messaggi che posso ricevere da lui sono pochi: «mio suo», i rapporti, R e rapporto, RRR,
! RR73, 73. Si codificano tutti (128 bit ciascuno) e i bit della trama, ricavati dalla fase mobile (lib/nbm_mskmobile.f90), si
! confrontano con ognuno: vince il piu' simile, se lo e' abbastanza (soglia) e se stacca il secondo (margine).
! Nessuna ricerca nuova e nessuna somma fra ping: le trame sono quelle gia' provate e non lette del blocco.
module nbm_mskap
  implicit none
  integer, parameter :: MAXHYP=110
  integer :: nhyp=0
  character*37 :: hmsg(MAXHYP)=' '
  real :: hcw(128,MAXHYP)=0.                         ! +1/-1
  character*12 :: my0='?',his0='?'
! 0 = spenta. L'accende la finestra principale, come la fase mobile
  integer :: nbm_msk_ap=0
! somiglianza (0..1) fra i bit della trama e il messaggio, e distacco dal secondo. Banco della voce 900: solo rumore fino a
! 0,36; messaggi dello stesso DX ad altri fino a 0,57; messaggi veri quasi tutti sopra 0,66
  real :: nbm_msk_ap_min=0.66
  real :: nbm_msk_ap_gap=0.10

contains

  subroutine nbm_msk_ap_list(mycall,hiscall)
    use packjt77, only: pack77_state,initialize_pack77_state,pack77_for_state,unpack77_for_state
    character*(*), intent(in) :: mycall,hiscall
    type(pack77_state), save, target :: st           ! tabelle sue: quelle del decoder non si toccano
    character*12 :: my,his
    integer :: i,k
    character*6 :: tail
    my=mycall
    his=hiscall
    if(my.eq.my0 .and. his.eq.his0) return
    my0=my
    his0=his
    nhyp=0
    if(my.eq.' ' .or. his.eq.' ' .or. my.eq.his .or. ichar(his(1:1)).eq.0) return
    call initialize_pack77_state(st)
    call add(' ')
    call add('RRR')
    call add('RR73')
    call add('73')
    do i=-20,30
       write(tail,'(sp,i3.2)') i
       call add(tail(1:3))
       call add('R'//tail(1:3))
    enddo

  contains

    subroutine add(x)
      character*(*), intent(in) :: x
      character*37 :: msg,back
      character*77 :: c77
      integer :: i3,n3
      integer*1 :: b77(77),cw(128)
      logical :: ok
      if(nhyp.ge.MAXHYP) return
      msg=trim(my)//' '//trim(his)//' '//x
      i3=-1
      n3=-1
      call pack77_for_state(st,msg,i3,n3,c77)
      if(i3.ne.1) return                              ! solo nominativi normali: gli altri viaggiano ridotti o come testo libero
      call unpack77_for_state(st,c77,1,back,ok)
      if(.not.ok .or. back.ne.msg) return
      read(c77,'(77i1)') b77
      call encode_128_90(b77,cw)
      nhyp=nhyp+1
      hmsg(nhyp)=msg
      do k=1,128
         hcw(k,nhyp)=2.0*cw(k)-1.0
      enddo
    end subroutine add
  end subroutine nbm_msk_ap_list

! best: somiglianza del migliore; gap: distacco dal secondo; k: quale
  subroutine nbm_msk_ap_match(llr,best,gap,k)
    real, intent(in) :: llr(128)
    real, intent(out) :: best,gap
    integer, intent(out) :: k
    real :: x(128),r,second,e
    integer :: i
    best=-1.
    second=-1.
    gap=0.
    k=0
    if(nhyp.lt.1) return
    x=max(-6.0,min(6.0,llr))                          ! un bit solo molto forte non deve decidere
    e=sqrt(128.0*sum(x*x))
    if(.not.(e.gt.0.)) return
    do i=1,nhyp
       r=sum(x*hcw(:,i))/e
       if(r.gt.best) then
          second=best
          best=r
          k=i
       else if(r.gt.second) then
          second=r
       endif
    enddo
    gap=best-second
  end subroutine nbm_msk_ap_match
end module nbm_mskap

subroutine nbm_msk_set_ap(n)
  use nbm_mskap, only: nbm_msk_ap
  integer n
  nbm_msk_ap=n
end subroutine nbm_msk_set_ap
