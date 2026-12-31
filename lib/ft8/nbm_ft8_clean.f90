! IC8TEM-Claude (31/12, voce 890, IC8TEM: «segnali sovrapposti: sottrazione più precisa, studio e misure»): toglie dall'audio
! originale tutti i segnali FT8 gia' letti, meglio di quanto si puo' fare mentre si leggono uno alla volta:
!  - inizio del segnale al campione (le letture lo sanno a 5 ms) e frequenza corretta con la fase da un simbolo all'altro;
!  - ampiezza e fase di ogni segnale stimate di nuovo dopo aver tolto gli altri: due segnali sovrapposti non si sporcano piu'.
! Non cambia le righe gia' uscite: prepara solo l'audio per i passaggi che vengono dopo.
module nbm_ft8_clean
  implicit none
  private
  public :: clean_signals

  integer, parameter :: NMAX=180000,NSPS=1920,NN=79,NFRAME=NSPS*NN,NFILT=4000,NH=NFILT/2

contains

  ! dd: audio originale in entrata, ripulito in uscita. dt: secondi dall'inizio dell'audio (come xdt_save), non cambiano
  ! tstop: istante di system_clock oltre il quale si lascia perdere; ok falso = lavoro a meta', dd non serve
  subroutine clean_signals(dd,n,itone,f1,dt,nrounds,tstop,ok)
    real, intent(inout) :: dd(NMAX)
    integer, intent(in) :: n,itone(NN,n),nrounds
    real, intent(in) :: f1(n),dt(n)
    integer(kind=8), intent(in), optional :: tstop
    logical, intent(out), optional :: ok
    integer(kind=8) :: now
    complex, allocatable :: cref(:)
    real, allocatable :: delta(:,:)
    real :: f(n),xjunk(1)
    integer :: n0(n),i,ir,ia,ib

    if(present(ok)) ok=.true.
    if(n.le.0) return
    allocate(cref(NFRAME),delta(NFRAME,n))
    delta=0.
    do ir=1,nrounds
       do i=1,n
          if(present(tstop)) then
             call system_clock(now)
             if(now.gt.tstop) then
                if(present(ok)) ok=.false.
                return
             endif
          endif
          if(ir.eq.1) then
             f(i)=f1(i)
             n0(i)=int(dt(i)*12000.0)
          endif
          call gen_ft8wave(itone(1,i),NN,NSPS,2.0,12000.0,f(i),cref,xjunk,1,NFRAME)
          if(ir.gt.1) then                        ! si rimette il segnale e lo si ristima senza gli altri
             ia=max(1,1-n0(i)); ib=min(NFRAME,NMAX-n0(i))
             dd(n0(i)+ia:n0(i)+ib)=dd(n0(i)+ia:n0(i)+ib)-delta(ia:ib,i)
          endif
          if(ir.le.2) then
             if(refine(dd,cref,n0(i),f(i))) call gen_ft8wave(itone(1,i),NN,NSPS,2.0,12000.0,f(i),cref,xjunk,1,NFRAME)
          endif
          call model(dd,cref,n0(i),delta(1,i))
          ia=max(1,1-n0(i)); ib=min(NFRAME,NMAX-n0(i))
          dd(n0(i)+ia:n0(i)+ib)=dd(n0(i)+ia:n0(i)+ib)+delta(ia:ib,i)
       enddo
    enddo
  end subroutine clean_signals

  ! forza del segnale sommata simbolo per simbolo con l'inizio spostato di k campioni; zz: un numero per simbolo
  real function power(dd,cref,n0,zz)
    real, intent(in) :: dd(NMAX)
    complex, intent(in) :: cref(NFRAME)
    integer, intent(in) :: n0
    complex, intent(out) :: zz(NN)
    integer :: k,i,ia,ib
    real :: zr,zi

    power=0.
    do k=1,NN
       zr=0.; zi=0.
       ia=max((k-1)*NSPS+1,1-n0); ib=min(k*NSPS,NMAX-n0)
       !$omp simd reduction(+:zr,zi)
       do i=ia,ib
          zr=zr+dd(n0+i)*real(cref(i))
          zi=zi-dd(n0+i)*aimag(cref(i))
       enddo
       zz(k)=cmplx(zr,zi)
       power=power+zr*zr+zi*zi
    enddo
  end function power

  ! inizio al campione (entro 42 campioni, 3,5 ms) e frequenza (entro 0,6 Hz); vero se la frequenza e' cambiata
  logical function refine(dd,cref,n0,f)
    real, intent(in) :: dd(NMAX)
    complex, intent(in) :: cref(NFRAME)
    integer, intent(inout) :: n0
    real, intent(inout) :: f
    integer, parameter :: STEP=14
    complex :: zz(NN),zb(NN)
    real :: p(-3:3),s,df,den
    integer :: k,kb

    do k=-3,3
       p(k)=power(dd,cref,n0+k*STEP,zz)
       if(k.eq.-3) then
          kb=k; zb=zz
       else if(p(k).gt.p(kb)) then
          kb=k; zb=zz
       endif
    enddo
    s=kb
    if(abs(kb).lt.3) then
       den=p(kb-1)-2.*p(kb)+p(kb+1)
       if(den.lt.0.) s=s+0.5*(p(kb-1)-p(kb+1))/den
    endif
    n0=n0+nint(s*STEP)
    df=0.
    zz(1)=sum(zb(2:NN)*conjg(zb(1:NN-1)))
    if(abs(zz(1)).gt.0.) df=atan2(aimag(zz(1)),real(zz(1)))/(8.*atan(1.)*NSPS/12000.)
    refine=abs(df).gt.0.02 .and. abs(df).lt.0.6
    if(refine) f=f+df
  end function refine

  ! correzione da sommare a dd: come subtractft8 (stessa finestra), centrata sul campione giusto
  subroutine model(dd,cref,n0,delta)
    real, intent(in) :: dd(NMAX)
    complex, intent(in) :: cref(NFRAME)
    integer, intent(in) :: n0
    real, intent(out) :: delta(NFRAME)
    complex, allocatable, save :: c(:)
    complex*16, save :: erot(0:NFILT-1)
    real, save :: ec(0:NH),sumw
    logical, save :: first=.true.
    real :: w(-NH:NH)
    complex*16 :: sa,sb,sc,t,e
    complex :: z
    integer :: i,j,k

    if(first) then
       allocate(c(NFRAME))
       do j=-NH,NH
          w(j)=cos(4.*atan(1.)*j/NFILT)**2
       enddo
       sumw=sum(w)
       do j=0,NH                                  ! j campioni dentro il bordo: parte della finestra che cade fuori
          ec(j)=sumw/sum(w(-j:NH))
       enddo
       do k=0,NFILT-1
          erot(k)=exp(dcmplx(0.d0,8.d0*atan(1.d0)*k/NFILT))
       enddo
       first=.false.
    endif
    do i=1,NFRAME
       j=n0+i
       if(j.ge.1 .and. j.le.NMAX) then
          c(i)=dd(j)*conjg(cref(i))
       else
          c(i)=0.
       endif
    enddo
    sa=0; sb=0; sc=0
    do k=1,NH+1
       t=c(k); e=erot(modulo(k,NFILT))
       sa=sa+t; sb=sb+t*conjg(e); sc=sc+t*e
    enddo
    do i=1,NFRAME
       e=erot(modulo(i,NFILT))
       z=(0.5d0*sa+0.25d0*(conjg(e)*sc+e*sb))/sumw
       if(i-1.lt.NH) z=z*ec(i-1)
       if(NFRAME-i.lt.NH) z=z*ec(NFRAME-i)
       delta(i)=-2.*real(z*cref(i))
       k=i+NH+1
       if(k.le.NFRAME) then
          t=c(k); e=erot(modulo(k,NFILT))
          sa=sa+t; sb=sb+t*conjg(e); sc=sc+t*e
       endif
       k=i-NH
       if(k.ge.1) then
          t=c(k); e=erot(modulo(k,NFILT))
          sa=sa-t; sb=sb-t*conjg(e); sc=sc-t*e
       endif
    enddo
  end subroutine model
end module nbm_ft8_clean
