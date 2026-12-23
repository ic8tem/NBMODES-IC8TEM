module q65_windows

! IC8TEM-Claude (22/12, voce 564). IC8TEM: «q65 avevo in testa di creare un sistema per abbassare l'ftol al minimo e
! creare un ascolto multiplo di spettro audio spezzettato, di modo che secondo W7GJ ftol minimo assicura profondita' di
! decodifica e maggiori probabilita' di ascolto, ma con un ascolto multiplo sullo spettro possiamo magari aiutare
! nell'ascolto del q65-pileup».
!
! Lo spettro audio si divide in finestre strette affiancate, ognuna col suo F Tol piccolo; ognuna cerca il SUO
! sincronismo e fa i SUOI tentativi, cosi' un segnale debole non perde contro il picco piu' forte del resto della
! banda. Qui ci sono solo i conti (nessuno stato): spettri e media li calcola una volta sola il modulo q65, le finestre
! li leggono. L'ordine, il tempo massimo e le righe decodificate stanno in q65_decode (decode_windows).

  use, intrinsic :: iso_c_binding, only: c_int
  implicit none
  private
  public :: q65_window_plan,q65_flatten,q65_sync_map,q65_map_level,q65_window_peak,q65_window_list, &
       q65_window_s3,q65_align_signal,q65_remove_signal,q65_word_evidence,q65_fine_sync,q65_blank_cells, &
       q65_average_gain,q65_shared_evidence,q65_rival_evidence,q65_word_level,q65_erase_signal
  real, parameter, public :: Q65_REST=3.0     ! energia di troppo nel sincronismo di un segnale letto (q65_remove_signal)

  integer, parameter :: NSTEP=8               ! passi di tempo per simbolo, come nel modulo q65
  integer, parameter :: MAXCELLS=64           ! celle (frequenza, tempo) provate con la lista in una finestra
  integer, parameter :: isync(22) = [1,9,12,13,15,22,23,26,27,33,35, &
       38,46,50,55,60,62,66,69,74,76,85]

  interface
! Mezza larghezza e passo delle finestre: una tabella sola per il decoder e per la grafica (q65_window_plan.h)
     subroutine q65_window_plan_c(period,submode,half_hz,step_hz) bind(C,name='q65_window_plan_c')
       import c_int
       integer(c_int), value :: period,submode
       integer(c_int), intent(out) :: half_hz,step_hz
     end subroutine
  end interface

contains

  subroutine q65_window_plan(period,submode,half_hz,step_hz)
    integer, intent(in) :: period,submode
    integer, intent(out) :: half_hz,step_hz
    integer(c_int) :: h,s
    call q65_window_plan_c(int(period,c_int),int(submode,c_int),h,s)
    half_hz=h
    step_hz=s
  end subroutine

  subroutine q65_flatten(src,iz,jz,use_bin,dst,ok)

! Divide gli spettri per il livello del rumore di ogni bin: poi il rumore vale 1 ovunque, anche col filtro della radio
! non piatto, e si possono confrontare finestre lontane. Il livello e' una media col tetto a 3 volte il livello stesso:
! i segnali forti non lo alzano, altrimenti il debole accanto sparirebbe. Tocca solo i bin con use_bin vero.
    integer, intent(in) :: iz,jz
    real, intent(in) :: src(iz,jz)
    logical, intent(in) :: use_bin(iz)
    real, intent(inout) :: dst(iz,jz)
    logical, intent(out) :: ok
    integer, parameter :: LSM=30
    real :: avg(iz),cap(iz),base(iz),scale,floor
    real*8 :: cum(0:iz),total
    integer :: num(0:iz),i,j,i1,i2,n,ipass
    ok=.false.
    cap=huge(1.0)
    base=0.
    do ipass=1,5
       avg=0.
       do j=1,jz,2                            ! le colonne pari sono interpolate: bastano le dispari
          avg=avg+min(src(:,j),cap)
       enddo
       avg=avg/((jz+1)/2)
       if(ipass.eq.5) exit
       cum(0)=0.d0
       num(0)=0
       do i=1,iz
          cum(i)=cum(i-1)
          num(i)=num(i-1)
          if(.not.use_bin(i)) cycle
          cum(i)=cum(i)+avg(i)
          num(i)=num(i)+1
       enddo
       do i=1,iz
          i1=max(1,i-LSM)
          i2=min(iz,i+LSM)
          n=num(i2)-num(i1-1)
          if(n.gt.0) base(i)=real((cum(i2)-cum(i1-1))/n)
       enddo
       cap=3.0*base
       if(ipass.eq.4) then
          floor=1.e-4*maxval(base)
          if(floor.le.0.) return              ! audio muto
          base=max(base,floor)
          cap=10.0*base
       endif
    enddo
