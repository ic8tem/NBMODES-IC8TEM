! IC8TEM-Claude (29/12, voce 822): secondo giro di QMAP con le larghezze strette in Q65-60D.
! Un minuto di I/Q con segnali deboli quasi fermi (evanescenza lenta, circa 0,4 Hz) e uno forte passa dalle routine vere di QMAP
! due volte: solo il giro normale, poi anche il secondo. Le righe del giro normale devono restare tutte e per prime, il
! secondo giro ne deve aggiungere, e nessuna riga puo' essere diversa dai messaggi trasmessi.
program test_qmap_narrow_pass
  use timer_impl, only: init_timer, fini_timer
  use prog_args, only: data_dir
  use qmap_decode_ipc, only: ndecodes, result
  use qmap_params, only: MAX_NSMAX, MAX_NFFT, qmap_set_runtime_params, narrow_pass
  implicit none
  integer, parameter :: FS=96000, NS=60*FS, NF=32768, NSIG=20, STEP=480
  real, parameter :: TWOPI=6.2831853
  real dd1,ss1,savg1,dd,ss,savg,fselected
  real*8 fcenter1,fcenter
  integer nutc1,junk(41)
  integer nutc,mousedf,mousefqso,nagain,ndepth,ndiskdat,ntx60,newdat,nfa,nfb,nfcal,nfshift,ntx30a,ntx30b,ntol,n60, &
       nCFOM,nfsample,ndop58,nmode,ndop00,nsave,max_drift,offset,nhsym,junk1,junk2
  character mycall*12,mygrid*6,hiscall*12,hisgrid*6,datetime*20
  logical*1 bAlso30
  common/datcom/dd1(2,MAX_NSMAX),ss1(400,MAX_NFFT),savg1(MAX_NFFT),fcenter1,nutc1,junk
  common/datcom2/dd(2,MAX_NSMAX),ss(400,MAX_NFFT),savg(MAX_NFFT),fcenter,nutc,fselected,mousedf,mousefqso,nagain, &
       ndepth,ndiskdat,ntx60,newdat,nfa,nfb,nfcal,nfshift,ntx30a,ntx30b,ntol,n60,nCFOM,nfsample,ndop58,nmode,    &
       ndop00,nsave,max_drift,offset,nhsym,mycall,mygrid,hiscall,hisgrid,datetime,junk1,junk2,bAlso30
  character*37 msg(NSIG),sent,normal(50)
  character*80 row
  integer i,j,ih,nseed,nnormal,nkhz,nzap
  integer, allocatable :: seed(:)
  real pxdb,slimit,ssz5a(NF)
  logical*1 lstrong(0:1023)

  data_dir='.'
  call qmap_set_runtime_params(FS,NF)
  call ftninit
  call init_timer()
  call random_seed(size=nseed)
  allocate(seed(nseed)); seed=[(822*7919+i*104729,i=1,nseed)]
  call random_seed(put=seed)
  dd1=0.; ss1=0.; savg1=0.
  call add_noise()
  do i=1,NSIG
     write(msg(i),'(a,a1,a)') 'CQ K1',char(64+i),'BC FN42'
     call add_signal(msg(i),5000.d0+(i-1)*4200.d0,merge(-15.,-24.,i.eq.1),sent)
     msg(i)=sent
  enddo
  dd1=anint(17.8*dd1)

  fcenter1=1296.100d0; nutc1=1200; slimit=0.; ih=0
  do i=1,390
     call symspec((i+1)*14400,1,0,0,FS,pxdb,ssz5a,nkhz,ih,nzap,slimit,lstrong)
     if(ih.eq.390) exit
  enddo
  call require(ih.eq.390,'spettri completi')
  close(12,status='delete')                    !all_qmap.txt aperto da ftninit
  open(12,status='scratch')

  call decode(.false.)
  nnormal=ndecodes
  do i=1,nnormal
     normal(i)=text(i)
  enddo
  print '(a,i3)','Righe del giro normale:',nnormal
  call require(any(normal(1:nnormal).eq.msg(1)),'il segnale forte esce dal giro normale')

  call decode(.true.)
  print '(a,i3)','Righe con le larghezze strette:',ndecodes
  call require(ndecodes.ge.nnormal,'nessuna riga in meno')
  do i=1,nnormal
     call require(text(i).eq.normal(i),'le righe del giro normale restano, nello stesso ordine')
  enddo
  do i=1,ndecodes
     call require(any(msg.eq.text(i)),'nessuna riga falsa')
     do j=1,i-1
        call require(text(i).ne.text(j),'nessuna riga doppia')
     enddo
  enddo
  call require(ndecodes.ge.nnormal+3,'il secondo giro aggiunge segnali stretti')

