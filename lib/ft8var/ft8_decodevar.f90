module ft8_decodevar
  use packjt77, only: pack77_state
  use nbm_srcstat, only: nbm_src_note,nbm_last_sens,NBM_SRC_LDPC,NBM_SRC_SD,NBM_SRC_S
  use decoder_engine_types, only: ft8_signal_evidence
  use ft8var_work_types

  logical ltry_a8
! IC8TEM-Claude (16/12, voce 439): FT8SD dei call composti (memoria dei messaggi con '<call>' e '/').
! NBM_FT8SDC=1 acceso, 0 come la 1.10.0. Su r15 (15 file veri del 15/12) +76/-5 righe rispetto alla 1.10.0;
! le 5 perse sono collisioni (una riga FT8SD composta vera, segnata a9, si prende il posto di un segnale vero
! vicino). Di serie ACCESO dal 16/12 (IC8TEM: «Accendila»). -1 = da leggere.
  integer, save :: nft8sdc=-1
  integer, parameter :: NFT8SDC_DEFAULT=1
! IC8TEM-Claude (23/12, voce 690): righe trovate vicino al bordo di una fetta, in attesa della fine della tappa
  type, private :: border_decode
     character(len=37) :: msg=''
     integer :: snr=0
     real :: dt=0.,freq=0.,qual=0.
     integer :: aptype=0,i3=0,nspecial=1
     logical :: free_text=.false.,from_sd=.false.,from_s=.false.,hidden=.false.,hash=.false.
     type(ft8_signal_evidence) :: evidence
     integer :: snrw=0                    ! voce 895: dB da mostrare
  end type border_decode
  integer, parameter, private :: max_border=60