! Il tetto abbassa un poco il livello (6% col rumore di un solo periodo): si corregge con la media di tutta la banda
    total=0.d0
    n=0
    do i=1,iz
       if(.not.use_bin(i)) cycle
       total=total+avg(i)/base(i)
       n=n+1
    enddo
    if(n.eq.0 .or. total.le.0.d0) return
    scale=real(n/total)
    where(use_bin)
       avg=scale/base
    elsewhere
       avg=0.
    end where
    if(all(use_bin)) then
       do j=1,jz
          dst(:,j)=src(:,j)*avg
       enddo
    else
       do j=1,jz
          where(use_bin) dst(:,j)=src(:,j)*avg
       enddo
    endif
    ok=.true.
  end subroutine q65_flatten

  subroutine q65_average_gain(count,n,gain)

! Dove la media e' stata pulita da poco ci sono meno periodi, e il rumore oscilla di piu' che nel resto della banda: li'
! sembrerebbe pieno di segnali. gain(i) = di quanto stringere gli scarti dal livello medio perche' il rumore sia uguale
! ovunque (1 = niente). La media pesa al massimo 4 periodi (q65_average_bins): valgono 1, 2, 3, 4, 4,9, 5,7 ... 7 periodi.
    integer, intent(in) :: n,count(n)
    real, intent(out) :: gain(n)
    real :: looks(0:20)
    integer :: k
    looks(0)=1.0
    do k=1,20
       looks(k)=k
       if(k.gt.4) looks(k)=1.0/(0.5625/looks(k-1)+0.0625)
    enddo
    do k=1,n
       gain(k)=sqrt(looks(min(20,max(0,count(k)))))
    enddo
    gain=gain/maxval(gain)
  end subroutine q65_average_gain

  subroutine q65_sync_map(s,iz,jz,i1,i2,ia,ib,lag1,lag2,j0,map)

