! NBMODES-IC8TEM (30/12, voci 888, 909, 911 e 763, IC8TEM: «Più segnali deboli»; «solo aggiunte»): passaggio in coda alla
! beta8 della fase tardiva, sull'audio già ripulito da tutte le righe trovate. Scritto da noi dalla teoria, niente codice altrui.
!
! La beta8 pesa i bit con il massimo dei moduli su 1, 2 o 3 simboli, un modo per volta. Qui la fase del segnale è una
! grandezza nascosta che cammina a caso da un simbolo all'altro: per ogni simbolo la si tiene su NP valori e la si segue
! avanti e indietro su tutti i 79 simboli (somma-prodotto), sommando sui toni possibili. Se la fase è libera il conto diventa
! la metrica di Bessel ln I0 (voce 888); se è ferma diventa la somma coerente (voce 763). I casi, con piccoli scarti di
! frequenza, si pesano con la verosimiglianza che ciascuno dà ai dati e si uniscono PRIMA della correzione d'errore (voce 911).
! Se la correzione non riesce, quello che ha capito dei bit torna indietro come probabilità dei toni e si riprova.
module nbm_ft8_phase
  implicit none
  private
  integer, parameter :: NN=79,ND=58
  integer, parameter, public :: FP_NP=24            ! valori della fase
  integer, parameter :: NP=FP_NP
  integer, parameter :: NOFF=9                      ! scarti di frequenza provati, -4..4
  integer, parameter :: NW=3                        ! quanto cammina la fase: poco, medio, libera
  integer, parameter :: icos7(0:6)=(/3,1,4,0,6,5,2/)
  integer, parameter :: graymap(0:7)=(/0,1,3,2,5,6,4,7/)
  real, parameter :: SIGW(NW)=(/0.12,0.40,1.10/)    ! rad per simbolo
  integer, parameter :: MAXMIX=4
  integer, parameter :: NA=3                        ! livelli dell'ampiezza, rispetto a quella media: evanescenza
  integer, parameter :: NS=NP*NA
  real, parameter :: LIV(NA)=(/0.40,0.90,1.45/),CAMBIO=0.08   ! probabilita' di cambiare livello a ogni simbolo
  real, parameter :: DISTURBO=4.                    ! voce 913: rumore locale oltre tante volte la media = scarica o portante

  type, public :: fp_signal
     real :: g(NS,0:7,NN)=0.       ! verosimiglianza del tono i con fase p al simbolo k, scalata per simbolo
     real :: gmax(NN)=0.           ! logaritmo della scala tolta
     real :: ampl=0.,snr=0.        ! ampiezza stimata e A**2/sigma**2
     integer :: nmix=0             ! casi tenuti, per la prova dopo la decodifica
     integer :: moff(MAXMIX)=0,mw(MAXMIX)=0
     real :: wmix(MAXMIX)=0.
     real :: ev=0.                 ! logaritmo della verosimiglianza, toni sconosciuti
     integer :: best_w=0,best_off=0
  end type fp_signal

  public :: fp_prepare,fp_bits,fp_margin
contains

  integer function data_symbol(j)
    integer, intent(in) :: j       ! 1..58 -> 1..79
    data_symbol=j+7
    if(j.gt.29) data_symbol=j+14
  end function data_symbol

  subroutine kernel(iw,ker)
    integer, intent(in) :: iw
    real, intent(out) :: ker(-NP/2:NP/2-1)
    integer :: i,m
    real :: d,twopi
    twopi=8.0*atan(1.0)
    do i=-NP/2,NP/2-1
       ker(i)=0.
       do m=-1,1
          d=twopi*(real(i)/NP+m)
          ker(i)=ker(i)+exp(-0.5*(d/SIGW(iw))**2)
       enddo
    enddo
    ker=ker/sum(ker)
  end subroutine kernel

