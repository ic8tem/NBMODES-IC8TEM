module ft4_decode
   use packjt77, only: pack77_state,pack77_for_state,unpack77_for_state
   use decoder_engine_types, only: ft4_signal_evidence,engine_payload_decoded
   use ft4_codec, only: ft4_tones_from_77bits
   use nbm_srcstat, only: nbm_last_sens,nbm_sens_later   ! IC8TEM-Claude (12/12, voce 391): motore sensibile

   type :: ft4_decoder
      procedure(ft4_decode_callback), pointer :: callback => null()
      character(len=12) :: mycall0='',hiscall0=''
      integer :: apbits(174)=99,apmy_ru(28)=0,aphis_fd(28)=0
      logical :: ap_ready=.false.
   contains
      procedure :: decode
      procedure :: reset
   end type ft4_decoder

   abstract interface
      subroutine ft4_decode_callback (this,sync,snr,dt,freq,decoded,nap,qual,evidence)
         import ft4_decoder,ft4_signal_evidence
         implicit none
         class(ft4_decoder), intent(inout) :: this
         real, intent(in) :: sync
         integer, intent(in) :: snr
         real, intent(in) :: dt
         real, intent(in) :: freq
         character(len=37), intent(in) :: decoded
         integer, intent(in) :: nap
         real, intent(in) :: qual
         type(ft4_signal_evidence), intent(in) :: evidence
      end subroutine ft4_decode_callback
   end interface

contains

   subroutine reset(this)
      class(ft4_decoder), intent(inout) :: this
      this%mycall0=''
      this%hiscall0=''
      this%apbits=99
      this%apmy_ru=0
      this%aphis_fd=0
      this%ap_ready=.false.
      nullify(this%callback)
   end subroutine reset

   subroutine decode(this,callback,iwave,nQSOProgress,nfqso,    &
      nfa,nfb,ndepth,lapcqonly,ncontest,mycall,hiscall,knowledge)
      use timer_module, only: timer
      include 'ft4/ft4_params.f90'
      parameter (MAXCAND=200)
      class(ft4_decoder), intent(inout) :: this
      type(pack77_state), target, intent(inout) :: knowledge
      type(ft4_signal_evidence) :: evidence
      procedure(ft4_decode_callback) :: callback
      parameter (NSS=NSPS/NDOWN,NDMAX=NMAX/NDOWN)
      character message*37,msgsent*37
      character c77*77
      character*37 decodes(MAXCAND)
      character*12 mycall,hiscall

      complex cd2(0:NDMAX-1)                  !Complex waveform
      complex cb(0:NDMAX-1)
      complex cd(0:NN*NSS-1)                       !Complex waveform
      complex ctwk(2*NSS),ctwk2(2*NSS,-16:16)

      real a(5)
      real bitmetrics(2*NN,3)
      real dd(NMAX)
      real llr(2*ND),llra(2*ND),llrb(2*ND),llrc(2*ND),llrd(2*ND)
      real candidate(2,MAXCAND)
      real savg(NH1),sbase(NH1)

      integer*2 iwave(NMAX)                 !Raw received data
      integer*1 message77(77),rvec(77),apmask(2*ND),cw(2*ND)
      integer*1 message91(91)
      integer*1 hbits(2*NN)
      integer i4tone(103)
      integer nappasses(0:5)    ! # of decoding passes for QSO States 0-5
      integer naptypes(0:5,4)   ! nQSOProgress, decoding pass
      integer mcq(29),mcqru(29),mcqfd(29),mcqtest(29),mcqww(29)
      integer mrrr(19),m73(19),mrr73(19)

      logical nohiscall,unpk77_success
      logical first, dobigfft
      logical dosubtract,doosd
      logical badsync
      logical, intent(in) :: lapcqonly
      integer, external :: nbm_sens   ! IC8TEM-Claude (12/12, voce 391)
      ! voce 918: segnali dell'ultimo giro normale arrivati alla correzione e non letti (Hz, forza, sincronismo), dal migliore
      integer, parameter :: NBMSENS=4
      real :: nbmfail(3,NBMSENS)
      integer :: nbmnf
      type(pack77_state), allocatable :: nbmknow
      logical lnbmsens,lnbmskip
      logical lnbmlate                ! IC8TEM-Claude (29/12, voce 814)
      integer iseg1,iseg2,nnbmsub,inbm,nprima
      integer nbmtone(103,100)
      real nbmf(100),nbmt(100)
      real, allocatable, save :: dd0(:)       ! voce 814: audio originale meno i primi nnbmtolti segnali letti
      integer nnbmtolti
      integer*1 togli(103,MAXCAND)            ! segnali da togliere da dd, solo se dd serve ancora
      real toglif(MAXCAND),toglit(MAXCAND)
      integer ntogli

      data first/.true./
      data     mcq/0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0/
      data   mcqru/0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,1,1,1,1,0,0,1,1,0,0/
      data   mcqfd/0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,1,0,0,1,0,0,0,1,0/
      data mcqtest/0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,1,0,1,0,1,1,1,1,1,1,0,0,1,0/
      data   mcqww/0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,1,1,0,1,1,1,1,0/      
      data    mrrr/0,1,1,1,1,1,1,0,1,0,0,1,0,0,1,0,0,0,1/
      data     m73/0,1,1,1,1,1,1,0,1,0,0,1,0,1,0,0,0,0,1/
      data   mrr73/0,1,1,1,1,1,1,0,0,1,1,1,0,1,0,1,0,0,1/
      data rvec/0,1,0,0,1,0,1,0,0,1,0,1,1,1,1,0,1,0,0,0,1,0,0,1,1,0,1,1,0, &
         1,0,0,1,0,1,1,0,0,0,0,1,0,0,0,1,0,1,0,0,1,1,1,1,0,0,1,0,1, &
         0,1,0,1,0,1,1,0,1,1,1,1,1,0,0,0,1,0,1/
      save dd,fs,dt,tt,txt,twopi,h,first,nappasses,naptypes,ctwk2

      associate(mycall0=>this%mycall0,hiscall0=>this%hiscall0,apbits=>this%apbits, &
           apmy_ru=>this%apmy_ru,aphis_fd=>this%aphis_fd)
      this%callback => callback

      smax1=0.
      nd1=0

      if(first) then
         fs=12000.0/NDOWN                !Sample rate after downsampling
         dt=1/fs                         !Sample interval after downsample (s)
         tt=NSPS*dt                      !Duration of "itone" symbols (s)
         txt=NZ*dt                       !Transmission length (s) without ramp up/down
         twopi=8.0*atan(1.0)
         h=1.0

         do idf=-16,16
            a=0.
            a(1)=real(idf)
            ctwk=1.
            call twkfreq1(ctwk,2*NSS,fs/2.0,a,ctwk2(:,idf))
         enddo

         mcq=2*mod(mcq+rvec(1:29),2)-1
         mcqru=2*mod(mcqru+rvec(1:29),2)-1
         mcqfd=2*mod(mcqfd+rvec(1:29),2)-1
         mcqtest=2*mod(mcqtest+rvec(1:29),2)-1
         mcqww=2*mod(mcqww+rvec(1:29),2)-1
         mrrr=2*mod(mrrr+rvec(59:77),2)-1
         m73=2*mod(m73+rvec(59:77),2)-1
         mrr73=2*mod(mrr73+rvec(59:77),2)-1
         nappasses(0)=2
         nappasses(1)=2
         nappasses(2)=2
         nappasses(3)=2
         nappasses(4)=2
         nappasses(5)=3

