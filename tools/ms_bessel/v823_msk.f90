! SPDX-License-Identifier: GPL-3.0-or-later
! Voce 823, SOLO BANCO: passata aggiuntiva MSK144 con demodulatori diversi. Candidati, sincronismo e medie di 2-7 trame sono
! gli stessi di msk144spd e mskrtd (copiati); cambia solo come si ricavano i 144 valori dei bit dalla trama.
!  1 = come oggi (controllo: non deve aggiungere niente)
!  2 = coerente, ma la fase gira diritta da un gruppo di sincronismo all'altro
!  3 = Bessel: log I0(L|S+z|)-log I0(L|S-z|), S = i 16 bit di sincronismo
!  4 = fase libera di muoversi piano (0,05 rad per bit): somma su tutte le fasi, cioe' la Bessel estesa a tutta la trama
!  5 = come 4, fase piu' mossa (0,12 rad per bit)
!  6 = come 4 ma senza usare i bit di sincronismo: prova della teoria (deve dare zero)
subroutine v823_frame(ct,ic0,kind,msg,nok)
  use packjt77
  parameter (NSPM=864,NQ=32)
  complex ct(NSPM),z(144),cca,ccb,s,zz
  character*37 msg
  character*77 c77
  integer*1 dec(77),ap(128),cw(128)
  integer s8(8),npil(144),ord(144)
  real pp(12),soft(144),llr(128),x(NQ),cs(NQ),sn(NQ),al(NQ,0:144),be(NQ),t(NQ),u(NQ)
  real a1,a2,ph,p
  logical ok
  common/v823c/nldpc,zmax6
  data s8/-1,1,1,1,-1,-1,1,-1/

  nok=0
  msg=' '
  pi=4.0*atan(1.0)
  do i=1,12
     pp(i)=sin((i-1)*pi/12.0)
  enddo
! z(k): uscita complessa del filtro adattato, riportata sull'asse del bit
  z(1)=sum(ct(1:6)*pp(7:12))+sum(ct(859:864)*pp(1:6))
  z(1)=z(1)*cmplx(0.,-1.)
  z(2)=sum(ct(1:12)*pp)
  do i=2,72
     z(2*i-1)=sum(ct(1+(i-1)*12-6:1+(i-1)*12+5)*pp)*cmplx(0.,-1.)
     z(2*i)=sum(ct(7+(i-1)*12-6:7+(i-1)*12+5)*pp)
  enddo
  npil=0
  npil(1:8)=s8
  npil(57:64)=s8
  cca=sum(z(1:8)*s8)
  ccb=sum(z(57:64)*s8)
  s=cca+ccb
  if(abs(s).le.0.0 .or. abs(cca).le.0.0 .or. abs(ccb).le.0.0) return

  if(kind.le.2) then
     ph=atan2(aimag(s),real(s))
     slope=0.
     if(kind.eq.2) then
        zz=ccb*conjg(cca)
        slope=atan2(aimag(zz),real(zz))/56.0
        ph=atan2(aimag(cca),real(cca))-4.5*slope
     endif
     do k=1,144
        q=ph
        if(kind.eq.2) then
           q=ph+slope*k
! bit fisicamente prima del taglio della trama: la fase prosegue all'indietro
           kk=nint((NSPM-ic0+2-1)/6.0)+1
           if(ic0.gt.1 .and. k.ge.kk) q=ph+slope*(k-144)
        endif
        soft(k)=real(z(k)*cmplx(cos(q),-sin(q)))
     enddo
  else
     sc=sqrt(1.49/max(1e-20,sum(abs(z)**2)/144.0))   ! livello fisso di progetto, sigma 0,60 come oggi
     z=z*sc
     s=s*sc
     fl=1.0/(0.60*0.60)
     if(kind.eq.3) then
        do k=1,144
           soft(k)=v823_li0(2*fl*abs(s+z(k)))-v823_li0(2*fl*abs(s-z(k)))
        enddo
     else
        step=2*pi/NQ
        sig=0.05
        if(kind.eq.5) sig=0.12
        p=sig*sig/(2*step*step)
        do i=1,NQ
           cs(i)=cos((i-1)*step)
           sn(i)=sin((i-1)*step)
        enddo
