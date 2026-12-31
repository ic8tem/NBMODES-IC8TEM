! NBMODES-IC8TEM (30/12, voci 888, 909, 911): passaggio a fase seguita su segnali fatti qui, con rumore a seme fisso.
! - segnali deboli a -21 dB: deve leggerne quasi tutti, a frequenza, ritardo e messaggio giusti;
! - voce 913, dieci scariche brevi sopra un segnale a -16 dB: ne legge 7 su 10 (3 senza la correzione), niente righe false;
! - voce 912, l'arresto anticipato scatta sul rumore e non cambia le righe;
! - voce 910, sotto il margine sicuro la riga esce segnata «al limite», una volta sola e mai se e' gia' nota;
! - voce 917, chi chiama me passa subito dopo la zona della frequenza RX, anche se e' il piu' debole;
! - solo rumore: nessuna riga; - un messaggio gia' noto non si ripete; - senza tempo non fa niente.
program test_nbm_ft8_phase
  use nbm_ft8_phase_pass
  use packjt77, only: pack77_state
  use ft8_codec_context, only: get_ft8_codec_state
  implicit none
  integer, parameter :: NMAX=180000,NW=79*1920
  type(pack77_state), pointer :: codec
  type(fp_line) :: lines(FP_MAXNEW)
  character(len=37) :: known(1),msgs(4),sent
  real, allocatable :: dd(:),wave(:),dd2(:)
  type(fp_line) :: tutte(FP_MAXNEW)
  integer :: ntutte,limite
  complex :: xjunk
  integer :: itone(79),i3,n3,i,j,nl,ok,fals
  integer*1 :: bits(77)
  integer, allocatable :: seed(:)
  real :: f,amp
  allocate(dd(NMAX),wave(NW),dd2(NMAX))
  limite=fp_maxunsat
  codec => get_ft8_codec_state()
  call random_seed(size=i); allocate(seed(i)); seed=888; call random_seed(put=seed)
  msgs=[character(len=37) :: 'CQ IC8TEM JN70','K1ABC W9XYZ EN37','DL1ABC IK0NHT -15','F5NZ LA8ENA RR73']
  known=' '
  ok=0; fals=0
  do i=1,8
     call noise()
     f=600.+271.3*i
     i3=-1; n3=-1
     call genft8(msgs(mod(i,4)+1),i3,n3,sent,bits,itone)
     call gen_ft8wave(itone,79,1920,2.0,12000.0,f,xjunk,wave,0,NW)
     amp=100.*sqrt(2.*2500./6000.*10.**(-2.1))
     dd(6001:6000+NW)=dd(6001:6000+NW)+amp*wave
     dd2=dd
     call fp_pass(dd,200,4000,1500,known,0,codec,lines,nl,0.)
     if(i.le.4) then
        fp_maxunsat=99
        call fp_pass(dd2,200,4000,1500,known,0,codec,tutte,ntutte,0.)
        fp_maxunsat=limite
        if(nl.ne.ntutte .or. any(lines(1:nl)%msg.ne.tutte(1:nl)%msg)) error stop 'arresto anticipato: righe diverse'
     endif
     do j=1,nl
        if(lines(j)%msg.eq.sent .and. abs(lines(j)%freq-f).lt.2. .and. abs(lines(j)%dt-0.5).lt.0.05) then
           ok=ok+1
        else
           fals=fals+1
        endif
     enddo
  enddo
  print *,'letti',ok,'su 8, falsi',fals
  if(ok.lt.5 .or. fals.ne.0) error stop 'segnali deboli'
  do i=1,6
     call noise()
     call fp_pass(dd,200,4000,1500,known,0,codec,lines,nl,0.)
     if(nl.ne.0) error stop 'riga inventata dal rumore'
     if(3*fp_nstop.lt.fp_ntry) error stop 'arresto anticipato che non scatta'
  enddo
  call noise()
  dd(6001:6000+NW)=dd(6001:6000+NW)+4.*amp*wave
  dd2=dd
  fp_minmargin=1.e6                       ! niente e' sicuro: la stessa riga diventa «al limite»
  call fp_pass(dd2,200,4000,1500,known,0,codec,lines,nl,0.)
  if(nl.ne.1) error stop 'riga al limite: una sola'
  if(.not.lines(1)%limite .or. lines(1)%msg.ne.sent) error stop 'riga al limite non segnata'
  if(any(dd2.ne.dd)) error stop 'riga al limite tolta dall audio'
  known(1)=sent
  dd2=dd
  call fp_pass(dd2,200,4000,1500,known,1,codec,lines,nl,0.)
  if(nl.ne.0) error stop 'riga al limite gia nota'
  fp_minmargin=5.
  dd2=dd
  call fp_pass(dd2,200,4000,1500,known,0,codec,lines,nl,0.)
  if(nl.ne.1 .or. lines(1)%limite) error stop 'riga sicura segnata al limite'
  call fp_pass(dd,200,4000,1500,known,1,codec,lines,nl,0.)
  if(nl.ne.0) error stop 'riga gia nota ripetuta'
  call fp_pass(dd,200,4000,1500,known,0,codec,lines,nl,1.e-6)
  if(nl.ne.0) error stop 'tempo finito non rispettato'
  call scariche(ok,fals)
  print *,'con scariche: letti',ok,'su 10, falsi',fals
  if(ok.lt.5 .or. fals.ne.0) error stop 'scariche'
  call precedenza()
  print *,'tutto giusto'