! Forza dei 22 simboli di sincronismo per ogni bin e ogni ritardo, meno quella che si aspetta dagli altri 63 simboli
! dello stesso bin (una portante fissa cosi' vale zero). s = spettri normalizzati da q65_flatten.
! Calcola solo i bin i1..i2 di una mappa ia..ib: dopo avere tolto un segnale si rifa' solo il pezzo cambiato.
    integer, intent(in) :: iz,jz,i1,i2,ia,ib,lag1,lag2,j0
    real, intent(in) :: s(iz,jz)
    real, intent(inout) :: map(ia:ib,lag1:lag2)
    real :: tot(max(i1,ia):min(i2,ib),0:NSTEP-1),r
    integer :: ntot(0:NSTEP-1),k,j,lag,n,nd,m,m1,m2
    m1=max(i1,ia)
    m2=min(i2,ib)
    if(m2.lt.m1) return
    do lag=lag1,lag2
       m=modulo(lag-lag1,NSTEP)
       if(lag-lag1.lt.NSTEP) then             ! somma degli 85 simboli a questo ritardo...
          tot(:,m)=0.
          ntot(m)=0
          do k=1,85
             j=NSTEP*(k-1)+1+lag+j0
             if(j.lt.1 .or. j.gt.jz) cycle
             tot(:,m)=tot(:,m)+s(m1:m2,j)
             ntot(m)=ntot(m)+1
          enddo
       else                                   ! ... poi, un simbolo dopo, ne esce uno e ne entra un altro
          j=1+lag-NSTEP+j0
          if(j.ge.1 .and. j.le.jz) then
             tot(:,m)=tot(:,m)-s(m1:m2,j)
             ntot(m)=ntot(m)-1
          endif
          j=NSTEP*84+1+lag+j0
          if(j.ge.1 .and. j.le.jz) then
             tot(:,m)=tot(:,m)+s(m1:m2,j)
             ntot(m)=ntot(m)+1
          endif
       endif
       n=0
       map(m1:m2,lag)=0.
       do k=1,22
          j=NSTEP*(isync(k)-1)+1+lag+j0
          if(j.lt.1 .or. j.gt.jz) cycle
          n=n+1
          map(m1:m2,lag)=map(m1:m2,lag)+s(m1:m2,j)
       enddo
       nd=ntot(m)-n
       if(n.eq.0 .or. nd.le.0) then
          map(m1:m2,lag)=0.
          cycle
       endif
       r=real(n)/nd
       map(m1:m2,lag)=(1.0+r)*map(m1:m2,lag)-r*tot(:,m)
    enddo
  end subroutine q65_sync_map

  subroutine q65_map_level(map,n,ave,rms)

! Media e scarto del rumore nella mappa, senza le celle dei segnali (tre giri con taglio a 3 scarti)
    integer, intent(in) :: n
    real, intent(in) :: map(n)
    real, intent(out) :: ave,rms
    real*8 :: s1,s2
    real :: hi
    integer :: i,m,ipass
    ave=0.
    rms=0.
    hi=huge(hi)
    do ipass=1,3
       s1=0.d0
       s2=0.d0
       m=0
       do i=1,n
          if(map(i).gt.hi) cycle
          m=m+1
          s1=s1+map(i)
          s2=s2+dble(map(i))**2
       enddo
       if(m.lt.10) return
       ave=real(s1/m)
       rms=real(sqrt(max(0.d0,s2/m-(s1/m)**2)))
       hi=ave+3.0*rms
    enddo
  end subroutine q65_map_level

  subroutine q65_window_peak(map,ia,ib,lag1,lag2,i1,i2,mode,ipk,lagpk,peak)

! Picco di sincronismo DELLA finestra i1..i2: solo un massimo vero, non la coda di un segnale della finestra vicina
    integer, intent(in) :: ia,ib,lag1,lag2,i1,i2,mode
    real, intent(in) :: map(ia:ib,lag1:lag2)
    integer, intent(out) :: ipk,lagpk
    real, intent(out) :: peak
    integer :: i,lag,n1,n2
    real :: x
    ipk=0
    lagpk=0
    peak=-1.e30
    do lag=lag1,lag2
       do i=max(i1,ia),min(i2,ib)
          x=map(i,lag)
          if(x.le.peak) cycle
          n1=max(ia,i-mode)
          n2=min(ib,i+mode)
          if(maxval(map(n1:n2,lag)).gt.x) cycle
          peak=x
          ipk=i
          lagpk=lag
       enddo
    enddo
  end subroutine q65_window_peak

  real function word_strength(s,iz,jz,ic,lag,j0,mode,word) result(x)

! Energia di un messaggio noto in una cella: somma sugli 85 simboli, meno il rumore
    integer, intent(in) :: iz,jz,ic,lag,j0,mode,word(63)
    real, intent(in) :: s(iz,jz)
    integer :: k,kd,j,jj,i,n
    x=0.
    n=0
    k=1
    kd=0
    do j=1,85
       i=ic
       if(j.eq.isync(k)) then
          k=min(22,k+1)
       else
          kd=kd+1
          i=ic+mode*(word(kd)+1)
       endif
       jj=NSTEP*(j-1)+1+lag+j0
       if(jj.lt.1 .or. jj.gt.jz .or. i.lt.1 .or. i.gt.iz) cycle
       x=x+s(i,jj)
       n=n+1
    enddo
    x=x-n
  end function word_strength

  subroutine q65_window_list(s,iz,jz,map,ia,ib,lag1,lag2,j0,i1,i2,mode,words,nw1,nw2,ave,rms,zmin, &
       ibest,lagbest,iwbest,zbest)

! Dentro la finestra i1..i2 confronta i messaggi nw1..nw2 della lista con tutti gli 85 simboli, solo nelle celle dove
! il sincronismo sale almeno di zmin scarti sul rumore. zbest = forza del migliore, in scarti del rumore.
    integer, intent(in) :: iz,jz,ia,ib,lag1,lag2,j0,i1,i2,mode,nw1,nw2
    real, intent(in) :: s(iz,jz),map(ia:ib,lag1:lag2),ave,rms,zmin
    integer, intent(in) :: words(63,*)
    integer, intent(out) :: ibest,lagbest,iwbest
    real, intent(out) :: zbest
    integer :: ci(MAXCELLS),cl(MAXCELLS)
    real :: cv(MAXCELLS),table(0:63,63),thr,x,a1,a2,a3
    integer :: jd(63),n,i,lag,k,kd,j,iw,ic,it,nd,low,ld
    ibest=0
    lagbest=0
    iwbest=0
    zbest=0.
    if(nw2.lt.nw1 .or. rms.le.0.) return
    thr=ave+zmin*rms
    n=0
    low=0
    do lag=lag1,lag2
       do i=max(i1,ia),min(i2,ib)
          x=map(i,lag)
          if(x.lt.thr) cycle
          if(lag.gt.lag1) then                ! nel tempo solo i massimi: le celle vicine le guarda l'affinamento
             if(map(i,lag-1).gt.x) cycle
          endif
          if(lag.lt.lag2) then
             if(map(i,lag+1).ge.x) cycle
          endif
          if(n.lt.MAXCELLS) then
             n=n+1
             ci(n)=i
             cl(n)=lag
             cv(n)=x
             low=0
          else
             if(low.eq.0) low=minloc(cv,1)
             if(x.le.cv(low)) cycle
             ci(low)=i
             cl(low)=lag
             cv(low)=x
             low=0
          endif
       enddo
    enddo
    if(n.eq.0) return
    kd=0
    k=1
    do j=1,85
       if(j.eq.isync(k)) then
          k=min(22,k+1)
       else
          kd=kd+1
          jd(kd)=NSTEP*(j-1)+1+j0
       endif
    enddo
    do i=1,n
       ic=ci(i)
       if(ic+64*mode.gt.iz) cycle
       nd=0
       do k=1,63
          j=jd(k)+cl(i)
          if(j.lt.1 .or. j.gt.jz) then
             table(:,k)=0.
          else
             nd=nd+1
             if(mode.eq.1) then
                table(:,k)=s(ic+1:ic+64,j)
             else
                do it=0,63
                   table(it,k)=s(ic+mode*(it+1),j)
                enddo
             endif
          endif
       enddo
       do iw=nw1,nw2
          a1=0.
          a2=0.
          a3=0.
          do k=1,61,3
             a1=a1+table(words(k,iw),k)
             a2=a2+table(words(k+1,iw),k+1)
             a3=a3+table(words(k+2,iw),k+2)
          enddo
          x=cv(i)-ave+a1+a2+a3-nd
          if(x.gt.zbest) then
             zbest=x
             ibest=ic
             lagbest=cl(i)
             iwbest=iw
          endif
       enddo
    enddo
    if(iwbest.eq.0) return
! Affina: la cella vera puo' essere accanto (un passo di frequenza, uno o due di tempo)
    ic=ibest
    ld=lagbest
    zbest=word_strength(s,iz,jz,ic,ld,j0,mode,words(1,iwbest))
    do lag=max(lag1,ld-2),min(lag2,ld+2)
       do i=max(ia,ic-1),min(ib,ic+1)
          if(i.eq.ic .and. lag.eq.ld) cycle
          x=word_strength(s,iz,jz,i,lag,j0,mode,words(1,iwbest))
          if(x.gt.zbest) then
             zbest=x
             ibest=i
             lagbest=lag
          endif
       enddo
    enddo
    zbest=zbest/(rms*sqrt(85.0/(22.0*(1.0+22.0/63.0))))   ! rms della mappa = 22 simboli piu' la correzione dei 63
  end subroutine q65_window_list

  subroutine q65_word_evidence(s,iz,jz,ic,lag,j0,mode,word,looks,gain,data,sync,table)

! Quanto i dati preferiscono QUESTO messaggio, in neper (logaritmo del rapporto di verosimiglianza): data = i 63 simboli
! contro un messaggio qualunque, sync = i 22 di sincronismo. Per ogni simbolo il tono atteso si confronta con la media
! degli altri 63: un messaggio sbagliato supera x neper con probabilita' al massimo exp(-x), anche se in quel punto c'e'
! un segnale forte che dice altro. Rispetto alla verosimiglianza di q65.c (tarata sulla soglia del codice, circa 2 dB
! piu' su) il peso segue la forza vera del segnale: per i segnali della lista vale di piu' quando sono deboli.
! looks = quante misure indipendenti ci sono in una cella (1 = un periodo solo, senza lisciatura), dove gain vale 1.
! gain = q65_average_gain: qui si torna alle energie vere, e contano i periodi che ci sono in questa banda.
! table(v,k) = lo stesso conto per ogni valore v del simbolo k: serve per gli altri messaggi possibili (q65_rival_evidence)
    integer, intent(in) :: iz,jz,ic,lag,j0,mode,word(63)
    real, intent(in) :: s(iz,jz),looks,gain(iz)
    real, intent(out) :: data,sync,table(0:63,63)
    real :: e(0:64),g(0:64),here,snr,w,top,x
    integer :: itone(85),j,jj,k,kd,m,it
    data=0.
    sync=0.
    table=0.
    if(ic.lt.1 .or. ic+64*mode.gt.iz) return
    do m=0,64
       g(m)=1.0/gain(ic+mode*m)
    enddo
    here=looks/maxval(g)**2
    snr=0.
    k=1
    kd=0
    do j=1,85
       it=0
       if(j.eq.isync(k)) then
          k=min(22,k+1)
       else
          kd=kd+1
          it=word(kd)+1
       endif
       itone(j)=it
       jj=NSTEP*(j-1)+1+lag+j0
       if(jj.ge.1 .and. jj.le.jz) snr=snr+(s(ic+mode*it,jj)-1.0)*g(it)
    enddo
    snr=max(0.4/sqrt(here),min(20.0,snr/85.0))
    w=here*snr/(1.0+snr)
    top=min(20.0,60.0/w)
    kd=0
    do j=1,85
       it=itone(j)
       if(it.gt.0) kd=kd+1
       jj=NSTEP*(j-1)+1+lag+j0
       if(jj.lt.1 .or. jj.gt.jz) cycle
       do m=0,64
          e(m)=w*min(top,1.0+(s(ic+mode*m,jj)-1.0)*g(m))
       enddo
       if(it.eq.0) then
          x=e(0)
          sync=sync+x-log((exp(e(0))+sum(exp(e(1:64))))/65.0)
       else
          table(:,kd)=e(1:64)-log(sum(exp(e(1:64)))/64.0)
          data=data+table(it-1,kd)
       endif
    enddo
  end subroutine q65_word_evidence

  real function q65_shared_evidence(table,word) result(x)

! Il limite exp(-x) di q65_word_evidence vale contro un messaggio qualunque, non contro uno che gli assomiglia: due
! messaggi della stessa stazione hanno in comune da 9 a 25 dei 63 simboli, e «K1JT W9XYZ» a -26 dB bastava a dare per
! certo «K1JT W9XYZ RR73» (revisione). Qui la forza delle tre famiglie di cui si conosce solo la parte in comune:
!   gli stessi nominativi con un finale ignoto (un altro locatore);
!   lo stesso che trasmette, con lo stesso finale, ma diretto a un altro (CQ...);
!   lo stesso destinatario e lo stesso finale, ma da un'altra stazione.
! Contano i simboli dell'informazione (i primi 13, 6 bit l'uno: 28+1 bit per nominativo, poi R, 15 bit, tipo); quelli di
! controllo cambiano tutti. Un simbolo a cavallo di due campi conta solo se e' a favore.
    real, intent(in) :: table(0:63,63)
    integer, intent(in) :: word(63)
    real :: v(13),a(3)
    integer :: k
    do k=1,13
       v(k)=table(word(k),k)
    enddo
    a(1)=sum(v(1:9))+max(0.0,v(10))
    a(2)=sum(v(6:13))+max(0.0,v(5))
    a(3)=sum(v(1:4))+sum(v(11:13))+max(0.0,v(5))+max(0.0,v(10))
    x=maxval(a)
    x=x+log(sum(exp(max(-60.0,a-x))))
  end function q65_shared_evidence

  real function q65_rival_evidence(table,word,words,n) result(x)

! Forza, sommata, di tutti i messaggi di words diversi da word, nella stessa cella (vedi q65_shared_evidence)
    integer, intent(in) :: n,word(63),words(63,n)
    real, intent(in) :: table(0:63,63)
    real :: y(n)
    integer :: i,k
    x=-1.e30
    if(n.le.0) return
    do i=1,n
       y(i)=-1.e30
       if(all(words(:,i).eq.word)) cycle
       y(i)=0.
       do k=1,63
          y(i)=y(i)+table(words(k,i),k)
       enddo
    enddo
    x=maxval(y)
    if(x.gt.-1.e29) x=x+log(sum(exp(max(-60.0,y-x))))
  end function q65_rival_evidence

  subroutine q65_window_s3(s,iz,jz,ic,lag,j0,mode,LL,gain,s3)

! Energie vere (gain: vedi q65_average_gain) dei 63 simboli di dati attorno a ic, rumore = 1, con un tetto ai disturbi e
! senza le portanti fisse
    integer, intent(in) :: iz,jz,ic,lag,j0,mode,LL
    real, intent(in) :: s(iz,jz),gain(iz)
    real, intent(out) :: s3(-64:LL-65,63)
    real, parameter :: S3LIM=20.0
    integer, parameter :: NBZAP=15
    integer :: hist(-64:LL-65),ipk(1),i,j,k,n,i1,i2
    s3=0.
    i1=ic+mode-64
    i2=i1+LL-1
    if(i1.lt.1 .or. i2.gt.iz) return
    n=0
    k=1
    hist=0
    do j=1,85
       if(j.eq.isync(k)) then
          k=min(22,k+1)
          cycle
       endif
       n=n+1
       i=NSTEP*(j-1)+1+lag+j0
       if(i.lt.1 .or. i.gt.jz) then
          s3(:,n)=1.0
          cycle
       endif
       s3(:,n)=max(0.0,min(S3LIM,1.0+(s(i1:i2,i)-1.0)/gain(i1:i2)))
       ipk=maxloc(s3(:,n))
       hist(ipk(1)-65)=hist(ipk(1)-65)+1
    enddo
    do i=-64,LL-65
       if(hist(i).gt.NBZAP) s3(i,1:63)=1.0
    enddo
  end subroutine q65_window_s3

  subroutine q65_align_signal(s,iz,jz,lag1,lag2,j0,mode,word,ic,lag)

! La decodifica normale da' frequenza e tempo piu' fini degli spettri: cerca la cella piu' forte li' attorno
    integer, intent(in) :: iz,jz,lag1,lag2,j0,mode,word(63)
    real, intent(in) :: s(iz,jz)
    integer, intent(inout) :: ic,lag
    integer :: i,l,ib,lb
    real :: x,best
    best=-1.e30
    ib=ic
    lb=lag
    do l=max(lag1,lag-2),min(lag2,lag+2)
       do i=max(1,ic-2),min(iz,ic+2)
          x=word_strength(s,iz,jz,i,l,j0,mode,word)
          if(x.le.best) cycle
          best=x
          ib=i
          lb=l
       enddo
    enddo
    ic=ib
    lag=lb
  end subroutine q65_align_signal

  subroutine q65_remove_signal(s,iz,jz,ic,lag,j0,mode,word,nb,rest)

! Toglie dagli spettri normalizzati SOLO le celle di un segnale gia' decodificato (i suoi 85 toni, di cui si conosce il
! posto) e ci mette il livello del rumore: chi trasmette sulle stesse frequenze resta visibile.
! nb = bin puliti a ogni lato del tono: quanti ne occupa davvero (segnale forte, Doppler, deriva), misurati qui.
! I simboli di sincronismo sono uguali per tutti: chi chiama proprio sulla stessa frequenza li ha nelle stesse celle, e
! togliendoli del tutto sparirebbe (revisione). I toni dei dati dicono quanta energia mette il segnale letto: se nel
! sincronismo ce n'e' di piu', oltre l'errore della misura, li' c'e' qualcun altro, e il di piu' resta.
! rest = quanto e' quel di piu', in scarti (da Q65_REST in su conta). Dove il segnale letto ha poca energia uno che gli sta
! accanto si vede bene, e il rumore da solo fa picchi piu' alti: li' ne servono fino a una volta e mezza tanti.
    integer, intent(in) :: iz,jz,ic,lag,j0,mode,word(63)
    real, intent(inout) :: s(iz,jz)
    integer, intent(out) :: nb
    real, intent(out) :: rest
    real :: prof(0:24+4*mode),x,cap,peak,var,z
    real, dimension(-24-4*mode:24+4*mode,-7:7) :: tone,square,sync
    integer, dimension(-24-4*mode:24+4*mode,-7:7) :: ntone,nsync
    integer :: itone(85),n(0:24+4*mode),j,k,l,kd,jj,j1,j2,i1,i2,m,mmax,nt,side
    mmax=24+4*mode
    k=1
    kd=0
    do j=1,85
       if(j.eq.isync(k)) then
          k=min(22,k+1)
          itone(j)=0
       else
          kd=kd+1
          itone(j)=word(kd)+1
       endif
    enddo
    prof=0.
    n=0
    do j=1,85
       jj=NSTEP*(j-1)+1+lag+j0
       if(jj.lt.1 .or. jj.gt.jz) cycle
       do m=0,mmax
          i1=ic+mode*itone(j)-m
          i2=ic+mode*itone(j)+m
          if(i1.lt.1 .or. i2.gt.iz) cycle
          x=min(30.0,s(i1,jj))+min(30.0,s(i2,jj))
          prof(m)=prof(m)+x-2.0
          n(m)=n(m)+2
       enddo
    enddo
    nb=max(1,mode/2)
    do m=nb,mmax                              ! si allarga finche' il profilo resta sopra il rumore
       if(n(m).lt.20) exit
       if(prof(m)/n(m).lt.3.0/sqrt(real(n(m)))) exit
       nb=m
    enddo
    nb=min(nb+1,mmax)
    nt=6
    if(n(0).gt.0) then
       if(prof(0)/n(0).gt.10.0) nt=7
    endif
