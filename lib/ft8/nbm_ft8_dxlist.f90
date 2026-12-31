! NBMODES-IC8TEM (31/12, voce 914, IC8TEM: «Sì, se molto sicura»): DX in QSO, confronto diretto fra il segnale e le risposte
! che può mandarmi: rapporto, R+rapporto, RRR, RR73, 73. Il locatore del DX non serve (la a8 di WSJT-X lo vuole). Scritto da
! noi sopra il passaggio a fase seguita (nbm_ft8_phase.f90), niente codice altrui.
!
! Qui non si decodifica: si chiede quale fra circa 125 messaggi spiega meglio il segnale, vicino alla frequenza RX.
! 1. Somma delle potenze sui toni di ogni messaggio, per ogni ritardo (passi di 40 ms) e frequenza (1/4 di tono).
! 2. I migliori si riprovano con la fase seguita. forza = quanto il messaggio spiega il segnale meglio di toni a caso (nats).
!    I toni di sincronismo contano uguale da tutte e due le parti: un'altra stazione FT8 nello stesso punto non aiuta.
! 3. stacco = quanto il messaggio scelto supera il secondo.
! Le soglie vengono dalle misure: docs/STUDIO-914-RISPOSTE-DX-FT8.md
module nbm_ft8_dxlist
  use nbm_ft8_phase
  use packjt77, only: pack77_state
  use decoder_engine_types, only: ft8_signal_evidence
  implicit none
  private
  integer, parameter :: NN=79,NF=3,NTOP=8,MAXH=330
  type, public :: dx_result
     character(len=37) :: msg=' '
     real :: forza=-999.,stacco=0.,freq=0.,dt=0.,snr=-30.   ! dt come nel decoder: 0,5 = inizio nominale
     integer :: itone(NN)=0
     integer*1 :: bits(77)=0
     integer :: nhyp=0,posto=0
     type(ft8_signal_evidence) :: evidence
     real :: potenza=0.                 ! parte della potenza sui toni del messaggio: 1/8 = rumore
  end type dx_result
  ! soglie sul voto, il minore fra forza e stacco
  real, public :: dx_limite=15.,dx_sicura=30.
  ! ricerca, cambiata solo dal banco
  real, public :: dx_tmin=-1.0,dx_tmax=1.5
  real, public :: dx_colpo=3.
  integer, public :: dx_prove=NTOP          ! quanti dei migliori si riprovano con la fase
  public :: dx_compare,dx_pass
contains

