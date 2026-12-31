! SPDX-License-Identifier: GPL-3.0-or-later
! NBMODES voce 902: MSK144, segnale forte tolto per cercare quello sotto (lib/nbm_mskunder.f90), sul codice del programma.
!  1) due segnali sovrapposti: le righe di oggi restano identiche e il secondo segnale si legge;
!  2) un segnale solo, o solo rumore: nessuna riga in piu';
!  3) il clic da' la riga in piu' in coda, con la «m» in colonna 80.
program test_msk144_under
  use nbm_mskunder, only: nbm_msk_under_line
  use nbm_mskmobile, only: nbm_msk_mobile_line
  implicit none
  integer, parameter :: NPTS=15*12000,NP=9
  integer*2 :: id2(NPTS)
  real :: y(NPTS),tp(NP)
  character*12 :: his
  character*37 :: strong(NP),weak(NP)
  character*80 :: off(60),on(60),more(60),lines(20)
  integer :: i,j,q,n,noff,non,nmore,gain,wrong,kind
  integer*8 :: seed
  logical :: ok

  seed=902
  his=' '
  call nbm_msk_set_mobile(1,1000000,1000000)
  gain=0
  wrong=0
  do kind=1,3                                         ! 1 = due segnali, 2 = uno, 3 = solo rumore
     y=0.
     weak=' '
     do q=1,NP
        tp(q)=0.6+(q-1)*1.5+0.4*uni()
        strong(q)=trim(call6('K1'))//' '//trim(call6('W9'))//' EN37'
        if(kind.lt.3) call ping(strong(q),tp(q),0.2,8.0,1500.0+60*(uni()-0.5))
        if(kind.eq.1) then
           weak(q)=trim(call6('G4'))//' '//trim(call6('F6'))//' JN18'
           call ping(weak(q),tp(q),0.2,2.0,1500.0+120*(uni()-0.5))
        endif
     enddo
     call noise()
     call pass(0,off,noff,more,nmore)
     call check(nmore.eq.0,'spenta: nessuna riga in piu''')
     call pass(1,on,non,more,nmore)
     write(*,'(a,i0,3(a,i0))') 'caso ',kind,': righe di oggi ',noff,' e ',non,', in piu'' ',nmore
     call check(noff.eq.non .and. all(off(1:noff).eq.on(1:non)),'righe di oggi identiche')
     if(kind.gt.1) call check(nmore.eq.0,'niente righe inventate')
     do i=1,nmore
        ok=.false.
        do q=1,NP
           if(more(i)(25:61).eq.weak(q)) ok=.true.
        enddo
        if(ok) then
           gain=gain+1
        else
           wrong=wrong+1
        endif
     enddo
     if(kind.eq.1) then
        call pick(tp(2)-0.2,tp(2)+0.4,lines,n)
        ok=.false.
        do j=1,n
           if(lines(j)(80:80).eq.'m' .and. lines(j)(25:61).eq.weak(2)) ok=.true.
        enddo
        call check(ok .and. lines(1)(80:80).ne.'m','clic: riga in piu'' in coda')
     endif
  enddo
  write(*,'(2(a,i0))') 'segnali sotto letti ',gain,' su 9, sbagliati ',wrong
  call check(gain.ge.6,'il segnale sotto si legge')
  call check(wrong.eq.0,'nessuno sbagliato')
  print *,'MSK144, segnale sotto quello forte: prove superate'

contains

  subroutine pass(mode,today,nt,extra,ne)
    integer, intent(in) :: mode
    character*80, intent(out) :: today(60),extra(60)
    integer, intent(out) :: nt,ne
    character*80 :: line
    integer :: m
    call nbm_msk_set_under(mode)
    call reset()
    nt=0
    ne=0
    do m=7168,NPTS,3584
       call one(id2(m-7167:m),(m-7168)/12000.0,'IC8TEM      ',line)
       if(nbm_msk_under_line(1:1).ne.char(0)) then
          ne=ne+1
          extra(ne)=nbm_msk_under_line(1:61)
       endif
       if(line(1:1).eq.char(0) .or. nbm_msk_mobile_line.ne.0) cycle
       nt=nt+1
       today(nt)=line(1:61)
    enddo
  end subroutine pass

  subroutine reset()
    integer*2 :: zero(7168)
    character*80 :: line
    zero=0
    call one(zero,0.0,'K9AZZ       ',line)
    call one(zero,0.0,'K9AZZ       ',line)
    call one(zero,0.0,'IC8TEM      ',line)
  end subroutine reset

  subroutine one(x,tsec,my,line)
    integer*2, intent(in) :: x(7168)
    real, intent(in) :: tsec
    character*12, intent(in) :: my
    character*80, intent(out) :: line
    logical*1 :: bshmsg,btrain,bswl
    real*8 :: pc(5)
    bshmsg=.false.
    btrain=.false.
    bswl=.false.
    pc=0.d0
    line=' '
    call mskrtd(x,120000,tsec,120,1500,3,my,his,bshmsg,btrain,pc,bswl,'.',line)
  end subroutine one

  subroutine pick(t0,t1,lines,n)
    real, intent(in) :: t0,t1
    character*80, intent(out) :: lines(20)
    integer, intent(out) :: n
    real*8 :: pc(5)
    pc=0.d0
    lines=' '
    call nbm_msk144_pick(id2,NPTS,t0,t1,120000,120,1500,3,pc,'IC8TEM      ',his,'.',lines,n)
  end subroutine pick

! aggiunge a y un ping di len secondi all'istante t
  subroutine ping(msg,t,len,snrdb,f)
    character*37, intent(in) :: msg
    real, intent(in) :: t,len,snrdb,f
    character*37 :: m,got
    integer :: itone(144),itype,ichk,i0,s0,k,n
    real*8 :: ph,twopi
    real :: amp
    twopi=8.d0*atan(1.d0)
    amp=30.0*sqrt(2.0*2500.0/6000.0)*10.0**(0.05*snrdb)
    m=msg
    ichk=0
    call genmsk_128_90(m,ichk,got,itone,itype)
    call check(got.eq.msg,'messaggio di prova: '//msg)
    i0=int(t*12000)
    s0=int(uni()*863.9)
    ph=twopi*uni()
    n=int(len*12000)
    do k=0,n-1
       ph=ph+twopi*(f+merge(500.d0,-500.d0,itone(mod((s0+k)/6,144)+1).ne.0))/12000.d0
       y(i0+k)=y(i0+k)+amp*real(cos(ph))
    enddo
  end subroutine ping

  subroutine noise()
    integer :: k
    do k=1,NPTS
       id2(k)=nint(y(k)+30.0*gauss())
    enddo
  end subroutine noise

  character*6 function call6(p)
    character*2, intent(in) :: p
    call6=p//letter()//letter()//letter()
  end function call6

  real function uni()
    seed=mod(seed*16807_8,2147483647_8)
    uni=real(seed)/2147483648.0
  end function uni

  real function gauss()
    gauss=sqrt(-2.0*log(max(uni(),1e-9)))*cos(6.2831853*uni())
  end function gauss

  character*1 function letter()
    letter=char(65+min(25,int(26*uni())))
  end function letter

  subroutine check(condition,label)
    logical, intent(in) :: condition
    character(len=*), intent(in) :: label
    if(.not.condition) then
       write(*,'(a)') 'FALLITA: '//label
       error stop 1
    endif
  end subroutine check
end program test_msk144_under