! Celle del sincronismo e dei dati a confronto, posto per posto attorno al tono. Non contano quelle dove arriva anche il
! simbolo prima o dopo (toni vicini, due simboli di sincronismo di fila); un colpo isolato di un altro conta fino a cap
    tone=0.
    square=0.
    sync=0.
    ntone=0
    nsync=0
    cap=4.0*(1.0+max(0.0,prof(0)/max(1,n(0))))
    do j=1,85
       i1=ic+mode*itone(j)
       if(i1-nb.lt.1 .or. i1+nb.gt.iz) cycle
       do l=-nt,nt
          jj=NSTEP*(j-1)+1+lag+j0+l
          if(jj.lt.1 .or. jj.gt.jz) cycle
          side=j
          if(l.ne.0) side=max(1,min(85,j+sign(1,l)))
          do m=-nb,nb
             if(side.ne.j .and. abs(mode*(itone(side)-itone(j))-m).le.nb) cycle
             x=min(cap,s(i1+m,jj))
             if(itone(j).eq.0) then
                sync(m,l)=sync(m,l)+x
                nsync(m,l)=nsync(m,l)+1
             else
                tone(m,l)=tone(m,l)+x
                square(m,l)=square(m,l)+x*x
                ntone(m,l)=ntone(m,l)+1
             endif
          enddo
       enddo
    enddo
    peak=max(0.1,tone(0,0)/max(1,ntone(0,0))-1.0)
    rest=0.
    do l=-nt,nt
       do m=-nb,nb
          z=0.
          if(nsync(m,l).ge.8 .and. ntone(m,l).ge.20) then
             tone(m,l)=tone(m,l)/ntone(m,l)
             var=max(1.e-3,square(m,l)/ntone(m,l)-tone(m,l)**2)
             sync(m,l)=sync(m,l)/nsync(m,l)-tone(m,l)
             z=sync(m,l)/sqrt(var*(1.0/nsync(m,l)+1.0/ntone(m,l)))
             z=z/(1.5-0.5*max(0.0,min(1.0,(tone(m,l)-1.0)/peak)))
          endif
          if(abs(m).le.mode/2+1) rest=max(rest,z)
          if(z.lt.Q65_REST) sync(m,l)=0.
       enddo
    enddo
    do j=1,85
       i1=max(1,ic+mode*itone(j)-nb)
       i2=min(iz,ic+mode*itone(j)+nb)
       if(i2.lt.i1) cycle
       jj=NSTEP*(j-1)+1+lag+j0
       j1=max(1,jj-nt)
       j2=min(jz,jj+nt)
       do k=j1,j2
          s(i1:i2,k)=1.0
          if(itone(j).eq.0) s(i1:i2,k)=1.0+sync(i1-ic:i2-ic,k-jj)
       enddo
    enddo
  end subroutine q65_remove_signal

  real function q65_word_level(raw,iz,jz,ic,lag,j0,mode,word) result(x)

