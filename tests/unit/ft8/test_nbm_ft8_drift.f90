! NBMODES-IC8TEM (31/12, voce 763): segnali FT8 che scivolano in frequenza (QO-100), su tutta la banda; rumore a seme fisso.
! - deriva di +-0,5, +-1 e +-2 Hz/s a -15 dB, lontano dalla frequenza RX: li legge, con frequenza a meta', ritardo e deriva giusti;
! - la fase seguita della voce 888, da sola, quelli a 1 e 2 Hz/s non li legge;
! - una riga gia' nota non si ripete; 5 Hz/s e' fuori dall'intervallo e non si cerca; solo rumore: nessuna riga;
! - bordi della banda e bande strette: nessun accesso fuori dai limiti (il test e' compilato con -fcheck=bounds).
program test_nbm_ft8_drift
  use nbm_ft8_phase_pass, only: fp_pass,fp_line,FP_MAXNEW
  use nbm_ft8_drift_pass
  use packjt77, only: pack77_state
  use ft8_codec_context, only: get_ft8_codec_state
  implicit none
  integer, parameter :: NMAX=180000,NW=79*1920
  type(pack77_state), pointer :: codec
  type(fp_line) :: l8(FP_MAXNEW),ld(DP_MAXNEW)
  character(len=37) :: known(1),sent,msgs(6)
  real, allocatable :: dd(:),d2(:)
  integer, allocatable :: seed(:)
  real :: rates(DP_MAXNEW),f
  real, parameter :: DER(6)=[0.5,-0.5,1.,-1.,2.,-2.]
  integer :: i,j,nl,nd,letti,falsi,prima
  allocate(dd(NMAX),d2(NMAX))
  codec => get_ft8_codec_state()
  call random_seed(size=i); allocate(seed(i)); seed=763; call random_seed(put=seed)
  msgs=[character(len=37) :: 'CQ IC8TEM JN70','K1ABC W9XYZ EN37','DL1ABC IK0NHT -15','F5NZ LA8ENA RR73','CQ PA1HD JO22','CQ DK5EW JN48']
  known=' '
  letti=0; falsi=0; prima=0
  do i=1,6
     f=500.+411.3*i
     call noise()
     call add(msgs(i),f,DER(i),-15.)
     d2=dd
     call fp_pass(d2,200,4000,1500,known,0,codec,l8,nl,0.)
     if(abs(DER(i)).ge.1.) prima=prima+count(.not.l8(1:nl)%limite)
     call dp_pass(dd,200,4000,known,0,codec,ld,rates,nd,0.)
     do j=1,nd
        if(ld(j)%msg.eq.sent .and. abs(ld(j)%freq-f).lt.2. .and. abs(ld(j)%dt-0.5).lt.0.05 .and. abs(rates(j)-DER(i)).lt.0.2) then
           letti=letti+1
        else
           falsi=falsi+1
        endif
     enddo
  enddo
  print *,'letti',letti,'su 6, falsi',falsi,', gia'' letti dalla 888 a 1 e 2 Hz/s',prima
  if(letti.lt.5 .or. falsi.ne.0) error stop 'segnali con deriva'
  if(prima.ne.0) error stop 'la 888 li leggeva gia'': il confronto non vale'

  known(1)=sent                                      ! l'ultimo, letto o no: non deve uscire
  call dp_pass(dd,200,4000,known,1,codec,ld,rates,nd,0.)
  if(nd.ne.0) error stop 'riga gia'' nota ripetuta'

  call noise()
  call add(msgs(1),1500.,5.,-8.)
  known=' '
  call dp_pass(dd,200,4000,known,0,codec,ld,rates,nd,0.)
  if(nd.ne.0) error stop 'deriva oltre l''intervallo'

  do i=1,4
     call noise()
     call dp_pass(dd,merge(0,200,i.eq.1),merge(6000,4000,i.eq.1),known,0,codec,ld,rates,nd,0.)
     if(nd.ne.0) error stop 'riga inventata dal rumore'
  enddo
  call add(msgs(2),30.,2.,0.)                        ! ai bordi
  call add(msgs(3),5930.,-2.,0.)
  call dp_pass(dd,0,6000,known,0,codec,ld,rates,nd,0.)
  call dp_pass(dd,1490,1510,known,0,codec,ld,rates,nd,0.)
  if(nd.ne.0) error stop 'banda troppo stretta'
  dd=0.
  call dp_pass(dd,200,4000,known,0,codec,ld,rates,nd,0.)
  if(nd.ne.0) error stop 'silenzio'
  print '(a)','ok'
contains
! segnale con la frequenza f a meta' trasmissione e deriva d (Hz/s), inizio a 0,5 s
  subroutine add(msg,f0,d,snr)
    character(len=37), intent(in) :: msg
    real, intent(in) :: f0,d,snr
    integer :: itone(79),i3,n3,k
    integer*1 :: bits(77)
    complex, allocatable :: cw(:)
    real, allocatable :: w(:)
    real :: t,ph
    allocate(cw(NW),w(NW))
    i3=-1; n3=-1
    call genft8(msg,i3,n3,sent,bits,itone)
    call gen_ft8wave(itone,79,1920,2.0,12000.0,f0,cw,w,1,NW)
    do k=1,NW
       t=(k-1)/12000.-6.32
       ph=3.14159265*d*t*t
       dd(6000+k)=dd(6000+k)+100.*sqrt(2.*2500./6000.*10.**(0.1*snr))*real(cw(k)*cmplx(cos(ph),sin(ph)))
    enddo
  end subroutine add

  subroutine noise()
    real :: u,v
    integer :: k
    do k=1,NMAX
       call random_number(u); call random_number(v)
       dd(k)=100.*sqrt(-2.*log(max(u,1.e-30)))*cos(6.2831853*v)
    enddo
  end subroutine noise
end program test_nbm_ft8_drift
