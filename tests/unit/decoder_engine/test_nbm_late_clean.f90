! IC8TEM-Claude (31/12, voce 889): il multithread lascia l'audio ripulito, la beta8 tardiva lo legge in coda e aggiunge solo righe
! nuove. Senza file, col file di un altro periodo o a meta' le righe sono quelle di prima. NBM_FT8_CLEAN la mette ctest.
program test_nbm_late_clean
  use iso_c_binding, only: c_int16_t,c_int64_t
  use decoder_engine, only: engine_host_decode_request,attempt_request,host_decode_context
  use decode_completion_module, only: decode_completion_result
  use decoder_callbacks, only: nbm_period_utc,nbm_period_n,nbm_period_msgs
  use jt9_params_init, only: cli_args_t
  use jt9_wav_request, only: build_wav_request
  use ft8_codec_context, only: genft8_for_state
  use packjt77, only: pack77_state,initialize_pack77_state
  use prog_args, only: data_dir,temp_dir,share_dir
  use ft8_a7, only: a7_solid,a7_nsync
  use nbm_ft8_late_clean, only: late_clean_write,late_clean_read,late_rows
  implicit none
  integer, parameter :: NMAX=180000,NW=79*1920
  character(len=*), parameter :: FILE='nbm_ft8_clean.raw'
  integer(c_int16_t), allocatable, target :: uno(:),due(:),iw(:),debole(:)
  integer(c_int64_t) :: id=0
  character(len=400) :: solo,r
  integer :: u
  logical :: ex
  real :: prima,dopo
  type(late_rows) :: ora,prima30
  character(len=37) :: nessuna(0),storia(1)='K1ABC W9XYZ EN37'
  real :: zero(0)

  data_dir='.'; temp_dir='.'; share_dir='.'
  allocate(uno(NMAX),due(NMAX),iw(NMAX),debole(NMAX))
  call audio(['CQ K1ABC FN42         ','CQ JA1ABC PM95        '],1,uno)
  call audio(['CQ K1ABC FN42         ','CQ W9XYZ EN37         '],2,due)
  call togli(FILE); call togli('nbm_late_clean.cfg')

  ! il multithread scrive solo se la finestra lo chiede
  call leggi(uno,120000,.true.,r)
  inquire(file=FILE,exist=ex); call vero(.not.ex,'nessun file senza richiesta')
  open(newunit=u,file='nbm_late_clean.cfg',status='replace'); write(u,'(i1)') 1; close(u)
  call leggi(uno,120000,.true.,r)
  call vero(index(r,'K1ABC').gt.0 .and. index(r,'JA1ABC').gt.0,'righe del multithread')
  call vero(late_clean_read(FILE,120000,iw,ora,prima30),'file di questo periodo')
  call vero(.not.late_clean_read(FILE,120015,iw,ora,prima30),'file di un altro periodo')
  if(late_clean_read(FILE,120000,iw,ora,prima30)) continue
  prima=sum(real(uno)**2); dopo=sum(real(iw)**2)
  print *,'energia rimasta',dopo/prima
  call vero(dopo.lt.0.75*prima,'segnali letti tolti')

  ! la fase tardiva: senza niente di nuovo le righe non cambiano e non si ripetono
  call leggi(uno,120000,.false.,r)
  call togli(FILE)
  call leggi(uno,120000,.false.,solo)
  call vero(r.eq.solo,'stesse righe')
  ! con la storia di un'altra stazione il segnale forte non esce: si cerca solo il seguito dei QSO, non si rilegge tutto
  call late_clean_write(FILE,115930,real(uno),['CQ DL1ABC JO62                       '],[2300.],[0.])
  call late_clean_write(FILE,120000,real(due),nessuna,zero,zero)
  call leggi(uno,120000,.false.,r); call vero(r.eq.solo,'solo a7')
  a7_nsync=5; call vero(a7_solid(48) .and. .not.a7_solid(49),'a7 solida, 5 toni')
  a7_nsync=8; call vero(a7_solid(58) .and. .not.a7_solid(59),'a7 solida, 8 toni')
  a7_nsync=4; call vero(.not.a7_solid(10),'a7 senza sincronismo')
  ! il CQ sentito 30 s prima che sta solo nell'audio ripulito esce (a7), quello gia' letto no
  call late_clean_write(FILE,115930,real(uno),['CQ W9XYZ EN37                        '],[1700.],[0.])
  call late_clean_write(FILE,120000,real(due),nessuna,zero,zero)
  call leggi(uno,120000,.false.,r)
  call vero(index(r,trim(solo)).eq.1 .and. index(r,'CQ W9XYZ EN37').gt.0,'riga nuova in coda')
  call vero(index(r,'K1ABC').eq.index(r,'K1ABC',back=.true.),'riga ripetuta')
  ! file di un altro periodo, o a meta'
  call late_clean_write(FILE,115945,real(due),nessuna,zero,zero)
  call leggi(uno,120000,.false.,r); call vero(r.eq.solo,'altro periodo')
  open(newunit=u,file=FILE,status='replace',access='stream',form='unformatted'); write(u) 120000,due(1:9000); close(u)
  call leggi(uno,120000,.false.,r); call vero(r.eq.solo,'file a meta''')

  ! il seguito di un QSO di 30 s prima: a circa -25 dB da solo non si legge, con la storia si' (a7)
  call audio(['K1ABC W9XYZ R-05      '],3,debole,6.3)
  call late_clean_write(FILE,115930,real(uno),storia,[1100.],[0.])
  call late_clean_write(FILE,120000,real(debole),nessuna,zero,zero)
  call vero(late_clean_read(FILE,120000,iw,ora,prima30),'file con la storia')
  call vero(prima30%n.eq.1 .and. prima30%nutc.eq.115930 .and. prima30%msg(1).eq.storia(1) .and. ora%n.eq.0,'storia di 30 s prima')
  call leggi(uno,120000,.false.,r)
  call vero(index(r,trim(solo)).eq.1 .and. index(r,'K1ABC W9XYZ R-05').gt.0,'a7 dalla storia')
  call late_clean_write(FILE,115930,real(uno),nessuna,zero,zero)
  call late_clean_write(FILE,120000,real(debole),nessuna,zero,zero)
  call leggi(uno,120000,.false.,r); call vero(r.eq.solo,'senza storia')
  call togli(FILE); call togli('nbm_late_clean.cfg')
  print '(a)','test_nbm_late_clean: ok'