! cs(i,k): spettro complesso del simbolo k al tono i. pesa: i pezzi disturbati contano meno (voce 913); disturbi: ce n'erano
  subroutine fp_prepare(cs,s,pesa,disturbi)
    complex, intent(in) :: cs(0:7,NN)
    type(fp_signal), intent(inout) :: s
    logical, intent(in) :: pesa
    logical, intent(out) :: disturbi
    real :: pn,ps,pt,var,a2,a2s,a2t,ph,twopi,u(NS),v(NP),big
    real :: pw(0:7,NN),vk(0:7,NN),vsimb,vtono,vloc
    complex :: rot(NP)
    integer :: k,b,i,p,n,l,k1
    twopi=8.0*atan(1.0)
    pn=0.; ps=0.; n=0
    do b=0,2
       do i=0,6
          k=36*b+i+1
          ps=ps+sq(cs(icos7(i),k))
          pn=pn+sum(sqv(cs(:,k)))-sq(cs(icos7(i),k))
          n=n+1
       enddo
    enddo
    var=max(pn/(7*n),1.e-12)
    a2s=ps/n-var
    pt=0.
    do k=1,NN
       pt=pt+sum(sqv(cs(:,k)))
    enddo
    a2t=pt/NN-8*var
    a2=0.5*(a2s+max(a2t,0.))
    a2=min(max(a2,0.9*var),60.*var)
    s%ampl=sqrt(a2)
    s%snr=a2/var
    do p=1,NP
       ph=twopi*(p-1)/NP
       rot(p)=cmplx(cos(ph),-sin(ph))
    enddo
! voce 913 (31/12, IC8TEM: disturbi brevi e portanti): dove il rumore supera di molto la media, quel simbolo (scarica, su tutti
! i toni) o quel tono (portante, su 11 simboli) pesa di meno. Con la mediana il segnale stesso non si conta come disturbo;
! 0,80 riporta la mediana alla media. Sotto DISTURBO non cambia niente.
    vk=var
    disturbi=.false.
    do k=1,NN
       pw(:,k)=sqv(cs(:,k))
    enddo
    do k=1,NN
       if(.not.pesa) exit
       vsimb=mediana(pw(:,k),8)/0.80
       k1=max(1,min(k-5,NN-10))
       do i=0,7
          vtono=mediana(pw(i,k1:k1+10),11)/0.80
          vloc=max(vsimb,vtono)
          if(vloc.le.DISTURBO*var) cycle
          vk(i,k)=vloc
          disturbi=.true.
       enddo
    enddo
    do k=1,NN
       big=-1.e30
       do i=0,7
          v=real(cs(i,k)*rot)
          do l=1,NA
             u((l-1)*NP+1:l*NP)=(2.*LIV(l)*s%ampl*v-LIV(l)**2*a2)/vk(i,k)
          enddo
          s%g(:,i,k)=u
          big=max(big,maxval(u))
       enddo
       s%gmax(k)=big
       s%g(:,:,k)=exp(s%g(:,:,k)-big)
    enddo
  contains
    real function mediana(x,m)
      integer, intent(in) :: m
      real, intent(in) :: x(m)
      real :: y(m),h
      integer :: a,c
      y=x
      do a=2,m
         h=y(a); c=a-1
         do while(c.ge.1)
            if(y(c).le.h) exit
            y(c+1)=y(c); c=c-1
         enddo
         y(c+1)=h
      enddo
      mediana=0.5*(y((m+1)/2)+y(m/2+1))
    end function mediana
    real function sq(z)
      complex, intent(in) :: z
      sq=real(z)**2+aimag(z)**2
    end function sq
    function sqv(z) result(r)
      complex, intent(in) :: z(0:7)
      real :: r(0:7)
      r=real(z)**2+aimag(z)**2
    end function sqv
  end subroutine fp_prepare

! verosimiglianza per fase, coi toni pesati con le loro probabilita' (o noti)
  subroutine collapse(s,prior,tones,q)
    type(fp_signal), intent(in) :: s
    real, intent(in) :: prior(0:7,ND)
    integer, intent(in), optional :: tones(NN)
    real, intent(out) :: q(NS,NN)
    integer :: b,i,j,k
    if(present(tones)) then
       do k=1,NN
          q(:,k)=s%g(:,tones(k),k)
       enddo
       return
    endif
    do b=0,2
       do i=0,6
          q(:,36*b+i+1)=s%g(:,icos7(i),36*b+i+1)
       enddo
    enddo
    do j=1,ND
       k=data_symbol(j)
       q(:,k)=0.
       do i=0,7
          q(:,k)=q(:,k)+prior(i,j)*s%g(:,i,k)
       enddo
    enddo
  end subroutine collapse

