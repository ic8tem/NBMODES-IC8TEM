! SPDX-License-Identifier: GPL-3.0-or-later
! IC8TEM-Claude (29/12, voce 828, dallo studio della voce 823): MSK144, «fase mobile».
! msk144decodeframe suppone una fase ferma per tutta la trama (72 ms). Qui la fase puo' muoversi piano: si sommano tutte
! le fasi possibili (32 valori, in avanti e all'indietro lungo la trama) e i bit che ne escono vanno allo stesso
! decodificatore LDPC, con gli stessi controlli di oggi.
! Solo in aggiunta: mskrtd la chiama quando il decoder di oggi non ha trovato niente nel blocco. Le trame sono quelle gia'
! cercate e sincronizzate da msk144spd e mskrtd (nessuna seconda ricerca), messe da parte in nbm_msk_frames.
! Non cambia nulla di quello che usa il decoder di oggi: anche le tabelle dei nominativi si leggono soltanto.
module nbm_mskmobile
  use nbm_mskap, only: nbm_msk_ap,nbm_msk_ap_min,nbm_msk_ap_gap,nbm_msk_ap_match,nhyp,hmsg   ! voce 900
  implicit none
  integer, parameter :: MNSPM=864, MCAP=34          ! 5 candidati x 6 somme (msk144spd) + 4 somme lunghe (mskrtd)
  integer, parameter :: NQ=32                       ! valori di fase

  type nbm_msk_frames
     integer :: n=0
     complex :: c(MNSPM,MCAP)                       ! trama sommata
     integer :: npk(2,MCAP)                         ! i due inizi migliori
     real    :: xm(MCAP),fest(MCAP),t(MCAP)         ! qualita' del sincronismo, frequenza, tempo nel blocco
  end type nbm_msk_frames

! 0 = spenta, di serie: mskrtd e' quello di prima (jt9 e le prove: stesse righe a ogni giro, senza limiti di tempo di mezzo).
! L'accende la finestra principale (fastSink), che sa trattare le righe in piu' (widgets/NbmMskMobile.hpp)
  integer :: nbm_msk_mobile=0
! Due limiti, in ms di orologio: hspec gira nel thread dell'interfaccia e il blocco dura 299 ms.
! 1) nel tempo reale non parte se il decoder di oggi ha gia' speso nbm_msk_mobile_ms nel blocco: su un PC che non tiene il
!    passo si spegne da sola, blocco per blocco (nella lettura del ping, che non ha scadenza, questo limite non vale);
! 2) in ogni caso si ferma dopo nbm_msk_mobile_own ms suoi
  integer :: nbm_msk_mobile_ms=200
  integer :: nbm_msk_mobile_own=20
! tempo speso dall'ultima chiamata (ms), per le misure
  real :: nbm_msk_mobile_spent=0.
! 1 = l'ultima riga di mskrtd viene dalla fase mobile, 2 = dai due nominativi noti (voce 900). Vale solo con il lock di nbm_mskrtd_lock.c tenuto
  integer :: nbm_msk_mobile_line=0
! lo stesso per l'ultima chiamata del tempo reale (hspec): la legge il thread dell'interfaccia
  integer :: nbm_msk_live_mobile=0
! spostamento della fase da un bit al successivo (rad)
  real :: nbm_msk_mobile_sig=0.05
! voce 900: la trama piu' somigliante del blocco. Solo con il lock di nbm_mskrtd_lock.c tenuto
  real :: apbest=-1.,apgap=0.
  integer :: apk=0,apf=0,apcur=0
! IC8TEM-Claude (31/12, voce 919): le trame meglio spiegate da un segnale MSK144 che la correzione normale non ha letto. A
! fine giro, se resta tempo, si riprovano col passo profondo (OSD); la riga esce solo se il messaggio trovato spiega l'audio
! molto meglio di bit a caso, come nelle voci 861 e 888
  integer, parameter :: MDEEP=8
  integer :: nbm_msk_deep=1                         ! 0 = spento
  integer :: nbm_msk_deep_order=2,nbm_msk_deep_max=6
