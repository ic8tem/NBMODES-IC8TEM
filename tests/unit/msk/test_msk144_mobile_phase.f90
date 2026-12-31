! SPDX-License-Identifier: GPL-3.0-or-later
! NBMODES voce 828: fase mobile di MSK144 (lib/nbm_mskmobile.f90), sul codice del programma (mskrtd e nbm_msk144_pick).
!  1) le righe del decoder di oggi sono identiche, una per una, con la fase mobile accesa e spenta;
!  2) la fase mobile aggiunge messaggi giusti su ping deboli e nessuno sbagliato;
!  3) sul solo rumore non esce niente;
!  4) quando il tempo del blocco e' finito la fase mobile non parte;
!  4b) voce 919: il passo profondo aggiunge altri ping deboli, tutti giusti, e non toglie niente;
!  5) il clic: prima le righe di oggi, identiche, poi quelle in piu' con la «m» in colonna 80.
program test_msk144_mobile_phase
  use nbm_mskmobile, only: nbm_msk_mobile_line,nbm_msk_deep
  use packjt77, only: recent_calls,nzhash,calls10,calls12,calls22,ihash22,unpack77
  implicit none
  integer, parameter :: NPTS=30*12000,NPING=18,NPER=2,MAXL=200
  integer*2 :: id2(NPTS)
  character*80 :: off(MAXL),on(MAXL),more(MAXL),l0(20),l1(20)
  character*37 :: sent(NPING)
  character*13, allocatable :: rec0(:),rec1(:),a10(:),b10(:),a12(:),b12(:),a22(:),b22(:)
  integer, allocatable :: ah(:),bh(:)
  real :: tping(NPING)
  integer :: noff,non,nmore,nx,i,j,p,q,n0,n1,ntoday,ngain,nwrong,npickgain,nz0,nz1
  integer*8 :: seed
  integer :: ndeep(0:1),ndwrong
  logical :: ok

  seed=828
  ntoday=0
  ngain=0
  nwrong=0
  npickgain=0
  do p=1,NPER
     call make(.true.,merge(0.0,1.0,mod(p,2).eq.0),merge(0.0,2.0,mod(p,2).eq.0))
     call pass(0,1000000,off,noff,more,nx)
     write(*,'(2(a,i0))') 'periodo ',p,': righe di oggi ',noff
     call check(nx.eq.0,'fase mobile spenta: nessuna riga in piu''')
     rec0=recent_calls
     a10=calls10
     a12=calls12
     a22=calls22
     ah=ihash22
     nz0=nzhash
     call pass(1,1000000,on,non,more,nmore)
     rec1=recent_calls
     b10=calls10
     b12=calls12
     b22=calls22
     bh=ihash22
     nz1=nzhash
     call check(noff.eq.non,'stesso numero di righe di oggi')
     call check(all(off(1:noff).eq.on(1:non)),'righe di oggi identiche')
     call check(all(rec0.eq.rec1),'nominativi recenti identici')
     if(nz0.ne.nz1) write(*,'(a,2i6)') 'nominativi in tabella, spenta e accesa:',nz0,nz1
     call check(nz0.eq.nz1,'numero di nominativi in tabella identico')
     call check(all(a10.eq.b10) .and. all(a12.eq.b12) .and. all(a22.eq.b22) .and. all(ah.eq.bh), &
          'tabelle dei nominativi identiche')
     do i=1,nmore
        ok=.false.
        do q=1,NPING
           if(more(i)(25:61).eq.sent(q)) ok=.true.
        enddo
        if(.not.ok) nwrong=nwrong+1
     enddo
     do q=1,NPING
        ok=.false.
        do i=1,noff
           if(off(i)(25:61).eq.sent(q)) ok=.true.
        enddo
        if(ok) then
           ntoday=ntoday+1
           cycle
        endif
        do i=1,nmore
           if(more(i)(25:61).eq.sent(q)) ok=.true.
        enddo
        if(ok) ngain=ngain+1
     enddo
     if(p.ne.2) cycle                                 ! il periodo con piu' righe di oggi
     call check(noff.ge.5,'righe di oggi da confrontare')
     call pass(1,1,on,non,more,nmore)
     call check(nmore.eq.0,'tempo del blocco finito: la fase mobile non parte')
     call check(noff.eq.non .and. all(off(1:noff).eq.on(1:non)),'tempo finito: righe di oggi identiche')
     do q=1,NPING
        call pick(0,tping(q)-0.2,tping(q)+0.3,l0,n0)
        call pick(1,tping(q)-0.2,tping(q)+0.3,l1,n1)
        call check(n1.ge.n0,'clic: nessuna riga persa')
        do j=1,n1
           if(j.le.n0) then
              call check(l0(j)(1:61).eq.l1(j)(1:61) .and. l1(j)(80:80).ne.'m','clic: righe di oggi identiche e per prime')
           else
              call check(l1(j)(80:80).eq.'m','clic: riga in piu'' segnata')
              npickgain=npickgain+1
           endif
        enddo
     enddo
  enddo
  write(*,'(4(a,i0))') 'messaggi di oggi ',ntoday,', in piu'' con la fase mobile ',ngain,', sbagliati ',nwrong, &
       ', in piu'' dal clic ',npickgain
  call check(ntoday.ge.5,'il segnale di prova si legge gia'' oggi in parte')
  call check(ngain.ge.2,'la fase mobile aggiunge messaggi')
  call check(nwrong.eq.0,'nessun messaggio sbagliato')

