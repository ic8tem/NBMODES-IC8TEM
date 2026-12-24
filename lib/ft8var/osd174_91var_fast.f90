subroutine osd174_91var_fast(llr,apmask,ndeep,message77,cw,nhardmin,dmin, &
     progress_generation)
!
! IC8TEM-Claude (24/12, voce 744): osd174_91var per ndeep da 1 a 5 su bit impacchettati.  Stesse prove
! nello stesso ordine, stessi confronti e stesse somme in virgola mobile di osd174_91var_core: i risultati
! sono uguali all'ultimo bit (prova test_osd174_91var_pairs).  llr deve essere finito.
!
! Un vettore di 174 bit sta in 4 parole: 1-2 i primi 91 posti (messaggio), 3-4 gli altri 83 (parita').
! Il giro delle coppie (ndeep 3 e 5) usa una tabella di 4096 liste: 40 KB invece dei 2,1 MB di ndeep 5.
!
  use iso_fortran_env, only: int64
  use ft8_mod1, only : first_osd,gen
  use decode_completion_module, only : write_decode_progress
  implicit none
  integer, parameter :: N=174, K=91, NT=40, NTHETA=12, NPAIR=K*(K-1)/2, NHASH=4096
  real, intent(in) :: llr(N)
  integer*1, intent(in) :: apmask(N)
  integer, intent(inout) :: ndeep
  integer*1, intent(out) :: message77(77),cw(N)
  integer, intent(out) :: nhardmin
  real, intent(out) :: dmin
  integer, intent(in) :: progress_generation

  integer(int64), save :: genc(2,N)
  logical, save :: lfirst=.true.
  integer(int64) cols(2,N),rows(4,K),s(2),mk,x,c0(4),hd(4),nx0(4),nxbest(4),e(4),ap(2),m(4),scr(K),es,w,tmask
  integer indx(N),indices(N),cnt(K)
  integer i,j,c,id,iw,ib,icol,itmp,b,jw,nord,ntau,nwork,ia,i1,i2,lastkey,inext,ip,key,ekey,in1,in2,npairs
  integer ckey(K),pkey(NPAIR),nxt(NPAIR),head(0:NHASH-1)
  integer*1 pi1(NPAIR),pi2(NPAIR)
  real absrx(N),absr(N),d1,dd
  integer*1 hdb(N),decoded(K)
  integer nbadcrc
  logical lpre1,lpre2

  !$omp critical(first_osd)
  if(lfirst) then
    if(first_osd) then
      call osd174_91var_gen(gen)
      first_osd=.false.
    endif
    genc=0
    do c=1,N
      do i=1,K
        if(gen(i,c).eq.1) genc((i-1)/64+1,c)=ibset(genc((i-1)/64+1,c),mod(i-1,64))
      enddo
    enddo
    lfirst=.false.
  endif
  !$omp end critical(first_osd)

! Colonne in ordine di affidabilita' decrescente.
  absrx=abs(llr)
  call indexx(absrx,N,indx)
  do i=1,N
    indices(i)=indx(N+1-i)
    cols(1,i)=genc(1,indices(i))
    cols(2,i)=genc(2,indices(i))
  enddo

! Eliminazione di Gauss: «riga ii = riga ii + riga id» diventa, per ogni colonna con 1 nella riga id,
! «colonna + colonna pivot senza il bit id».  Le colonne gia' ridotte a un solo 1 non cambiano piu'.
! Il pivot si cerca fino all'ultima colonna: la matrice ha rango 91, quindi c'e' sempre.  WSJT-X si ferma a
! K+20 e in un caso raro il pivot manca: i primi 91 posti non sono piu' una base e la distanza e' sbagliata.
  do id=1,K
    iw=(id-1)/64+1
    ib=mod(id-1,64)
    do icol=id,N-1
      if(btest(cols(iw,icol),ib)) exit
    enddo
    if(icol.ne.id) then
      s=cols(:,id)
      cols(:,id)=cols(:,icol)
      cols(:,icol)=s
      itmp=indices(id)
      indices(id)=indices(icol)
      indices(icol)=itmp
    endif
    s=cols(:,id)
    s(iw)=ibclr(s(iw),ib)
    do j=id,N
      mk=-iand(shiftr(cols(iw,j),ib),1_int64)
      cols(1,j)=ieor(cols(1,j),iand(mk,s(1)))
      cols(2,j)=ieor(cols(2,j),iand(mk,s(2)))
    enddo
  enddo

! Righe della matrice ridotta.
  rows=0
  do c=1,N
    if(c.le.K) then
      jw=(c-1)/64+1
      b=mod(c-1,64)
    else
      jw=(c-K-1)/64+3
      b=mod(c-K-1,64)
    endif
    do iw=1,2
      x=cols(iw,c)
      do while(x.ne.0)
        i=trailz(x)
        x=iand(x,x-1)
        rows(jw,(iw-1)*64+i+1)=ibset(rows(jw,(iw-1)*64+i+1),b)
      enddo
    enddo
  enddo

! Decisioni secche, affidabilita' e bit AP nel nuovo ordine.
  hd=0
  ap=0
  do i=1,N
    absr(i)=absrx(indices(i))
    if(i.le.K) then
      jw=(i-1)/64+1
      b=mod(i-1,64)
      if(iand(int(apmask(indices(i))),1).eq.1) ap(jw)=ibset(ap(jw),b)
    else
      jw=(i-K-1)/64+3
      b=mod(i-K-1,64)
    endif
    if(llr(indices(i)).ge.0.) hd(jw)=ibset(hd(jw),b)
  enddo

! Parola di ordine 0.
  c0=0
  do i=1,K
    if(btest(hd((i-1)/64+1),mod(i-1,64))) c0=ieor(c0,rows(:,i))
  enddo
  nx0=ieor(c0,hd)
  nxbest=nx0
  dmin=huge(dmin)
  dmin=dist(nx0,1,0.)

  if(ndeep.gt.5) ndeep=5
  nord=1
  if(ndeep.ge.4) nord=2
  lpre1=ndeep.ge.2
  lpre2=ndeep.eq.3 .or. ndeep.eq.5
  ntau=14
  if(ndeep.eq.5) ntau=19

  if(ndeep.gt.0) then
    tmask=shiftl(1_int64,NT)-1
    do i=1,K
      scr(i)=iand(rows(3,i),tmask)
    enddo

! Ordine 1: il bit ia, poi (con npre1) ia e un bit piu' basso.
    nwork=0
    do ia=K,1,-1
      nwork=nwork+1
      if(mod(nwork,32).eq.0) call write_decode_progress(progress_generation)
      if(apbit(ia)) cycle
      e=ieor(nx0,rows(:,ia))
      call provali(ia,absr(ia))
    enddo

! Ordine 2: le coppie (ia,i2) con ia<i2, poi un terzo bit sotto ia.
    if(nord.eq.2) then
      nwork=0
      do ia=K-1,1,-1
        do i2=K,ia+1,-1
          nwork=nwork+1
          if(mod(nwork,32).eq.0) call write_decode_progress(progress_generation)
          if(apbit(ia) .or. apbit(i2)) cycle
          e=ieor(ieor(nx0,rows(:,ia)),rows(:,i2))
          call provali(ia,absr(ia)+absr(i2))
        enddo
      enddo
    endif

    if(lpre2) call coppie()
  endif

! La parola migliore torna nell'ordine [messaggio][parita'].
  nhardmin=0
  do iw=1,4
    nhardmin=nhardmin+pc64(nxbest(iw))
  enddo
  nxbest=ieor(nxbest,hd)
  do i=1,N
    if(i.le.K) then
      hdb(i)=int(iand(shiftr(nxbest((i-1)/64+1),mod(i-1,64)),1_int64),1)
    else
      hdb(i)=int(iand(shiftr(nxbest((i-K-1)/64+3),mod(i-K-1,64)),1_int64),1)
    endif
  enddo
  cw(indices)=hdb
  decoded=cw(1:K)
  call chkcrc14a(decoded,nbadcrc)
  message77=decoded(1:77)
  if(nbadcrc.eq.1) nhardmin=-nhardmin
  return