! misurato: sul solo rumore 1 tentativo su 40 passa 6, e il codice di controllo ne ferma altri 8191 su 8192
  real :: nbm_msk_deep_margin=6.
  integer :: nbm_msk_deep_own=6                     ! ms in piu' per il passo profondo, dopo quelli della fase mobile
  integer :: ndp=0,dpf(MDEEP)=0
  real :: dpev(MDEEP)=0.,dpllr(128,MDEEP)=0.
  complex :: dpz(144,MDEEP)=0.
  integer :: dpk0(MDEEP)=0

contains

  subroutine nbm_msk_keep(f,c,npk,xmax,fest,t)
    type(nbm_msk_frames), intent(inout) :: f
    complex, intent(in) :: c(MNSPM)
    integer, intent(in) :: npk(2)
    real, intent(in) :: xmax,fest,t
    if(f%n.ge.MCAP) return
    f%n=f%n+1
    f%c(:,f%n)=c
    f%npk(:,f%n)=npk
    f%xm(f%n)=xmax
    f%fest(f%n)=fest
    f%t(f%n)=t
  end subroutine nbm_msk_keep

! Voce 900: se nessuna trama si legge da sola, la piu' somigliante a uno dei messaggi possibili fra i due nominativi noti (nok=2)
  subroutine nbm_msk_mobile_decode(f,msg,fest,t,nok)
    type(nbm_msk_frames), intent(in) :: f
    character*37, intent(out) :: msg
    real, intent(out) :: fest,t
    integer, intent(out) :: nok
    apbest=-1.
    apgap=0.
    apk=0
    apf=0
    call nbm_msk_mobile_try(f,msg,fest,t,nok)
    if(nok.eq.1 .or. nbm_msk_ap.eq.0 .or. nhyp.lt.1 .or. apk.lt.1) return
    if(apbest.lt.nbm_msk_ap_min .or. apgap.lt.nbm_msk_ap_gap) return
    nok=2
    msg=hmsg(apk)
    fest=f%fest(apf)
    t=f%t(apf)
  end subroutine nbm_msk_mobile_decode

! Prova le trame messe da parte, dalla meglio sincronizzata, per al massimo nbm_msk_mobile_own ms
  subroutine nbm_msk_mobile_try(f,msg,fest,t,nok)
    type(nbm_msk_frames), intent(in) :: f
    character*37, intent(out) :: msg
    real, intent(out) :: fest,t
    integer, intent(out) :: nok
    logical :: todo(MCAP)
    integer :: i,k,ipk,is,ic0,nhard
    real :: am
    integer*1 :: m77(77),cw(128),ap(128)
    integer*8 :: t0,now,rate
    real :: pp(12),cs(NQ/2),sn(NQ/2),pi

    call system_clock(t0)
    nok=0
    msg=' '
    fest=0.
    t=0.
    pi=4.0*atan(1.0)
    do i=1,12
       pp(i)=sin((i-1)*pi/12.0)
    enddo
    do i=1,NQ/2
       cs(i)=cos((i-1)*2*pi/NQ)
       sn(i)=sin((i-1)*2*pi/NQ)
    enddo
    ndp=0
    todo=.false.
    todo(1:f%n)=.true.
    trame: do i=1,f%n
       k=maxloc(f%xm,1,todo)
       todo(k)=.false.
       do ipk=1,2
          do is=1,3
             call system_clock(now,rate)
             nbm_msk_mobile_spent=real(now-t0)*1000./real(rate)
             if((now-t0)*1000.ge.int(nbm_msk_mobile_own,8)*rate) exit trame
             ic0=f%npk(ipk,k)
             if(is.eq.2) ic0=max(1,ic0-1)
             if(is.eq.3) ic0=min(MNSPM,ic0+1)
             apcur=k
             call mobile_frame(f%c(1,k),ic0,pp,cs,sn,msg,nok)
             if(nok.eq.1) then
                fest=f%fest(k)
                t=f%t(k)
                return
             endif
          enddo
       enddo
    enddo trame
    if(nbm_msk_deep.eq.0) return
    ap=0
    todo=.false.
    todo(1:ndp)=.true.
    call system_clock(t0)
    do i=1,min(ndp,nbm_msk_deep_max)
       call system_clock(now,rate)
       if((now-t0)*1000.ge.int(nbm_msk_deep_own,8)*rate) return
       k=maxloc(dpev,1,todo(1:MDEEP))
       todo(k)=.false.
       call osd128_90(dpllr(1,k),ap,nbm_msk_deep_order,m77,cw,nhard,am)
       if(nhard.lt.0 .or. nhard.ge.30 .or. sum(int(cw)).eq.0) cycle
       am=deep_margin(k,cw,cs,sn)
       if(am.lt.nbm_msk_deep_margin) cycle
       call unpack_keeping_tables(m77,msg,nok)
       if(nok.eq.1) then
          fest=f%fest(dpf(k))
          t=f%t(dpf(k))
          return
       endif
    enddo
  end subroutine nbm_msk_mobile_try

