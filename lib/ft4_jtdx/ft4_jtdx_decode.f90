! NBMODES-IC8TEM (voce 53): decoder FT4 di JTDX, adattato alle interfacce di NBMODES.
! Provenienza: https://github.com/jtdx-project/jtdx commit 2a0e2bea8c66c9ca94d2ea8034cf83a68cfa40eb,
! file lib/ft4_decode.f90 (Igor Chernikov UA3DJY e altri autori di JTDX, su base WSJT-X di K1JT e K9AN).
! Licenza GNU GPL v3 (stessa di WSJT-X/NBMODES, vedi COPYING).
!
! Cosa resta di JTDX: dati a 73728 campioni con AGC opzionale (agccft4), spettri dei candidati con FFT 2560 e
! finestra ai bordi, ricerca del DT in tre segmenti con verifica che il secondo/terzo battano il primo, scarto dei
! candidati con meno di 20 bit di sincronismo giusti su 32, BP + OSD4 (ndeep=3) dello stesso JTDX, sottrazione,
! messaggio vuoto scartato come falso, parentesi <> tolte come in JTDX (solo testo mostrato).
! Cosa NON c'e': i controlli delle false con l'archivio nominativi di JTDX (chkfalse8, chkflscall, searchcalls su
! ALLCALL7), il DT medio della sessione (avexdt=0, finestra DT fissa) e i filtri di JTDX (lfilter, lhidetest).
! Le decodifiche vengono rese a ft4_decode, che le passa al resto di NBMODES come quelle del FT4 attuale.

module ft4_jtdx_decode
  use packjt77, only: pack77_state,unpack77_for_state
  private
  public :: ft4_jtdx_mode, ft4_jtdx_result, ft4_jtdx_run

  type :: ft4_jtdx_result
     character(len=37) :: message=''
     integer :: nsnr=0, iaptype=0, ibest=0
     real :: xdt=0., f1=0., smax=0., qual=0.
     integer*1 :: message77(77)=0
  end type ft4_jtdx_result