! iaptype
!------------------------
!   1        CQ     ???    ???           (29 ap bits)
!   2        MyCall ???    ???           (29 ap bits)
!   3        MyCall DxCall ???           (58 ap bits)
!   4        MyCall DxCall RRR           (77 ap bits)
!   5        MyCall DxCall 73            (77 ap bits)
!   6        MyCall DxCall RR73          (77 ap bits)
!********
         naptypes(0,1:4)=(/1,2,0,0/) ! Tx6 selected (CQ)
         naptypes(1,1:4)=(/2,3,0,0/) ! Tx1
         naptypes(2,1:4)=(/2,3,0,0/) ! Tx2
         naptypes(3,1:4)=(/3,6,0,0/) ! Tx3
         naptypes(4,1:4)=(/3,6,0,0/) ! Tx4
         naptypes(5,1:4)=(/3,1,2,0/) ! Tx5

         first=.false.
      endif

      l1=index(mycall,char(0))
      if(l1.ne.0) mycall(l1:)=" "
      l1=index(hiscall,char(0))
      if(l1.ne.0) hiscall(l1:)=" "
      knowledge%dxcall13=hiscall
      knowledge%mycall13=mycall
      if(.not.this%ap_ready .or. mycall.ne.mycall0 .or. hiscall.ne.hiscall0) then
         apbits=0
         apbits(1)=99
         apbits(30)=99
         apmy_ru=0
         aphis_fd=0

         if(len(trim(mycall)) .lt. 3) go to 10

         nohiscall=.false.
         hiscall0=hiscall
         if(len(trim(hiscall0)).lt.3) then
            hiscall0=mycall  ! use mycall for dummy hiscall - mycall won't be hashed.
            nohiscall=.true.
         endif
         message=trim(mycall)//' '//trim(hiscall0)//' RR73'
         i3=-1
         n3=-1
         call pack77_for_state(knowledge,message,i3,n3,c77)
         call unpack77_for_state(knowledge,c77,1,msgsent,unpk77_success)
         if(i3.ne.1 .or. (message.ne.msgsent) .or. .not.unpk77_success) go to 10
         read(c77,'(77i1)') message77
         apmy_ru=2*mod(message77(1:28)+rvec(2:29),2)-1
         aphis_fd=2*mod(message77(30:57)+rvec(29:56),2)-1
         message77=mod(message77+rvec,2)
         call encode174_91(message77,cw)
         apbits=2*cw-1
         if(nohiscall) apbits(30)=99

10       continue
         mycall0=mycall
         hiscall0=hiscall
         this%ap_ready=.true.
      endif
      ndecodes=0
      decodes=' '
      fa=nfa
      fb=nfb
      dd=iwave