! quanto il messaggio spiega i dati piu' di bit a caso, in nats, meno i 77 bit che lo scelgono
  real function deep_margin(k,cw,cs,sn)
    integer, intent(in) :: k
    integer*1, intent(in) :: cw(128)
    real, intent(in) :: cs(NQ/2),sn(NQ/2)
    integer :: b(144)
    integer, parameter :: s8(8)=(/-1,1,1,1,-1,-1,1,-1/)
    b(1:8)=s8
    b(57:64)=s8
    b(9:56)=2*cw(1:48)-1
    b(65:144)=2*cw(49:128)-1
    deep_margin=evidence(dpz(1,k),dpk0(k),b,cs,sn)-dpev(k)-77*log(2.0)
  end function deep_margin

! logaritmo della verosimiglianza della trama coi bit dati (0 = sconosciuto)
  real function evidence(z,k0,b,cs,sn)
    complex, intent(in) :: z(144)
    integer, intent(in) :: k0,b(144)
    real, intent(in) :: cs(NQ/2),sn(NQ/2)
    real :: v(NQ),u(NQ),ep(NQ),em(NQ),x(NQ/2),p,t
    integer :: j,k
    p=nbm_msk_mobile_sig**2/(2*(8*atan(1.0)/NQ)**2)
    v=1.0/NQ
    evidence=0.
    do j=1,144
       k=mod(k0+j-2,144)+1
       x=max(-40.,min(40.,2/(0.60*0.60)*(real(z(k))*cs+aimag(z(k))*sn)))
       ep(1:NQ/2)=exp(x)
       ep(NQ/2+1:NQ)=1.0/ep(1:NQ/2)
       em(1:NQ/2)=ep(NQ/2+1:NQ)
       em(NQ/2+1:NQ)=ep(1:NQ/2)
       if(j.gt.1) call diffuse(v,p)
       call weight(b(k),ep,em,u)
       v=v*u
       t=max(sum(v),1e-30)
       evidence=evidence+log(t)
       v=v/t
    enddo
  end function evidence

