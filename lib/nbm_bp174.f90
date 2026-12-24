! IC8TEM-Claude (24/12, voce 744): il passo «dai controlli ai bit» della BP per la (174,91), comune a
! bpdecode174_91var, decode174_91 e nbm_osd3_174_91.  Stessi risultati, all'ultimo bit, dei cicli che
! sostituisce, tranne la tanh (vedi sotto): stesso ordine dei prodotti e delle somme.  Va piu' veloce perche'
!  - la posizione del controllo fra i 3 di ogni bit si cerca una volta sola (nbm_bp174_slots), non a ogni giro;
!  - il prodotto di «tutti meno uno» riusa la parte iniziale gia' fatta e lavora su 4 controlli alla volta;
!  - tanh e platanh sono senza chiamate e senza salti (vedi nbm_tanhmezzi).
subroutine nbm_bp174_slots(Mn,Nm,nrw,nslot)
  implicit none
  integer, parameter :: N=174, M=83
  integer, intent(in) :: Mn(3,N),Nm(7,M),nrw(M)
  integer, intent(out) :: nslot(7,M)
  integer i,j,kk
  nslot=1
  do j=1,M
    do i=1,nrw(j)
      do kk=1,3
        if(Mn(kk,Nm(i,j)).eq.j) nslot(i,j)=kk
      enddo
    enddo
  enddo
  return
end subroutine nbm_bp174_slots

subroutine nbm_bp174_bits(llr,apmask,tov,zn)
! valore di ogni bit: quello ricevuto piu' i messaggi dei suoi 3 controlli; i bit AP restano com'erano
  implicit none
  integer, parameter :: N=174
  real, intent(in) :: llr(N),tov(3,N)
  integer*1, intent(in) :: apmask(N)
  real, intent(out) :: zn(N)
  integer i
  do i=1,N
    zn(i)=llr(i)
    if(apmask(i).ne.1) zn(i)=llr(i)+((tov(1,i)+tov(2,i))+tov(3,i))
  enddo
  return
end subroutine nbm_bp174_bits

subroutine nbm_bp174_syndrome(zn,Nm,nrw,cw,ncheck)
! decisioni secche e numero di controlli di parita' non soddisfatti
  implicit none
  integer, parameter :: N=174, M=83
  real, intent(in) :: zn(N)
  integer, intent(in) :: Nm(7,M),nrw(M)
  integer*1, intent(out) :: cw(N)
  integer, intent(out) :: ncheck
  integer i,k
  do i=1,N
    cw(i)=merge(1_1,0_1,zn(i).gt.0.)
  enddo
  ncheck=0
  do i=1,M
    k=cw(Nm(1,i))+cw(Nm(2,i))+cw(Nm(3,i))+cw(Nm(4,i))+cw(Nm(5,i))+cw(Nm(6,i))
    if(nrw(i).eq.7) k=k+cw(Nm(7,i))
    ncheck=ncheck+iand(k,1)
  enddo
  return
end subroutine nbm_bp174_syndrome

subroutine nbm_bp174_checks(Nm,nrw,nslot,zn,tov)
  implicit none
  integer, parameter :: N=174, M=83, MV=84        ! MV: multiplo di 4, per i calcoli a 4 alla volta
  integer, intent(in) :: Nm(7,M),nrw(M),nslot(7,M)
  real, intent(in) :: zn(N)
  real, intent(inout) :: tov(3,N)
  real t(MV,7),y(MV,7),p(MV),q(MV),x,z,w
  integer i,j,l

! dai bit ai controlli: ogni bit toglie quello che aveva ricevuto da quel controllo
  t=0.
  do j=1,M
    do i=1,nrw(j)
      t(j,i)=-(zn(Nm(i,j))-tov(nslot(i,j),Nm(i,j)))
    enddo
  enddo
  call nbm_tanhmezzi(t,7*MV)
  do j=1,M
    if(nrw(j).eq.6) t(j,7)=1.                     ! il posto vuoto non cambia il prodotto
  enddo

! dai controlli ai bit: prodotto di tutti gli altri, nell'ordine 1..7, poi platanh (lib/platanh.f90) senza salti
  p=-1.
  do i=1,7
    q=p
    do l=i+1,7
      q=q*t(:,l)
    enddo
    p=p*t(:,i)
    do j=1,MV
      x=q(j)
      z=abs(x)
      w=merge((z-0.9914)/0.0012,7.0,z.le.0.9998)
      w=merge((z-0.8378)/0.0524,w,z.le.0.9951)
      w=merge((z-0.4064)/0.322,w,z.le.0.9217)
      w=merge(z/0.83,w,z.le.0.664)
      y(j,i)=2*sign(w,x)
    enddo
  enddo
  do j=1,M
    do i=1,nrw(j)
      tov(nslot(i,j),Nm(i,j))=y(j,i)
    enddo
  enddo
  return
end subroutine nbm_bp174_checks

subroutine nbm_tanhmezzi(v,n)
! v=tanh(v/2) per un vettore, senza salti e senza chiamate: gcc ne fa 2 alla volta anche con la sola SSE2.
! tanh(a/2)=e/(e+2) con e=expm1(a), calcolata in doppia precisione e arrotondata a singola.  La tanhf di
! Windows non e' arrotondata al meglio e cambia con la versione di Windows: qui il risultato e' lo stesso
! dappertutto e differisce da quella al massimo di 1 sull'ultima cifra, in meno dell'1 % dei casi.
  use iso_fortran_env, only: int64,real64
  implicit none
  integer, intent(in) :: n
  real, intent(inout) :: v(n)
  real(real64), parameter :: magico=6755399441055744.0_real64   ! 1,5*2**52: arrotonda all'intero piu' vicino
  real(real64) a,q,r,p,p2,e
  integer(int64) k
  integer i
  do i=1,n
    a=min(abs(real(v(i),real64)),40.0_real64)
    q=a*1.4426950408889634_real64+magico
    k=transfer(q,k)
    r=a-(q-magico)*0.6931471805599453_real64
    p=((((((((((r/39916800+1/3628800.0_real64)*r+1/362880.0_real64)*r+1/40320.0_real64)*r            &
         +1/5040.0_real64)*r+1/720.0_real64)*r+1/120.0_real64)*r+1/24.0_real64)*r+1/6.0_real64)*r     &
         +0.5_real64)*r+1)*r
    p2=transfer(shiftl(k+1023_int64,52),p2)
    e=p2*p+(p2-1)
    v(i)=sign(real(e/(e+2)),v(i))
  enddo
  return
end subroutine nbm_tanhmezzi