! ordine nel tempo vero: si parte dal primo bit dopo il taglio della trama
        k0=1
        if(ic0.gt.1) k0=nint((NSPM-ic0+1)/6.0)+1
        if(k0.gt.144) k0=1
        do j=1,144
           ord(j)=mod(k0+j-2,144)+1
        enddo
        al(:,0)=1.0/NQ
        do j=1,144
           k=ord(j)
           x=2*fl*(real(z(k))*cs+aimag(z(k))*sn)
           t=al(:,j-1)
           if(j.gt.1) t=(1-2*p)*al(:,j-1)+p*(cshift(al(:,j-1),1)+cshift(al(:,j-1),-1))
           if(npil(k).ne.0 .and. kind.ne.6) then
              u=exp(npil(k)*x)
           else
              u=0.5*(exp(x)+exp(-x))
           endif
           t=t*u
           al(:,j)=t/sum(t)
        enddo
        be=1.0/NQ
        do j=144,1,-1
           k=ord(j)
           x=2*fl*(real(z(k))*cs+aimag(z(k))*sn)
           t=al(:,j-1)
           if(j.gt.1) t=(1-2*p)*al(:,j-1)+p*(cshift(al(:,j-1),1)+cshift(al(:,j-1),-1))
           a1=sum(t*be*exp(x))
           a2=sum(t*be*exp(-x))
           soft(k)=log(max(a1,1e-30)/max(a2,1e-30))
           if(npil(k).ne.0 .and. kind.ne.6) then
              u=exp(npil(k)*x)
           else
              u=0.5*(exp(x)+exp(-x))
           endif
           t=be*u
           t=(1-2*p)*t+p*(cshift(t,1)+cshift(t,-1))
           be=t/sum(t)
        enddo
        if(kind.eq.6) zmax6=max(zmax6,maxval(abs(soft)))
     endif
  endif

! cancello sul sincronismo: come oggi (4 errori al massimo su 16); per 2-5 ogni gruppo con la sua fase
  nbad=0
  do i=1,8
     if(kind.eq.1) then
        if(soft(i)*s8(i).lt.0) nbad=nbad+1
        if(soft(56+i)*s8(i).lt.0) nbad=nbad+1
     else
        if(real(z(i)*conjg(cca))*s8(i).lt.0) nbad=nbad+1
        if(real(z(56+i)*conjg(ccb))*s8(i).lt.0) nbad=nbad+1
     endif
  enddo
  if(nbad.gt.4) return
  if(kind.le.2) then
     sav=sum(soft)/144
     ssig=sqrt(max(1e-20,sum(soft*soft)/144-sav*sav))
     soft=2.0*soft/ssig/(0.60*0.60)
  endif
  llr(1:48)=soft(9:56)
  llr(49:128)=soft(65:144)
  ap=0
  nldpc=nldpc+1
  call bpdecode128_90(llr,ap,10,dec,cw,nhard,niter)
  if(nhard.ge.0 .and. nhard.lt.18) then
     write(c77,'(77i1)') dec
     read(c77(72:77),'(2b3)') n3,i3
     if((i3.eq.0.and.(n3.eq.1.or.n3.eq.3.or.n3.eq.4.or.n3.gt.5)).or.i3.eq.3.or.i3.gt.5) return
     call unpack77(c77,1,msg,ok)
     if(ok) nok=1
  endif
end subroutine v823_frame