! ndepth=3: 3 passes, bp+osd
! ndepth=2: 3 passes, bp only
! ndepth=1: 1 pass, no subtraction

      max_iterations=40
      napwid=50
      syncmin=1.18
      dosubtract=.true.
      doosd=.true.
      nsp=3
      if(ndepth.eq.2) then
         doosd=.false.
      endif
      if(ndepth.eq.1) then
         nsp=1
         dosubtract=.false.
         doosd=.false.
      endif

      ! IC8TEM-Claude (12/12, voce 391): motore sensibile (dalla voce 918 sempre acceso e per ultimo), un giro in piu' DOPO gli
      ! altri (anche quando questi finiscono prima), sul segnale rimasto dopo le sottrazioni: cosi' non
      ! anticipa mai una riga che il decoder normale troverebbe. A motore spento il ciclo fa esattamente
      ! quello di prima (le uscite anticipate diventano giri saltati fino alla fine).
      lnbmskip=.false.
      nbmnf=0
      ! IC8TEM-Claude (29/12, voce 814): altri giri dopo quelli normali. Le righe di prima escono uguali e
      ! nello stesso ordine, le nuove si aggiungono. Fanno due cose:
      ! - cerca anche i segnali in ritardo, con DT da +1,02 a +1,4 s (come fa WS 3.2.1);
      ! - se c'e' gia' qualche riga, riparte dall'audio originale e toglie i segnali letti col tempo preciso al
      !   campione (i giri normali lo arrotondano a 1,5 ms e lasciano un resto): sotto si leggono i deboli.
      ! Sono al massimo tre: ci si ferma appena un giro non aggiunge righe.
      if(.not.allocated(dd0)) allocate(dd0(NMAX))
      dd0=dd
      nnbmsub=0
      nnbmtolti=0
      ntogli=0
      nprima=-1
      do isp = 1,nsp+4
         ! voce 918: il motore sensibile e' l'ultimo (era prima dei giri della 814, che leggono quasi tutto da soli e senza «?»)
         lnbmsens=isp.eq.nsp+4
         lnbmlate=isp.gt.nsp .and. .not.lnbmsens
         if(lnbmlate .and. isp.gt.nsp+1 .and. ndecodes.eq.nprima) cycle
         nprima=ndecodes
         if(lnbmsens) call togli_segnali()
         ! IC8TEM-Claude (31/12, voci 861 e 918): prima il passaggio dei segnali deboli, che da' righe sicure, poi il motore
         ! sensibile: al contrario una riga col «?» coprirebbe la stessa letta bene, e il «?» passerebbe alle righe sicure
         if(lnbmsens .and. ndepth.ge.3 .and. .not.lapcqonly .and. ncontest.lt.6) then
            nbm_last_sens=.false.
            call timer('ft4fase ',0)
            call nbm_ft4_fase(this,dd,fa,fb,nfqso,ctwk2,decodes,ndecodes,knowledge)
            call timer('ft4fase ',1)
         endif
         if(lnbmsens .and. (nbm_sens().eq.0 .or. .not.doosd .or. nbm_sens_later)) cycle
         if(lnbmskip .and. .not.lnbmsens .and. .not.lnbmlate) cycle
         iseg1=1
         iseg2=3
         if(lnbmlate) then
            iseg1=4
            iseg2=4
            if(dosubtract .and. nnbmsub.gt.0) then
               iseg1=1
               nbmnf=0                       ! voce 918
               ! i segnali gia' tolti nel giro finale di prima restano tolti (stesso ordine, stesso risultato): solo i nuovi
               do inbm=nnbmtolti+1,nnbmsub
                  call nbm_subtractft4_fine(dd0,nbmtone(1,inbm),nbmf(inbm),nbmt(inbm))
               enddo
               nnbmtolti=nnbmsub
               dd=dd0
               ntogli=0
            endif
         endif
         if(isp.eq.2 .and. .not.lnbmsens .and. .not.lnbmlate) then   ! voce 918: con ndepth=1 il secondo giro e' gia' della 814
            if(ndecodes.eq.0) then
               lnbmskip=.true.
               cycle
            endif
            nd1=ndecodes
         elseif(isp.eq.3 .and. .not.lnbmsens .and. .not.lnbmlate) then
            nd2=ndecodes-nd1
            if(nd2.eq.0) then
               lnbmskip=.true.
               cycle
            endif
         endif

         ! IC8TEM-Claude (31/12, voce 918, IC8TEM: «motore sensibile più leggero, solo sui segnali più promettenti»): il motore
         ! sensibile rifaceva la ricerca su tutta la banda, circa il 20% di tempo in piu'. I segnali che recupera sono sempre fra
         ! i primi due per sincronismo di quelli non letti: si riprovano solo i primi NBMSENS dell'ultimo giro, senza cercare di nuovo.
         if(lnbmsens) then
            ncand=min(nbmnf,NBMSENS)
            candidate(:,1:ncand)=nbmfail(1:2,1:ncand)
            iseg2=4
         else
         if(.not.lnbmlate) nbmnf=0
         call togli_segnali()
         candidate=0.0
         ncand=0
         call timer('getcand4',0)
         call getcandidates4(dd,fa,fb,syncmin,nfqso,MAXCAND,savg,candidate,   &
            ncand,sbase)
         call timer('getcand4',1)
         endif
         dobigfft=.true.
         do icand=1,ncand
            f0=candidate(1,icand)
            snr=candidate(2,icand)-1.0
            call timer('ft4_down',0)
            call ft4_downsample(dd,dobigfft,f0,cd2)  !Downsample to 32 Sam/Sym
            call timer('ft4_down',1)
            if(dobigfft) dobigfft=.false.
            sum2=sum(cd2*conjg(cd2))/(real(NMAX)/real(NDOWN))
            if(sum2.gt.0.0) cd2=cd2/sqrt(sum2)
