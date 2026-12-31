! NBMODES-IC8TEM (31/12, voce 915): confronto coi CQ recenti su segnali fatti qui, con rumore a seme fisso.
! - il CQ di una stazione dell'elenco a -25 dB si legge, al posto giusto;
! - la stazione che non trasmette piu', chi chiama CQ al suo posto (anche con una lettera diversa) e la stessa stazione che manda
!   altro non danno mai una riga sicura; - chi si e' gia' letto nel periodo non si prova; - elenco rovinato: le righe si saltano.
program test_nbm_ft8_recent_cq
  use nbm_ft8_recent_cq
  use packjt77, only: pack77_state
  use ft8_codec_context, only: get_ft8_codec_state
  implicit none
  integer, parameter :: NMAX=180000,NW=79*1920
  type(pack77_state), pointer :: codec
  type(rq_entry) :: list(RQ_MAX)
  type(rq_line) :: lines(RQ_MAX)
  character(len=37) :: known(1)
  real, allocatable :: dd(:),wave(:)
  real :: sbase(1920)
  integer :: i,n,nl,lu,letti
  integer, allocatable :: seed(:)
  allocate(dd(NMAX),wave(NW))
  codec => get_ft8_codec_state()
  call random_seed(size=i); allocate(seed(i)); seed=915; call random_seed(put=seed)
  sbase=40.; known=' '
  list(1)%msg='CQ IK0NHT JN61'; list(1)%freq=1201.; list(1)%dt=0.1
  list(2)%msg='CQ DX F5SJF JN08'; list(2)%freq=2000.; list(2)%dt=-0.3
  letti=0
  do i=1,6
     call noise(); call add('CQ IK0NHT JN61',1200.4,0.13,-25.)
     call rq_pass(dd,list,2,known,0,sbase,codec,lines,nl)
     if(nl.ge.1) then
        if(nl.ne.1 .or. lines(1)%msg.ne.'CQ IK0NHT JN61' .or. abs(lines(1)%freq-1200.4).gt.1. .or.            &
             abs(lines(1)%dt-0.63).gt.0.03) error stop 'riga sbagliata'
        if(.not.lines(1)%limite) letti=letti+1
     endif
  enddo
  print *,'letti',letti,'su 6'
  if(letti.lt.5) error stop 'CQ debole non letto'
  if(.not.rq_near(lines,nl,1200.,0.6) .or. rq_near(lines,nl,1250.,0.6)) error stop 'rq_near'
! gia' letto nel periodo, con lo stesso CQ o con altro
  known(1)='CQ IK0NHT JN61'; call rq_pass(dd,list,2,known,1,sbase,codec,lines,nl)
  if(nl.ne.0) error stop 'CQ gia letto'
  known(1)='K1ABC IK0NHT -10'; call rq_pass(dd,list,2,known,1,sbase,codec,lines,nl)
  if(nl.ne.0) error stop 'stazione gia letta'
  known=' '
  do i=1,12
     call noise()
     if(mod(i,4).eq.1) call add('CQ SP1ZMO JO73',1201.,0.1,-14.-i)
     if(mod(i,4).eq.2) call add('CQ IK0NHX JN61',1201.,0.1,-14.-i)
     if(mod(i,4).eq.3) call add('K1ABC IK0NHT -10',1201.,0.1,-14.-i)
     call rq_pass(dd,list,2,known,0,sbase,codec,lines,nl)
     if(any(.not.lines(1:nl)%limite)) error stop 'riga falsa sicura'
     if(nl.gt.0 .and. mod(i,4).ne.2) error stop 'riga falsa al limite'
  enddo
! elenco su file
  open(newunit=lu,file='cq-recenti-prova.txt',status='replace')
  write(lu,'(a)') '1201 0.1 CQ IK0NHT JN61'
  write(lu,'(a)') ''
  write(lu,'(a)') 'sporca'
  write(lu,'(a)') '99999 0.1 CQ K1ABC FN42'
  write(lu,'(a)') 'x y CQ K1ABC FN42'
  write(lu,'(a)') '2000 -0.3 CQ DX F5SJF JN08'
  write(lu,'(a)') '1500 0.1 K1ABC W9XYZ'
  close(lu)
  call rq_load('cq-recenti-prova.txt',list,n)
  open(newunit=lu,file='cq-recenti-prova.txt'); close(lu,status='delete')
  if(n.ne.2) error stop 'elenco'
  if(list(1)%msg.ne.'CQ IK0NHT JN61' .or. abs(list(2)%dt+0.3).gt.1.e-3 .or. list(2)%msg.ne.'CQ DX F5SJF JN08') error stop 'elenco letto male'
  call rq_load('non-c-e.txt',list,n)
  if(n.ne.0) error stop 'elenco che manca'
  call rq_pass(dd,list,0,known,0,sbase,codec,lines,nl)
  if(nl.ne.0) error stop 'elenco vuoto'
  print *,'tutto giusto'
contains
  subroutine add(msg,f,dt,db)
    character(len=*), intent(in) :: msg
    real, intent(in) :: f,dt,db
    character(len=37) :: m,sent
    integer :: itone(79),i3,n3,i0
    integer*1 :: bits(77)
    complex :: xj
    m=msg; i3=-1; n3=-1
    call genft8(m,i3,n3,sent,bits,itone)
    call gen_ft8wave(itone,79,1920,2.0,12000.0,f,xj,wave,0,NW)
    i0=6000+nint(dt*12000.)
    dd(i0+1:i0+NW)=dd(i0+1:i0+NW)+100.*sqrt(2.*2500./6000.*10.**(0.1*db))*wave
  end subroutine add
  subroutine noise()
    integer :: k
    real :: u,v
    do k=1,NMAX,2
       call random_number(u); call random_number(v)
       u=100.*sqrt(-2.*log(1.-u))
       dd(k)=u*cos(6.2831853*v); dd(k+1)=u*sin(6.2831853*v)
    enddo
  end subroutine noise
end program test_nbm_ft8_recent_cq