! tiene le MDEEP trame migliori; di una stessa trama gli inizi vicini contano una volta sola
  subroutine deep_keep(z,llr,ev,k0)
    complex, intent(in) :: z(144)
    real, intent(in) :: llr(128),ev
    integer, intent(in) :: k0
    integer :: k,i
    k=0
    do i=1,ndp
       if(dpf(i).eq.apcur .and. abs(dpk0(i)-k0).le.1) k=i
    enddo
    if(k.gt.0) then
       if(ev.le.dpev(k)) return
    else if(ndp.lt.MDEEP) then
       ndp=ndp+1
       k=ndp
    else
       k=minloc(dpev,1)
       if(ev.le.dpev(k)) return
    endif
    dpz(:,k)=z
    dpllr(:,k)=llr
    dpev(k)=ev
    dpk0(k)=k0
    dpf(k)=apcur
  end subroutine deep_keep

  subroutine mobile_frame(c,ic0,pp,cs,sn,msg,nok)
    complex, intent(in) :: c(MNSPM)
    integer, intent(in) :: ic0
    real, intent(in) :: pp(12),cs(NQ/2),sn(NQ/2)
    character*37, intent(out) :: msg
    integer, intent(out) :: nok
    complex :: ct(MNSPM),z(144),cca,ccb
    integer :: npil(144),i,j,k,k0,nbad,nhard,niter
    integer*1 :: dec(77),ap(128),cw(128)
    real :: soft(144),llr(128),ep(NQ,144),em(NQ,144),pred(NQ,144),be(NQ),v(NQ),u(NQ),x(NQ/2)
    real :: sc,p,fl,r,gap,ev,t
    integer, parameter :: s8(8)=(/-1,1,1,1,-1,-1,1,-1/)

    nok=0
    msg=' '
    ct=cshift(c,ic0-1)
! uscita complessa del filtro adattato, riportata sull'asse del bit
    z(1)=(sum(ct(1:6)*pp(7:12))+sum(ct(859:864)*pp(1:6)))*cmplx(0.,-1.)
    z(2)=sum(ct(1:12)*pp)
    do i=2,72
       z(2*i-1)=sum(ct(12*i-17:12*i-6)*pp)*cmplx(0.,-1.)
       z(2*i)=sum(ct(12*i-11:12*i)*pp)
    enddo
! cancello sul sincronismo come oggi (al massimo 4 bit sbagliati su 16), ogni gruppo con la sua fase
    cca=sum(z(1:8)*s8)
    ccb=sum(z(57:64)*s8)
    if(.not.(abs(cca).gt.0.0 .and. abs(ccb).gt.0.0)) return
    nbad=0
    do i=1,8
       if(real(z(i)*conjg(cca))*s8(i).lt.0) nbad=nbad+1
       if(real(z(56+i)*conjg(ccb))*s8(i).lt.0) nbad=nbad+1
    enddo
    if(nbad.gt.4) return

    npil=0
    npil(1:8)=s8
    npil(57:64)=s8
    sc=sqrt(1.49/max(1e-20,sum(abs(z)**2)/144.0))   ! livello fisso di progetto, sigma 0,60 come oggi
    fl=1.0/(0.60*0.60)
    p=nbm_msk_mobile_sig**2/(2*(8*atan(1.0)/NQ)**2)