contains
! otto segnali a -5 dB per altri, uno a -20 dB per me in fondo alla lista, uno nella zona RX a meta' lista
  subroutine precedenza()
    real :: cand(3,1000),prima(3,1000)
    integer :: c,mybits(27),n,giusti
    giusti=0
    do n=1,5
       call noise()
       cand=0.
       do c=1,10
          f=500.+300.*c
          i3=-1; n3=-1
          if(c.eq.10) then
             call genft8('IC8TEM K1ABC -15                     ',i3,n3,sent,bits,itone)
             mybits=2*bits(1:27)-1
          else
             call genft8(msgs(mod(c,4)+1),i3,n3,sent,bits,itone)
          endif
          call gen_ft8wave(itone,79,1920,2.0,12000.0,f,xjunk,wave,0,NW)
          amp=100.*sqrt(2.*2500./6000.*10.**merge(-2.0,-0.5,c.eq.10))
          dd(6001:6000+NW)=dd(6001:6000+NW)+amp*wave
          cand(:,c)=[f+1.,0.01,20.-c]
       enddo
       prima=cand
       call fp_first(dd,cand,10,1998,mybits,i)          ! zona RX: il quinto, 2000 Hz
       if(i.eq.1 .and. cand(1,1).eq.prima(1,5) .and. cand(1,2).eq.prima(1,10) .and. cand(1,3).eq.prima(1,1)) giusti=giusti+1
       if(abs(sum(cand)-sum(prima)).gt.0.1) error stop 'precedenza: candidati persi'
    enddo
    print *,'precedenza: giusti',giusti,'su 5'
    if(giusti.lt.4) error stop 'precedenza a chi chiama me'
    mybits(1)=99; cand=prima
    call fp_first(dd,cand,10,1998,mybits,i)
    if(i.ne.0 .or. any(cand.ne.prima)) error stop 'precedenza senza nominativo'
  end subroutine precedenza

! 10 scariche di 0,16 s a tutta banda, 4 volte il rumore
  subroutine scariche(letti,falsi)
    integer, intent(out) :: letti,falsi
    integer :: c,m,b,k0,k
    real :: u,v
    letti=0; falsi=0
    known=' '
    do c=1,10
       call noise()
       f=600.+171.3*c
       i3=-1; n3=-1
       call genft8(msgs(mod(c,4)+1),i3,n3,sent,bits,itone)
       call gen_ft8wave(itone,79,1920,2.0,12000.0,f,xjunk,wave,0,NW)
       amp=100.*sqrt(2.*2500./6000.*10.**(-1.6))
       dd(6001:6000+NW)=dd(6001:6000+NW)+amp*wave
       do b=1,10
          call random_number(u)
          k0=6000+int(u*(NW-1920))
          do k=1,1920
             call random_number(u); call random_number(v)
             dd(k0+k)=dd(k0+k)+400.*sqrt(-2.*log(1.-u))*cos(6.2831853*v)
          enddo
       enddo
       call fp_pass(dd,200,4000,1500,known,0,codec,lines,nl,0.)
       do m=1,nl
          if(lines(m)%msg.eq.sent) then
             letti=letti+1
          else
             falsi=falsi+1
          endif
       enddo
    enddo
  end subroutine scariche

  subroutine noise()
    integer :: k
    real :: u,v
    do k=1,NMAX,2
       call random_number(u); call random_number(v)
       u=100.*sqrt(-2.*log(1.-u))
       dd(k)=u*cos(6.2831853*v); dd(k+1)=u*sin(6.2831853*v)
    enddo
  end subroutine noise
end program test_nbm_ft8_phase