! esito: 0 niente, 1 al limite («?», solo da guardare), 2 sicura (puo' mandare avanti il QSO). noti e hz: le righe gia' lette
! nel periodo e la loro frequenza
  subroutine dx_pass(dd,nfqso,mycall,hiscall,noti,hz,codec,r,esito)
    use decoder_engine_types, only: engine_payload_hypothesis
    real, intent(in) :: dd(180000),hz(:)
    integer, intent(in) :: nfqso
    character(len=12), intent(in) :: mycall,hiscall
    character(len=37), intent(in) :: noti(:)
    type(pack77_state), pointer, intent(in) :: codec
    type(dx_result), intent(out) :: r
    integer, intent(out) :: esito
    real :: voto
    integer :: i
    logical :: altrove
    esito=0
    altrove=.false.
    if(len_trim(mycall).lt.3 .or. len_trim(hiscall).lt.3 .or. nfqso.lt.100) return
    do i=1,size(noti)
       if(.not.trasmette(noti(i),hiscall)) cycle
       if(abs(hz(i)-nfqso).lt.10. .or. parola(noti(i),1).eq.mycall) return   ! il DX e' gia' letto qui, o la sua risposta
       altrove=.true.                      ! una DXpedition con piu' segnali: per me solo da guardare
    enddo
    call dx_compare(dd,nfqso,mycall,hiscall,codec,r)
    voto=min(r%forza,r%stacco)
    if(voto.lt.dx_limite) return
    esito=1
    if(voto.ge.dx_sicura .and. .not.altrove) esito=2
    r%evidence%payload77=r%bits
    r%evidence%tones=int(r%itone,kind(r%evidence%tones))
    r%evidence%payload_origin=engine_payload_hypothesis
    r%evidence%has_tones=1
    r%evidence%has_waveform_start=1
    r%evidence%waveform_start_seconds=r%dt
    r%evidence%method=9
  end subroutine dx_pass

! la parola n del messaggio, senza < >
  function parola(msg,n) result(w)
    character(len=*), intent(in) :: msg
    integer, intent(in) :: n
    character(len=12) :: w
    integer :: i,k,m
    w=' '; k=1; m=0
    do i=1,len_trim(msg)
       if(msg(i:i).eq.' ') then
          if(i.gt.1) then
             if(msg(i-1:i-1).ne.' ') k=k+1
          endif
          if(k.gt.n) return
       else if(k.eq.n .and. msg(i:i).ne.'<' .and. msg(i:i).ne.'>' .and. m.lt.12) then
          m=m+1; w(m:m)=msg(i:i)
       endif
    enddo
  end function parola

! vero se il messaggio e' trasmesso da call: seconda parola, terza nei CQ direzionali, quarta nelle righe doppie
  logical function trasmette(msg,call)
    character(len=*), intent(in) :: msg,call
    trasmette=parola(msg,2).eq.call
    if(trasmette) return
    if(parola(msg,1).eq.'CQ') trasmette=parola(msg,3).eq.call
    if(parola(msg,2).eq.'RR73;') trasmette=parola(msg,4).eq.call
  end function trasmette

  subroutine dx_compare(dd,nfqso,mycall,hiscall,codec,r)
    real, intent(in) :: dd(180000)
    integer, intent(in) :: nfqso
    character(len=12), intent(in) :: mycall,hiscall
    type(pack77_state), pointer, intent(in) :: codec
    type(dx_result), intent(out) :: r
    character(len=37) :: msgs(MAXH)
    integer :: tones(NN,MAXH),nh,i,j,k,m,it,i0,ntop1,i1,i2,ih,ifr
    integer*1 :: bits(77,MAXH)
    complex :: cd(0:3199),cs(0:7,NN)
    real :: p(0:7,NN),tot,x,best(NTOP),f1,xf,xt,forza(MAXH),l
    integer :: bh(NTOP),bi(NTOP),bf(NTOP)
    logical :: newdat,dist
    type(fp_signal), save :: s,sm
    complex :: migliori(0:7,NN)
    call risposte(mycall,hiscall,codec,msgs,tones,bits,nh)
    r%nhyp=nh
    if(nh.eq.0) return
    f1=nfqso
    newdat=.true.
    call ft8_downsample(dd,newdat,f1,cd)
    best=0.; bh=0; bi=0; bf=0
    i1=nint((dx_tmin+0.5)*200.); i2=nint((dx_tmax+0.5)*200.)
    do ifr=-NF,NF
       do i0=i1,i2,8
          call spettri(cd,i0,ifr*1.5625,cs)
          p=real(cs)**2+aimag(cs)**2
          tot=sum(p)
          if(tot.le.0.) cycle
          do j=1,nh
             x=0.
             do k=1,NN
                x=x+p(tones(k,j),k)
             enddo
             x=x/tot
             if(x.le.best(NTOP)) cycle
             call metti(x,j,i0,ifr)
          enddo
       enddo
    enddo
    ntop1=min(count(bh.gt.0),dx_prove)
    do m=1,ntop1
       ih=bh(m)
       call affina(cd,tones(:,ih),bi(m),bf(m)*1.5625,it,xf,cs)
       call fp_prepare(cs,s,.true.,dist)
       l=fp_margin(s,tones(:,ih))+77.*log(2.0)
       if(l.le.r%forza) cycle
       r%forza=l; r%posto=m; r%potenza=best(m)
       r%msg=msgs(ih); r%itone=tones(:,ih); r%bits=bits(:,ih)
       r%freq=f1+xf; xt=(it-1)*0.005; r%dt=xt
       r%snr=rapporto(cs,tones(:,ih))
       migliori=cs; sm=s
    enddo
    if(r%forza.lt.0.) return
! il secondo: gli altri messaggi nello stesso punto, prima con le potenze, poi i due migliori con la fase
    p=real(migliori)**2+aimag(migliori)**2
    do j=1,nh
       forza(j)=0.
       do k=1,NN
          forza(j)=forza(j)+p(tones(k,j),k)
       enddo
    enddo
    where(msgs(1:nh).eq.r%msg) forza(1:nh)=-1.
    x=-999.
    do i=1,2
       j=maxloc(forza(1:nh),1)
       if(forza(j).lt.0.) exit
       x=max(x,fp_margin(sm,tones(:,j))+77.*log(2.0))
       forza(j)=-1.
    enddo
    r%stacco=r%forza-x
  contains
    subroutine metti(x,j,i0,ifr)
      real, intent(in) :: x
      integer, intent(in) :: j,i0,ifr
      integer :: a,q
      a=NTOP
      do q=1,NTOP                             ! lo stesso messaggio una volta sola, nel suo punto migliore
         if(bh(q).eq.j) then
            if(best(q).ge.x) return
            a=q
            exit
         endif
      enddo
      do while(a.gt.1)
         if(best(a-1).ge.x) exit
         best(a)=best(a-1); bh(a)=bh(a-1); bi(a)=bi(a-1); bf(a)=bf(a-1)
         a=a-1
      enddo
      best(a)=x; bh(a)=j; bi(a)=i0; bf(a)=ifr
    end subroutine metti
  end subroutine dx_compare

! i messaggi possibili, scritti come nella a8 (getmsg), senza CQ e locatore e coi rapporti fra -30 e +30
  subroutine risposte(mycall,hiscall,codec,msgs,tones,bits,nh)
    use ft8_a7, only: getmsg
    use ft8_codec_context, only: genft8_for_state
    use packjt77, only: ihashcall,save_hash_call_for_state
    character(len=12), intent(in) :: mycall,hiscall
    type(pack77_state), pointer, intent(in) :: codec
    character(len=37), intent(out) :: msgs(MAXH)
    integer, intent(out) :: tones(NN,MAXH),nh
    integer*1, intent(out) :: bits(77,MAXH)
    character(len=37) :: msg,sent
    character(len=12) :: my,his
    character(len=13) :: c13,prima
    integer :: n10,n12,n22
    character(len=6) :: nogrid
    integer :: i,i3,n3,j
    nh=0
    if(len_trim(mycall).lt.3 .or. len_trim(hiscall).lt.3 .or. mycall.eq.hiscall) return
    my=mycall; his=hiscall; nogrid=' '
! fra < > c'e' solo un codice corto (hash): qui valgono i due nominativi del QSO. Il mio non entra mai nella tabella
! (save_hash_call_core) e senza di lui RRR, RR73 e 73 di un nominativo speciale tornavano «<...>»: si mette solo qui
    c13=his
    call save_hash_call_for_state(codec,c13,n10,n12,n22)
    c13=my
    call save_hash_call_for_state(codec,c13,n10,n12,n22)
    n12=ihashcall(c13,12)
    prima=codec%calls12(n12)
    codec%calls12(n12)=c13
    do i=2,411
       if(i.eq.5 .or. i.eq.6 .or. i.eq.207 .or. i.eq.208) cycle
       if(i.ge.7 .and. i.le.206) then
          if(abs(-50+(i-7)/2).gt.30) cycle
       endif
       call getmsg(i,my,his,nogrid,msg)
       if(len_trim(msg).eq.0) cycle
       if(nh.ge.MAXH) exit
       call genft8_for_state(codec,msg,i3,n3,sent,bits(:,nh+1),tones(:,nh+1))
       if(sent.ne.msg .or. index(sent,'<...>').gt.0) cycle   ! non si scrive in un messaggio standard
       do j=1,nh
          if(all(tones(:,j).eq.tones(:,nh+1))) exit
       enddo
       if(j.le.nh) cycle
       nh=nh+1
       msgs(nh)=sent
! alcuni programmi mandano RR73 scritto come locatore (RR73 e' anche un quadrato): stesso testo, altri bit
       if(index(sent,' RR73').gt.0 .and. i3.eq.1 .and. nh.lt.MAXH) then
          bits(:,nh+1)=bits(:,nh)
          do j=0,14
             bits(74-j,nh+1)=int(ibits(32373,j,1),1)
          enddo
          call get_ft8_tones_from_77bits(bits(:,nh+1),tones(:,nh+1))
          nh=nh+1
          msgs(nh)=sent
       endif
    enddo
    codec%calls12(n12)=prima
  end subroutine risposte

! spettri dei 79 simboli dal campione i0, con la frequenza spostata di df Hz
  subroutine spettri(cd,i0,df,cs)
    complex, intent(in) :: cd(0:3199)
    integer, intent(in) :: i0
    real, intent(in) :: df
    complex, intent(out) :: cs(0:7,NN)
    complex :: c(32),w(32),giro
    real :: ph
    integer :: i,k
    do i=1,32
       ph=-6.2831853*df*0.005*(i-1)
       w(i)=cmplx(cos(ph),sin(ph))
    enddo
    do k=1,NN
       i=i0+(k-1)*32
       if(i.lt.0 .or. i+31.gt.2811) then
          cs(:,k)=0.
          cycle
       endif
       c=cd(i:i+31)*w
       call four2a(c,32,1,-1,1)
       ph=-6.2831853*mod(df*0.16*(k-1),1.0)
       giro=cmplx(cos(ph),sin(ph))
       cs(:,k)=c(1:8)*giro*1.e-3
    enddo
    call limita(cs)
  end subroutine spettri

! un colpo forte e breve (scarica, inizio o fine di un altro segnale) raccoglieva da solo quasi tutta la potenza e faceva
! perdere segnali a -10 dB: nessun simbolo conta piu' di dx_colpo volte quello mediano
  subroutine limita(cs)
    complex, intent(inout) :: cs(0:7,NN)
    real :: e(NN),y(NN),h,m
    integer :: a,c,n
    do a=1,NN
       e(a)=sum(real(cs(:,a))**2+aimag(cs(:,a))**2)
    enddo
    n=0
    do a=1,NN
       if(e(a).le.0.) cycle                  ! simboli fuori dall'audio
       h=e(a); c=n; n=n+1
       do while(c.ge.1)
          if(y(c).le.h) exit
          y(c+1)=y(c); c=c-1
       enddo
       y(c+1)=h
    enddo
    if(n.lt.20) return
    m=dx_colpo*y((n+1)/2)
    do a=1,NN
       if(e(a).gt.m) cs(:,a)=cs(:,a)*sqrt(m/e(a))
    enddo
  end subroutine limita

! ritardo e frequenza fini, coi toni del messaggio in prova: potenza coerente su gruppi di 8 simboli
  subroutine affina(cd,tone,i0,df0,it,xf,cs)
    complex, intent(in) :: cd(0:3199)
    integer, intent(in) :: tone(NN),i0
    real, intent(in) :: df0
    integer, intent(out) :: it
    real, intent(out) :: xf
    complex, intent(out) :: cs(0:7,NN)
    complex :: z(NN),t
    real :: x,xm,d,ph
    integer :: k,j,jm,i
    xm=-1.; it=i0
    do i=i0-6,i0+6,2
       call spettri(cd,i,df0,cs)
       x=0.
       do k=1,NN
          x=x+real(cs(tone(k),k))**2+aimag(cs(tone(k),k))**2
       enddo
       if(x.gt.xm) then
          xm=x; it=i
       endif
    enddo
    call spettri(cd,it,df0,cs)
    do k=1,NN
       z(k)=cs(tone(k),k)
    enddo
    xm=-1.; jm=0
    do j=-12,12
       d=0.1*j
       x=0.; t=0.
       do k=1,NN
          ph=-6.2831853*mod(d*0.16*k,1.0)
          t=t+z(k)*cmplx(cos(ph),sin(ph))
          if(mod(k,8).eq.0 .or. k.eq.NN) then
             x=x+real(t)**2+aimag(t)**2
             t=0.
          endif
       enddo
       if(x.gt.xm) then
          xm=x; jm=j
       endif
    enddo
    xf=df0+0.1*jm
    call spettri(cd,it,xf,cs)
  end subroutine affina

! S/N in 2500 Hz: potenza sui toni del messaggio contro quella sugli altri
  real function rapporto(cs,tone)
    complex, intent(in) :: cs(0:7,NN)
    integer, intent(in) :: tone(NN)
    real :: ps,pt,a
    integer :: k
    ps=0.; pt=0.
    do k=1,NN
       a=real(cs(tone(k),k))**2+aimag(cs(tone(k),k))**2
       ps=ps+a
       pt=pt+sum(real(cs(:,k))**2+aimag(cs(:,k))**2)-a
    enddo
    a=7.*ps/max(pt,1.e-20)-1.
    rapporto=min(max(10.*log10(max(a,1.e-3))-26.0,-30.),30.)
  end function rapporto
end module nbm_ft8_dxlist