! chiamate che non sono l'ultima del minuto: niente secondo giro, quindi righe uguali
  call decode(.true.,330)
  nnormal=ndecodes
  call decode(.false.,330)
  call require(ndecodes.eq.nnormal,'a meta'' minuto il secondo giro non parte')
  call fini_timer()
  print '(a)','QMAP larghezze strette: passata.'

contains

  subroutine decode(narrow,nstage)
    logical, intent(in) :: narrow
    integer, intent(in), optional :: nstage
    narrow_pass=narrow
    ndecodes=0
    dd=dd1; ss=ss1; savg=savg1
    fcenter=fcenter1; nutc=nutc1; fselected=0.; mousedf=0; mousefqso=100; nagain=0; ndepth=1; ndiskdat=0
    ntx60=0; newdat=1; nfa=55; nfb=145; nfcal=0; nfshift=0; ntx30a=0; ntx30b=0; ntol=100; n60=0; nCFOM=0
    nfsample=FS; ndop58=0; ndop00=0; nsave=0; max_drift=0; offset=0; nhsym=390; nmode=4
    if(present(nstage)) nhsym=nstage
    mycall='K9AN'; mygrid='EN50  '; hiscall=' '; hisgrid=' '; datetime='261229_1200'
    junk1=0; junk2=0; bAlso30=.false.
    call q65c
  end subroutine decode

  character(len=37) function text(k)
    integer, intent(in) :: k
    row=result(k)
    text=row(42:min(78,index(row//char(0),char(0))-1))
  end function text

  subroutine add_noise()
    real u(2,1000)
    integer k
    do k=1,NS,1000
       call random_number(u)
       u(1,:)=sqrt(-2.*log(1.-u(1,:)))
       dd1(1,k:k+999)=u(1,:)*cos(TWOPI*u(2,:))
       dd1(2,k:k+999)=u(1,:)*sin(TWOPI*u(2,:))
    enddo
  end subroutine add_noise

  subroutine add_signal(message,fc,snrdb,msgsent)
! SNR in 2500 Hz; cinque righe fra -0,2 e +0,2 Hz con fase a caso fanno l'allargamento
    character*37, intent(in) :: message
    real*8, intent(in) :: fc
    real, intent(in) :: snrdb
    character*37, intent(out) :: msgsent
    complex fad(0:NS/STEP),z
    real p(5),sig,w
    integer itone(85),i3,n3,k,k0,l
    real*8 phi
    call genq65(message,0,msgsent,itone,i3,n3,0)
    call random_number(p)
    do k=0,NS/STEP
       fad(k)=0.
       do l=1,5
          w=TWOPI*(p(l)+0.1*(l-3)*k*STEP/real(FS))
          fad(k)=fad(k)+cmplx(cos(w),sin(w))/sqrt(5.)
       enddo
    enddo
    if(snrdb.gt.-20.) fad=1.                  !quello forte non svanisce
    sig=sqrt(2.*2500./FS)*10.**(0.05*snrdb)
    k0=nint(3.5*FS)
    phi=0.d0
    do k=0,85*57600-1
       phi=phi-(fc+itone(k/57600+1)*40.d0/3.d0)/FS
       phi=phi-aint(phi)
       l=k0+k
       w=mod(l,STEP)/real(STEP)
       z=sig*((1.-w)*fad(l/STEP)+w*fad(l/STEP+1))*cmplx(cos(TWOPI*real(phi)),sin(TWOPI*real(phi)))
       dd1(1,l+1)=dd1(1,l+1)+real(z)
       dd1(2,l+1)=dd1(2,l+1)+aimag(z)
    enddo
  end subroutine add_signal

  subroutine require(ok,what)
    logical, intent(in) :: ok
    character(len=*), intent(in) :: what
    if(ok) return
    print '(a)','FAIL: '//what
    error stop 1
  end subroutine require
end program test_qmap_narrow_pass

real function sec_midn()
! al posto di quella di lib: su un PC carico i limiti di tempo di qmapa non devono cambiare l'esito della prova
  sec_midn=0.
end function sec_midn
