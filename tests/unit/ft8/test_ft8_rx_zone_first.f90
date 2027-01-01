! IC8TEM-Claude (31/12, voce 893): in QSO i segnali fino a 10 Hz dalla frequenza RX vanno in testa alla lista del decoder
! principale, preceduti dai vicini piu' forti (entro 60 Hz). Il resto della lista deve restare lo stesso, nello stesso ordine: niente si perde e niente si aggiunge.
program test_ft8_rx_zone_first
  use ft8_mod1, only : windowx,facx,icos7,lagcc,lagccbail,nfawide,nfbwide,rx_zone_hz,rx_near_hz
  use ft8_mtd_residual, only : mtd_prepare
  implicit none
  integer, parameter :: NMAX=180000,NW=79*1920,RX=1500
  real, allocatable :: dd(:),wave(:)
  real :: u,v,normale(4,510),inqso(4,510),altro(4,510)
  integer :: k,i,nn,nq,na,nzona,nvicini,seme(64)
  logical :: visto,forte

  allocate(dd(NMAX),wave(NW))
  seme=893; call random_seed(put=seme(1:min(64,semi())))
  facx=1.0/300.0
  do i=0,200
     windowx(i)=facx*(1.0+cos(i*3.14159265/200.0))/2.0
  enddo
  icos7=[3,1,4,0,6,5,2]
  lagcc=.false.; lagccbail=.true.
  nfawide=200; nfbwide=3000
  do k=1,NMAX,2
     call random_number(u); call random_number(v)
     u=100.0*sqrt(-2.0*log(1.0-u))
     dd(k)=u*cos(6.2831853*v); dd(k+1)=u*sin(6.2831853*v)
  enddo
  ! quattro segnali forti lontani, il DX piu' debole a 7 Hz dalla RX
  call aggiungi(600.0,-3.0); call aggiungi(1100.0,-2.0); call aggiungi(2050.0,0.0); call aggiungi(2600.0,-4.0)
  call aggiungi(real(RX)+7.0,-10.0); call aggiungi(real(RX)+55.0,-3.0)   ! e un vicino piu' forte addosso

  call lista(.true.,.false.,normale,nn)
  call lista(.true.,.true.,inqso,nq)
  call lista(.false.,.true.,altro,na)          ! la RX sta nella fetta di un altro thread

  ! prima i segnali entro 3 Hz e i due posti virtuali, come sempre; poi la zona fino a 10 Hz
  nvicini=0
  do i=1,nn
     if(abs(normale(1,i)-RX).gt.3.0) exit
     nvicini=i
  enddo
  nzona=nq-nn
  do i=1,nn
     if(abs(normale(1,i)-RX).lt.80.) print '(a,3f8.2)','  vicino',normale(1:3,i)
  enddo
  print '(a,4i5)','candidati normali, in QSO, in piu'' in testa, entro 3 Hz: ',nn,nq,nzona,nvicini
  if(nzona.lt.1) error stop 'il DX a 7 Hz non e'' stato messo in testa'
  if(any(inqso(:,1:nvicini).ne.normale(:,1:nvicini))) error stop 'cambiati i segnali entro 3 Hz'
  forte=.false.
  do i=nvicini+1,nvicini+nzona
     if(abs(inqso(1,i)-RX-55.0).lt.4.0) forte=.true.
     if(abs(inqso(1,i)-RX).le.3.0 .or. abs(inqso(1,i)-RX).gt.rx_near_hz) error stop 'in testa un segnale fuori zona'
     visto=.false.
     do k=nvicini+1,nn
        if(all(inqso(:,i).eq.normale(:,k))) visto=.true.
     enddo
     if(.not.visto) error stop 'in testa un segnale che la lista normale non ha'
  enddo
  if(.not.forte) error stop 'il vicino piu'' forte non e'' in testa'
  if(abs(inqso(1,nvicini+nzona)-RX).gt.rx_zone_hz) error stop 'in testa un vicino piu'' debole della zona RX'
  if(any(inqso(:,nvicini+nzona+1:nq).ne.normale(:,nvicini+1:nn))) error stop 'il resto della lista e'' cambiato'
  do i=1,na
     if(i.gt.nvicini) exit
     if(abs(altro(1,i)-RX).gt.3.0 .and. abs(altro(1,i)-RX).le.rx_zone_hz .and. altro(3,i).lt.altro(3,min(na,nvicini+1))) &
          error stop 'zona RX anche nel thread sbagliato'
  enddo
  print '(a)','test_ft8_rx_zone_first: ok'

contains

  integer function semi()
    call random_seed(size=semi)
  end function semi

  subroutine lista(lqsothread,lqso,cand,n)
    logical, intent(in) :: lqsothread,lqso
    real, intent(out) :: cand(4,510)
    integer, intent(out) :: n
    logical(1) :: lq
    lq=lqsothread
    cand=0.
    call mtd_prepare(dd,1,cooperative=.true.)
    call sync8var(dd,200,3000,1.3,RX,cand,n,-62,62,1,lq,lqso,100,0,0)
  end subroutine lista

  subroutine aggiungi(hz,db)
    real, intent(in) :: hz,db
    integer :: itone(79),j
    complex :: xj
    do j=1,79
       itone(j)=mod(j*5+int(hz),8)
    enddo
    itone(1:7)=icos7; itone(37:43)=icos7; itone(73:79)=icos7
    call gen_ft8wave(itone,79,1920,2.0,12000.0,hz,xj,wave,0,NW)
    dd(6001:6000+NW)=dd(6001:6000+NW)+100.0*sqrt(2.0*2500.0/6000.0*10.0**(0.1*db))*wave
  end subroutine aggiungi
end program test_ft8_rx_zone_first