! voce 919
  ndeep=0
  ndwrong=0
  do p=1,3
     call make(.true.,0.0,0.0)
     do j=0,1
        nbm_msk_deep=j
        call pass(1,1000000,on,non,more,nmore)
        if(j.eq.0) then
           noff=non
           off=on
        endif
        do i=1,nmore
           if(any(more(i)(25:61).eq.sent)) then
              ndeep(j)=ndeep(j)+1
           else
              ndwrong=ndwrong+1
           endif
        enddo
     enddo
     call check(noff.eq.non .and. all(off(1:noff).eq.on(1:non)),'passo profondo: righe di oggi identiche')
  enddo
  write(*,'(3(a,i0))') 'righe in piu'' senza passo profondo ',ndeep(0),', col passo profondo ',ndeep(1),', sbagliate ',ndwrong
  call check(ndeep(1).ge.ndeep(0)+3,'il passo profondo aggiunge messaggi')
  call check(ndwrong.eq.0,'passo profondo: nessun messaggio sbagliato')

  call make(.false.,0.0,0.0)
  call pass(1,1000000,on,non,more,nmore)
  call check(non.eq.0 .and. nmore.eq.0,'solo rumore: niente')
  print *,'MSK144, fase mobile: prove superate'

contains

! 18 ping da 100 ms in un periodo da 30 s, rumore bianco; drift = rad di vagabondaggio della fase in tutto il ping
  subroutine make(signal,snrdb,drift)
    logical, intent(in) :: signal
    real, intent(in) :: snrdb,drift
    integer :: itone(144),itype,i0,s0,k,n,b
    character*37 :: msg
    real :: y(NPTS),amp
    real*8 :: ph,twopi,f
    y=0.
    twopi=8.d0*atan(1.d0)
    amp=30.0*sqrt(2.0*2500.0/6000.0)*10.0**(0.05*snrdb)
    sent=' '
    if(signal) then
       do q=1,NPING
          msg='K1'//letter()//letter()//letter()//' W9'//letter()//letter()//letter()//' EN37'
          itype=1
          call genmsk_128_90(msg,0,sent(q),itone,itype)
          i0=int((0.8+(q-1)*1.6+0.6*uni())*12000)
          tping(q)=i0/12000.0
          s0=int(uni()*863.9)
          f=1500.0+200.0*(uni()-0.5)
          ph=twopi*uni()
          n=1200
          do k=0,n-1
             b=mod((s0+k)/6,144)+1
             ph=ph+twopi*(f+merge(500.d0,-500.d0,itone(b).ne.0))/12000.d0
             y(i0+k)=amp*real(cos(ph+drift*sin(twopi*k/n)))
          enddo
       enddo
    endif
    do k=1,NPTS
       id2(k)=nint(y(k)+30.0*gauss())
    enddo
  end subroutine make

! il tempo reale su tutto il periodo, da capo
  subroutine pass(mob,ms,today,nt,extra,ne)
    integer, intent(in) :: mob,ms
    character*80, intent(out) :: today(MAXL),extra(MAXL)
    integer, intent(out) :: nt,ne
    character*80 :: line
    character*37 :: msg
    integer*2 :: zero(7168)
    integer :: k
    logical :: ok
    call nbm_msk_set_mobile(mob,ms,1000000)
    today=' '
    extra=' '
    nt=0
    ne=0
    zero=0
! mskrtd prende il nominativo nuovo e riparte da capo alla chiamata dopo quella in cui lo vede cambiato
    call one(zero,0.0,'K9AZZ       ',line)
    call one(zero,0.0,'K9AZZ       ',line)
! packjt77 registra il nominativo proprio solo quando cambia: gli si fa vedere K9AZZ, poi tabelle vuote. Cosi' i due
! passaggi partono dallo stesso stato
    call unpack77(repeat('0',77),1,msg,ok)
    nzhash=0
    ihash22=-1
    calls10=' '
    calls12=' '
    calls22=' '
    recent_calls=' '
    call one(zero,0.0,'IC8TEM      ',line)
    do k=7168,NPTS,3584
       call one(id2(k-7167:k),(k-7168)/12000.0,'IC8TEM      ',line)
       if(line(1:1).eq.char(0)) cycle
       if(nbm_msk_mobile_line.ne.0) then
          ne=ne+1
          extra(ne)=line(1:61)
       else
          nt=nt+1
          today(nt)=line(1:61)
       endif
    enddo
  end subroutine pass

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
    call mskrtd(x,120000,tsec,200,1500,3,my,'            ',bshmsg,btrain,pc,bswl,'.',line)
  end subroutine one

  subroutine pick(mob,t0,t1,lines,n)
    integer, intent(in) :: mob
    real, intent(in) :: t0,t1
    character*80, intent(out) :: lines(20)
    integer, intent(out) :: n
    real*8 :: pc(5)
    call nbm_msk_set_mobile(mob,1000000,1000000)
    pc=0.d0
    lines=' '
    call nbm_msk144_pick(id2,NPTS,t0,t1,120000,200,1500,3,pc,'IC8TEM      ','            ','.',lines,n)
  end subroutine pick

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
end program test_msk144_mobile_phase