! Sample rate is now 12000/18 = 666.67 samples/second
            do iseg=iseg1,iseg2        ! DT search is done over 3 segments (piu' il quarto, voce 814)
               do isync=1,2          
                  if(isync.eq.1) then
                     idfmin=-12
                     idfmax=12
                     idfstp=3
                     ibmin=-344
                     ibmax=1012
                     if(iseg.eq.1) then
                        ibmin=108
                        ibmax=560
                     elseif(iseg.eq.2) then
                        smax1=smax
                        ibmin=560
                        ibmax=1012
                     elseif(iseg.eq.3) then
                        ibmin=-344
                        ibmax=108
                     elseif(iseg.eq.4) then
                        ibmin=1012
                        ibmax=1268
                     endif
                     ibstp=4
                  else
                     idfmin=idfbest-4
                     idfmax=idfbest+4
                     idfstp=1
                     ibmin=ibest-5
                     ibmax=ibest+5
                     ibstp=1
                  endif
                  ibest=-1
                  idfbest=0
                  smax=-99.
                  call timer('sync4d  ',0)
                  call nbm_sync4d_grid(cd2,ctwk2,idfmin,idfmax,idfstp,ibmin,ibmax,ibstp,smax,ibest,idfbest)
                  call timer('sync4d  ',1)
               enddo
               if(iseg.eq.1) smax1=smax
               if(smax.lt.1.2) cycle
               if(iseg.gt.1 .and. iseg.lt.4 .and. smax.lt.smax1) cycle 
               f1=f0+real(idfbest)
               if( f1.le.10.0 .or. f1.ge.4990.0 ) cycle
               call timer('ft4down ',0)
               call ft4_downsample(dd,dobigfft,f1,cb) !Final downsample, corrected f0
               call timer('ft4down ',1)
               sum2=sum(abs(cb)**2)/(real(NSS)*NN)
               if(sum2.gt.0.0) cb=cb/sqrt(sum2)
               cd=0.
               if(ibest.ge.0) then
                  it=min(NDMAX-1,ibest+NN*NSS-1)
                  np=it-ibest+1
                  cd(0:np-1)=cb(ibest:it)
               else
                  cd(-ibest:ibest+NN*NSS-1)=cb(0:NN*NSS+2*ibest-1)
               endif
               call timer('bitmet  ',0)
               call get_ft4_bitmetrics(cd,bitmetrics,badsync)
               call timer('bitmet  ',1)
               if(badsync) cycle
               hbits=0
               where(bitmetrics(:,1).ge.0) hbits=1
               ns1=count(hbits(  1:  8).eq.(/0,0,0,1,1,0,1,1/))
               ns2=count(hbits( 67: 74).eq.(/0,1,0,0,1,1,1,0/))
               ns3=count(hbits(133:140).eq.(/1,1,1,0,0,1,0,0/))
               ns4=count(hbits(199:206).eq.(/1,0,1,1,0,0,0,1/))
               nsync_qual=ns1+ns2+ns3+ns4
               if(nsync_qual.lt. 20) cycle
               if(lnbmlate .and. iseg.lt.4 .and. nsync_qual.lt.22) then   ! voce 814: contro le righe inventate
                  if(abs(nfqso-f1).gt.napwid) call note_failed(nbmfail,nbmnf,f0,snr+1.0,smax)   ! voce 918
                  cycle
               endif

               scalefac=2.83
               llra(  1: 58)=bitmetrics(  9: 66, 1)
               llra( 59:116)=bitmetrics( 75:132, 1)
               llra(117:174)=bitmetrics(141:198, 1)
               llra=scalefac*llra
               llrb(  1: 58)=bitmetrics(  9: 66, 2)
               llrb( 59:116)=bitmetrics( 75:132, 2)
               llrb(117:174)=bitmetrics(141:198, 2)
               llrb=scalefac*llrb
               llrc(  1: 58)=bitmetrics(  9: 66, 3)
               llrc( 59:116)=bitmetrics( 75:132, 3)
               llrc(117:174)=bitmetrics(141:198, 3)
               llrc=scalefac*llrc

               apmag=maxval(abs(llra))*1.1
               npasses=3+nappasses(nQSOProgress)
               if(lapcqonly) npasses=4
               if(ndepth.eq.1) npasses=3
               if(ncontest.ge.6) npasses=3  ! Don't support Fox and Hound
               do ipass=1,npasses
                  if(ipass.eq.1) llr=llra
                  if(ipass.eq.2) llr=llrb
                  if(ipass.eq.3) llr=llrc
                  if(ipass.le.3) then
                     apmask=0
                     iaptype=0
                  endif

                  if(ipass .gt. 3) then
                     llrd=llrc
                     iaptype=naptypes(nQSOProgress,ipass-3)
                     if(lapcqonly) iaptype=1

! ncontest=0 : NONE
!          1 : NA_VHF
!          2 : EU_VHF
!          3 : FIELD DAY
!          4 : RTTY
!          5 : WW_DIGI 
!          6 : FOX
!          7 : HOUND
!
! Conditions that cause us to bail out of AP decoding
                     napwid=50
                     if(ncontest.le.5 .and. iaptype.ge.3 .and. (abs(f1-nfqso).gt.napwid) ) cycle
                     if(iaptype.ge.2 .and. apbits(1).gt.1) cycle  ! No, or nonstandard, mycall
                     if(iaptype.ge.3 .and. apbits(30).gt.1) cycle ! No, or nonstandard, dxcall

                     if(iaptype.eq.1) then  ! CQ or CQ TEST or CQ FD or CQ RU or CQ WW 
                        apmask=0
                        apmask(1:29)=1
                        if( ncontest.eq.0 ) llrd(1:29)=apmag*mcq(1:29)
                        if( ncontest.eq.1 ) llrd(1:29)=apmag*mcqtest(1:29)
                        if( ncontest.eq.2 ) llrd(1:29)=apmag*mcqtest(1:29)
                        if( ncontest.eq.3 ) llrd(1:29)=apmag*mcqfd(1:29)
                        if( ncontest.eq.4 ) llrd(1:29)=apmag*mcqru(1:29) 
                        if( ncontest.eq.5 ) llrd(1:29)=apmag*mcqww(1:29) 
                     endif

                     if(iaptype.eq.2) then ! MyCall,???,???
                        apmask=0
                        if(ncontest.eq.0.or.ncontest.eq.1.or.ncontest.eq.5) then
                           apmask(1:29)=1
                           llrd(1:29)=apmag*apbits(1:29)
                        else if(ncontest.eq.2) then
                           apmask(1:28)=1
                           llrd(1:28)=apmag*apbits(1:28)
                        else if(ncontest.eq.3) then
                           apmask(1:28)=1
                           llrd(1:28)=apmag*apbits(1:28)
                        else if(ncontest.eq.4) then
                           apmask(2:29)=1
                           llrd(2:29)=apmag*apmy_ru(1:28)
                        endif
                     endif

                     if(iaptype.eq.3) then ! MyCall,DxCall,???
                        apmask=0
                        if(ncontest.eq.0.or.ncontest.eq.1.or.ncontest.eq.2.or.ncontest.eq.5) then
                           apmask(1:58)=1
                           llrd(1:58)=apmag*apbits(1:58)
                        else if(ncontest.eq.3) then ! Field Day
                           apmask(1:56)=1
                           llrd(1:28)=apmag*apbits(1:28)
                           llrd(29:56)=apmag*aphis_fd(1:28)
                        else if(ncontest.eq.4) then 
                           apmask(2:57)=1
                           llrd(2:29)=apmag*apmy_ru(1:28)
                           llrd(30:57)=apmag*apbits(30:57)
                        endif
                     endif

                     if(iaptype.eq.4 .or. iaptype.eq.5 .or. iaptype.eq.6) then
                        apmask=0
                        if(ncontest.le.5) then
                           apmask(1:77)=1   ! mycall, hiscall, RRR|73|RR73
                           if(iaptype.eq.6) llrd(1:77)=apmag*apbits(1:77)
                        endif
                     endif

                     llr=llrd
                  endif
                  message77=0
                  dmin=0.0

                  ndeep=2
                  maxosd=2  
                  if(abs(nfqso-f1).le.napwid) then
                     ndeep=2
                     maxosd=3
                  endif
                  if(.not.doosd) maxosd = -1
                  call timer('dec174_9',0)
                  Keff=91
                  nbm_last_sens=.false.
                  if(.not.lnbmsens) then
                     call decode174_91(llr,Keff,maxosd,ndeep,apmask,message91,cw, &
                                       ntype,nharderror,dmin)
                  else
                     ! voce 391, giro del motore sensibile: fuori dalla finestra RX la terza passata OSD
                     ! (quella che entro napwid c'e' gia'); il resto l'hanno gia' provato i giri normali.
                     if(maxosd.ne.2) then
                        call timer('dec174_9',1)
                        cycle
                     endif
                     call nbm_osd3_174_91(llr,Keff,ndeep,apmask,message91,cw,nharderror,dmin)
                     if(nharderror.ge.0) nbm_last_sens=.true.
                  endif
                  message77=message91(1:77)
                  call timer('dec174_9',1)

                  if(sum(message77).eq.0) cycle
                  if( nharderror.ge.0 ) then
                     message77=mod(message77+rvec,2) ! remove rvec scrambling
                     write(c77,'(77i1)') message77(1:77)
                     if(lnbmsens) then            ! voce 918: una riga dubbia non insegna nominativi al decoder
                        if(.not.allocated(nbmknow)) allocate(nbmknow)
                        nbmknow=knowledge
                        call unpack77_for_state(nbmknow,c77,1,message,unpk77_success)
                     else
                        call unpack77_for_state(knowledge,c77,1,message,unpk77_success)
                     endif
                     if(.not.unpk77_success) exit
                     evidence=ft4_signal_evidence()
                     evidence%payload77=message77
                     evidence%payload_origin=engine_payload_decoded
                     call ft4_tones_from_77bits(message77,i4tone)
                     evidence%tones=int(i4tone,kind(evidence%tones))
                     evidence%has_tones=1
                     evidence%waveform_start_seconds=real(ibest)/666.67-real(NSPS)/12000.0
                     evidence%has_waveform_start=1
                     ! voce 814: dentro un giro si usa lo spettro fatto all'inizio, quindi il segnale si toglie dopo, e
                     ! solo se un altro giro parte da dd e non dall'audio originale
                     if(dosubtract .and. .not.lnbmsens) then
                        if(ntogli.eq.MAXCAND) call togli_segnali()
                        ntogli=ntogli+1
                        togli(:,ntogli)=int(i4tone,1)
                        toglif(ntogli)=f1
                        toglit(ntogli)=real(ibest)/666.67
                     endif
                     idupe=0
                     do i=1,ndecodes
                        if(decodes(i).eq.message) idupe=1
                     enddo
                     if(idupe.eq.1) exit
                     if(ndecodes.ge.size(decodes)) cycle
                     ndecodes=ndecodes+1
                     decodes(ndecodes)=message
                     if(nnbmsub.lt.100) then     ! voce 814
                        nnbmsub=nnbmsub+1
                        nbmtone(:,nnbmsub)=i4tone
                        nbmf(nnbmsub)=f1
                        nbmt(nnbmsub)=real(ibest)/666.67
                     endif
                     if(snr.gt.0.0) then
                        xsnr=10*log10(snr)-14.8
                     else
                        xsnr=-21.0
                     endif
                     nsnr=nint(max(-21.0,xsnr))
                     xdt=ibest/666.67 - 0.5
                     qual=1.0-(nharderror+dmin)/60.0 
                     call this%callback(smax,nsnr,xdt,f1,message,iaptype,qual,evidence)
                     exit
                  endif
               enddo                      !Sequence estimation
               ! voce 918: vicino alla frequenza RX la terza passata OSD c'e' gia'; un segnale letto in un altro tratto esce dall'elenco
               if(nharderror.ge.0) then
                  if(.not.lnbmsens) call drop_read(nbmfail,nbmnf,f0)
                  exit
               endif
               if(.not.lnbmsens .and. abs(nfqso-f1).gt.napwid) call note_failed(nbmfail,nbmnf,f0,snr+1.0,smax)
            enddo                         !3 DT segments
         enddo                            !Candidate list
      enddo                               !Subtraction loop
      end associate
      return

   contains
      subroutine togli_segnali()
         integer :: n,it(103)
         do n=1,ntogli
            it=togli(:,n)
            call timer('subtract',0)
            call subtractft4(dd,it,toglif(n),toglit(n))
            call timer('subtract',1)
         enddo
         ntogli=0
      end subroutine togli_segnali
   end subroutine decode

   ! IC8TEM-Claude (31/12, voce 918): tiene i migliori segnali non letti, uno per frequenza (Hz, forza, sincronismo)
   subroutine note_failed(best,n,f0,strength,smax)
      real, intent(inout) :: best(:,:)
      integer, intent(inout) :: n
      real, intent(in) :: f0,strength,smax
      real, parameter :: SENSSYNC=2.0
      integer :: k,l
      if(smax.lt.SENSSYNC) return
      do k=1,n
         if(best(1,k).eq.f0) exit
      enddo
      if(k.le.n) then
         if(best(3,k).ge.smax) return
         call drop_read(best,n,f0)
      endif
      do k=1,n
         if(smax.gt.best(3,k)) exit
      enddo
      if(k.gt.size(best,2)) return
      do l=min(n,size(best,2)-1),k,-1
         best(:,l+1)=best(:,l)
      enddo
      best(:,k)=[f0,strength,smax]
      n=min(n+1,size(best,2))
   end subroutine note_failed

   subroutine drop_read(best,n,f0)
      real, intent(inout) :: best(:,:)
      integer, intent(inout) :: n
      real, intent(in) :: f0
      integer :: k,l
      do k=1,n
         if(best(1,k).eq.f0) exit
      enddo
      if(k.gt.n) return
      do l=k,n-1
         best(:,l)=best(:,l+1)
      enddo
      n=n-1
   end subroutine drop_read

   ! IC8TEM-Claude (31/12, voci 861 e 911): passaggio in coda per i segnali FT4 deboli, sull'audio gia' ripulito da tutte le
   ! righe trovate: fase seguita (lib/ft4/nbm_ft4_phase.f90), pesi dei bit uniti prima della correzione e controllo dei falsi
   ! sul segnale. Aggiunge righe e non tocca quelle di prima. Si ferma da solo dopo 0,4 s (0,2 con meno di 4 thread); i
   ! candidati vicini alla frequenza RX sono i primi della lista.
   ! Margine: su 3500 parole nate dal rumore la migliore sta a -0,8; sotto MARGMIN non si mostra niente.
   subroutine nbm_ft4_fase(this,dd,nfa,nfb,nfqso,ctwk2,decodes,ndecodes,knowledge)
      use nbm_ft4_phase
      use omp_lib, only: omp_get_num_procs
      use, intrinsic :: iso_fortran_env, only: int64
      include 'ft4/ft4_params.f90'
      parameter (NSS=NSPS/NDOWN,NDMAX=NMAX/NDOWN,MAXC=200)
      class(ft4_decoder), intent(inout) :: this
      real, intent(inout) :: dd(NMAX)
      real, intent(in) :: nfa,nfb
      integer, intent(in) :: nfqso
      complex, intent(in) :: ctwk2(2*NSS,-16:16)
      character(len=37), intent(inout) :: decodes(:)
      integer, intent(inout) :: ndecodes
      type(pack77_state), target, intent(inout) :: knowledge
      type(ft4_signal_evidence) :: evidence
      type(f4p_signal), save :: s
      complex cd2(0:NDMAX-1),cb(0:NDMAX-1),cs(0:3,NN),z(NSS)
      real savg(NH1),sbase(NH1),cand(2,MAXC),llr(174),pr(174),q(174),dmin,amargin
      integer*1 apmask(174),cw(174),m91(91),m77(77),mr(77)
      integer itone(103),ip(1)
      integer :: icos4(4,4)
      character c77*77,msg*37
      logical dobig,good,dist
      integer*1 rv(77)
      integer(int64) :: t0,t1,rate
      real, parameter :: SYNCMIN=1.18,SMAXMIN=1.0,MARGMIN=5.
      integer, parameter :: NSYNCMIN=6,NGIRI=3,KEFF=77
      data icos4/0,1,3,2, 1,0,2,3, 2,3,1,0, 3,2,0,1/
      data rv/0,1,0,0,1,0,1,0,0,1,0,1,1,1,1,0,1,0,0,0,1,0,0,1,1,0,1,1,0, &
         1,0,0,1,0,1,1,0,0,0,0,1,0,0,0,1,0,1,0,0,1,1,1,1,0,0,1,0,1, &
         0,1,0,1,0,1,1,0,1,1,1,1,1,0,0,0,1,0,1/
      call system_clock(t0,rate)
      tmax=0.4
      if(omp_get_num_procs().lt.4) tmax=0.2
      cand=0.; ncand=0
      call getcandidates4(dd,nfa,nfb,SYNCMIN,nfqso,MAXC,savg,cand,ncand,sbase)
      ! dopo la zona RX (20 Hz) prima i piu' forti: conta quando il tempo non basta per tutti
      do ic=1,ncand-1
         if(abs(cand(1,ic)-nfqso).le.20.0) cycle
         k=ic-1+maxloc(cand(2,ic:ncand),1)
         z(1)=cmplx(cand(1,ic),cand(2,ic))
         cand(:,ic)=cand(:,k)
         cand(1,k)=real(z(1))
         cand(2,k)=aimag(z(1))
      enddo
      dobig=.true.
      do ic=1,ncand
         call system_clock(t1)
         if(real(t1-t0)/real(rate).gt.tmax) exit
         f0=cand(1,ic)
         call ft4_downsample(dd,dobig,f0,cd2)
         dobig=.false.
         sum2=sum(cd2*conjg(cd2))/(real(NMAX)/real(NDOWN))
         if(sum2.gt.0.0) cd2=cd2/sqrt(sum2)
         smax=-99.; ibest=0; idfbest=0
         call nbm_sync4d_grid(cd2,ctwk2,-12,12,3,-344,1268,4,smax,ibest,idfbest)
         if(smax.lt.SMAXMIN) cycle
         i0=ibest; id0=idfbest
         call nbm_sync4d_grid(cd2,ctwk2,id0-4,id0+4,1,i0-5,i0+5,1,smax,ibest,idfbest)
         f1=f0+real(idfbest)
         if(f1.le.10.0 .or. f1.ge.4990.0) cycle
         call ft4_downsample(dd,.false.,f1,cb)
         sum2=sum(abs(cb)**2)/(real(NSS)*NN)
         if(sum2.gt.0.0) cb=cb/sqrt(sum2)
         nsync=0
         do k=1,NN
            i=ibest+(k-1)*NSS
            z=0.
            if(i.ge.0 .and. i+NSS-1.le.NDMAX-1) z=cb(i:i+NSS-1)
            call four2a(z,NSS,1,-1,1)
            cs(0:3,k)=z(1:4)
            if(mod(k-1,33).lt.4) then
               ip=maxloc(abs(z(1:4)))
               if(ip(1)-1.eq.icos4(mod(k-1,33)+1,(k-1)/33+1)) nsync=nsync+1
            endif
         enddo
         if(nsync.lt.NSYNCMIN) cycle
         call f4p_prepare(cs,s,.true.,dist)
         pr=0.; apmask=0; good=.false.
         do ir=1,NGIRI
            call f4p_bits(s,pr,llr,ir.le.2)
            call decode174_91(llr+pr,KEFF,2,2,apmask,m91,cw,ntype,nhard,dmin)
            if(nhard.ge.0 .and. nhard.le.48 .and. sum(int(cw)).ne.0) then
               mr=m91(1:77)
               m77=mod(mr+rv,2)
               write(c77,'(77i1)') m77
               read(c77(72:74),'(b3)') n3
               read(c77(75:77),'(b3)') i3
               if(.not.(i3.gt.5 .or. (i3.eq.0 .and. (n3.gt.6 .or. n3.eq.2)))) then
                  call unpack77_for_state(knowledge,c77,1,msg,good)
                  if(good .and. (index(msg,'/R').gt.0 .or. msg(1:4).eq.'TU; ') .and. i3.ge.1 .and. i3.le.3) good=.false.
               endif
               if(good) then
                  call ft4_tones_from_77bits(m77,itone)
                  amargin=f4p_margin(s,itone)
                  good=amargin.ge.MARGMIN
                  if(.not.(i3.eq.1 .or. i3.eq.2 .or. i3.eq.4)) good=amargin.ge.MARGMIN+10.
               endif
               if(good) exit
            endif
            if(ir.lt.NGIRI) then
               call nbm_ft4_extrinsic(llr+pr,q)
               pr=q
            endif
         enddo
         if(.not.good) cycle
         dtx=real(ibest)/666.67
         call nbm_subtractft4_fine(dd,itone,f1,dtx)
         dobig=.true.
         do i=1,ndecodes
            if(decodes(i).eq.msg) good=.false.
         enddo
         if(.not.good) cycle
         if(ndecodes.ge.size(decodes)) exit
         ndecodes=ndecodes+1
         decodes(ndecodes)=msg
         evidence=ft4_signal_evidence()
         evidence%payload77=m77
         evidence%payload_origin=engine_payload_decoded
         evidence%tones=int(itone,kind(evidence%tones))
         evidence%has_tones=1
         evidence%waveform_start_seconds=dtx-real(NSPS)/12000.0
         evidence%has_waveform_start=1
         xsnr=-21.0
         if(cand(2,ic).gt.1.0) xsnr=10*log10(cand(2,ic)-1.0)-14.8
         nsnr=nint(max(-21.0,xsnr))
         call this%callback(smax,nsnr,dtx-0.5,f1,msg,0,1.0-(nhard+dmin)/60.0,evidence)
      enddo
   end subroutine nbm_ft4_fase

   ! quello che i controlli di parita' aggiungono al valore ricevuto (come nel passaggio FT8 della voce 888)
   subroutine nbm_ft4_extrinsic(llr,pr)
      real, intent(in) :: llr(174)
      real, intent(out) :: pr(174)
      integer, parameter :: N=174,M=83
      integer :: Mn(3,N),Nm(7,M),nrw(M),nslot(7,M),ncw,it
      real :: tov(3,N),zn(N)
      integer*1 :: ap(N)
      include 'ft8/ldpc_174_91_c_parity.f90'
      ap=0; tov=0.
      call nbm_bp174_slots(Mn,Nm,nrw,nslot)
      do it=1,6
         call nbm_bp174_bits(llr,ap,tov,zn)
         call nbm_bp174_checks(Nm,nrw,nslot,zn,tov)
      enddo
      call nbm_bp174_bits(llr,ap,tov,zn)
      pr=0.7*(zn-llr)
   end subroutine nbm_ft4_extrinsic

   ! IC8TEM-Claude (29/12, voce 814): come subtractft4, ma prima cerca l'inizio al campione (12 kHz), entro
   ! +/-14 campioni da dt: vince lo spostamento col segnale piu' forte, sommato a blocchi di due simboli.
   subroutine nbm_subtractft4_fine(dd,itone,f0,dt)
      implicit none
      integer, parameter :: NMAX=21*3456,NSPS=576,NFILT=1400,NFRAME=(103+2)*NSPS,NBLK=2*NSPS
      real, intent(inout) :: dd(NMAX)
      integer, intent(in) :: itone(103)
      real, intent(in) :: f0,dt
      complex, allocatable, save :: cref(:),cfilt(:),cw(:)
      integer, parameter :: NL=12              ! spostamenti provati insieme
      real, allocatable, save :: xjunk(:),terzi(:,:)
      real :: window(-NFILT/2:NFILT/2),pi,s(NL),sbest
      integer :: i,j,k,nk,kbest,k1,k2,kstep,n0,nstart,jstep

      if(.not.allocated(cw)) then
         allocate(cref(NFRAME),cfilt(NMAX),cw(NMAX),xjunk(NFRAME),terzi(0:NMAX/3+NL,0:2))
         terzi=0.
         pi=4.0*atan(1.0)
         do j=-NFILT/2,NFILT/2
            window(j)=cos(pi*j/NFILT)**2
         enddo
         cw=0.
         cw(1:NFILT+1)=window/sum(window)
         cw=cshift(cw,NFILT/2+1)
         call four2a(cw,NMAX,1,-1,1)
         cw=cw/real(NMAX)
      endif
      call gen_ft4wave(itone,103,NSPS,12000.0,f0,cref,xjunk,1,NFRAME)
      n0=nint(dt*12000.0)+1-NSPS

      kbest=0
      do jstep=1,2
         if(jstep.eq.1) then
            k1=-12
            k2=12
            kstep=3
         else
            k1=kbest-2
            k2=kbest+2
            kstep=1
         endif
         nk=(k2-k1)/kstep+1
         call forze(k1,kstep,s)
         sbest=-1.0
         do k=1,nk
            if(s(k).gt.sbest) then
               sbest=s(k)
               kbest=k1+(k-1)*kstep
            endif
         enddo
      enddo

      nstart=n0+kbest
      cfilt=0.
      do i=1,NFRAME
         j=nstart+i-1
         if(j.ge.1 .and. j.le.NMAX) cfilt(i)=dd(j)*conjg(cref(i))
      enddo
      call four2a(cfilt,NMAX,1,-1,1)
      cfilt=cfilt*cw
      call four2a(cfilt,NMAX,1,1,1)
      do i=1,NFRAME
         j=nstart+i-1
         if(j.ge.1 .and. j.le.NMAX) dd(j)=dd(j)-2*real(cfilt(i)*cref(i))
      enddo
   contains
      ! forza del segnale per nk spostamenti (k1, k1+kstep, ...) insieme; ogni somma ha l'ordine di quando si facevano uno per volta
      subroutine forze(k1,kstep,s)
         integer, intent(in) :: k1,kstep
         real, intent(out) :: s(NL)
         real :: zr(NL),zi(NL),cr,ci
         integer :: i,j,l,m,n,p
         if(kstep.eq.3) then                   ! campioni presi di tre in tre: gli spostamenti diventano vicini in memoria
            do i=0,NMAX/3-1
               terzi(i,0)=dd(3*i+1); terzi(i,1)=dd(3*i+2); terzi(i,2)=dd(3*i+3)
            enddo
         endif
         s=0.
         do i=1,NFRAME-NBLK+1,NBLK
            zr=0.; zi=0.
            m=n0+k1-1                          ! dd(m+j) e' il primo spostamento
            if(m+i.lt.1 .or. m+(NL-1)*kstep+i+NBLK-1.gt.NMAX) then      ! ai bordi uno per volta
               do l=1,nk
                  p=m+(l-1)*kstep
                  if(p+i.lt.1 .or. p+i+NBLK-1.gt.NMAX) cycle
                  do j=i,i+NBLK-1
                     zr(l)=zr(l)+dd(p+j)*real(cref(j))
                     zi(l)=zi(l)-dd(p+j)*aimag(cref(j))
                  enddo
               enddo
            elseif(kstep.eq.3) then
               do j=i,i+NBLK-1
                  cr=real(cref(j)); ci=aimag(cref(j))
                  p=m+j-1; n=p/3-1; p=mod(p,3)
                  do l=1,NL
                     zr(l)=zr(l)+terzi(n+l,p)*cr
                     zi(l)=zi(l)-terzi(n+l,p)*ci
                  enddo
               enddo
            else
               do j=i,i+NBLK-1
                  cr=real(cref(j)); ci=aimag(cref(j))
                  do l=1,8
                     zr(l)=zr(l)+dd(m+l-1+j)*cr
                     zi(l)=zi(l)-dd(m+l-1+j)*ci
                  enddo
               enddo
            endif
            s=s+zr**2+zi**2
         enddo
      end subroutine forze
   end subroutine nbm_subtractft4_fine

   ! IC8TEM-Claude (12/12, voce 391): solo la terza passata OSD di decode174_91 (lib/ft8/decode174_91.f90),
   ! per un candidato su cui decode174_91 con maxosd=2 ha gia' fallito: stesse 3 iterazioni BP iniziali
   ! (la somma zsave(:,3)), poi osd174_91. Cosi' il costo e' quello della sola passata in piu'.
   subroutine nbm_osd3_174_91(llr,Keff,norder,apmask,message91,cw,nharderror,dmin)
      implicit none
      integer, parameter :: N=174, K=91, M=N-K
      real, intent(in) :: llr(N)
      integer, intent(in) :: Keff,norder
      integer*1, intent(in) :: apmask(N)
      integer*1, intent(out) :: message91(91),cw(N)
      integer, intent(out) :: nharderror
      real, intent(out) :: dmin
      integer*1 nxor(N),hdec(N)
      integer nrw(M),ncw
      integer Nm(7,M)
      integer Mn(3,N)
      real tov(3,N),zn(N),zsum(N),dminosd
      integer nslot(7,M)
      integer i,iter
      include "ft8/ldpc_174_91_c_parity.f90"

      tov=0.0
      call nbm_bp174_slots(Mn,Nm,nrw,nslot)
      zsum=0.0
      do iter=0,3
         do i=1,N
            if(apmask(i).ne.1) then
               zn(i)=llr(i)+sum(tov(1:ncw,i))
            else
               zn(i)=llr(i)
            endif
         enddo
         zsum=zsum+zn
         if(iter.eq.3) exit
         call nbm_bp174_checks(Nm,nrw,nslot,zn,tov)   ! lib/nbm_bp174.f90
      enddo

      zn=zsum
      call osd174_91(zn,Keff,apmask,norder,message91,cw,nharderror,dminosd)
      if(nharderror.gt.0) then
         hdec=0
         where(llr .ge. 0) hdec=1
         nxor=ieor(hdec,cw)
         dmin=sum(nxor*abs(llr))
      else
         nharderror=-1
         dmin=0.0
      endif
   end subroutine nbm_osd3_174_91

end module ft4_decode