! spostamento della fase, in passi della griglia, al simbolo k per lo scarto ioff (un passo = 1/5 di giro su 79 simboli ~ 0,05 Hz)
  integer function shift(ioff,k)
    integer, intent(in) :: ioff,k
    shift=modulo(nint(ioff*0.05*0.16*NP*(k-40)),NP)
  end function shift

  subroutine forward(q,ker,ioff,a,ev,keep)
    real, intent(in) :: q(NS,NN),ker(-NP/2:NP/2-1)
    integer, intent(in) :: ioff
    real, intent(out) :: a(NS,NN),ev         ! a(:,k): previsione prima del simbolo k
    logical, intent(in) :: keep
    real :: x(NS),y(NS),t
    integer :: k
    x=1./NS
    ev=0.
    do k=1,NN
       if(keep) a(:,k)=x
       y=x*gira(q(:,k),shift(ioff,k))
       t=max(sum(y),1.e-30)
       ev=ev+log(t)
       y=y/t
       call convolve(y,ker,x)
    enddo
    if(.not.keep) a(:,1)=x
  end subroutine forward

! fase girata di n passi, livello per livello
  function gira(q,n) result(r)
    real, intent(in) :: q(NS)
    integer, intent(in) :: n
    real :: r(NS)
    integer :: l,m,i0
    m=modulo(n,NP)
    do l=0,NA-1
       i0=l*NP
       r(i0+1:i0+NP-m)=q(i0+1+m:i0+NP)
       r(i0+NP-m+1:i0+NP)=q(i0+1:i0+m)
    enddo
  end function gira

! un simbolo dopo: la fase si sposta secondo ker, l'ampiezza puo' passare al livello vicino
  subroutine convolve(y,ker,x)
    real, intent(in) :: y(NS),ker(-NP/2:NP/2-1)
    real, intent(out) :: x(NS)
    real :: yy(1-NP/2:NP+NP/2),z(NP,NA)
    integer :: d,l
    do l=1,NA
       yy(1:NP)=y((l-1)*NP+1:l*NP)
       yy(1-NP/2:0)=yy(NP/2+1:NP)
       yy(NP+1:NP+NP/2)=yy(1:NP/2)
       z(:,l)=0.
       do d=-NP/2,NP/2-1
          if(ker(d).lt.1.e-3) cycle
          z(:,l)=z(:,l)+ker(d)*yy(1+d:NP+d)
       enddo
    enddo
    do l=1,NA
       x((l-1)*NP+1:l*NP)=(1.-CAMBIO)*z(:,l)+0.5*CAMBIO*(z(:,max(l-1,1))+z(:,min(l+1,NA)))
    enddo
  end subroutine convolve