! Energia media, sopra il rumore = 1, dei 63 simboli di dati di un messaggio in spettri NON normalizzati: dice se un
! messaggio uscito dalla media c'e' anche in questo periodo, o se e' quello di prima
    integer, intent(in) :: iz,jz,ic,lag,j0,mode,word(63)
    real, intent(in) :: raw(iz,jz)
    real :: level
    integer :: j,jj,k,kd,i,n
    x=0.
    n=0
    k=1
    kd=0
    do j=1,85
       if(j.eq.isync(k)) then
          k=min(22,k+1)
          cycle
       endif
       kd=kd+1
       i=ic+mode*(word(kd)+1)
       jj=NSTEP*(j-1)+1+lag+j0
       if(i.lt.1 .or. i.gt.iz .or. jj.lt.1 .or. jj.gt.jz) cycle
       level=row_level(raw,iz,jz,i)
       if(level.le.0.) cycle
       x=x+min(20.0,raw(i,jj)/level)-1.0
       n=n+1
    enddo
    if(n.gt.0) x=x/n
  end function q65_word_level

  real function row_level(raw,iz,jz,i)
! Livello del rumore di un bin: media nel tempo, coi picchi dei segnali tagliati
    integer, intent(in) :: iz,jz,i
    real, intent(in) :: raw(iz,jz)
    row_level=sum(raw(i,1:jz:2))/((jz+1)/2)
    row_level=sum(min(raw(i,1:jz:2),2.5*row_level))/((jz+1)/2)
  end function row_level

  subroutine q65_erase_signal(raw,iz,jz,ic,lag,j0,mode,word,nb)