contains

  subroutine togli(nome)
    character(len=*), intent(in) :: nome
    integer :: lu,ios
    open(newunit=lu,file=nome,status='old',iostat=ios)
    if(ios.eq.0) close(lu,status='delete')
  end subroutine togli

  subroutine leggi(x,utc,mtd,righe)
    integer(c_int16_t), target, intent(in) :: x(:)
    integer, intent(in) :: utc
    logical, intent(in) :: mtd
    character(len=*), intent(out) :: righe
    type(cli_args_t) :: args
    type(attempt_request) :: request
    type(host_decode_context) :: context
    type(decode_completion_result) :: completion
    integer :: i
    args%ndepth=3; args%nmt=2; args%multift8=mtd
    nbm_period_utc=-1                             ! ogni lettura e' un processo nuovo
    id=id+1
    call build_wav_request(args,8,15.d0,utc,50,mtd,id,1,0,request)
    context=host_decode_context(legacy_mode=8,utc=utc,half_symbol_stage=50)
    call engine_host_decode_request(x,request,context,12000,completion,0,NMAX)
    righe=' '
    if(nbm_period_utc.ne.utc) return
    do i=1,nbm_period_n
       righe=trim(righe)//'|'//trim(nbm_period_msgs(i))
    enddo
  end subroutine leggi

  subroutine vero(ok,che)
    logical, intent(in) :: ok
    character(len=*), intent(in) :: che
    if(ok) return
    print '(4a)','SBAGLIATO: ',che,' -> ',trim(r)
    print '(2a)','   da solo: ',trim(solo)
    error stop 1
  end subroutine vero

  subroutine audio(msg,seme,x,forza)
    real, intent(in), optional :: forza
    character(len=*), intent(in) :: msg(:)
    integer, intent(in) :: seme
    integer(c_int16_t), intent(out) :: x(:)
    type(pack77_state) :: codec
    character(len=37) :: m,inviato
    integer :: i3,n3,itone(79),k,n,s(64)
    integer*1 :: bits(77)
    real, allocatable :: d(:),w(:)
    real :: a,b,amp
    complex :: xj
    allocate(d(NMAX),w(NW))
    amp=100.; if(present(forza)) amp=forza
    call random_seed(size=n); s=seme; call random_seed(put=s(1:min(n,64)))
    do k=1,NMAX,2
       call random_number(a); call random_number(b)
       a=100.*sqrt(-2.*log(1.-a)); d(k)=a*cos(6.2831853*b); d(k+1)=a*sin(6.2831853*b)
    enddo
    call initialize_pack77_state(codec)
    do k=1,size(msg)
       m=msg(k); i3=-1; n3=-1
       call genft8_for_state(codec,m,i3,n3,inviato,bits,itone)
       call gen_ft8wave(itone,79,1920,2.0,12000.0,500.+600.*k,xj,w,0,NW)
       d(6001:6000+NW)=d(6001:6000+NW)+amp*w           ! 100 = circa -1 dB
    enddo
    x=int(nint(d),c_int16_t)
  end subroutine audio
end program test_nbm_late_clean