contains

  ! 0 = FT4 attuale (di serie), 1 = decoder JTDX, 2 = decoder JTDX con AGCc.
  ! Letto dalla variabile d'ambiente NBM_FT4_DECODER (attuale|jtdx|jtdx-agcc), che la finestra principale
  ! imposta prima di avviare il processo di decodifica.
  integer function ft4_jtdx_mode()
    character(len=32) :: v
    integer :: ln, st
    ft4_jtdx_mode=0
    call get_environment_variable('NBM_FT4_DECODER',v,ln,st)
    if(st.ne.0) return
    if(trim(v).eq.'jtdx') ft4_jtdx_mode=1
    if(trim(v).eq.'jtdx-agcc') ft4_jtdx_mode=2
  end function ft4_jtdx_mode

  subroutine ft4_jtdx_run(iwave,nQSOProgress,nfqso,nfa,nfb,ndepth,apbits,lagcc,knowledge,res,nres)
    use jx4_mod, only : jx4dd
    include 'ft4_params_jtdx.f90'
    parameter (NSS=NSPS/NDOWN,NDMAX=NMAX/NDOWN)
    integer*2, intent(in) :: iwave(72576)
    integer, intent(in) :: nQSOProgress,nfqso,nfa,nfb,ndepth
    integer, intent(in) :: apbits(174)
    logical, intent(in) :: lagcc
    type(pack77_state), target, intent(inout) :: knowledge
    type(ft4_jtdx_result), intent(out) :: res(100)
    integer, intent(out) :: nres

    character message*37,c77*77
    character*37 decodes(100)
    complex cd2(0:NDMAX-1),cb(0:NDMAX-1),cd(0:NN*NSS-1)
    complex ctwk(2*NSS),ctwk2(2*NSS,-16:16)
    real a(5),bitmetrics(2*NN,3)
    real llr(2*ND),llra(2*ND),llrb(2*ND),llrc(2*ND),llrd(2*ND)
    real candidate(2,100)
    integer*1 message77(77),rvec(77),apmask(2*ND),cw(2*ND),hbits(2*NN)
    integer i4tone(103)
    integer nappasses(0:5),naptypes(0:5,4)
    integer mcq(29),mrrr(19),m73(19),mrr73(19)
    logical unpk77_success,first,dobigfft,dosubtract,doosd,badsync
    real fs,dt1,twopi,smax,smax1,fa,fb,syncmin,f0,f1,snr,sum2,scalefac,apmag,dmin,xsnr,xdt,dt,sync
    integer maxcand,ndecodes,max_iterations,nsp,isp,nd1,nd2,ncand,icand,nf0,ibwindow,ibottom,iseg,isync
    integer idfmin,idfmax,idfstp,ibmin,ibmax,ibstp,ibest,idfbest,idf,istart,it,np,ns1,ns2,ns3,ns4,nsync_qual
    integer npasses,ipass,iaptype,napwid,nharderror,niterations,ncheck,ndeep,i,idupe,nsnr,n3,i3
    integer ispc1,ispc2,ispc3,ieoc1,iboc2,ieoc2,iboc3,ieoc3
    logical lFreeText

    data first/.true./
    data     mcq/0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0/
    data    mrrr/0,1,1,1,1,1,1,0,1,0,0,1,0,0,1,0,0,0,1/
    data     m73/0,1,1,1,1,1,1,0,1,0,0,1,0,1,0,0,0,0,1/
    data   mrr73/0,1,1,1,1,1,1,0,0,1,1,1,0,1,0,1,0,0,1/
    data rvec/0,1,0,0,1,0,1,0,0,1,0,1,1,1,1,0,1,0,0,0,1,0,0,1,1,0,1,1,0, &
      1,0,0,1,0,1,1,0,0,0,0,1,0,0,0,1,0,1,0,0,1,1,1,1,0,0,1,0,1, &
      0,1,0,1,0,1,1,0,1,1,1,1,1,0,0,0,1,0,1/
    save fs,dt1,twopi,first,nappasses,naptypes,ctwk2,mcq,mrrr,m73,mrr73

    nres=0
    smax=0.; smax1=0.; nd1=0; ibest=0; idfbest=0

    if(first) then
      fs=12000.0/NDOWN
      dt1=1/fs
      twopi=8.0*atan(1.0)
      do idf=-16,16
        a=0.
        a(1)=real(idf)
        ctwk=1.
        call twkfreq1(ctwk,2*NSS,fs/2.0,a,ctwk2(:,idf))
      enddo
      mcq=2*mod(mcq+rvec(1:29),2)-1
      mrrr=2*mod(mrrr+rvec(59:77),2)-1
      m73=2*mod(m73+rvec(59:77),2)-1
      mrr73=2*mod(mrr73+rvec(59:77),2)-1
      nappasses(0)=2; nappasses(1)=2; nappasses(2)=2; nappasses(3)=2; nappasses(4)=2; nappasses(5)=3
      naptypes(0,1:4)=(/1,2,0,0/)
      naptypes(1,1:4)=(/2,3,0,0/)
      naptypes(2,1:4)=(/2,3,0,0/)
      naptypes(3,1:4)=(/3,6,0,0/)
      naptypes(4,1:4)=(/3,6,0,0/)
      naptypes(5,1:4)=(/3,1,2,0/)
      first=.false.
    endif

    ! dati: 72576 campioni di NBMODES + 1152 zeri (NMAX di JTDX = 73728)
    jx4dd=0.
    jx4dd(1:72576)=iwave
    if(lagcc) call jx4_agcc()

    maxcand=100; ndecodes=0; decodes=' '; fa=nfa; fb=nfb
    max_iterations=40; syncmin=1.2; dosubtract=.true.; doosd=.true.; nsp=3
    if(ndepth.eq.2) doosd=.false.
    if(ndepth.eq.1) then; nsp=1; dosubtract=.false.; doosd=.false.; endif

    do isp = 1,nsp
      if(isp.eq.2) then; if(ndecodes.eq.0) exit; nd1=ndecodes
      elseif(isp.eq.3) then; nd2=ndecodes-nd1; if(nd2.eq.0) exit
      endif

      candidate=0.0
      ncand=0
      call jx4_getcandidates4(fa,fb,syncmin,nfqso,maxcand,candidate,ncand)
      dobigfft=.true.
      do icand=1,ncand
        f0=candidate(1,icand)
        nf0=nint(f0)
        snr=candidate(2,icand)-1.0
        call jx4_downsample(dobigfft,f0,cd2)
        if(dobigfft) dobigfft=.false.
        sum2=real(sum(cd2*conjg(cd2)))/(real(NMAX)/real(NDOWN))
        if(sum2.gt.0.0) cd2=cd2/sqrt(sum2)
        ibwindow=490
        ibottom=nint((0.5+0.0)*666.67-667)
        do iseg=1,3                ! DT search is done over 3 segments
          do isync=1,2
            if(isync.eq.1) then
              idfmin=-12
              idfmax=12
              idfstp=3
              ! avexdt=0 in NBMODES: finestre fisse di JTDX
              if(iseg.eq.1) then
                ibmin=194; ibmax=730
              elseif(iseg.eq.2) then
                smax1=smax
                ibmin=731; ibmax=1266
              else
                ibmin=-344; ibmax=193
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
            do idf=idfmin,idfmax,idfstp
              do istart=ibmin,ibmax,ibstp
                call jx4_sync4d(cd2,istart,ctwk2(:,idf),1,sync)
                if(sync.gt.smax) then
                  smax=sync
                  ibest=istart
                  idfbest=idf
                endif
              enddo
            enddo
          enddo
          if(iseg.eq.1) smax1=smax
          if(smax.lt.1.2) cycle
          if(iseg.gt.1 .and. smax.lt.smax1) cycle
          f1=f0+real(idfbest)
          if( f1.le.10.0 .or. f1.ge.4990.0 ) cycle
          call jx4_downsample(dobigfft,f1,cb)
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
          call jx4_bitmetrics(cd,bitmetrics,badsync)
          if(badsync) cycle
          hbits=0
          where(bitmetrics(:,1).ge.0) hbits=1
          ns1=count(hbits(  1:  8).eq.(/0,0,0,1,1,0,1,1/))
          ns2=count(hbits( 67: 74).eq.(/0,1,0,0,1,1,1,0/))
          ns3=count(hbits(133:140).eq.(/1,1,1,0,0,1,0,0/))
          ns4=count(hbits(199:206).eq.(/1,0,1,1,0,0,0,1/))
          nsync_qual=ns1+ns2+ns3+ns4
          if(nsync_qual.lt. 20) cycle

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
          if(ndepth.eq.1) npasses=3
          nharderror=-1
          do ipass=1,npasses
            if(ipass.eq.1) llr=llra
            if(ipass.eq.2) llr=llrb
            if(ipass.eq.3) llr=llrc
            if(ipass.le.3) then; apmask=0; iaptype=0; endif
            if(ipass.gt.3) then
              llrd=llra
              iaptype=naptypes(nQSOProgress,ipass-3)
              napwid=50
              if(iaptype.eq.0) cycle
              if(iaptype.ge.3 .and. (abs(f1-nfqso).gt.napwid)) cycle
              if(iaptype.ge.2 .and. apbits(1).gt.1) cycle
              if(iaptype.ge.3 .and. apbits(30).gt.1) cycle
              if(iaptype.eq.1) then; apmask=0; apmask(1:29)=1; llrd(1:29)=apmag*mcq(1:29); endif
              if(iaptype.eq.2) then; apmask=0; apmask(1:29)=1; llrd(1:29)=apmag*apbits(1:29); endif
              if(iaptype.eq.3) then; apmask=0; apmask(1:58)=1; llrd(1:58)=apmag*apbits(1:58); endif
              if(iaptype.eq.4 .or. iaptype.eq.5 .or. iaptype.eq.6) then
                apmask=0; apmask(1:77)=1; if(iaptype.eq.6) llrd(1:77)=apmag*apbits(1:77)
              endif
              llr=llrd
            endif
            message77=0; dmin=0.0
            call bpdecode174_91(llr,apmask,max_iterations,message77,cw,nharderror,niterations,ncheck)
            if(doosd .and. nharderror.lt.0) then
              ndeep=3
              call jx4_osd174_91(llr,apmask,ndeep,message77,cw,nharderror,dmin)
            endif

            if(sum(message77).eq.0) cycle
            if(nharderror.ge.0) then
              message77=mod(message77+rvec,2) ! remove rvec scrambling
              write(c77,'(77i1)') message77(1:77)
              read(c77(72:74),'(b3)') n3
              read(c77(75:77),'(b3)') i3
              call unpack77_for_state(knowledge,c77,1,message,unpk77_success)
              if(.not.unpk77_success) then; nharderror=-1; cycle; endif
              if(message.eq."") then; nharderror=-1; cycle; endif   ! JTDX: falsa
              if(dosubtract) then
                call get_ft4_tones_from_77bits(message77,i4tone)
                dt=real(ibest)/666.67
                call jx4_subtract(i4tone,f1,dt)
              endif

              lFreeText=(i3.eq.0 .and. n3.eq.0)
              ! JTDX: parentesi del nominativo con hash tolte (le <...> restano)
              if(.not.lFreeText .and. index(message,'<').gt.0) then
                ispc1=index(message,' '); ispc2=index(message((ispc1+1):),' ')+ispc1
                ispc3=index(message((ispc2+1):),' ')+ispc2
                ieoc1=ispc1-1; iboc2=ispc1+1; ieoc2=ispc2-1
                if(message(1:1).eq.'<' .and. message(2:2).ne.'.') then
                  message(ieoc1:37)=message(ieoc1+1:37)//' '; message(1:37)=message(2:37)//' '
                else if(message(iboc2:iboc2).eq.'<' .and. message(iboc2+1:iboc2+1).ne.'.') then
                  message(ieoc2:37)=message(ieoc2+1:37)//' '; message(iboc2:37)=message(iboc2+1:37)//' '
                else
                  iboc3=ispc2+1; ieoc3=ispc3-1
                  if(message(iboc3:iboc3).eq.'<' .and. message(iboc3+1:iboc3+1).ne.'.') then
                    message(ieoc3:37)=message(ieoc3+1:37)//' '; message(iboc3:37)=message(iboc3+1:37)//' '
                  endif
                endif
              endif

              idupe=0
              do i=1,ndecodes; if(decodes(i).eq.message) idupe=1; enddo
              if(idupe.eq.1) exit
              if(ndecodes.ge.100) exit
              ndecodes=ndecodes+1; decodes(ndecodes)=message
              if(snr.gt.0.0) then; xsnr=10*log10(snr)-14.8; else; xsnr=-21.0; endif
              nsnr=nint(max(-21.0,xsnr))
              xdt=ibest/666.67 - 0.5
              nres=nres+1
              res(nres)%message=message
              res(nres)%nsnr=nsnr
              res(nres)%xdt=xdt
              res(nres)%f1=f1
              res(nres)%smax=smax
              res(nres)%iaptype=iaptype
              res(nres)%ibest=ibest
              res(nres)%qual=1.0-(nharderror+dmin)/60.0
              res(nres)%message77=message77
              exit
            endif
          enddo !Sequence estimation
          if(nharderror.ge.0) exit
        enddo !3 DT segments
      enddo    !Candidate list
    enddo       !Subtraction loop
  end subroutine ft4_jtdx_run

end module ft4_jtdx_decode
