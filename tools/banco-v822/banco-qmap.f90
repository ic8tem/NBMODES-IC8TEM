! IC8TEM-Claude (29/12, voce 822): banco di prova di QMAP senza finestre.
! Genera un minuto di I/Q con tanti segnali Q65, lo passa alle routine vere di QMAP (symspec, q65c) e decodifica gli STESSI
! campioni due volte: Bessel spenta e accesa. Conta righe giuste, in piu', perse e false, e il tempo di CPU.
! Uso: banco-qmap SOTTOMODO TR DOP FORMA DERIVA SNR NSEG NFILE SEME FASI [MAXDRIFT] [ROVESCIA] [LENTO] [ALSO30] [CLIC]
!   SOTTOMODO A-E di base di QMAP; TR 60 o 30 (a 30 s QMAP usa il sottomodo sotto); DOP come fDop di q65sim (Hz)
!   FORMA L o G (come Q65SIM_SHAPE); DERIVA Hz/min; NSEG 0 = solo rumore; FASI 390, 200390 o tutte
!   ROVESCIA 1 = I/Q rovesciato nel tempo, 2 = nel tempo senza invertire lo spettro
!   Con la variabile BANCO_WAV=file.wav (12 kHz, 60 s) al posto dei segnali simulati si mette in banda la registrazione, 40 kHz sopra
!   il bordo, col rumore di fondo della stessa densita' piu' SNR dB di rumore aggiunto (SNR = -99: niente rumore in piu')
!   Con BANCO_STRETTE=1 si confronta il secondo giro di QMAP (larghezze strette) spento e acceso, a Bessel spenta; 0 = spento due volte
!   LENTO 0 = senza limiti di tempo di qmapa, x = orologio di qmapa = CPU per x
program banco_qmap
  use qmap_params, only: MAX_NSMAX, MAX_NFFT, qmap_set_runtime_params
  use prog_args, only: data_dir
  use q65, only: q65_bessel_mode
  use qmap_params, only: narrow_pass
  implicit none
  integer, parameter :: FS=96000, NS=60*FS, NF=32768, MAXSIG=48, NHSYM_MAX=400
  real dd1,ss1,savg1,dd,ss,savg,fsel1,fselected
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
  integer ndecodes,ncand2,nQDecoderDone,nWDecoderBusy,nWTransmitting,kHzRequested
  character*80 result(50)
  common/decodes/ndecodes,ncand2,nQDecoderDone,nWDecoderBusy,nWTransmitting,kHzRequested,result
  real slow
  common/orologio/slow
  character*40 arg
  character*1 csub,cshape
  integer ntr,nsig,nfile,iseed,irev,iargc,ifile,isig,i,j,k,m,iv,iord,nstage,is,istages(4),ih,nzap,nkhz,maxdr,iclic
  integer mode65,nsps,itone(85),i3,n3,isym,k0,ntones,nseed,ntot,nhalf_off
  integer nwav,nbessel,nb(0:1)
  real smin_v,snr_v
  common/soglie/smin_v,snr_v,nbessel
  character*200 cwav
  integer, allocatable :: seed(:)
  real fdop,drift,snrdb,pxdb,slimit,sig,u,cpu0,cpu1
  real savgs(NF,4),ssz5a(NF)
  real*8 baud,f0,f00,fc,twopi,dphi,phi,t0
  complex*16 rot,ph
  complex, allocatable :: base(:),fad(:)
  real, allocatable :: gn(:,:)
  logical*1 lstrong(0:1023)
  character*37 msg(MAXSIG),msgsent,row
  logical hit(MAXSIG,0:1),known,also
  integer nhit(0:1),nfalse(0:1),nboth,nadd,nlost,ndup(0:1),nrows(0:1),nold,ncand(0:1),ncmax,naddcq,ntotcq,nhitcq(0:1)
  real*8 cput(0:1),cpumax(0:1),c
  data twopi/6.283185307179586d0/

  call getarg(1,csub)
  call getarg(2,arg); read(arg,*) ntr
  call getarg(3,arg); read(arg,*) fdop
  call getarg(4,cshape)
  call getarg(5,arg); read(arg,*) drift
  call getarg(6,arg); read(arg,*) snrdb
  call getarg(7,arg); read(arg,*) nsig
  call getarg(8,arg); read(arg,*) nfile
  call getarg(9,arg); read(arg,*) iseed
  call getarg(10,arg)
  nstage=1; istages=390
  if(arg.eq.'200390') then
     nstage=2; istages(1:2)=[200,390]
  else if(arg.eq.'tutte') then
     nstage=4; istages=[130,200,330,390]
  endif
  maxdr=0; irev=0; slow=0.; also=.true.; iclic=0
  if(iargc().ge.11) then; call getarg(11,arg); read(arg,*) maxdr; endif
  if(iargc().ge.12) then; call getarg(12,arg); read(arg,*) irev; endif
  if(iargc().ge.13) then; call getarg(13,arg); read(arg,*) slow; endif
  if(iargc().ge.14) then; call getarg(14,arg); read(arg,*) i; also=i.ne.0; endif
  if(iargc().ge.15) then; call getarg(15,arg); read(arg,*) iclic; endif

  data_dir='.'
  smin_v=1.4; snr_v=5.0                                !soglie di QMAP; si cambiano solo coi file della variante
  call get_environment_variable('BANCO_SMIN',arg,length=i); if(i.gt.0) read(arg,*) smin_v
  call get_environment_variable('BANCO_SYNC',arg,length=i); if(i.gt.0) read(arg,*) snr_v
  nwav=0
  call get_environment_variable('BANCO_WAV',cwav,length=nwav)
  call qmap_set_runtime_params(FS,NF)
  call ftninit
  call random_seed(size=nseed)
  allocate(seed(nseed)); seed=[(iseed*7919+i*104729,i=1,nseed)]
  call random_seed(put=seed)

  nmode=ichar(csub)-ichar('A')+1
  mode65=2**(nmode-1); nsps=57600                      !0,6 s a 96 kHz
  if(ntr.eq.30) then
     nsps=28800
     mode65=2**(max(1,nmode-1)-1)
  endif
  baud=dble(FS)/nsps
  allocate(base(NS),fad(0:60*2000),gn(2,NS))
  nhit=0; nfalse=0; nboth=0; nadd=0; nlost=0; ndup=0; nrows=0; cput=0; cpumax=0; ncand=0; ntot=0; ncmax=0
  nb=0; ntotcq=0; nhitcq=0

  do ifile=1,nfile
! rumore: varianza 1 per componente
     call gauss(gn,2*NS)
     base=cmplx(gn(1,:),gn(2,:))
     if(nwav.gt.0) call putwav(cwav,snrdb,base)
     do isig=1,nsig
        call newmsg(isig,msg(isig))
        call genq65(msg(isig),0,msgsent,itone,i3,n3,0)
        msg(isig)=msgsent
        fc=5000.d0+(isig-0.5d0)*85500.d0/nsig           !tono di sincronismo, Hz dal bordo basso
        call random_number(u); fc=fc+20.*(u-0.5)
        call random_number(u); t0=2.5d0+0.6d0*(u-0.5)   !eco della Luna
        t0=t0+merge(0.5d0,1.0d0,ntr.eq.30)
        nhalf_off=0
        if(ntr.eq.30 .and. mod(isig,2).eq.0) nhalf_off=30*FS
        call fading(fdop,cshape,fad)
        sig=sqrt(2.0*2500.0/FS)*10.0**(0.05*snrdb)
        k0=nint(t0*FS)+nhalf_off
        phi=0.d0
        ph=(1.d0,0.d0)
        do isym=1,85
           do m=0,15                                     !la deriva si aggiorna 16 volte per simbolo
              j=(isym-1)*nsps+m*nsps/16
              f00=drift*(dble(j)/FS-42.5d0*nsps/FS)/60.d0
              f0=fc+itone(isym)*baud*mode65+f00
              dphi=-twopi*f0/FS
              rot=dcmplx(cos(dphi),sin(dphi))
              ph=ph/abs(ph)
              do i=1,nsps/16
                 ph=ph*rot
                 k=k0+j+i
                 if(k.gt.NS) cycle
                 u=(k-1)/48.0                            !evanescenza a 2000 Hz, interpolata
                 ih=int(u); u=u-ih
                 base(k)=base(k)+sig*cmplx(ph)*((1.-u)*fad(ih)+u*fad(ih+1))
              enddo
           enddo
        enddo
     enddo
     dd1(1,1:NS)=anint(17.8*real(base)); dd1(2,1:NS)=anint(17.8*aimag(base))
     if(irev.ge.1) then
        dd1(1,1:NS)=dd1(1,NS:1:-1); dd1(2,1:NS)=dd1(2,NS:1:-1)
        if(irev.eq.2) dd1(2,1:NS)=-dd1(2,1:NS)
     endif

! come dataSink di QMAP
     fcenter1=1296.100d0; nutc1=1200+mod(ifile,60); slimit=0.
     is=1
     do i=1,391
        k=i*14400
        if(k.gt.NS-9000) exit
        call symspec(k,1,0,0,FS,pxdb,ssz5a,nkhz,ih,nzap,slimit,lstrong)
        if(ih.eq.istages(min(is,nstage)) .and. is.le.nstage) then
           savgs(:,is)=savg1(1:NF); is=is+1
        endif
        if(ih.eq.390) exit
     enddo
     if(is.ne.nstage+1) stop 'spettri mancanti'

     do iord=0,1
        iv=mod(iord+ifile,2)                             !ordine alternato, per i tempi
        q65_bessel_mode=iv
        call get_environment_variable("BANCO_AMB",arg,length=i)
        if(i.gt.0 .and. iv.eq.1) q65_bessel_mode=-1          !la scelta la legge il decoder da NBM_Q65_BESSEL, come nel QMAP vero
        call get_environment_variable('BANCO_STRETTE',arg,length=i)
        if(i.gt.0) then                                      !si confronta il secondo giro (voce 822, seguito) e non la Bessel
           q65_bessel_mode=0
           narrow_pass=iv.eq.1 .and. arg(1:1).ne.'0'           !0 = spento tutte e due le volte (controllo)
        else
           narrow_pass=.false.
        endif
        ndecodes=0; nbessel=0
        nold=0; c=0.
        do is=1,nstage
           k=(istages(is)+1)*14400
           dd(:,1:k)=dd1(:,1:k); dd(:,k+1:NS)=0.
           ss(1:istages(is),1:NF)=ss1(1:istages(is),1:NF); ss(istages(is)+1:400,1:NF)=0.
           savg(1:NF)=savgs(:,is)
           fcenter=fcenter1; nutc=nutc1; fselected=0.; mousedf=0; mousefqso=100; nagain=iclic; ndepth=1; ndiskdat=0
           if(iclic.eq.1) ndepth=3
           ntx60=0; newdat=1; nfa=55; nfb=145; nfcal=0; nfshift=0; ntx30a=0; ntx30b=0; ntol=100; n60=0; nCFOM=0
           nfsample=FS; ndop58=0; ndop00=0; nsave=0; max_drift=maxdr; offset=0; nhsym=istages(is)
           mycall='IC8TEM'; mygrid='JN70  '; hiscall=' '; hisgrid=' '; datetime='261229_1200'
           junk1=0; junk2=0; bAlso30=also
           if(iclic.eq.1) fselected=100-48+0.001*(5000.+0.5*85500./max(1,nsig))   !solo il primo segnale
           call cpu_time(cpu0)
           call q65c
           call cpu_time(cpu1)
           c=c+cpu1-cpu0
           ncand(iv)=ncand(iv)+ncand2
           if(iv.eq.0) ncmax=max(ncmax,ncand2)
        enddo
        nb(iv)=nb(iv)+nbessel
        cput(iv)=cput(iv)+c; cpumax(iv)=max(cpumax(iv),c)
        hit(:,iv)=.false.
        do i=1,ndecodes
           m=index(result(i),char(0)); if(m.eq.0) m=81
           row=result(i)(42:min(m-1,78))
           nrows(iv)=nrows(iv)+1
           known=.false.
           do isig=1,nsig
              if(row.eq.msg(isig)) then
                 if(hit(isig,iv)) ndup(iv)=ndup(iv)+1
                 hit(isig,iv)=.true.; known=.true.
              endif
           enddo
           if(.not.known) then
              nfalse(iv)=nfalse(iv)+1
              write(*,'(a,i2,1x,a)') 'FALSA',iv,result(i)(1:m-1)
           endif
        enddo
     enddo
     do isig=1,nsig
        if(iclic.eq.1 .and. isig.gt.1) cycle
        ntot=ntot+1
        if(msg(isig)(1:3).eq.'CQ ') ntotcq=ntotcq+1
        do iv=0,1
           if(hit(isig,iv)) nhit(iv)=nhit(iv)+1
           if(hit(isig,iv) .and. msg(isig)(1:3).eq.'CQ ') nhitcq(iv)=nhitcq(iv)+1
        enddo
        if(hit(isig,0).and.hit(isig,1)) nboth=nboth+1
        if(hit(isig,1).and..not.hit(isig,0)) nadd=nadd+1
        if(hit(isig,0).and..not.hit(isig,1)) then
           nlost=nlost+1
           write(*,'(a,2i4,1x,a)') 'PERSA',ifile,isig,msg(isig)
        endif
     enddo
  enddo
  write(*,1010) csub,ntr,fdop,cshape,drift,snrdb,maxdr,ntot,nhit,nadd,nlost,nfalse,nrows,ndup,ntotcq,nhitcq,ncand,ncmax, &
       cput/nfile,cpumax,nb,smin_v,snr_v
1010 format('R ',a1,i3,f7.1,1x,a1,f7.1,f7.1,i3,' N',i5,' lette',2i5,' piu',i4,' perse',i4,' false',2i3,' righe',2i5, &
       ' doppie',2i3,' CQ',3i5,' cand',2i6,' max',i3,' cpu',2f8.2,' cpumax',2f8.2,' B',2i5,' soglie',2f5.2)

contains

  subroutine gauss(x,n)
    integer, intent(in) :: n
    real, intent(out) :: x(n)
    real a(4096),b(4096)
    integer i1,l
    do i1=1,n,8192
       call random_number(a); call random_number(b)
       a=sqrt(-2.*log(1.-a)); b=6.2831853*b
       l=min(4096,n-i1+1)
       x(i1:i1+l-1)=a(1:l)*cos(b(1:l))
       l=min(4096,n-i1-4095)
       if(l.gt.0) x(i1+4096:i1+4095+l)=a(1:l)*sin(b(1:l))
    enddo
  end subroutine gauss

  subroutine putwav(name,extra,b)
! registrazione vera: lo spettro (0-6000 Hz) si copia in quello a 96 kHz, a 40 kHz dal bordo; livello = rumore (mediana) uguale
! a quello simulato, poi rumore in piu' di "extra" dB rispetto al suo
    character*(*), intent(in) :: name
    real, intent(in) :: extra
    complex, intent(inout) :: b(NS)
    integer*2, allocatable, save :: iw(:)
    complex, allocatable, save :: a(:),w(:)
    real, allocatable :: p(:)
    integer*2 ihdr(22)
    real q
    integer ii,ios,io
    if(.not.allocated(w)) then
       allocate(iw(720000),a(0:720000-1),w(0:NS-1),p(5000))
       iw=0
       open(40,file=trim(name),access='stream',status='old')
       read(40) ihdr
       read(40,iostat=ios) iw
       close(40)
       a=cmplx(real(iw),0.)
       call four2a(a,720000,1,-1,1)
       do ii=1,5000                                        !densita' di rumore: mediana per tratti fra 400 e 2400 Hz
          p(ii)=sum(abs(a(24000+(ii-1)*24:24000+ii*24-1))**2)/24.
       enddo
       call pctile(p,5000,50,q)
       w=0.
       io=(40000-1000)*60                                  !1000 Hz dell'audio -> 40000 Hz dal bordo
       do ii=300*60,3000*60
          w(NS-(io+ii))=conjg(a(ii))/sqrt(q)               !banda rovesciata, come i segnali simulati
       enddo
       call four2a(w,NS,1,1,1)                             !rumore: densita' 1 per bin
       w=w*sqrt(2./NS)*1.0                                 !varianza 2 su tutta la banda, come il rumore simulato
    endif
! dentro la banda della registrazione il rumore simulato si toglie, salvo quello "in piu'"
    call notch(b,(40000-1000+300)*60,(40000-1000+3000)*60,10.**(0.05*extra))
    b=b+w
  end subroutine putwav

  subroutine notch(b,n1,n2,g)
    complex, intent(inout) :: b(NS)
    integer, intent(in) :: n1,n2
    real, intent(in) :: g
    call four2a(b,NS,1,-1,1)
    b(NS-n2+1:NS-n1+1)=b(NS-n2+1:NS-n1+1)*g
    call four2a(b,NS,1,1,1)
    b=b/NS
  end subroutine notch

  subroutine fading(fs0,shape0,g)
! stessa forma di q65sim: Lorentziana tagliata (o Gaussiana), potenza media 1; 2000 campioni al secondo
    real, intent(in) :: fs0
    character*1, intent(in) :: shape0
    complex, intent(out) :: g(0:120000)
    complex, save :: s(0:119999)
    real a,x,p(2),df,f
    integer ii
    if(fs0.le.0.) then
       g=1.
       return
    endif
    s=0.; s(0)=1.; df=1./60.
    do ii=1,59999
       f=ii*df
       a=0.
       if(shape0.eq.'G') then
          x=f/(0.1693*fs0); if(x.lt.4.) a=exp(-0.25*x*x)
       else
          x=6.*f/fs0; if(x.lt.3.) a=sqrt(1.111/(1.+x*x)-0.1)
       endif
       if(a.le.0.) exit
       call random_number(p); p=6.2831853*p
       s(ii)=a*cmplx(cos(p(1)),sin(p(1)))
       s(120000-ii)=a*cmplx(cos(p(2)),sin(p(2)))
    enddo
    call four2a(s,120000,1,1,1)
    a=sqrt(sum(real(s)**2+aimag(s)**2)/120000.)
    g(0:119999)=s/a; g(120000)=g(0)
  end subroutine fading

  subroutine newmsg(n,m0)
! meta' CQ, meta' fra due stazioni qualsiasi (nessun nominativo noto a QMAP)
    integer, intent(in) :: n
    character*37, intent(out) :: m0
    character*6 c1,c2
    character*4 g
    real r(4)
    call rcall(c1); call rcall(c2)
    call random_number(r)
    g=char(65+int(18*r(1)))//char(65+int(18*r(2)))//char(48+int(10*r(3)))//char(48+int(10*r(4)))
    if(mod(n,4).lt.2) then
       m0='CQ '//c1//' '//g
    else
       m0=c1//' '//c2//' '//g
    endif
  end subroutine newmsg

  subroutine rcall(c0)
    character*6, intent(out) :: c0
    real r(5)
    call random_number(r)
    c0=merge('K','W',r(1).lt.0.5)//char(65+int(26*r(2)))//char(48+int(10*r(3)))//char(65+int(26*r(4)))// &
         char(65+int(26*r(5)))//char(65+int(26*mod(r(1)*37.,1.)))
  end subroutine rcall
end program banco_qmap

real function sec_midn()
! prende il posto di quella di lib: i limiti di tempo di qmapa si spengono o si legano alla CPU usata
  real slow,c
  common/orologio/slow
  c=0.
  if(slow.gt.0.) call cpu_time(c)
  sec_midn=slow*c
end function sec_midn