real function v823_li0(x)
  real x,y
  if(x.lt.3.75) then
     y=(x/3.75)**2
     v823_li0=log(1.0+y*(3.5156229+y*(3.0899424+y*(1.2067492+y*(0.2659732+y*(0.0360768+y*0.0045813))))))
  else
     y=3.75/x
     v823_li0=x-0.5*log(x)+log(0.39894228+y*(0.01328592+y*(0.00225319+y*(-0.00157565+y*(0.00916281   &
          +y*(-0.02057706+y*(0.02635537+y*(-0.01647633+y*0.00392377))))))))
  endif
end function v823_li0

! un blocco da 7168 campioni come mskrtd; kinds(k)=1: prova il demodulatore k. msgs(k) = messaggio trovato (vuoto = niente)
subroutine v823_block(id2,ntol,nrx,kinds,msgs,nld,z6)
  parameter (NZ=7168,NSPM=864,NFFT1=8192,NK=6)
  integer*2 id2(NZ)
  integer kinds(NK),nld,iav8(8,4),npk(10),nav(3,6),mask(3),nstart(5),todo(NK)
  character*37 msgs(NK),msg
  complex cdat(NFFT1),c(NSPM),ct(NSPM),c3(3*NSPM)
  real d(NFFT1),ferrs(5)
  real*8 pc(5)
  logical*1 bvar
  common/v823c/nldpc,zmax6
  data nav/0,1,0, 1,0,0, 0,0,1, 1,1,0, 0,1,1, 1,1,1/
  data iav8/1,1,1,1,0,0,0,0, 0,0,1,1,1,1,0,0, 1,1,1,1,1,0,0,0, 1,1,1,1,1,1,1,0/
  msgs=' '
  todo=kinds
  nldpc=0
  zmax6=0.
  pc=0.d0
  d(1:NZ)=id2
  rms=sqrt(sum(d(1:NZ)**2)/NZ)
  if(rms.lt.1.0) return
  d(1:NZ)=d(1:NZ)/rms
  d(NZ+1:NFFT1)=0.
  bvar=.true.
  call analytic(d,NZ,NFFT1,cdat,pc,bvar)
  fc=nrx
  n=8*NSPM
  call v823_cand(cdat,n,ntol,fc,ndet,nstart,ferrs)
  do ic=1,ndet
     ib=max(1,nstart(ic)-NSPM)
     if(ib-1+3*NSPM.gt.n) ib=n-3*NSPM+1
     c3=cdat(ib:ib-1+3*NSPM)
     fo=fc+ferrs(ic)
     do iav=1,6
        mask=nav(:,iav)
        call msk144sync(c3,3,8,2.0,mask,2,fo,fest,npk,nsy,xmax,c)
        if(nsy.eq.0) cycle
        call peaks()
        if(sum(todo).eq.0) goto 900
     enddo
  enddo
  do iav=1,4
     call msk144sync(cdat(1:n),8,ntol,10.0/sum(iav8(:,iav)),iav8(:,iav),2,fc,fest,npk,nsy,xmax,c)
     if(nsy.eq.0) cycle
     call peaks()
     if(sum(todo).eq.0) exit
  enddo
900 nld=nldpc
  z6=zmax6
contains
  subroutine peaks()
    do ipk=1,2
       do is=1,3
          ic0=npk(ipk)
          if(is.eq.2) ic0=max(1,ic0-1)
          if(is.eq.3) ic0=min(NSPM,ic0+1)
          ct=cshift(c,ic0-1)
          do kd=1,NK
             if(todo(kd).eq.0) cycle
             call v823_frame(ct,ic0,kd,msg,nok)
             if(nok.eq.1) then
                msgs(kd)=msg
                todo(kd)=0
             endif
          enddo
       enddo
    enddo
  end subroutine peaks
end subroutine v823_block

subroutine v823_tones(msg,itone,sent)
  character*37 msg,sent
  integer itone(144)
  itype=1
  call genmsk_128_90(msg,0,sent,itone,itype)
end subroutine v823_tones
