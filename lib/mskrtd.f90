subroutine mskrtd(id2,nutc0,tsec,ntol,nrxfreq,ndepth,mycall,hiscall,      &
     bshmsg,btrain,pcoeffs,bswl,datadir,line)

! Real-time decoder for MSK144.  
! Analysis block size = NZ = 7168 samples, t_block = 0.597333 s 
! Called from hspec() at half-block increments, about 0.3 s

  use packjt77
  use nbm_mskavg, only: nbm_msk_single, nbm_msk_pick_call   ! NBMODES voce 9e, voce 96
  use nbm_mskmobile   ! NBMODES voce 828
  use nbm_mskap, only: nbm_msk_ap_list   ! NBMODES voce 900
  use nbm_mskunder   ! NBMODES voce 902

  parameter (NZ=7168)                !Block size
  parameter (NSPM=864)               !Number of samples per message frame
  parameter (NFFT1=8192)             !FFT size for making analytic signal
  parameter (NPATTERNS=4)            !Number of frame averaging patterns to try
  parameter (NSHMEM=50)              !Number of recent SWL messages to remember

  character*4 decsym                 !"&" for mskspd or "^" for long averages
  character*37 msgreceived           !Decoded message
  character*37 msglast,msglastswl    !Used for dupechecking
  character*(*) line                  !Formatted line with UTC dB T Freq Msg
  character*(*) mycall,hiscall
  character*37 recent_shmsgs(NSHMEM)
  character*(*) datadir

  complex cdat(NFFT1)                !Analytic signal
  complex c(NSPM)                    !Coherently averaged complex data
  complex ct(NSPM)

  integer*2 id2(NZ)                  !Raw 16-bit data
  integer iavmask(8)
  integer iavpatterns(8,NPATTERNS)
  integer npkloc(10)
  integer nhasharray(MAXRECENT,MAXRECENT)
  integer nsnrlast,nsnrlastswl

  real d(NFFT1)
  real pow(8)
  real softbits(144)
  real xmc(NPATTERNS)
  real*8 pcoeffs(5)

  logical*1 bshmsg,btrain,bswl
  logical*1 first
  logical*1 bshdecode
  logical*1 seenb4
  logical*1 bflag
  logical*1 bvar
! NBMODES voce 96: copia dello stato del tempo reale durante una chiamata del clic del display MS
  character*37 k_msglast,k_msglastswl
  integer k_nutc00,k_nsnrlast,k_nsnrlastswl
  real k_tsec0,k_pnoise
  logical k_pick
! NBMODES voce 828: fase mobile, solo dove il decoder di oggi non trova niente
  type(nbm_msk_frames) frames
  character*37 fmsg,shown
  real tshown,pnoise0
  integer nfok
  integer*8 nt0,nt1,nrate
! NBMODES voce 902: il segnale sotto quello letto
  type(nbm_msk_frames) frames2
  complex cres(8*NSPM)
  character*37 umsg,ushown
  real utshown,usoft(144),upow
  complex uct(NSPM)
  logical uok
  data ushown/' '/,utshown/-99.0/
  save frames2,cres,ushown,utshown
 
  data first/.true./
  data iavpatterns/ &
       1,1,1,1,0,0,0,0, &
       0,0,1,1,1,1,0,0, &
       1,1,1,1,1,0,0,0, &
       1,1,1,1,1,1,1,0/
  data xmc/2.0,4.5,2.5,3.5/     !Used to set time at center of averaging mask
  save frames,shown,tshown
  save first,tsec0,nutc00,pnoise,cdat,msglast,msglastswl,     &
       nsnrlast,nsnrlastswl,nhasharray,recent_shmsgs
!       nsnrlast,nsnrlastswl,nhasharray,recent_shmsgs,mycall13

  call system_clock(nt0)
  nbm_msk_mobile_line=0
  nbm_msk_under_line=char(0)   ! voce 902
  frames%n=0
  if(first) then
     shown=' '
     tshown=-99.0
     tsec0=tsec
     nutc00=nutc0
     pnoise=-1.0
     do i=1,MAXRECENT
       recent_calls(i)(1:13)=' '
     enddo
     do i=1,nshmem
       recent_shmsgs(i)(1:37)=' '
     enddo
     msglast='                                     '
     msglastswl='                                     '
     nsnrlast=-99
     nsnrlastswl=-99
!     mycall13=mycall//' '
!     dxcall13=hiscall//' '
     mycall13=' '
     dxcall13=' '
     mycall13(1:12)=mycall(1:12)
     dxcall13(1:12)=hiscall(1:12)
     first=.false.
  endif