! la trama e' ciclica, il tempo no: si parte dal primo bit dopo il taglio
    k0=1
    if(ic0.gt.1) k0=nint((MNSPM-ic0+1)/6.0)+1
    if(k0.gt.144) k0=1
    v=1.0/NQ
    ev=0.
    do j=1,144
       k=mod(k0+j-2,144)+1
       x=max(-40.,min(40.,2*fl*sc*(real(z(k))*cs+aimag(z(k))*sn)))
       ep(1:NQ/2,k)=exp(x)
       ep(NQ/2+1:NQ,k)=1.0/ep(1:NQ/2,k)             ! fase opposta: segno opposto
       em(1:NQ/2,k)=ep(NQ/2+1:NQ,k)
       em(NQ/2+1:NQ,k)=ep(1:NQ/2,k)
       if(j.gt.1) call diffuse(v,p)
       pred(:,k)=v
       call weight(npil(k),ep(1,k),em(1,k),u)
       v=v*u
       t=sum(v)
       ev=ev+log(max(t,1e-30))
       v=v/t
    enddo
    be=1.0/NQ
    do j=144,1,-1
       k=mod(k0+j-2,144)+1
       v=pred(:,k)*be
       soft(k)=log(max(sum(v*ep(:,k)),1e-30)/max(sum(v*em(:,k)),1e-30))
       call weight(npil(k),ep(1,k),em(1,k),u)
       be=be*u
       call diffuse(be,p)
       be=be/sum(be)
    enddo
    llr(1:48)=soft(9:56)
    llr(49:128)=soft(65:144)
    if(nbm_msk_ap.ne.0 .and. nhyp.gt.0) then         ! voce 900
       call nbm_msk_ap_match(llr,r,gap,k)
       if(r.gt.apbest) then
          apbest=r
          apgap=gap
          apk=k
          apf=apcur
       endif
    endif
    ap=0
    call bpdecode128_90(llr,ap,10,dec,cw,nhard,niter)
    if(nhard.lt.0 .or. nhard.ge.18) then
       if(nbm_msk_deep.ne.0) call deep_keep(z*sc,llr,ev,k0)
       return
    endif
    call unpack_keeping_tables(dec,msg,nok)
  end subroutine mobile_frame

  subroutine diffuse(v,p)
    real, intent(inout) :: v(NQ)
    real, intent(in) :: p
    real :: w(0:NQ+1)
    w(1:NQ)=v
    w(0)=v(NQ)
    w(NQ+1)=v(1)
    v=(1-2*p)*w(1:NQ)+p*(w(0:NQ-1)+w(2:NQ+1))
  end subroutine diffuse

  subroutine weight(npil,ep,em,u)
    integer, intent(in) :: npil
    real, intent(in) :: ep(NQ),em(NQ)
    real, intent(out) :: u(NQ)
    if(npil.gt.0) then
       u=ep
    else if(npil.lt.0) then
       u=em
    else
       u=0.5*(ep+em)
    endif
  end subroutine weight

! Come in msk144decodeframe, ma su una copia delle tabelle dei nominativi (hash e recenti): quelle vere si leggono soltanto, e
! le righe del decoder di oggi non cambiano per una riga in piu'
  subroutine unpack_keeping_tables(dec,msg,nok)
    use packjt77, only: pack77_state,initialize_pack77_state,unpack77_for_state, &
         calls10,calls12,calls22,ihash22,nzhash,recent_calls,mycall13,dxcall13
    integer*1, intent(in) :: dec(77)
    character*37, intent(out) :: msg
    integer, intent(out) :: nok
    type(pack77_state), save, target :: st           ! una sola: mskrtd gira sotto il lucchetto di nbm_mskrtd_lock.c
    integer :: n3,i3
    character*77 :: c77
    logical :: ok
    nok=0
    msg=' '
    write(c77,'(77i1)') dec
    read(c77(72:77),'(2b3)') n3,i3
    if((i3.eq.0.and.(n3.eq.1.or.n3.eq.3.or.n3.eq.4.or.n3.gt.5)).or.i3.eq.3.or.i3.gt.5) return
    call initialize_pack77_state(st)
    st%calls10=calls10
    st%calls12=calls12
    st%calls22=calls22
    st%recent_calls=recent_calls
    st%ihash22=ihash22
    st%nzhash=nzhash
    st%mycall13=mycall13
    st%dxcall13=dxcall13
    st%mycall13_0=' '                                ! il nominativo proprio entra ogni volta nella copia
    call unpack77_for_state(st,c77,1,msg,ok)
    if(ok .and. msg.ne.' ') nok=1
  end subroutine unpack_keeping_tables
end module nbm_mskmobile

! n: 0 spenta, 1 accesa. ms, own: i due limiti di tempo (0 = non cambiarlo)
subroutine nbm_msk_set_mobile(n,ms,own)
  use nbm_mskmobile
  integer n,ms,own
  nbm_msk_mobile=n
  if(ms.gt.0) nbm_msk_mobile_ms=ms
  if(own.gt.0) nbm_msk_mobile_own=own
end subroutine nbm_msk_set_mobile

integer function nbm_msk_last_mobile()
  use nbm_mskmobile
  nbm_msk_last_mobile=nbm_msk_live_mobile
end function nbm_msk_last_mobile