contains

  pure integer function pc64(v)
! Conta dei bit senza l'istruzione popcnt, che sui PC vecchi puo' mancare.
    integer(int64), intent(in) :: v
    integer(int64) y
    y=v-iand(shiftr(v,1),int(z'5555555555555555',int64))
    y=iand(y,int(z'3333333333333333',int64))+iand(shiftr(y,2),int(z'3333333333333333',int64))
    y=iand(y+shiftr(y,4),int(z'0F0F0F0F0F0F0F0F',int64))
    y=y+shiftr(y,8)
    y=y+shiftr(y,16)
    y=y+shiftr(y,32)
    pc64=int(iand(y,127_int64))
  end function pc64

  logical function apbit(i)
    integer, intent(in) :: i
    apbit=btest(ap((i-1)/64+1),mod(i-1,64))
  end function apbit

  real function dist(v,jw1,base)
! base + somma delle affidabilita' dei bit accesi dalla parola jw1 in poi, in ordine di posto.  I termini non
! sono negativi, quindi la somma parziale non cala: appena base+somma arriva a dmin la prova e' persa.
    integer(int64), intent(in) :: v(4)
    integer, intent(in) :: jw1
    real, intent(in) :: base
    integer jw,off
    integer(int64) y
    real ss
    integer, parameter :: noff(4)=[1,65,K+1,K+65]
    ss=0.
    do jw=jw1,4
      y=v(jw)
      off=noff(jw)
      do while(y.ne.0)
        ss=ss+absr(off+trailz(y))
        y=iand(y,y-1)
      enddo
      if(base+ss.ge.dmin) exit
    enddo
    dist=base+ss
  end function dist

  subroutine provali(ia,d1in)