! IC8TEM-Claude (9/12, voce 96): il clic del display MS (nbm_msk144_pick) decodifica un altro periodo fra due
! chiamate del tempo reale (hspec). Lavora su una copia dello stato: a fine chiamata si rimettono dupe-check,
! periodo, tsec0 e rumore del tempo reale, cosi' il clic non tocca le righe e i dB del periodo in corso.
  k_pick=nbm_msk_pick_call.ne.0
  if(k_pick) then
     k_tsec0=tsec0
     k_nutc00=nutc00
     k_pnoise=pnoise
     k_msglast=msglast
     k_msglastswl=msglastswl
     k_nsnrlast=nsnrlast
     k_nsnrlastswl=nsnrlastswl
  endif

  fc=nrxfreq

! Reset if mycall or dxcall changes
  if(mycall13(1:12).ne.mycall(1:12) .or. dxcall13(1:12).ne.hiscall(1:12)) first=.true.

! Dupe checking setup 
  if(nutc00.ne.nutc0 .or. tsec.lt.tsec0) then ! reset dupe checker
    msglast='                                     '
    msglastswl='                                     '
    nsnrlast=-99
    nsnrlastswl=-99
    nutc00=nutc0
    if(.not.k_pick) shown=' '   ! voce 828
    if(.not.k_pick) ushown=' '  ! voce 902
  endif
  
  tframe=float(NSPM)/12000.0 
  line(1:1)=char(0)
  msgreceived='                                     '
  max_iterations=10
  niterations=0
  d(1:NZ)=id2
  rms=sqrt(sum(d(1:NZ)*d(1:NZ))/NZ)
  if(rms.lt.1.0) go to 999
  fac=1.0/rms
  d(1:NZ)=fac*d(1:NZ)
  d(NZ+1:NFFT1)=0.
  bvar=.true.
  if( btrain ) bvar=.false.   ! if training, turn off rx eq
  call analytic(d,NZ,NFFT1,cdat,pcoeffs,bvar)  

! Calculate average power for each frame and for the entire block.
! If decode is successful, largest power will be taken as signal+noise.
! If no decode, entire-block average will be used to update noise estimate.
  pmax=-99
  do i=1,8 
     ib=(i-1)*NSPM+1
     ie=ib+NSPM-1
     pow(i)=real(dot_product(cdat(ib:ie),cdat(ib:ie)))*rms**2
     pmax=max(pmax,pow(i))
  enddo
  pavg=sum(pow)/8.0

! Short ping decoder uses squared-signal spectrum to determine where to
! center a 3-frame analysis window and attempts to decode each of the 
! 3 frames along with 2- and 3-frame averages. 
  np=8*NSPM
  call msk144spd(cdat,np,ntol,ndecodesuccess,msgreceived,fc,fest,tdec,navg,ct, &
                 softbits,frames)
  bshdecode=.false.
  if(ndecodesuccess.eq.0 .and. (bshmsg.or.bswl)) then
     call msk40spd(cdat,np,ntol,mycall,hiscall,bswl,nhasharray,      &
              ndecodesuccess,msgreceived,fc,fest,tdec,navg)
     if(ndecodesuccess .ge.1) bshdecode=.true.
  endif
  if( ndecodesuccess .ge. 1 ) then
    tdec=tsec+tdec
    ipk=0
    is=0
    goto 900
  endif 

! If short ping decoder doesn't find a decode, 
! Fast - short ping decoder only. 
! Normal - try 4-frame averages
! Deep - try 4-, 5- and 7-frame averages. 
  npat=NPATTERNS
  if( ndepth .eq. 1 ) npat=0
  if( ndepth .eq. 2 ) npat=2
! NBMODES voce 9e: somma delle trame spenta = niente medie di 4/5/7 trame
  if( nbm_msk_single .ne. 0 ) npat=0
  do iavg=1,npat
     iavmask=iavpatterns(1:8,iavg)
     navg=sum(iavmask)
     deltaf=10.0/real(navg)  ! search increment for frequency sync
     npeaks=2
     call msk144sync(cdat(1:8*NSPM),8,ntol,deltaf,iavmask,npeaks,fc,           &
          fest,npkloc,nsyncsuccess,xmax,c)
     if( nsyncsuccess .eq. 0 ) cycle
     call nbm_msk_keep(frames,c,npkloc,xmax,fest,xmc(iavg)*tframe)   ! voce 828

     do ipk=1,npeaks
        do is=1,3   
           ic0=npkloc(ipk)
           if(is.eq.2) ic0=max(1,ic0-1)
           if(is.eq.3) ic0=min(NSPM,ic0+1)
           ct=cshift(c,ic0-1)
           call msk144decodeframe(ct,softbits,msgreceived,ndecodesuccess)
           if(ndecodesuccess .gt. 0) then
              tdec=tsec+xmc(iavg)*tframe
              goto 900
           endif
        enddo                         !Slicer dither
     enddo                            !Peak loop 
  enddo


  msgreceived=' '

  pnoise0=pnoise   ! voce 828
