! SPDX-License-Identifier: GPL-3.0-or-later
! NBMODES voce 900: MSK144, aiuto coi due nominativi noti (lib/nbm_mskap.f90), sul codice del programma.
!  1) tutti i messaggi possibili fra i due nominativi, ognuno riconosciuto da solo;
!  2) ping deboli del DX per me: messaggi in piu', nessuno sbagliato, righe di oggi identiche;
!  3) lo stesso DX che chiama altri, o solo rumore: niente;
!  4) senza nominativo del DX: niente; il clic segna la riga con «a» in colonna 80.
program test_msk144_ap
  use nbm_mskmobile, only: nbm_msk_mobile_line
  use nbm_mskap
  implicit none
  integer, parameter :: NPTS=15*12000,NP=9
  integer*2 :: id2(NPTS)
  real :: y(NPTS),tp(NP),best,gap
  character*12 :: his
  character*37 :: sent(NP)
  character*80 :: off(60),on(60),ap(60),lines(20)
  integer :: i,j,k,q,n,noff,non,nap,gain,wrong,kind
  integer*8 :: seed
  character*4 :: rep(NP)
  logical :: ok
  data rep/'    ','+03 ','R-07','RRR ','RR73','73  ','R+12','-11 ','-02 '/

  seed=900
  his='IK3BNO'
  call nbm_msk_set_mobile(1,1000000,1000000)
  call nbm_msk_ap_list('IC8TEM      ',his)
  call check(nhyp.eq.106,'messaggi possibili: 4 e 51 rapporti con e senza R')
  do i=1,nhyp
     call nbm_msk_ap_match(4.0*hcw(:,i),best,gap,k)
     call check(k.eq.i .and. best.gt.0.999 .and. gap.gt.0.2,'ogni messaggio si riconosce da solo')
  enddo

  gain=0
  wrong=0
  do kind=1,3                                         ! 1 = il DX a me, 2 = il DX ad altri, 3 = solo rumore
     y=0.
     do q=1,NP
        tp(q)=0.6+(q-1)*1.5+0.5*uni()
        if(kind.eq.1) sent(q)='IC8TEM IK3BNO '//rep(q)
        if(kind.eq.2) sent(q)=trim(call6('K1'))//' IK3BNO '//rep(q)
        if(kind.lt.3) call ping(sent(q),tp(q),0.1,merge(-2.0,-1.0,kind.eq.1),1500.0+100*(uni()-0.5))
     enddo
     call noise()
     call pass(0,off,noff,ap,nap)
     call check(nap.eq.0,'spenta: nessuna riga')
     call pass(1,on,non,ap,nap)
     write(*,'(a,i0,3(a,i0))') 'caso ',kind,': righe di oggi ',noff,', con l''aiuto ',non,', coi due nominativi ',nap
     call check(noff.eq.non .and. all(off(1:noff).eq.on(1:non)),'righe di oggi identiche')
     if(kind.gt.1) call check(nap.eq.0,'niente righe inventate')
     do i=1,nap
        read(ap(i)(11:15),*) best
        ok=.false.
        do q=1,NP
           if(ap(i)(25:61).eq.sent(q) .and. abs(best-tp(q)).lt.0.7) ok=.true.
        enddo
        if(ok) then
           gain=gain+1
        else
           wrong=wrong+1
        endif
     enddo
     if(kind.eq.1) then
        ok=.false.
        do q=1,NP
           call pick(tp(q)-0.2,tp(q)+0.3,lines,n)
           do j=1,n
              if(lines(j)(80:80).eq.'a') then
                 ok=.true.
                 call check(lines(j)(25:61).eq.sent(q),'clic: messaggio giusto')
              endif
           enddo
        enddo
        call check(ok,'clic: riga segnata con «a»')
        his=' '
        call pass(1,on,non,ap,nap)
        call check(nhyp.eq.0 .and. nap.eq.0,'senza DX: niente')
        his='IK3BNO'
     endif
  enddo
  write(*,'(2(a,i0))') 'messaggi in piu'' ',gain,', sbagliati ',wrong
  call check(gain.ge.4,'messaggi in piu''')
  call check(wrong.eq.0,'nessuno sbagliato')
  print *,'MSK144, due nominativi noti: prove superate'

contains

  subroutine pass(mode,today,nt,extra,ne)
    integer, intent(in) :: mode
    character*80, intent(out) :: today(60),extra(60)
    integer, intent(out) :: nt,ne
    character*80 :: line
    integer :: m
    call nbm_msk_set_ap(mode)
    call reset()
    nt=0
    ne=0
    do m=7168,NPTS,3584
       call one(id2(m-7167:m),(m-7168)/12000.0,'IC8TEM      ',line)
       if(line(1:1).eq.char(0)) cycle
       if(nbm_msk_mobile_line.eq.2) then
          ne=ne+1
          extra(ne)=line(1:61)
       else if(nbm_msk_mobile_line.eq.0) then
          nt=nt+1
          today(nt)=line(1:61)
       endif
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
end program test_msk144_ap