! «Auto Clear Avg» di un segnale solo: nella media (spettri NON normalizzati) mette al livello del rumore i suoi 85 toni,
! nb bin per lato e un simbolo intero prima e dopo: di un segnale forte resterebbe abbastanza da rileggerlo spostato di
! mezzo secondo al periodo dopo. La somma degli altri, anche di chi gli sta sopra, va avanti
    integer, intent(in) :: iz,jz,ic,lag,j0,mode,word(63),nb
    real, intent(inout) :: raw(iz,jz)
    real :: level(ic-nb:ic+64*mode+nb)
    integer :: j,jj,k,kd,i,it
    level=0.
    do i=max(1,ic-nb),min(iz,ic+64*mode+nb)
       level(i)=row_level(raw,iz,jz,i)
    enddo
    k=1
    kd=0
    do j=1,85
       it=0
       if(j.eq.isync(k)) then
          k=min(22,k+1)
       else
          kd=kd+1
          it=word(kd)+1
       endif
       jj=NSTEP*(j-1)+1+lag+j0
       do i=max(1,ic+mode*it-nb),min(iz,ic+mode*it+nb)
          raw(i,max(1,jj-NSTEP):min(jz,jj+NSTEP))=level(i)
       enddo
    enddo
  end subroutine q65_erase_signal

  subroutine q65_fine_sync(c,npts2,nsps2,f0,jpk,gain,fbin,jshift)