! no decode - update noise level used for calculating displayed snr.  
  if( pnoise .lt. 0 ) then         ! initialize noise level
     pnoise=pavg
  elseif( pavg .gt. pnoise ) then  ! noise level is slow to rise
     pnoise=0.9*pnoise+0.1*pavg
  elseif( pavg .lt. pnoise ) then  ! and quick to fall
     pnoise=pavg
  endif

! IC8TEM-Claude (29/12, voce 828): il decoder di oggi ha finito e non ha trovato niente. Si riprovano le stesse trame con
! la fase che puo' muoversi piano (lib/nbm_mskmobile.f90). Una riga in piu' non tocca niente di cio' che il decoder di oggi
! usa al blocco dopo: rumore, doppioni, tabelle dei nominativi. Non parte in Veloce ne' durante l'addestramento, ne', nel
! tempo reale, se il decoder di oggi ha gia' speso nbm_msk_mobile_ms nel blocco.
  nbm_msk_mobile_spent=0.
  call system_clock(nt1,nrate)
  if(nbm_msk_mobile.ne.0 .and. ndepth.ne.1 .and. .not.btrain .and. frames%n.gt.0 .and.                &
       (k_pick .or. (nt1-nt0)*1000.lt.int(nbm_msk_mobile_ms,8)*nrate)) then
     if(nbm_msk_ap.ne.0) call nbm_msk_ap_list(mycall,hiscall)
     call nbm_msk_mobile_decode(frames,fmsg,fest,tdec,nfok)
! stesso messaggio gia' mostrato nei due blocchi prima (che si sovrappongono a questo): niente seconda riga
     if(nfok.ge.1 .and. .not.k_pick .and. fmsg.eq.shown .and. abs(tsec-tshown).lt.0.7) nfok=0
     if(nfok.ge.1) then
        nsnr=0
        if(pnoise0.gt.0.0 .and. pmax.gt.pnoise0) nsnr=nint(max(-8.0,min(24.0,10.0*log10(pmax/pnoise0-1.0))))
        write(line,1021) nutc0,nsnr,tsec+tdec,nint(fest),' &  ',fmsg,char(0)
        nbm_msk_mobile_line=nfok   ! 2 = letta coi due nominativi noti (voce 900)
        if(.not.k_pick) then
           shown=fmsg
           tshown=tsec
        endif
     endif
  endif
  go to 999

900 continue
! Successful decode - estimate snr 
  if( pnoise .gt. 0.0 ) then
    snr0=10.0*log10(pmax/pnoise-1.0)
  else
    snr0=0.0
  endif
  nsnr=nint(snr0)

  if(.not. bshdecode) then
    call msk144signalquality(ct,snr0,fest,tdec,softbits,msgreceived,hiscall,   &
                          btrain,datadir,ncorrected,eyeopening,pcoeffs)
  endif

  decsym=' &  '
  if( btrain ) decsym=' ^  '
  if( bshdecode ) then
    ncorrected=0
    eyeopening=0.0
  endif

  if( nsnr .lt. -8 ) nsnr=-8
  if( nsnr .gt. 24 ) nsnr=24

! Dupe check.
! NBMODES-IC8TEM (3/12): decodifica real-time sempre, tutti i ping come in MSHV.
! Si emette ogni decodifica riuscita con SNR diverso dall'ultima (prima solo SNR
! crescente, che lasciava un'unica riga per messaggio nel periodo); resta soppressa
! la sola ripetizione identica (stesso messaggio e stesso SNR) tra blocchi adiacenti
! sovrapposti dello stesso ping. tsec.lt.tsec0 gestisce l'inizio di un nuovo periodo.
  bflag=ndecodesuccess.eq.1 .and.                                              &
        (msgreceived.ne.msglast .or. nsnr.ne.nsnrlast .or. tsec.lt.tsec0)
  if(ndecodesuccess.eq.1 .and. .not.k_pick) then   ! voce 828
     shown=msgreceived
     tshown=tsec
  endif
  if(bflag) then
     msglast=msgreceived
     nsnrlast=nsnr
     if(.not. bshdecode) then
        call update_msk40_hasharray(nhasharray)
     endif
     write(line,1021) nutc0,nsnr,tdec,nint(fest),decsym,msgreceived,char(0)
