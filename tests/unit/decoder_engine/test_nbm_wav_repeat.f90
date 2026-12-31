! IC8TEM-Claude (31/12, voce 892): lo stesso file WAV da' sempre le stesse righe, qualunque cosa si sia letto o ascoltato prima.
! Il nominativo composto PJ4/K1ABC si impara dal suo CQ: chi lo sa scrive «<PJ4/K1ABC> W9XYZ -11», chi no «<...> W9XYZ -11».
program test_nbm_wav_repeat
  use iso_c_binding, only: c_int16_t,c_int64_t
  use decoder_engine, only: engine_host_decode_request,attempt_request,host_decode_context
  use decode_completion_module, only: decode_completion_result
  use decoder_callbacks, only: nbm_period_utc,nbm_period_n,nbm_period_msgs
  use jt9_params_init, only: cli_args_t
  use jt9_wav_request, only: build_wav_request
  use ft8_codec_context, only: genft8_for_state
  use packjt77, only: pack77_state,initialize_pack77_state
  use prog_args, only: data_dir,temp_dir,share_dir,persist_hash
  implicit none
  integer, parameter :: NMAX=180000,NW=79*1920
  integer(c_int16_t), allocatable, target :: impara(:),usa(:)
  integer(c_int64_t) :: id=0
  character(len=400) :: solo,r
  integer :: u,ios
  logical :: mtd
  integer :: giro

  data_dir='.'; temp_dir='.'; share_dir='.'; persist_hash=.true.
  open(newunit=u,file='nbm_hashcalls.txt',status='replace'); write(u,'(a)') 'EA8/DL1XYZ'; close(u)
  allocate(impara(NMAX),usa(NMAX))
  call audio(['CQ PJ4/K1ABC         ','CQ W9XYZ EN37        '],1,impara)
  call audio(['<PJ4/K1ABC> W9XYZ -11','CQ JA1ABC PM95       '],2,usa)

  do giro=1,2                                   ! decoder di WSJT-X e multithread
     mtd=giro.eq.2
     call leggi(usa,120000,1,solo)
     call vero(index(solo,'<...> W9XYZ -11').gt.0,'il file da solo non sa il nominativo')
     call vero(index(solo,'CQ JA1ABC PM95').gt.0,'secondo segnale')
     call leggi(usa,120000,1,r);  call vero(r.eq.solo,'stesso file riaperto')
     call leggi(impara,110000,1,r)
     call vero(index(r,'CQ PJ4/K1ABC').gt.0,'CQ letto')
     call leggi(usa,120000,1,r);  call vero(r.eq.solo,'dopo un file di un''ora prima')
     ! una serie di file di fila tiene la memoria
     call leggi(impara,115945,1,r)
     call leggi(usa,120000,1,r);  call vero(index(r,'<PJ4/K1ABC> W9XYZ -11').gt.0,'serie di file')
     ! a cavallo della mezzanotte
     call leggi(impara,235945,1,r)
     call leggi(usa,0,1,r);       call vero(index(r,'<PJ4/K1ABC> W9XYZ -11').gt.0,'serie a mezzanotte')
     ! in aria: la memoria resta, anche con dei file letti in mezzo
     call leggi(impara,100000,0,r)
     call leggi(usa,120000,1,r);  call vero(r.eq.solo,'file dopo l''ascolto')
     call leggi(usa,100500,0,r);  call vero(index(r,'<PJ4/K1ABC> W9XYZ -11').gt.0,'l''ascolto ricorda ancora')
  enddo
  ! i nominativi dei file non vanno nella tabella su disco, quella dell'ascolto si'
  open(newunit=u,file='nbm_hashcalls.txt',status='old')
  r=' '
  do
     read(u,'(a)',iostat=ios) solo
     if(ios.ne.0) exit
     r=trim(r)//' '//trim(solo)
  enddo
  close(u)
  call vero(index(r,'PJ4/K1ABC').gt.0 .and. index(r,'EA8/DL1XYZ').gt.0,'tabella su disco dell''ascolto')
  print '(a)','test_nbm_wav_repeat: ok'

contains

  subroutine leggi(x,utc,source,righe)
    integer(c_int16_t), target, intent(in) :: x(:)
    integer, intent(in) :: utc,source
    character(len=*), intent(out) :: righe
    type(cli_args_t) :: args
    type(attempt_request) :: request
    type(host_decode_context) :: context
    type(decode_completion_result) :: completion
    integer :: i
    args%ndepth=3; args%nmt=2; args%multift8=mtd
    id=id+1
    call build_wav_request(args,8,15.d0,utc,50,mtd,id,1,0,request)
    request%source=source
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

  subroutine audio(msg,seme,x)
    character(len=*), intent(in) :: msg(:)
    integer, intent(in) :: seme
    integer(c_int16_t), intent(out) :: x(:)
    type(pack77_state) :: codec
    character(len=37) :: m,inviato
    integer :: i3,n3,itone(79),k,n,s(64)
    integer*1 :: bits(77)
    real, allocatable :: d(:),w(:)
    real :: a,b
    complex :: xj
    allocate(d(NMAX),w(NW))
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
       d(6001:6000+NW)=d(6001:6000+NW)+100.*w          ! circa -1 dB
    enddo
    x=int(nint(d),c_int16_t)
  end subroutine audio
end program test_nbm_wav_repeat