! IC8TEM-Claude (23/12, voce 690, IC8TEM: "ok prepara"): fino a 4 thread bastano 3 tappe (nessuna riga persa su 40
! registrazioni, attesa piu' corta); a 8 thread con 3 o 4 se ne perdeva una, con 5 nessuna.
  integer, parameter, private :: few_threads=4
  integer, parameter, private :: pass_stages_few=3
  integer, parameter, private :: pass_stages_many=5
  real, parameter, private :: border_width=60.0
  type(border_decode), private, save :: border(max_border,24)
  integer, private, save :: nborder(24)=0
! IC8TEM-Claude (29/12, voce 814): righe buone che il filtro dei nominativi scartava (nbadcrc=2). Si scrivono in fondo
! al periodo e non toccano altro: niente sottrazione, niente memorie, niente media dei DT. Accettate subito, facevano
! perdere altre righe (SQ3RM per tre periodi).
  integer, parameter, private :: max_recovered=40
  integer, save :: nft8recovered=0        ! quante nell'ultimo periodo: ft8_timing_summary le lascia fuori

  type :: ft8_decodervar
     procedure(ft8_decodevar_callback), pointer :: callback
     type(pack77_state), pointer :: knowledge => null()
   contains
     procedure :: decodevar
  end type ft8_decodervar

  abstract interface
     subroutine ft8_decodevar_callback (this,snr,dt,freq,decodedvar,nap,qual,evidence)
       import ft8_decodervar,ft8_signal_evidence
       implicit none
       class(ft8_decodervar), intent(inout) :: this
       integer, intent(in) :: snr
       integer, intent(in) :: nap 
       real, intent(in) :: dt,freq,qual
       character(len=37), intent(in) :: decodedvar !ft8md was 26
       type(ft8_signal_evidence), intent(in), optional :: evidence
     end subroutine ft8_decodevar_callback
  end interface

  interface
    subroutine ft8bvar(residual,spectrum,newdat1,nQSOProgress,nfqso,nftx,napwid, &
         lsubtract,tmpcqdec,tmpmyc,nagainfil,iaptype,f1,xdt,nbadcrc,lft8sdec, &
         msg37,msg37_2,xsnr,stophint,nthr,lFreeText,ipass,lft8subpass,lspecial, &
         lcqcand,ncqsignal,nmycsignal,npass,i3bit,lft8s,lmycallstd,lhiscallstd, &
         levenint,loddint,lft8sd,i3,n3,nft8rxfsens,ncount,msgsrcvd,lrepliedother, &
         lhashmsg,lqsothread,lft8lowth,lhighsens,tmpcqsig,tmpmycsig,tmpqsosig, &
         lnohiscall,lnomycall,lnohisgrid,qual,iaptype2,progress_generation,knowledge,evidence,xsnrw)
      import pack77_state,ft8_signal_evidence,tmpcqdec_struct,tmpmyc_struct, &
           tmpcqsig_struct,tmpmycsig_struct,tmpqsosig_struct
      real :: residual(180000),f1,xdt,xsnr,qual
      real, optional, intent(out) :: xsnrw
      complex :: spectrum(0:96000)
      integer :: nQSOProgress,nfqso,nftx,napwid,iaptype,nbadcrc,nthr,ipass
      integer :: ncqsignal,nmycsignal,npass,i3bit,i3,n3,nft8rxfsens,ncount
      integer :: iaptype2,progress_generation
      logical :: newdat1,lsubtract,nagainfil,lFreeText,lspecial
      logical(kind=1) :: lft8sdec,stophint,lft8subpass,lcqcand,lft8s
      logical(kind=1) :: lmycallstd,lhiscallstd,levenint,loddint,lft8sd
      logical(kind=1) :: lrepliedother,lhashmsg,lqsothread,lft8lowth,lhighsens
      logical(kind=1) :: lnohiscall,lnomycall,lnohisgrid
      character(len=37) :: msg37,msg37_2,msgsrcvd(130)
      type(tmpcqdec_struct) :: tmpcqdec(*)
      type(tmpmyc_struct) :: tmpmyc(*)
      type(tmpcqsig_struct) :: tmpcqsig(*)
      type(tmpmycsig_struct) :: tmpmycsig(*)
      type(tmpqsosig_struct) :: tmpqsosig(*)
      type(pack77_state), target, optional, intent(inout) :: knowledge
      type(ft8_signal_evidence), optional, intent(out) :: evidence
    end subroutine ft8bvar
  end interface

contains

  subroutine decodevar(this,nQSOProgress,nfqso,nft8rxfsens,nftx,               &
       nfa,nfb,ncandthin,ndtcenter,nsec,napwid,lmycallstd,lhiscallstd,          &
       stophint,nthr,numthreads,nagainfil,lft8lowth,lft8subpass,lhideft8dupes,  &
       progress_generation,residual,spectrum)

    use omp_lib
    use nbm_ft8_snr, only : nbm_snr_baseline
    use ft8_codec_context, only: get_ft8_codec_state
    use ft8_mtd_residual, only : mtd_publish_worker,mtd_transform_phase,mtd_merge_pass,mtd_set_range
    use decode_completion_module, only : write_decode_progress

    use ft8_mod1, only : rx_zone_hz,rx_near_hz,ndecodes,allmessages,allsnrs,allfreq,odd,even,nmsg, &
         ft8_store_decoded_message_locked,    &
         ft8_store_call_dt_locked,ft8_publish_call_dt, &
         avexdt,mycall,hiscall,nfawide,nfbwide,nft8cycles,ncandallthr,nincallthr,evencq,        &
         oddcq,numcqsig,numdeccq,evenmyc,oddmyc,nummycsig,numdecmyc,lapmyc,     &
         evenqso,oddqso,ft8_qso_hints_suppressed,hisgrid4

    interface
       subroutine wsjt_tsan_acquire_ft8_find_dupes() bind(C)
       end subroutine wsjt_tsan_acquire_ft8_find_dupes
       subroutine wsjt_tsan_release_ft8_find_dupes() bind(C)
       end subroutine wsjt_tsan_release_ft8_find_dupes
       subroutine wsjt_tsan_acquire_ft8_update_structures() bind(C)
       end subroutine wsjt_tsan_acquire_ft8_update_structures
       subroutine wsjt_tsan_release_ft8_update_structures() bind(C)
       end subroutine wsjt_tsan_release_ft8_update_structures
    end interface

    include 'ft8_params.f90'

    class(ft8_decodervar), intent(inout) :: this
    real, intent(inout) :: residual(180000)
    complex, intent(inout) :: spectrum(0:96000)
    real candidate(4,510)
    real qual !ft8md
    integer, intent(in) :: nQSOProgress,nfqso,nft8rxfsens,nftx,nfa,nfb,         &
         ncandthin,ndtcenter,nsec,napwid,nthr,numthreads,progress_generation
    logical, intent(in) :: nagainfil
    logical(1), intent(in) :: stophint,lft8lowth,lft8subpass,lhideft8dupes,     &
         lmycallstd,lhiscallstd
    logical newdat1,lsubtract,ldupe,lFreeText,lspecial
    logical(1) lft8sdec,lft8s,lft8sd,lrepliedother,lhashmsg,lqsothread,         &
         lhidemsg,lhighsens,lcqcand,levenint,loddint,lnohiscall,                &
         lnomycall,lnohisgrid
    character msg37*37,msg37_2*37,msg26*37 !ft8md msg26 was *26
    character*37 msgsrcvd(130)
    real xsnrw
    integer nsnrw                         ! voce 895: dB da mostrare, col conto di WSJT-X
    integer nsnr,nmsgcopy,iteam,nteam,istage,nstage
    type(pack77_state), pointer :: codec
    type(ft8_signal_evidence) :: evidence

    type oddtmp_struct
       real freq
       real dt
       logical lstate
       character*37 msg
    end type oddtmp_struct
    type(oddtmp_struct) oddtmp(130)

    type eventmp_struct
       real freq
       real dt
       logical lstate
       character*37 msg
    end type eventmp_struct
    type(eventmp_struct) eventmp(130)

    type(tmpcqdec_struct) tmpcqdec(numdeccq) ! 40 sigs
    type(tmpcqsig_struct), allocatable :: tmpcqsig(:) ! 20 sigs
    type(tmpmyc_struct) tmpmyc(numdecmyc) ! 25 sigs
    type(tmpmycsig_struct) tmpmycsig(nummycsig) ! 5 sigs
    type(tmpqsosig_struct) tmpqsosig(1)
    type(border_decode) recovered(max_recovered)
    integer nrecovered
    integer nrxread                       ! voce 893: segnali della zona RX letti in anticipo in questa passata
    real rxread(2,60)
    logical lrxfirst

    nrecovered=0
    codec => this%knowledge
    if(.not.associated(codec)) codec => get_ft8_codec_state()
    allocate(tmpcqsig(numcqsig))
    oddtmp%lstate=.false.
    eventmp%lstate=.false.
    nmsgloc=0
    ncandthr=0
    nmsgcq=0
    tmpcqdec(:)%freq=6000.0
    nmsgmyc=0
    tmpmyc(:)%freq=6000.0
    tmpcqsig(:)%freq=6000.0
    tmpmycsig(:)%freq=6000.0
    tmpqsosig(1)%freq=6000.0
    levenint=.false.
    loddint=.false.
    if(nft8sdc.lt.0) then
!$omp critical(ft8sdc_init)
       if(nft8sdc.lt.0) call read_ft8sdc()
!$omp end critical(ft8sdc_init)
    endif
    if(nsec.eq.0 .or. nsec.eq.30) then
       levenint=.true.
    elseif(nsec.eq.15 .or. nsec.eq.45) then
       loddint=.true.
    endif

    lrepliedother=.false.
    lft8sdec=.false.
    lqsothread=.false.
    ncount=0
    mycalllen1=len_trim(mycall)+1
    nincallthr(nthr)=0
    ncqsignal=0
    nmycsignal=0

    lnohiscall=.false.
    if(len_trim(hiscall).lt.3) lnohiscall=.true.
    lnomycall=.false.
    if(len_trim(mycall).lt.3) lnomycall=.true.
    lnohisgrid=.false.
    if(len_trim(hisgrid4).ne.4) lnohisgrid=.true.
    if(nfqso.ge.nfa .and. nfqso.le.nfb) lqsothread=.true.

! sliding search over +/- 2.5s relative to 0.5s TX start time
    jzb=-62 + avexdt*25.
    jzt=62 + avexdt*25.

    npass=3 ! fallback
    if(nft8cycles.eq.1) then
       npass=3
    else if(nft8cycles.eq.2) then
       npass=6
    else if(nft8cycles.eq.3) then
       npass=9
    else
       npass=3
    endif

    syncmin=1.3
    call mtd_set_range(nthr,nfa)
    do ipass=1,npass
! IC8TEM-Claude (23/12, voce 690): a ogni passata, e a ogni tappa di una passata, i thread si aspettano e uno solo
! unisce quello che hanno trovato (sottrazioni e DT dei nominativi) in ordine fisso: l'uscita non dipende piu' da chi
! arriva prima.
       if(ipass.gt.1) call merge_workers(ipass.eq.4 .or. ipass.eq.7)
       call mtd_publish_worker(nthr,newdat1)
!$omp single
       call nbm_snr_baseline(residual,nfawide,nfbwide)   ! voce 895
!$omp end single
       lsubtract=.true.
       if(ipass.eq.1 .or. ipass.eq.4 .or. ipass.eq.7) then
          if(lft8lowth) syncmin=1.225
       elseif(ipass.eq.2 .or. ipass.eq.5 .or. ipass.eq.8) then
          if(lft8lowth) syncmin=1.3
       elseif(ipass.eq.3 .or. ipass.eq.6 .or. ipass.eq.9) then
          if(lft8lowth) syncmin=1.1
       endif
       if(ipass.gt.5 .or. (ipass.eq.3 .and. npass.eq.3)) lsubtract=.false.

       call write_decode_progress(progress_generation)
       call sync8var(residual,nfa,nfb,syncmin,nfqso,candidate,ncand,jzb,jzt,    &
            ipass,lqsothread,.not.logical(lnohiscall),ncandthin,ndtcenter,progress_generation)
       nrxread=0
       call write_decode_progress(progress_generation)
! Voce 690: i candidati vanno dal piu' forte al piu' debole. Le tappe fanno vedere ai segnali deboli vicini al bordo
! le sottrazioni dei segnali forti del thread accanto, come prima ma sempre allo stesso punto (senza, 064930 perdeva
! JH6XOD a 1590 Hz, coperto da BG9CHE a 1642, e poi UA0JBY).
       nstage=1
       if(lsubtract .and. numthreads.gt.1) then
          nstage=pass_stages_many
          if(numthreads.le.few_threads) nstage=pass_stages_few
       endif
       do istage=1,nstage
       if(istage.gt.1) then
          call merge_workers(.false.)
          call mtd_publish_worker(nthr,newdat1)
       endif
       do icand=1+(ncand*(istage-1))/nstage,(ncand*istage)/nstage
          if(mod(icand,8).eq.0) call write_decode_progress(progress_generation)
          sync=candidate(3,icand)
          f1=candidate(1,icand)
          xdt=candidate(2,icand)
! IC8TEM-Claude (31/12, voce 893): in QSO la zona RX (fino a 10 Hz, coi vicini forti) si legge per prima; chi e' gia' letto non si
! riprova al suo posto normale. Entro 3 Hz i doppioni c'erano gia' e restano com'erano
          if(nrxread.gt.0) then
             if(any(rxread(1,1:nrxread).eq.f1 .and. rxread(2,1:nrxread).eq.xdt)) cycle
          endif
          freqcand=f1
          dtcand=xdt
          lcqcand=.false.
          if(candidate(4,icand).gt.1.0) lcqcand=.true.
          lhighsens=.false.
          if(sync.lt.1.9 .or. ((ipass.eq.2 .or. ipass.eq.4 .or. ipass.eq.6)     &
               .and. sync.lt.3.15)) lhighsens=.true.
          lspecial=.false.
          lFreeText=.false.
          i3bit=0
          lft8s=.false.
          lft8sd=.false.
          lhashmsg=.false.
          iaptype=0
          msg37=''
          i3=16
          n3=16

          call ft8bvar(residual,spectrum,newdat1,nQSOProgress,nfqso,nftx,      &
               napwid,lsubtract,tmpcqdec,tmpmyc,nagainfil,iaptype,f1,xdt,      &
               nbadcrc,                                                         &
               lft8sdec,msg37,msg37_2,xsnr,stophint,nthr,lFreeText,ipass,       &
               lft8subpass,lspecial,lcqcand,ncqsignal,nmycsignal,npass,i3bit,   &
               lft8s,lmycallstd,lhiscallstd,levenint,loddint,lft8sd,i3,n3,      &
               nft8rxfsens,ncount,msgsrcvd,lrepliedother,lhashmsg,lqsothread,   &
               lft8lowth,lhighsens,tmpcqsig,tmpmycsig,tmpqsosig,                &
               lnohiscall,lnomycall,lnohisgrid,qual,iaptype2,                   &
               progress_generation,codec,evidence,xsnrw)
          nsnr=nint(xsnr)
          nsnrw=nint(xsnrw)
          xdt=xdt-0.5
          if(nbadcrc.eq.0) then
             lhidemsg=.false.
             if(lspecial) then
                nspecial=2
             else
                nspecial=1
             endif

! IC8TEM-Claude (23/12, voce 690): vicino al bordo della fetta la stessa riga puo' trovarla anche il thread accanto, e
! vinceva chi arrivava prima. Queste righe aspettano la fine della tappa (flush_border_decodes).
! Voce 893: la riga della zona RX letta all'inizio esce subito anche vicino al bordo. Il risultato non dipende dai tempi: la
! copia del thread accanto aspetta la fine della tappa, e li' e' un doppione.
             lrxfirst=ipass.eq.1 .and. istage.eq.1 .and. lqsothread .and. .not.lnohiscall .and.  &
                  abs(freqcand-nfqso).le.rx_zone_hz
             if(lqsothread .and. .not.lnohiscall .and. len_trim(msg37).gt.0) call note_rx_read()
             if(near_border(f1) .and. .not.lrxfirst) then
                call queue_border_decode()
             else
                call accept_decode()
             endif
          else if(nbadcrc.eq.2) then
             call keep_recovered()
          endif
       enddo !icand
       enddo !istage
       call write_decode_progress(progress_generation)
       ncandthr=ncandthr+ncand
    enddo !ipass
    call flush_border_decodes()
            
!a8 test code was here            

    if(levenint) then
       evencq(1:ncqsignal,nthr)%freq=tmpcqsig(1:ncqsignal)%freq
       evencq(1:ncqsignal,nthr)%xdt=tmpcqsig(1:ncqsignal)%xdt
       do ik=1,ncqsignal
          evencq(ik,nthr)%cs=tmpcqsig(ik)%cs
       enddo
       if(lapmyc) then
          evenmyc(1:nmycsignal,nthr)%freq=tmpmycsig(1:nmycsignal)%freq
          evenmyc(1:nmycsignal,nthr)%xdt=tmpmycsig(1:nmycsignal)%xdt
          do ik=1,nmycsignal
             evenmyc(ik,nthr)%cs=tmpmycsig(ik)%cs
          enddo
          if(.not.ft8_qso_hints_suppressed() .and. tmpqsosig(1)%freq.lt.5001.) then
             evenqso(1,nthr)%freq=tmpqsosig(1)%freq
             evenqso(1,nthr)%xdt=tmpqsosig(1)%xdt
             evenqso(1,nthr)%cs=tmpqsosig(1)%cs
          endif
       endif
    else if(loddint) then
       oddcq(1:ncqsignal,nthr)%freq=tmpcqsig(1:ncqsignal)%freq
       oddcq(1:ncqsignal,nthr)%xdt=tmpcqsig(1:ncqsignal)%xdt
       do ik=1,ncqsignal
          oddcq(ik,nthr)%cs=tmpcqsig(ik)%cs
       enddo
       if(lapmyc) then
          oddmyc(1:nmycsignal,nthr)%freq=tmpmycsig(1:nmycsignal)%freq
          oddmyc(1:nmycsignal,nthr)%xdt=tmpmycsig(1:nmycsignal)%xdt
          do ik=1,nmycsignal
             oddmyc(ik,nthr)%cs=tmpmycsig(ik)%cs
          enddo
          if(.not.ft8_qso_hints_suppressed() .and. tmpqsosig(1)%freq.lt.5001.) then
             oddqso(1,nthr)%freq=tmpqsosig(1)%freq
             oddqso(1,nthr)%xdt=tmpqsosig(1)%xdt
             oddqso(1,nthr)%cs=tmpqsosig(1)%cs
          endif
       endif
    endif

    ncandthr=nint(float(ncandthr)/npass)
    ncandallthr(nthr)=ncandallthr(nthr)+ncandthr

! IC8TEM-Claude (23/12, voce 690): le tabelle dei messaggi sentiti (AP storico) si riempiono in ordine di thread e non
! d'arrivo; con schedule(static,1) ogni thread esegue il suo solo giro.
    nteam=1
!$  nteam=omp_get_num_threads()
!$omp do ordered schedule(static,1)
    do iteam=1,nteam
!$omp ordered
    if(nmsgloc.gt.0) then
!$omp critical(update_structures)
       call wsjt_tsan_acquire_ft8_update_structures()
       if(levenint) then
          nmsgcopy=min(nmsgloc,max(0,size(even)-nmsg))
          if(nmsgcopy.gt.0) then
             even(nmsg+1:nmsg+nmsgcopy)%msg=eventmp(1:nmsgcopy)%msg
             even(nmsg+1:nmsg+nmsgcopy)%freq=eventmp(1:nmsgcopy)%freq
             even(nmsg+1:nmsg+nmsgcopy)%dt=eventmp(1:nmsgcopy)%dt
             even(nmsg+1:nmsg+nmsgcopy)%lstate=eventmp(1:nmsgcopy)%lstate
             nmsg=nmsg+nmsgcopy
          endif
       else if(loddint) then
          nmsgcopy=min(nmsgloc,max(0,size(odd)-nmsg))
          if(nmsgcopy.gt.0) then
             odd(nmsg+1:nmsg+nmsgcopy)%msg=oddtmp(1:nmsgcopy)%msg
             odd(nmsg+1:nmsg+nmsgcopy)%freq=oddtmp(1:nmsgcopy)%freq
             odd(nmsg+1:nmsg+nmsgcopy)%dt=oddtmp(1:nmsgcopy)%dt
             odd(nmsg+1:nmsg+nmsgcopy)%lstate=oddtmp(1:nmsgcopy)%lstate
             nmsg=nmsg+nmsgcopy
          endif
       endif
       call wsjt_tsan_release_ft8_update_structures()
!$omp end critical(update_structures)
    endif
!$omp end ordered
    enddo
!$omp end do

!$omp single
    call ft8_publish_call_dt(numthreads)
!$omp end single
    call emit_recovered()

    return

  contains

! Voce 893
    subroutine note_rx_read()
      if(abs(freqcand-nfqso).le.3.0 .or. abs(freqcand-nfqso).gt.rx_near_hz) return
      if(nrxread.ge.size(rxread,2)) return
      nrxread=nrxread+1
      rxread(:,nrxread)=[freqcand,dtcand]
    end subroutine note_rx_read

! Voce 814: la stessa riga torna a ogni passata; se ne tiene una, la piu' forte.
    subroutine keep_recovered()
      integer :: k

      do k=1,nrecovered
         if(recovered(k)%msg.ne.msg37) cycle
         if(nsnr.gt.recovered(k)%snr) then
            recovered(k)%snr=nsnr
            recovered(k)%snrw=nsnrw
            recovered(k)%dt=xdt
            recovered(k)%freq=f1
            recovered(k)%qual=qual
            recovered(k)%aptype=iaptype2
         endif
         return
      enddo
      if(nrecovered.ge.max_recovered) return
      nrecovered=nrecovered+1
      recovered(nrecovered)=border_decode(msg=msg37,snr=nsnr,dt=xdt,freq=f1,qual=qual, &
           aptype=iaptype2,snrw=nsnrw)
    end subroutine keep_recovered

    subroutine emit_recovered()
      integer :: iteam,nteam,k
      logical :: lsaved_a8

      nteam=1
!$    nteam=omp_get_num_threads()
!$omp single
      nft8recovered=0
!$omp end single
!$omp do ordered schedule(static,1)
      do iteam=1,nteam
!$omp ordered
!$omp critical(find_dupes)
         call wsjt_tsan_acquire_ft8_find_dupes()
         do k=1,nrecovered
            if(any(allmessages(1:ndecodes).eq.recovered(k)%msg)) cycle
            if(.not.ft8_store_decoded_message_locked(recovered(k)%msg,recovered(k)%snr,recovered(k)%freq)) cycle
            if(.not.associated(this%callback)) cycle
            nft8recovered=nft8recovered+1
            nbm_last_sens=.false.
            lsaved_a8=ltry_a8
            call this%callback(recovered(k)%snrw,recovered(k)%dt,recovered(k)%freq,recovered(k)%msg, &
                 recovered(k)%aptype,recovered(k)%qual,recovered(k)%evidence)
            ltry_a8=lsaved_a8
            call nbm_src_note(NBM_SRC_LDPC)
         enddo
         call wsjt_tsan_release_ft8_find_dupes()
!$omp end critical(find_dupes)
!$omp end ordered
      enddo
!$omp end do
    end subroutine emit_recovered

    logical function near_border(frequency) result(near)
      real, intent(in) :: frequency

      near=numthreads.gt.1 .and. nborder(nthr).lt.max_border .and.               &
           ((nthr.gt.1 .and. frequency.lt.nfa+border_width) .or.                &
           (nthr.lt.numthreads .and. frequency.gt.nfb-border_width))
    end function near_border

    subroutine queue_border_decode()
      nborder(nthr)=nborder(nthr)+1
      border(nborder(nthr),nthr)=border_decode(msg37,nsnr,xdt,f1,qual,iaptype2,i3,nspecial, &
           lFreeText,logical(lft8sd),logical(lft8s),logical(lhidemsg),          &
           logical(lhashmsg),evidence,nsnrw)
    end subroutine queue_border_decode

    subroutine merge_workers(transform)
      logical, intent(in) :: transform

      call flush_border_decodes()
!$omp single
      call mtd_merge_pass()
      call ft8_publish_call_dt(numthreads)
      if(transform) call mtd_transform_phase(ipass)
!$omp end single
    end subroutine merge_workers

! Una sola copia per segnale: la piu' forte fra i thread, a parita' quella del thread piu' basso.
    subroutine flush_border_decodes()
      integer :: iborder,iteam,nteam

      nteam=1
!$    nteam=omp_get_num_threads()
!$omp barrier
!$omp do ordered schedule(static,1)
      do iteam=1,nteam
!$omp ordered
         do iborder=1,nborder(nthr)
            if(border_decode_beaten(iborder)) cycle
            msg37=border(iborder,nthr)%msg
            nsnr=border(iborder,nthr)%snr
            nsnrw=border(iborder,nthr)%snrw
            xdt=border(iborder,nthr)%dt
            f1=border(iborder,nthr)%freq
            qual=border(iborder,nthr)%qual
            iaptype2=border(iborder,nthr)%aptype
            i3=border(iborder,nthr)%i3
            nspecial=border(iborder,nthr)%nspecial
            lFreeText=border(iborder,nthr)%free_text
            lft8sd=border(iborder,nthr)%from_sd
            lft8s=border(iborder,nthr)%from_s
            lhidemsg=border(iborder,nthr)%hidden
            lhashmsg=border(iborder,nthr)%hash
            evidence=border(iborder,nthr)%evidence
            call accept_decode()
         enddo
!$omp end ordered
      enddo
!$omp end do
      nborder(nthr)=0
    end subroutine flush_border_decodes

    logical function border_decode_beaten(iborder) result(beaten)
      integer, intent(in) :: iborder
      integer :: other,k

      beaten=.false.
      do other=max(1,nthr-1),min(numthreads,nthr+1)
         if(other.eq.nthr) cycle
         do k=1,nborder(other)
            if(border(k,other)%msg.ne.border(iborder,nthr)%msg) cycle
            if(abs(border(k,other)%freq-border(iborder,nthr)%freq).ge.45.0) cycle
            beaten=border(k,other)%snr.gt.border(iborder,nthr)%snr .or.         &
                 (border(k,other)%snr.eq.border(iborder,nthr)%snr .and. other.lt.nthr)
            if(beaten) return
         enddo
      enddo
    end function border_decode_beaten

    subroutine accept_decode()
!$omp critical(find_dupes)
             call wsjt_tsan_acquire_ft8_find_dupes()
             do k=1,nspecial
          !ft8md  if(k.eq.2) msg37=msg37_2  ! this splits DXpedition mode msg into 2 lines 
                ldupe=.false.
                if(msg37(1:6).eq."      ") ldupe=.true. 
                if(.not.ldupe .and. ndecodes.gt.0) then
                   do idec=1,ndecodes
                      if(lhideft8dupes) then
                         if(msg37.eq.allmessages(idec) .and.                    &
                              (nsnr.le.allsnrs(idec) .or.                       &
                              (nsnr.gt.allsnrs(idec) .and.                      &
                              abs(allfreq(idec)-f1).lt.45.0))) then
                            ldupe=.true.
                            exit
                         endif
                      else
                         if(msg37.eq.allmessages(idec) .and.                    &
                              ((nsnr.le.allsnrs(idec) .and.                     &
                              abs(allfreq(idec)-f1).lt.45.0) .or.               &
                              (nsnr.gt.allsnrs(idec) .and.                      &
                              abs(allfreq(idec)-f1).lt.45.0 .and.               &
                              numthreads.ne.1))) then
                            ldupe=.true.
                            exit
                         endif
                      endif
                   enddo
                endif
                
                if(.not.ldupe) then
                   if(.not.ft8_store_decoded_message_locked(msg37,nsnr,f1)) cycle
                   if(.not.lhidemsg) then
                      if(k.eq.1) call ft8_store_call_dt_locked(msg37,logical(lFreeText), &
                           logical(levenint),logical(loddint),xdt,nthr,numthreads)   ! voci 690 e 730
                      msg26=msg37(1:37) !ft8md was 1:26
                      if(associated(this%callback)) then
                         nbm_last_sens=.false.   ! voce 391: il motore sensibile c'e' solo in FT4 (voce 757)
                         call this%callback(nsnrw,xdt,f1,msg26,iaptype2,qual,evidence)
                         ! IC8TEM-Claude (6/12, benchmark dei decoder): da quale decoder viene la riga
                         if(lft8sd) then
                            call nbm_src_note(NBM_SRC_SD)
                         else if(lft8s) then
                            call nbm_src_note(NBM_SRC_S)
                         else
                            call nbm_src_note(NBM_SRC_LDPC)
                         endif
                      endif
                   endif

                   if(msg37(1:3).eq.'CQ ' .and. nmsgcq.lt.numdeccq) then
                      nmsgcq=nmsgcq+1
                      xdtr=xdt+0.5
                      tmpcqdec(nmsgcq)%freq=f1
                      tmpcqdec(nmsgcq)%xdt=xdtr
                   endif
                   
                   if(lapmyc .and. lmycallstd) then
                      ispc1=index(msg37,' ')
                      if(msg37(1:ispc1-1).eq.trim(mycall) .and.                 &
                           nmsgmyc.lt.numdecmyc) then
                         nmsgmyc=nmsgmyc+1
                         xdtr=xdt+0.5
                         tmpmyc(nmsgmyc)%freq=f1
                         tmpmyc(nmsgmyc)%xdt=xdtr
                      endif
                   endif

                   if(i3.eq.4 .and. msg37(1:3).eq.'CQ ' .and.                   &
                        mod(nsec,15).eq.0 .and. nmsgloc.lt.130) then
                      nmsgloc=nmsgloc+1

                      if(levenint) then
                         eventmp(nmsgloc)%msg=msg37
                         eventmp(nmsgloc)%freq=f1
                         eventmp(nmsgloc)%dt=xdt
                         eventmp(nmsgloc)%lstate=.true.
                      endif

                      if(loddint) then
                         oddtmp(nmsgloc)%msg=msg37
                         oddtmp(nmsgloc)%freq=f1
                         oddtmp(nmsgloc)%dt=xdt
                         oddtmp(nmsgloc)%lstate=.true.
                      endif
                      go to 4 ! tmp filled in
                   endif

                   if(.not.lFreeText) then
! protection against any possible free txtmsg bit corruption
                      ispc1=index(msg37,' ')
! IC8TEM-Claude (15/12, call composti senza DX call): in memoria vanno anche i messaggi con l'hash risolto
! ('<PE26XMAS> SV1EKI -10') e quelli con '/' (i3=1 '/R', i3=2 '/P'): tonesdvar ora sa costruirne i modelli e
! scarta da solo quelli che pack77 non sa codificare. Resta fuori solo '<...>' (hash non risolto).
! IC8TEM-Claude (16/12, voce 439, revisione 1.1): con un mio nominativo non standard (IT9/IC8TEM) in i3=1 arriva
! come '<IT9/IC8TEM>': anche quella forma e' indirizzata a me e resta fuori, come voleva JTDX.
! Con NBM_FT8SDC=0 la condizione e' quella della 1.10.0 (niente '<', niente composti salvo i CQ).
                      if(mod(nsec,15).eq.0 .and.                                &
                           msg37(1:ispc1-1).ne.trim(mycall) .and. nmsgloc.lt.130 .and. &
                           ((nft8sdc.gt.0 .and.                                  &
                             ((i3.ge.1 .and. i3.le.2 .and. .not.lft8sd) .or. lft8sd) .and. &
                             msg37(1:ispc1-1).ne.'<'//trim(mycall)//'>' .and.   &
                             index(msg37,'<...>').le.0) .or.                     &
                            (nft8sdc.le.0 .and. .not.lhashmsg .and.              &
                             ((i3.eq.1 .and. .not.lft8sd) .or. lft8sd) .and.     &
                             index(msg37,'<').le.0 .and.                         &
                             .not.(index(msg37,'/').gt.0 .and. msg37(1:3).ne.'CQ ')))) then


                         nmsgloc=nmsgloc+1
                         if(levenint) then
                            eventmp(nmsgloc)%msg=msg37
                            eventmp(nmsgloc)%freq=f1
                            eventmp(nmsgloc)%dt=xdt
                            eventmp(nmsgloc)%lstate=.true.
                         endif
                         if(loddint) then
                            oddtmp(nmsgloc)%msg=msg37
                            oddtmp(nmsgloc)%freq=f1
                            oddtmp(nmsgloc)%dt=xdt
                            oddtmp(nmsgloc)%lstate=.true.
                         endif
                      endif
                   endif
                endif
4               continue
             enddo !do k
             call wsjt_tsan_release_ft8_find_dupes()
!$omp end critical(find_dupes)
    end subroutine accept_decode

  end subroutine decodevar

  subroutine read_ft8sdc()
    character(len=8) :: ev
    integer :: st,ios,m
    m=NFT8SDC_DEFAULT
    call get_environment_variable('NBM_FT8SDC',ev,status=st)
    if(st.eq.0) then
       read(ev,*,iostat=ios) m
       if(ios.ne.0) m=NFT8SDC_DEFAULT
    endif
    nft8sdc=max(0,m)
  end subroutine read_ft8sdc
end module ft8_decodevar