! Lo schema gia' in e (bit piu' basso ia), poi lo stesso con un bit n1 < ia.
    integer, intent(in) :: ia
    real, intent(in) :: d1in
    integer n1
    d1=d1in
    es=iand(e(3),tmask)
    if(pc64(es)+1.le.NTHETA) then
      dd=dist(e,3,d1)
      if(dd.lt.dmin) then
        dmin=dd
        nxbest=e
      endif
    endif
    if(.not.lpre1) return
    do n1=1,ia-1
      w=ieor(es,scr(n1))
      w=w-iand(shiftr(w,1),int(z'5555555555555555',int64))
      w=iand(w,int(z'3333333333333333',int64))+iand(shiftr(w,2),int(z'3333333333333333',int64))
      w=iand(w+shiftr(w,4),int(z'0F0F0F0F0F0F0F0F',int64))
      w=w+shiftr(w,8)
      w=w+shiftr(w,16)
      w=w+shiftr(w,32)
      cnt(n1)=int(iand(w,127_int64))
    enddo
    do n1=ia-1,1,-1
      if(cnt(n1)+2.gt.NTHETA) cycle
      if(apbit(n1)) cycle
      m=ieor(e,rows(:,n1))
      dd=d1
      if(btest(m((n1-1)/64+1),mod(n1-1,64))) dd=d1+absr(n1)
      dd=dist(m,3,dd)
      if(dd.lt.dmin) then
        dmin=dd
        nxbest=m
      endif
    enddo
  end subroutine provali

  subroutine coppie()
! Seconda regola: le coppie (i1,i2) che azzerano i primi ntau bit di parita' dello schema, o tutti meno uno.
    tmask=shiftl(1_int64,ntau)-1
    do j=1,K
      ckey(j)=int(iand(rows(3,j),tmask))
    enddo
    npairs=0
    do i1=K,1,-1
      if(mod(i1,8).eq.0) call write_decode_progress(progress_generation)
      do i2=i1-1,1,-1
        npairs=npairs+1
        pkey(npairs)=ieor(ckey(i1),ckey(i2))
        pi1(npairs)=int(i1,1)
        pi2(npairs)=int(i2,1)
      enddo
    enddo
    head=0
    do ip=npairs,1,-1
      key=iand(pkey(ip),NHASH-1)
      nxt(ip)=head(key)
      head(key)=ip
    enddo
    lastkey=-1
    inext=0
    nwork=0
    if(nord.eq.1) then
      do ia=K,1,-1
        call cerca(ia,0)
      enddo
    else
      do ia=K-1,1,-1
        do itmp=K,ia+1,-1
          call cerca(ia,itmp)
        enddo
      enddo
    endif
  end subroutine coppie

  integer function trova(ip0,k0)
! La prima coppia con chiave k0 dalla ip0 in avanti nella sua lista, 0 se non c'e'.
    integer, intent(in) :: ip0,k0
    trova=ip0
    do while(trova.gt.0)
      if(pkey(trova).eq.k0) return
      trova=nxt(trova)
    enddo
  end function trova

  subroutine cerca(ja,jb)
    integer, intent(in) :: ja,jb
    integer it,l1,l2
    nwork=nwork+1
    if(mod(nwork,32).eq.0) call write_decode_progress(progress_generation)
    e=ieor(nx0,rows(:,ja))
    if(jb.gt.0) e=ieor(e,rows(:,jb))
    ekey=int(iand(e(3),tmask))
    do it=0,ntau
      key=ekey
      if(it.gt.0) key=ieor(key,shiftl(1,it-1))
! Come fetchit91var: se la chiave e' la stessa della ricerca precedente si riprende da dove era rimasta.
      if(key.eq.lastkey) then
        ip=inext
      else
        ip=trova(head(iand(key,NHASH-1)),key)
      endif
      lastkey=key
      do
        if(ip.le.0) then
          inext=0
          exit
        endif
        in1=pi1(ip)
        in2=pi2(ip)
        inext=trova(nxt(ip),key)
        if(in1.eq.ja .or. in2.eq.ja .or. in1.eq.jb .or. in2.eq.jb) exit
        if(apbit(in1) .or. apbit(in2) .or. apbit(ja)) exit
        if(jb.gt.0) then
          if(apbit(jb)) exit
        endif
        l1=in1
        l2=in2
        m=ieor(ieor(e,rows(:,l1)),rows(:,l2))
        dd=dist(m,1,0.)
        if(dd.lt.dmin) then
          dmin=dd
          nxbest=m
        endif
        ip=inext
      enddo
    enddo
  end subroutine cerca

end subroutine osd174_91var_fast

subroutine osd174_91var_gen(gen)
! Matrice generatrice [I|P] della (174,91), come la riempie osd174_91var_core.
  implicit none
  integer, parameter :: N=174, K=91, M=N-K
  integer*1, intent(out) :: gen(K,N)
  integer i,j,jj,istr,ibmax,irow
  include '../ft8/ldpc_174_91_c_generator.f90'
  gen=0
  do i=1,M
    do j=1,23
      read(g(i)(j:j),"(Z1)") istr
      ibmax=4
      if(j.eq.23) ibmax=3
      do jj=1,ibmax
        irow=(j-1)*4+jj
        if(btest(istr,4-jj)) gen(irow,K+i)=1
      enddo
    enddo
  enddo
  do irow=1,K
    gen(irow,irow)=1
  enddo
  return
end subroutine osd174_91var_gen