! prior(174): logaritmo del rapporto (1 su 0) gia' saputo per ogni bit; llr: quello nuovo, senza il vecchio dello stesso bit
  subroutine fp_bits(s,pr,llr,scegli)
    type(fp_signal), intent(inout) :: s
    real, intent(in) :: pr(174)
    real, intent(out) :: llr(174)
    logical, intent(in) :: scegli            ! vero: sceglie i casi; falso: tiene quelli di prima
    real :: q(NS,NN),a(NS,NN),b(NS),y(NS),ker(-NP/2:NP/2-1),prior(0:7,ND),pb(0:1,3)
    real :: evs(-NOFF/2:NOFF/2,NW),lt(0:7,ND),w(NS),t,ev,top,tn(0:7),s1,s0,x
    integer :: i,j,k,m,iw,io,ib,i3,loc(2),bit
    do j=1,ND
       do ib=1,3
          x=min(max(pr(3*(j-1)+ib),-12.),12.)
          pb(1,ib)=1./(1.+exp(-x))
          pb(0,ib)=1.-pb(1,ib)
       enddo
       do i3=0,7
          prior(graymap(i3),j)=pb(ibits(i3,2,1),1)*pb(ibits(i3,1,1),2)*pb(ibits(i3,0,1),3)
       enddo
    enddo
    call collapse(s,prior,q=q)
    if(scegli) then
       do iw=1,NW
          call kernel(iw,ker)
          do io=-NOFF/2,NOFF/2
             evs(io,iw)=-1.e30
             if(iw.eq.NW .and. mod(io,4).ne.0) cycle     ! fase libera: lo scarto conta poco
             call forward(q,ker,io,a,evs(io,iw),.false.)
          enddo
       enddo
       top=maxval(evs)
       s%nmix=0
       do m=1,MAXMIX
          loc=maxloc(evs)
          io=loc(1)-1-NOFF/2
          iw=loc(2)
          if(m.gt.1 .and. evs(io,iw).lt.top-3.0) exit
          s%nmix=m
          s%moff(m)=io
          s%mw(m)=iw
          evs(io,iw)=-1.e31
       enddo
       s%best_off=s%moff(1)
       s%best_w=s%mw(1)
    endif
    lt=0.
    s%ev=-1.e30
    do m=1,s%nmix
       call kernel(s%mw(m),ker)
       call forward(q,ker,s%moff(m),a,ev,.true.)
       if(m.eq.1) top=ev
       s%ev=max(s%ev,ev)
       s%wmix(m)=exp(min(ev-top,30.))
       b=1.
       do k=NN,1,-1
          j=0
          if(k.ge.8 .and. k.le.36) j=k-7
          if(k.ge.44 .and. k.le.72) j=k-14
          if(j.gt.0) then
             w=gira(a(:,k)*b,-shift(s%moff(m),k))
             do i=0,7
                tn(i)=sum(w*s%g(:,i,k))
             enddo
             t=max(sum(tn*prior(:,j)),1.e-30)
             lt(:,j)=lt(:,j)+s%wmix(m)*tn/t
          endif
          y=b*gira(q(:,k),shift(s%moff(m),k))
          y=y/max(maxval(y),1.e-30)
          call convolve(y,ker,b)
       enddo
    enddo
    do j=1,ND
       do ib=1,3
          x=min(max(pr(3*(j-1)+ib),-12.),12.)
          s1=1.e-20; s0=1.e-20
          do i3=0,7
             bit=ibits(i3,3-ib,1)
             t=lt(graymap(i3),j)*prior(graymap(i3),j)
             if(bit.eq.1) then
                s1=s1+t
             else
                s0=s0+t
             endif
          enddo
          llr(3*(j-1)+ib)=log(s1/s0)-x
       enddo
    enddo
    llr=min(max(llr,-25.),25.)
  end subroutine fp_bits

! quanto il messaggio trovato spiega i dati piu' di toni a caso, in nats, meno i 77 bit che lo scelgono: sopra 0 e' piu'
! probabile del rumore. Una parola sbagliata che passa il CRC per caso resta sotto.
  real function fp_margin(s,itone)
    type(fp_signal), intent(in) :: s
    integer, intent(in) :: itone(NN)
    real :: q(NS,NN),q0(NS,NN),a(NS,NN),ker(-NP/2:NP/2-1),prior(0:7,ND),e1,e0,ev
    integer :: iw,io
    prior=0.125
    call collapse(s,prior,itone,q)
    call collapse(s,prior,q=q0)
    e1=-1.e30; e0=-1.e30
    do iw=1,NW
       call kernel(iw,ker)
       do io=-NOFF/2,NOFF/2
          if(iw.eq.NW .and. mod(io,4).ne.0) cycle
          call forward(q,ker,io,a,ev,.false.); e1=max(e1,ev)
          call forward(q0,ker,io,a,ev,.false.); e0=max(e0,ev)
       enddo
    enddo
    fp_margin=e1-e0-77*log(2.0)
  end function fp_margin
end module nbm_ft8_phase