! Frequenza e tempo piu' fini degli spettri, dal segnale nel tempo (c, 6000 campioni/s). Gli spettri hanno un passo di
! frequenza pari alla velocita' di simbolo: un segnale a meta' fra due passi li' perde quasi 4 dB. Prova 5 frequenze
! (quarti di passo attorno a f0) e 3 tempi (un sedicesimo di simbolo attorno al campione jpk) sui 22 simboli di
! sincronismo. Ogni simbolo e' diviso in 16 pezzi gia' sommati: costa come una sola prova.
!  gain = quanto cresce il sincronismo rispetto al centro; fbin = spostamento in passi; jshift = in campioni
    integer, intent(in) :: npts2,nsps2,jpk
    complex, intent(in) :: c(0:npts2-1)
    real, intent(in) :: f0
    real, intent(out) :: gain,fbin
    integer, intent(out) :: jshift
    integer, parameter :: NP=16
    real, parameter :: TWOPI=6.283185307
    complex :: piece(-1:NP),turn(0:NP-1,-2:2),w,wstep,x
    real :: pow(-2:2,-1:1)
    integer :: k,q,j,ja,j1,j2,l,m,best(2)
    do m=-2,2
       do q=0,NP-1
          turn(q,m)=cmplx(cos(TWOPI*0.25*m*(q+0.5)/NP),-sin(TWOPI*0.25*m*(q+0.5)/NP))
       enddo
    enddo
    wstep=cmplx(cos(TWOPI*f0/6000.0),-sin(TWOPI*f0/6000.0))
    pow=0.
    do k=1,22
       ja=jpk+(isync(k)-1)*nsps2
       w=1.0
       do q=-1,NP
          piece(q)=0.
          j1=ja+nint(real(q)*nsps2/NP)
          j2=ja+nint(real(q+1)*nsps2/NP)-1
          do j=j1,j2
             if(j.ge.0 .and. j.lt.npts2) piece(q)=piece(q)+w*c(j)
             w=w*wstep
          enddo
       enddo
       do l=-1,1
          do m=-2,2
             x=sum(turn(:,m)*piece(l:l+NP-1))
             pow(m,l)=pow(m,l)+abs(x)          ! ampiezza, non energia: un tono forte del vicino pesa meno
          enddo
       enddo
    enddo
    best=maxloc(pow)
    m=best(1)-3
    l=best(2)-2
    gain=1.0
    if(pow(0,0).gt.0.) gain=(pow(m,l)/pow(0,0))**2
    fbin=0.25*m
    jshift=nint(real(l)*nsps2/NP)
  end subroutine q65_fine_sync

  subroutine q65_blank_cells(s3,LL,mode,dbin,dsym,word,nb,value)

