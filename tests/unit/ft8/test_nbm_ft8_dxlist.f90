! NBMODES-IC8TEM (31/12, voce 914): confronto diretto col segnale delle risposte possibili del DX, rumore a seme fisso.
! - a -23 dB, senza locatore: la risposta giusta, sicura, a frequenza e ritardo giusti; anche col nominativo composto;
! - RR73 scritto come locatore (altri bit, stesso testo): letto come RR73;
! - un'altra stazione sentita con lo stesso codice corto (hash) del mio nominativo: la risposta si legge lo stesso;
! - solo rumore, DX che chiama CQ, DX che risponde a un altro, un altro che chiama me: mai una riga sicura;
! - il DX gia' letto nel periodo: niente; letto altrove (piu' segnali insieme): solo al limite.
program test_nbm_ft8_dxlist
  use nbm_ft8_dxlist
  use packjt77, only: pack77_state,ihashcall,save_hash_call_for_state
  use ft8_codec_context, only: get_ft8_codec_state,genft8_for_state
  implicit none
  integer, parameter :: NMAX=180000,NW=79*1920
  type(pack77_state), pointer :: codec
  type(dx_result) :: r
  character(len=12) :: me,dx
  character(len=37) :: noti(1),vuoto(0),buone(6),altre(5),sent
  real :: hz(1),niente(0),amp,f
  real, allocatable :: dd(:),wave(:)
  integer, allocatable :: seed(:)
  integer :: i,esito,ok,sic,n10,n12,n22
  character(len=13) :: c13
  logical :: loc=.false.
  allocate(dd(NMAX),wave(NW))
  codec => get_ft8_codec_state()
  call random_seed(size=i); allocate(seed(i)); seed=914; call random_seed(put=seed)
  me='IC8TEM'
  codec%mycall13=me                          ! come nel decoder (ft8b.f90): il mio non entra nella tabella degli hash
  buone=[character(len=37) :: 'IC8TEM JA1XYZ -15','IC8TEM JA1XYZ R-18','IC8TEM JA1XYZ RR73','IC8TEM JA1XYZ 73',          &
       'IC8TEM <PJ4/K1ABC> -12','<IC8TEM> PJ4/K1ABC RR73']
  ok=0; sic=0
  do i=1,6
     dx='JA1XYZ'
     if(i.ge.5) dx='PJ4/K1ABC'
     f=500.+311.7*i
     call segnale(buone(i),-23.,f)
     call dx_pass(dd,nint(f)+2,me,dx,vuoto,niente,codec,r,esito)
     if(esito.eq.0) cycle
     if(r%msg.ne.buone(i)) error stop 'risposta sbagliata'
     if(abs(r%freq-f).gt.1.5 .or. abs(r%dt-0.5).gt.0.05) error stop 'frequenza o ritardo sbagliati'
     if(r%evidence%has_tones.ne.1) error stop 'toni mancanti'
     ok=ok+1
     if(esito.eq.2) sic=sic+1
  enddo
  print *,'a -23 dB: lette',ok,'su 6, sicure',sic
  if(ok.lt.6 .or. sic.lt.4) error stop 'risposte deboli perse'
  dx='JA1XYZ'
  loc=.true.
  call segnale(buone(3),-20.,1500.)
  loc=.false.
  call dx_pass(dd,1500,me,dx,vuoto,niente,codec,r,esito)
  if(esito.ne.2 .or. r%msg.ne.buone(3)) error stop 'RR73 come locatore'
  ! W0AAA, W0AAB...: il primo con lo stesso hash a 12 bit di IC8TEM
  dx='PJ4/K1ABC'
  call segnale(buone(6),-20.,1500.)
  c13=me
  n12=ihashcall(c13,12)
  do i=0,17575
     c13='W0'//achar(65+i/676)//achar(65+mod(i/26,26))//achar(65+mod(i,26))
     if(ihashcall(c13,12).eq.n12) exit
  enddo
  if(i.gt.17575) error stop 'nessuna collisione trovata'
  call save_hash_call_for_state(codec,c13,n10,n12,n22)
  call dx_pass(dd,1500,me,dx,vuoto,niente,codec,r,esito)
  if(esito.ne.2 .or. r%msg.ne.buone(6)) error stop 'hash uguale a un altra stazione'
  dx='JA1XYZ'
  altre=[character(len=37) :: 'CQ JA1XYZ PM95','K1ABC JA1XYZ -15','DL1ABC JA1XYZ RR73','IC8TEM W9XYZ -15','IC8TEM JA1XYZ PM95']
  do i=1,15
     call segnale(altre(mod(i,5)+1),-6.-6.*((i-1)/5),1200.)
     call dx_pass(dd,1200,me,dx,vuoto,niente,codec,r,esito)
     if(esito.eq.2) error stop 'riga sicura da un altro messaggio'
  enddo
  do i=1,10
     call segnale(' ',0.,0.)
     call dx_pass(dd,600+200*i,me,dx,vuoto,niente,codec,r,esito)
     if(esito.ne.0) error stop 'riga dal rumore'
  enddo
  call segnale(buone(3),-18.,1500.)
  noti='K1ABC JA1XYZ -15'; hz=1501.
  call dx_pass(dd,1500,me,dx,noti,hz,codec,r,esito)
  if(esito.ne.0) error stop 'DX gia letto qui'
  hz=900.
  call dx_pass(dd,1500,me,dx,noti,hz,codec,r,esito)
  if(esito.ne.1) error stop 'DX letto altrove: solo al limite'
  noti='IC8TEM JA1XYZ RR73'
  call dx_pass(dd,1500,me,dx,noti,hz,codec,r,esito)
  if(esito.ne.0) error stop 'risposta gia letta'
  noti='CQ K1ABC FN42'
  call dx_pass(dd,1500,me,dx,noti,hz,codec,r,esito)
  if(esito.ne.2) error stop 'un altra stazione non deve contare'
  dx=' '
  call dx_pass(dd,1500,me,dx,vuoto,niente,codec,r,esito)
  if(esito.ne.0) error stop 'senza DX'
  print *,'tutto giusto'
contains
  subroutine segnale(msg,db,hz0)
    character(len=*), intent(in) :: msg
    real, intent(in) :: db,hz0
    integer :: k,i3,n3,itone(79)
    integer*1 :: bits(77)
    complex :: xj
    real :: u,v
    character(len=37) :: m
    do k=1,NMAX,2
       call random_number(u); call random_number(v)
       u=100.*sqrt(-2.*log(1.-u))
       dd(k)=u*cos(6.2831853*v); dd(k+1)=u*sin(6.2831853*v)
    enddo
    if(msg.eq.' ') return
    m=msg
    call genft8_for_state(codec,m,i3,n3,sent,bits,itone)
    if(loc) then                             ! i 15 bit del locatore RR73
       do k=0,14
          bits(74-k)=int(ibits(32373,k,1),1)
       enddo
       call get_ft8_tones_from_77bits(bits,itone)
    endif
    call gen_ft8wave(itone,79,1920,2.0,12000.0,hz0,xj,wave,0,NW)
    amp=100.*sqrt(2.*2500./6000.*10.**(0.1*db))
    dd(6001:6000+NW)=dd(6001:6000+NW)+amp*wave
  end subroutine segnale
end program test_nbm_ft8_dxlist