1021 format(i6.6,i4,f5.1,i5,a4,a37,a1)
  elseif(bswl .and. ndecodesuccess.ge.2) then 
    seenb4=.false.
    do i=1,nshmem
      if( msgreceived .eq. recent_shmsgs(i) ) then
        seenb4=.true.
      endif
    enddo
    call update_recent_shmsgs(msgreceived,recent_shmsgs,nshmem)
    bflag=seenb4 .and.                                                        &
      (msgreceived.ne.msglastswl .or. nsnr.gt.nsnrlastswl .or. tsec.lt.tsec0) & 
      .and. nsnr.gt.-6
    if(bflag) then
      msglastswl=msgreceived
      nsnrlastswl=nsnr
      write(line,1021) nutc0,nsnr,tdec,nint(fest),decsym,msgreceived,char(0)
    endif
  endif

! IC8TEM-Claude (30/12, voce 902): la riga di oggi e' scritta. Si toglie dal blocco il segnale letto e si cerca nel resto, con
! lo stesso decoder dei ping, le stesse medie dentro il blocco e la fase mobile. Una riga in piu' va in nbm_msk_under_line
  if(nbm_msk_under.ne.0 .and. ndecodesuccess.eq.1 .and. .not.bshdecode .and. ndepth.ne.1 .and. .not.btrain) then
     call system_clock(nt1,nrate)
     if(k_pick .or. (nt1-nt0)*1000.lt.int(nbm_msk_mobile_ms,8)*nrate) then
        cres=cdat(1:8*NSPM)
        call nbm_msk_remove(cres,8*NSPM,msgreceived,fest,uok)
        nfok=0
        umsg=' '
        frames2%n=0
        if(uok) call msk144spd(cres,8*NSPM,ntol,nfok,umsg,fc,ufest,utdec,navg,uct,usoft,frames2)
        if(uok .and. nfok.eq.0) then
           do iavg=1,npat_under(ndepth,nbm_msk_single)
              iavmask=iavpatterns(1:8,iavg)
              deltaf=10.0/real(sum(iavmask))
              npeaks=2
              call msk144sync(cres,8,ntol,deltaf,iavmask,npeaks,fc,ufest,npkloc,nsyncsuccess,xmax,c)
              if(nsyncsuccess.eq.0) cycle
              utdec=xmc(iavg)*tframe
              call nbm_msk_keep(frames2,c,npkloc,xmax,ufest,utdec)
              do ipk=1,npeaks
                 do is=1,3
                    ic0=npkloc(ipk)
                    if(is.eq.2) ic0=max(1,ic0-1)
                    if(is.eq.3) ic0=min(NSPM,ic0+1)
                    uct=cshift(c,ic0-1)
                    if(nfok.eq.0) call msk144decodeframe(uct,usoft,umsg,nfok)
                 enddo
              enddo
              if(nfok.ne.0) exit
           enddo
        endif
        if(uok .and. nfok.eq.0 .and. nbm_msk_mobile.ne.0 .and. frames2%n.gt.0)                          &
             call nbm_msk_mobile_decode(frames2,umsg,ufest,utdec,nfok)
        if(nfok.eq.1 .and. umsg.ne.msgreceived .and. umsg.ne.' ' .and.                                   &
             .not.(.not.k_pick .and. umsg.eq.ushown .and. abs(tsec-utshown).lt.0.7)) then
           upow=0.
           do i=1,8
              ib=(i-1)*NSPM+1
              upow=max(upow,real(dot_product(cres(ib:ib+NSPM-1),cres(ib:ib+NSPM-1)))*rms**2)
           enddo
           nsnr=0
           if(pnoise.gt.0.0 .and. upow.gt.pnoise) nsnr=nint(max(-8.0,min(24.0,10.0*log10(upow/pnoise-1.0))))
           write(nbm_msk_under_line,1021) nutc0,nsnr,tsec+utdec,nint(ufest),' &  ',umsg,char(0)
           if(.not.k_pick) then
              ushown=umsg
              utshown=tsec
           endif
        endif
     endif
  endif
999 tsec0=tsec
  if(k_pick) then
     tsec0=k_tsec0
     nutc00=k_nutc00
     pnoise=k_pnoise
     msglast=k_msglast
     msglastswl=k_msglastswl
     nsnrlast=k_nsnrlast
     nsnrlastswl=k_nsnrlastswl
  endif

  return

contains
! voce 902: le stesse medie lunghe di oggi secondo la profondita'
  integer function npat_under(nd,nsingle)
    integer nd,nsingle
    npat_under=NPATTERNS
    if(nd.eq.2) npat_under=2
    if(nsingle.ne.0) npat_under=0
  end function npat_under
end subroutine mskrtd

subroutine update_recent_shmsgs(message,msgs,nsize)
  character*37 msgs(nsize)
  character*37 message
  logical*1 seen

  seen=.false.
  do i=1,nsize
    if( msgs(i) .eq. message ) seen=.true. 
  enddo

  if( .not. seen ) then
    do i=nsize,2,-1
      msgs(i)=msgs(i-1)
    enddo
    msgs(1)=message
  endif

  return
end subroutine update_recent_shmsgs