! Energie dei 63 simboli prese dal segnale nel tempo: mette al livello del rumore le celle dove trasmette un segnale gia'
! letto. dbin, dsym = quanto il segnale letto e' piu' alto in frequenza (passi) e piu' avanti nel tempo (simboli).
    integer, intent(in) :: LL,mode,word(63),nb
    real, intent(inout) :: s3(-64:LL-65,63)
    real, intent(in) :: dbin,dsym,value
    integer :: itone(85),k,kd,j,n,p,ip,i1,i2
    real :: x,part
    k=1
    kd=0
    do j=1,85
       if(j.eq.isync(k)) then
          k=min(22,k+1)
          itone(j)=0
       else
          kd=kd+1
          itone(j)=word(kd)+1
       endif
    enddo
    n=0
    k=1
    do j=1,85
       if(j.eq.isync(k)) then
          k=min(22,k+1)
          cycle
       endif
       n=n+1
       x=j-dsym                                ! dentro questo simbolo ne cadono due dell'altro segnale
       do ip=0,1
          p=floor(x)+ip
          part=1.0-abs(x-p)
          if(p.lt.1 .or. p.gt.85 .or. part.lt.0.1) cycle
          i1=max(-64,nint(dbin)+mode*(itone(p)-1)-nb)
          i2=min(LL-65,nint(dbin)+mode*(itone(p)-1)+nb)
          if(i2.ge.i1) s3(i1:i2,n)=value
       enddo
    enddo
  end subroutine q65_blank_cells

end module q65_windows
