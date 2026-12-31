module ft8_engine_kernel
!$ use omp_lib
  use prog_args, only: temp_dir
  use streaming_emit, only: streaming_emit_enabled, streaming_emit_replay_line
  use streaming_side, only: side_fox_callers
  use, intrinsic :: iso_fortran_env, only: error_unit
  use timer_module, only: timer
  use packjt77, only: pack77_state
  use decoder_engine_types, only: ft8_signal_evidence
  use ft8_decode, only: c2fox,g2fox,nsnrfox,nfreqfox,n30fox,n30z,nfox,ft8_a8d,MAXFOX,         &
       nbm_tl_nutc,nbm_tl_corr,nbm_period_age   ! IU1DOF (12/12): tempo limite di NB2 e della prova SuperFox
  use ft8_decodevar, only: ltry_a8
  use ft8_decode_ranges, only: max_ft8_decode_ranges, partition_ft8_decode_range
  use ft8_mtd_residual, only: mtd_prepare,mtd_finish,mtd_worker_residual,mtd_worker_spectrum
  use ft8var_rc9, only: rc9_prepare   ! IC8TEM-Claude (15/12): porting rc9 in ft8var
  use decoder_callbacks, only: decoder_callback_context,counting_ft8_decoder, &
       counting_ft8_decodervar,ft8_decoded,ft8_decodedvar, &
       nbm_period_utc,nbm_period_n,nbm_period_msgs,nbm_period_freqs,nbm_period_dts, &
       nbm_period_ap
  use decode_completion_module, only: decode_completion_result,reset_decode_completion, &
       set_decode_completion,write_decode_progress
  use sfrx_engine, only: sfrx_decode
  use nbm_ft8_late_clean, only: late_clean_write,late_clean_read,late_clean_file,late_rows   ! voce 889
  use nbm_sfprobe, only: nbm_sfprobe_run,nbm_sfprobe_flag   ! IC8TEM-Claude (10/12, voce 117)
  use nbm_blank, only: nbm_blank_opt   ! IC8TEM-Claude (12/12, voce 370): riparazione degli impulsi
  use nbm_srcstat, only: nbm_src_write, nbm_last_sens   ! IC8TEM-Claude (6/12): benchmark dei decoder; voce 391
  use ft8_mod1, only : mycall12_0,         &
       mycall12_00,hiscall12_0,nmsg,odd,even,prepare_ft8_hint_history,nlasttx,          &
       begin_ft8_qso_attempt,suppress_ft8_qso_hints,mycalllen1,msgroot,msgrootlen,lapmyc,lapon,sumxdtt,avexdt,          &
       lheardhistory,                                                           &
       nfawide,nfbwide,mycall,hiscall,lhound,mybcall,hisbcall,lenabledxcsearch, &
       lwidedxcsearch,hisgrid4,lmultinst,dd8,nft8cycles,lskiptx1,ncandallthr,   &
       nincallthr,incall,msgincall,xdtincall,maskincallthr,ltxing,hisgrid,      &
       prepare_ft8_qso_history,begin_ft8_result_attempt,report_ft8_result_overflow, &
       lagcc,lagccbail
  ! IC8TEM-Claude (20/12, voce 550): solo params_block invece di tutto jt9com.f90 (-92 MiB di .bss nel decoder)
  use, intrinsic :: iso_c_binding, only: c_int, c_short, c_float, c_char, c_bool
  include 'jt9com_params.f90'

  private
  public :: ft8_kernel_state,run_ft8_kernel,reset_ft8_kernel,release_ft8_input,params_block

  type :: ft8_kernel_state
     type(counting_ft8_decoder) :: my_ft8
     type(counting_ft8_decodervar) :: my_ft8var
     logical :: first=.true.,firstsd=.true.
     logical :: mtd_residual_ready=.false.
     logical(1) :: lhoundprev=.false.
     integer :: nutc=0,ndelay=0,ntr0=-1,nintcount=0,nwrap=0
     integer :: ndec41=0,ndec46=0,ndec47=0,ndec48=0,ndec49=0
  end type

  interface
     subroutine tone8(lmycallstd,lhiscallstd,knowledge)
       import pack77_state
       logical(1), intent(in) :: lmycallstd,lhiscallstd
       type(pack77_state), target, optional, intent(inout) :: knowledge
     end subroutine
     subroutine tone8myc(knowledge)
       import pack77_state
       type(pack77_state), target, optional, intent(inout) :: knowledge
     end subroutine
     subroutine cwfilter(first,knowledge,render_legacy)
       import pack77_state
       logical, intent(in) :: first
       type(pack77_state), target, optional, intent(inout) :: knowledge
       logical, optional, intent(in) :: render_legacy
     end subroutine
     subroutine partintft8(ndelay,nutc,render_legacy)
       integer :: ndelay,nutc
       logical, optional, intent(in) :: render_legacy
     end subroutine
     subroutine ft8apsetvar(lmycallstd,lhiscallstd,numthreads,knowledge)
       import pack77_state
       logical(1), intent(in) :: lmycallstd,lhiscallstd
       integer :: numthreads
       type(pack77_state), target, optional, intent(inout) :: knowledge
     end subroutine
     subroutine fillhashvar(numthreads,lfill,knowledge)
       import pack77_state
       integer, intent(in) :: numthreads
       logical, intent(in) :: lfill
       type(pack77_state), target, optional, intent(inout) :: knowledge
     end subroutine
  end interface

contains

  subroutine reset_ft8_kernel(state)
    use ft8_mod1, only: reset_ft8_mod1
    use ft8_a7, only: reset_ft8_a7
    type(ft8_kernel_state), intent(inout) :: state
    call state%my_ft8%reset()
    state%my_ft8%decoded=0
    state%my_ft8%first_result=.true.
    state%my_ft8%day_wrap=0
    state%my_ft8var%decodedvar=0
    state%my_ft8var%first_result=.true.
    state%my_ft8var%day_wrap=0
    state%my_ft8var%xdtt=0.
    state%first=.true.
    state%mtd_residual_ready=.false.
    state%firstsd=.true.
    state%lhoundprev=.false.
    state%nutc=0
    state%ndelay=0
    state%ntr0=-1
    state%nintcount=0
    state%nwrap=0
    state%ndec41=0
    state%ndec46=0
    state%ndec47=0
    state%ndec48=0
    state%ndec49=0
    c2fox=''
    g2fox=''
    nsnrfox=-99
    nfreqfox=-99
    n30fox=0
    n30z=0
    nfox=0
    ltry_a8=.true.
    call reset_ft8_mod1()
    call reset_ft8_a7()
    call reset_ft8apsetvar()
  end subroutine

  subroutine release_ft8_input(state)
    type(ft8_kernel_state), intent(inout) :: state
    call state%my_ft8%release_input()
    state%mtd_residual_ready=.false.
    state%ndec41=0
    state%ndec46=0
    state%ndec47=0
    state%ndec48=0
    state%ndec49=0
  end subroutine release_ft8_input

  subroutine run_ft8_kernel(state,knowledge,id2,params,completion,progress_generation,callback_context)
    type(ft8_kernel_state), intent(inout) :: state
    type(pack77_state), target, intent(inout) :: knowledge
    integer(c_short), intent(inout) :: id2(180000)
    type(params_block), intent(inout) :: params
    type(decode_completion_result), intent(out) :: completion
    integer, intent(in) :: progress_generation
    type(decoder_callback_context), intent(in) :: callback_context
    type(decoder_callback_context) :: context
    integer :: ft8_range_low(max_ft8_decode_ranges),ft8_range_high(max_ft8_decode_ranges)
    integer :: ft8_range_count,requested_threads,a8_requested_threads,nthr,active_progress_generation
    integer :: ncontest,nfqso
    logical :: nbm_ex,nbm_need
    integer :: nbm_ios,nbm_enable,nbm_i,nbm_found,nbm_nb,nbm_nknown,nbm_blk
    integer(8) :: nbm_dial
    real :: nbm_rate
    ! IC8TEM-Claude (12/12, revisione delle unioni 1.10.0): ora del periodo per il tempo limite di NB2 (ft8nb2r)
    real(8) :: nbm_tseq
    integer(8) :: nbm_corr_ms
    logical :: nbm_sfok   ! IU1DOF (12/12): prova SuperFox entro il tempo limite
    logical :: nbm_nolimit
    ! The distance and age of each caller houndcallers.txt gets (fox_callers).
    integer :: fox_km(MAXFOX),fox_age(MAXFOX)
    logical :: newdat,ex
    character(len=6) :: mygrid
    character(len=60) :: line

    associate(my_ft8=>state%my_ft8,my_ft8var=>state%my_ft8var,first=>state%first, &
         firstsd=>state%firstsd,lhoundprev=>state%lhoundprev,nutc=>state%nutc, &
         ndelay=>state%ndelay,ntr0=>state%ntr0,nintcount=>state%nintcount, &
         nwrap=>state%nwrap,ndec41=>state%ndec41,ndec46=>state%ndec46, &
         ndec47=>state%ndec47,ndec48=>state%ndec48,ndec49=>state%ndec49)
    call reset_decode_completion(completion)
    active_progress_generation=progress_generation
    context=callback_context
    ncontest=iand(params%nexp_decode,7)
    nsynced=0
    navg0=0
    my_ft8%decoded=0
    my_ft8var%decodedvar=0
    my_ft8%heard_history=params%nhint       ! voce 577: «AP storico», a7
    my_ft8var%xdtt=0.
    my_ft8%knowledge=>knowledge
    my_ft8var%knowledge=>knowledge
    my_ft8var%callback=>ft8_decodedvar

    if(.not.params%newdat .and. params%ntr.gt.ntr0) go to 800
    ntr0=params%ntr
    rms=sqrt(dot_product(real(id2),real(id2))/180000.0)
    if(rms.lt.0.5) go to 800

    mycall=transfer(params%mycall,mycall)
    mybcall=transfer(params%mybcall,mybcall)
    hiscall=transfer(params%hiscall,hiscall)
    hisbcall=transfer(params%hisbcall,hisbcall)
    mygrid=transfer(params%mygrid,mygrid)
    hisgrid=transfer(params%hisgrid,hisgrid)
    hisgrid4=hisgrid(1:4)
    ncandallthr=0
    if(params%nzhsym.eq.41 .or. params%lmultift8) ltry_a8=.true.

    if(context%render_legacy) then
       inquire(file='rx_messages.txt',exist=ex)
       if(ex) then
          if(params%nzhsym.eq.41) then
             open(39,file='rx_messages.txt',status='old')
             do i=1,9999
                read(39,'(a60)',end=5) line
                if(line(1:1).eq.' ' .or. line(1:1).eq.'-') exit
                if(streaming_emit_enabled()) then
                   call streaming_emit_replay_line(line)
                else
                   write(*,'(a)') trim(line)
                endif
             enddo
5            close(39)
          endif
          go to 800
       endif
       nfail=0
10     if(params%nagain) then
          open(13,file=trim(temp_dir)//'/decoded.txt',status='unknown',position='append',iostat=ios13)
       else
          open(13,file=trim(temp_dir)//'/decoded.txt',status='unknown',iostat=ios13)
       endif
       if(ios13.ne.0) then
          nfail=nfail+1
          if(nfail.le.3) then
             call sleep_msec(10)
             go to 10
          endif
       endif
       context%ios13=ios13
    endif
    context%nutc=params%nutc
    context%nfqso=params%nfqso
    context%ncontest=ncontest
    context%bVHF=iand(params%nexp_decode,64).ne.0
    context%b_superfox=params%b_superfox
    context%mycall=mycall
    my_ft8%context=context
    my_ft8var%context=context

     if(ncontest.eq.6 .and. context%render_legacy) then
        ! Fox mode: initialize and open houndcallers.txt
        inquire(file=trim(temp_dir)//'/houndcallers.txt',exist=ex)
        if(.not.ex) then
           c2fox='            '
           g2fox='    '
           nsnrfox=-99
           nfreqfox=-99
           n30z=0
           nwrap=0
           nfox=0
        endif
        open(19,file=trim(temp_dir)//'/houndcallers.txt',status='unknown')
     endif

     if(ncontest.eq.7 .and. params%b_superfox .and. params%b_even_seq) then
        if(params%nzhsym.lt.50) go to 800
        ! Call the superFox decoder
        call sfrx_decode(knowledge,context%superfox_sink,context%sink_user, &
             params%yymmdd,params%nutc,params%nfqso,params%ntol,id2)
     else
        call timer('decft8  ',0)
        if(params%nfa.gt.params%nfb) then
           call timer('decft8  ',1)
           go to 800
        endif
        newdat=params%newdat
        if(params%emedelay.ne.0.0.and..not.params%lmultift8) then
           id2(1:156000)=id2(24001:180000)  ! Drop the first 2 seconds of data
           id2(156001:180000)=0
           my_ft8%context%waveform_input_offset_seconds=2.0
        endif

! ft8md below
        if(params%lmultift8 .and. params%nmode.eq.8) then
           ! Disk retries continue subtraction on this input; live attempts start with fresh audio.
           if(.not.(params%ndiskdat.and.params%nagain.and.state%mtd_residual_ready)) dd8=real(id2)
           if(params%lmodechanged) then
              avexdt=0.
              nintcount=3
           endif ! avexdt fast track in FT8 after mode change

           if(.not.params%nagain) ndelay=params%ndelay
           call begin_ft8_qso_attempt(.false.)
           if(ndelay.gt.0) then ! received incomplete interval
              call partintft8(ndelay,params%nutc,context%render_legacy)
              call suppress_ft8_qso_hints()
           endif
           ntrials=params%nranera
           if(params%nsecbandchanged.gt.0) then
              nsamplesdel=params%nsecbandchanged*12000
              if(params%nsecbandchanged.gt.14) then
                 dd8=0. ! protection
              else
                 dd8(1:nsamplesdel)=0.
              endif
           endif

           ! IC8TEM-Claude (7/12, IC8TEM: «scarto/AGC: questo per ft8/ft4 mi serve»): compensazione AGC come JTDX
           ! (pulsante AGCc): bit 24 di nexp_decode. Corregge i livelli di inizio e fine periodo abbassati dall'AGC
           ! della radio; sotto 2 dB di differenza agccft8 rinuncia (lagccbail) e la sync resta quella normale.
           ! Solo sull'audio nuovo del periodo intero: le riprove sul residuo e le decodifiche anticipate non la usano.
           lagcc=iand(params%nexp_decode,16777216).ne.0
           lagccbail=.true.
           if(lagcc .and. params%nzhsym.ge.50 .and. &
                .not.(params%ndiskdat.and.params%nagain.and.state%mtd_residual_ready)) call agccft8(params%nfa,params%nfb)

           if(.not.params%nagain) nutc=params%nutc

           if(first) then
              call cwfilter(first,knowledge,context%render_legacy)
              first=.false.
           endif ! + ALLCALL to memory
           lenabledxcsearch=params%lenabledxcsearch
           lwidedxcsearch=params%lwidedxcsearch

           lmultinst=params%lmultinst
           lskiptx1=params%lskiptx1
           ltxing=params%ltxing

           mycalllen1=len_trim(mycall)+1
           msgroot=''
           msgroot=trim(mycall)//' '//trim(hiscall)//' '
           msgrootlen=len_trim(msgroot)
           lhound=params%lhound
           nft8cycles=params%nft8cycles
           forcedt=0.

           if((hiscall.ne.hiscall12_0 .and. hiscall.ne.'            ')          &
                .or. (mycall.ne.mycall12_0 .and. mycall.ne.'            ') .or. &
                (lhound.neqv.lhoundprev)) then
              if(hiscall.ne.'            ') then
                 call tone8(params%lmycallstd,params%lhiscallstd,knowledge)
                 hiscall12_0=hiscall
                 mycall12_0=mycall
              endif
              lhoundprev=lhound
           endif
           if(params%lmycallstd .and. mycall.ne.'            ' .and.      &
                mycall12_00.ne.mycall) then
              call tone8myc(knowledge)
              mycall12_00=mycall
           endif

           call begin_ft8_result_attempt()
           numcores=1
!$         numcores=omp_get_num_procs()
           nuserthr=params%nmt

           numthreads=1                                         ! fallback
           if(nuserthr.eq.0) then                               ! auto
              if(numcores.eq.1) then
                 numthreads=1
              else if(numcores.gt.1 .and. numcores.lt.5) then
                 numthreads=numcores-1
              else if(numcores.gt.4 .and. numcores.lt.9) then
                 numthreads=numcores-2
              else if(numcores.gt.8 .and. numcores.lt.16) then
                 numthreads=numcores-3
              else
                 numthreads=12
              endif
           else if(nuserthr.gt.0 .and. nuserthr.lt.13) then
              ! number of threads shall not exceed number of logical cores
              if(numcores.ge.nuserthr) then
                 numthreads=nuserthr
              else
                 numthreads=numcores
              endif
           endif

           a8_requested_threads=numthreads

!$         call omp_set_dynamic(.false.)
!$         call omp_set_max_active_levels(omp_get_supported_active_levels())

           nfa=params%nfa
           nfb=params%nfb
           nfqso=params%nfqso
           nfawide=params%nfa
           nfbwide=params%nfb

           if(params%nagainfil) then
              if(nfqso.lt.nfa .or. nfqso.gt.nfb) then
                 ! The stream's stdout carries only JSON events.
                 if(context%render_legacy .and. streaming_emit_enabled()) then
                    write(error_unit,'(a)') 'nfqso is out of bandwidth'
                 else if(context%render_legacy) then
                    write(*,64) nutc,'nfqso is out of bandwidth','d'
64                  format(i6.6,2x,a25,16x,a1)
                 endif
                 go to 800
              endif
              nfa=max(nfa,nfqso-25) ! 50Hz bandwidth for decode via double click
              nfb=min(nfb,nfqso+25)
              numthreads=min(4,numthreads)
! To do: withdraw limitation when threads are in sync at main passes?
           endif

           call partition_ft8_decode_range(nfa,nfb,numthreads,ft8_range_low, &
                ft8_range_high,ft8_range_count)
           if(ft8_range_count.eq.0) then
              call timer('decft8  ',1)
              go to 800
           endif
           numthreads=ft8_range_count
           requested_threads=numthreads

           nsec=mod(nutc,100)
           nmsg=0
           if(firstsd) then
              odd%lstate=.false.
              even%lstate=.false.
              firstsd=.false.
           endif

           call prepare_ft8_hint_history(nsec)
           lheardhistory=params%nhint              ! voce 577: «AP storico», FT8SD nel multithread

           nlasttx=params%nlasttx
           lapmyc=params%lapmyc
           ! voce 541 («Scelta A»): «Abilita AP» comanda anche il multithread. In Fox e Hound la casella e' nascosta
           ! e la GUI manda falso: li' AP resta sempre accesa, come prima (in WSJT-X ft8b: lapon.or.ncontest.eq.7)
           lapon=params%lft8apon .or. ncontest.eq.6 .or. ncontest.eq.7
           nFT8decd=0
           sumxdt=0.0
           if(params%nmode.eq.4) sumxdtt=0.0

           call prepare_ft8_qso_history(hiscall,mycall,.not.logical(params%nstophint), &
                nfqso.ge.nfa .and. nfqso.le.nfb,nsec.eq.0 .or. nsec.eq.30, &
                nsec.eq.15 .or. nsec.eq.45)

!$omp parallel num_threads(requested_threads) private(nthr) shared(numthreads)
!$omp single
           numthreads=1
!$         numthreads=omp_get_num_threads()
! Reduced teams cover wider frequency slices, so fixed per-worker candidate limits can lower crowded-band yield.
           call partition_ft8_decode_range(nfa,nfb,numthreads,ft8_range_low, &
                ft8_range_high,ft8_range_count)
           numthreads=ft8_range_count
           ! IC8TEM-Claude (15/12, porting rc9 in ft8var): fondo spettrale e stato del periodo per
           ! remove_tone e per la coda delle decodifiche anticipate (lib/ft8var/ft8var_rc9.f90).
           call rc9_prepare(dd8,nfa,nfb,params%kin, &
                .not.logical(params%ndiskdat) .and. .not.logical(params%nagainfil))
           call mtd_prepare(dd8,numthreads,cooperative=.true.)
           call fillhashvar(numthreads,.false.,knowledge)
           call ft8apsetvar(params%lmycallstd,params%lhiscallstd,numthreads,knowledge)
!$omp end single

           nthr=1
!$         nthr=omp_get_thread_num()+1
           call my_ft8var%decodevar(params%nQSOProgress,nfqso,                &
                params%nft8rxfsens,params%nftx,ft8_range_low(nthr),           &
                ft8_range_high(nthr),params%ncandthin,params%ndtcenter,nsec,  &
                params%napwid,params%lmycallstd,params%lhiscallstd,           &
                params%nstophint,nthr,numthreads,logical(params%nagainfil),   &
                params%lft8lowth,params%lft8subpass,params%lhideft8dupes,     &
                active_progress_generation,                                  &
                mtd_worker_residual(:,nthr),                                  &
                mtd_worker_spectrum(:,nthr))
!$omp end parallel

           call report_ft8_result_overflow()
           call write_decode_progress(active_progress_generation)
           call mtd_finish(dd8)
           state%mtd_residual_ready=.true.

           call write_decode_progress(active_progress_generation)
           call run_ft8_mtd_a8_decode()
           call write_decode_progress(active_progress_generation)

           do i=1,numthreads
              do m=1,nincallthr(i)
                 nindex=maskincallthr(i)+m
                 incall(30:2:-1)=incall(30-1:1:-1)
                 incall(1)%msg=msgincall(nindex)
                 incall(1)%xdt=xdtincall(nindex)
              enddo
           enddo

           if(nsec.eq.0 .or. nsec.eq.30) even(nmsg+1:130)%lstate=.false.
           if(nsec.eq.15 .or. nsec.eq.45) odd(nmsg+1:130)%lstate=.false.

           if(params%ndelay.eq.0) then
              call my_ft8var%timing_summary(nFT8decd,sumxdt)
!            if(params%lforcesync) then; nintcount=3 ! fast track after Sync
!            elseif(nintcount.gt.0) then; nintcount=nintcount-1
              if(nintcount.gt.0) then
                 nintcount=nintcount-1
              endif
!              if(params%lforcesync .and. nFT8decd.eq.0) then
              if(nFT8decd.eq.0) then
                 avexdt=forcedt
              else
                 if(nFT8decd.gt.2) then
                    if(nFT8decd.gt.5) then
                       avexdt=(avexdt+sumxdt/nFT8decd)/2
                    else if(nFT8decd.eq.5) then
                       avexdt=(1.1*avexdt+0.9*sumxdt/nFT8decd)/2
                    else if(nFT8decd.eq.4) then
                       avexdt=(1.25*avexdt+0.75*sumxdt/nFT8decd)/2
                    else if(nFT8decd.eq.3) then
                       avexdt=(1.35*avexdt+0.65*sumxdt/nFT8decd)/2
                    endif
                 else if(nFT8decd.gt.0) then
                    if(nFT8decd.eq.2) then
                       avexdt=(1.5*avexdt+0.5*sumxdt/nFT8decd)/2
                    else if(nFT8decd.eq.1) then
                       avexdt=(1.75*avexdt+0.25*sumxdt)/2
                    endif
                 endif
              endif
           endif

           if(nFT8decd.gt.10 .and. nintcount.eq.1) avexdt=sumxdt/nFT8decd ! fast track after Sync or mode change on crowded bands
           call fillhashvar(numthreads,.true.,knowledge)
           call write_decode_progress(active_progress_generation)
           ncandall=sum(ncandallthr(1:numthreads))
           if(nFT8decd.eq.0) avexdt=0. ! reset to let correct sliding in decoder
           call timer('decft8  ',1)
        else        ! still FT8 but not ft8md
           call my_ft8%decode(ft8_decoded,id2,params%nQSOProgress,params%nfqso,  &
                params%nftx,newdat,params%nutc,params%nfa,params%nfb,            &
                params%nzhsym,params%ndepth,params%emedelay,ncontest,            &
                logical(params%nagain),logical(params%lft8apon),ltry_a8,         &
                logical(params%lapcqonly),params%napwid,mycall,hiscall,hisgrid,  &
                params%ndiskdat)
           call timer('decft8  ',1)
        endif       ! end of 'still FT8 but not ft8md'
     endif         ! end of 'if not in SuperFox mode'

     ! NBMODES-IC8TEM (D2, D4): recupero del drift FT8 (MadModem) da 144 MHz in su e noise
     ! blanker NB2 "con e senza", dopo i passaggi normali. Impostazioni scritte dalla GUI in
     ! nbm_drift.cfg: drift acceso, drift massimo Hz/s, frequenza in Hz, NB2 acceso.
     ! IC8TEM-Claude (12/12, registro di IU1DOF, IC8TEM: «sembra che motore sensibile e doppio NB non vadano»): con
     ! l'FT8 multithread (MTD) la decodifica finale e' a nzhsym 48 o 49 secondo «Inizio decodifica» (50 solo con 1 e 4):
     ! con .eq.50 NB2 e recupero del drift non giravano mai (IU1DOF, avvio 3: «hsymStop: 49 nzhsym: 49»). Stessa soglia
     ! della prova SuperFox e del motore sensibile (f6321c2d6, decoder_engine.f90); le anticipate sono a 41/46/47
     nbm_tl_nutc=params%nutc
     nbm_tl_corr=0.d0
     if(params%nzhsym.ge.48 .and. .not.params%b_superfox .and. ncontest.ne.6 .and. ncontest.ne.7) then
        inquire(file=trim(temp_dir)//'/nbm_drift.cfg',exist=nbm_ex)
        nbm_enable=0
        nbm_nb=0
        nbm_corr_ms=0
        if(nbm_ex) then
           open(41,file=trim(temp_dir)//'/nbm_drift.cfg',status='old',iostat=nbm_ios)
           if(nbm_ios.eq.0) then
              ! IU1DOF (12/12): quinto campo = correzione dell'orologio in ms (voce 2), per il tempo limite di NB2
              read(41,*,iostat=nbm_ios) nbm_enable,nbm_rate,nbm_dial,nbm_nb,nbm_corr_ms
              if(nbm_ios.ne.0) then
                 nbm_corr_ms=0
                 rewind(41)
                 read(41,*,iostat=nbm_ios) nbm_enable,nbm_rate,nbm_dial,nbm_nb
              endif
              if(abs(nbm_corr_ms).le.10000_8) nbm_tl_corr=0.001d0*nbm_corr_ms
              if(nbm_ios.ne.0) then
                 nbm_nb=0
                 rewind(41)
                 read(41,*,iostat=nbm_ios) nbm_enable,nbm_rate,nbm_dial
                 if(nbm_ios.ne.0) nbm_enable=0
              endif
              close(41)
           endif
        endif
        nbm_nknown=0
        if(nbm_period_utc.eq.params%nutc) nbm_nknown=nbm_period_n
        ! IC8TEM-Claude (12/12, revisione delle unioni 1.10.0): file da disco (ndiskdat) o riprova dell'operatore
        ! (nagain, che puo' cadere in un momento qualsiasi del periodo): nessun tempo limite per i passaggi NB2.
        nbm_nolimit=logical(params%ndiskdat) .or. logical(params%nagain)
        ! IU1DOF (12/12): se la finale e' gia' oltre il tempo limite di NB2 (16 s dall'inizio del periodo decodificato,
        ! nbm_period_age) il primo passaggio non trova tempo per nessun candidato: si salta, risparmiando azzeramento e sync8
        nbm_tseq=15.d0
        if(nbm_nb.eq.1 .and. .not.nbm_nolimit) nbm_tseq=nbm_period_age()
        if(nbm_nb.eq.1 .and. (nbm_nolimit .or. nbm_tseq.lt.16.0d0)) then
           call timer('ft8nb2  ',0)
           call my_ft8%decode_blanked(ft8_decoded,id2,params%nQSOProgress,params%nfqso,      &
                params%nftx,params%nfa,params%nfb,params%ndepth,ncontest,                  &
                logical(params%lft8apon),logical(params%lapcqonly),params%napwid,mycall,   &
                hiscall,nbm_period_msgs,nbm_nknown,0,0,nbm_blk,nbm_found,nbm_nolimit)
           call timer('ft8nb2  ',1)
           if(nbm_period_utc.eq.params%nutc) nbm_nknown=nbm_period_n
        endif
        if(nbm_enable.eq.1 .and. nbm_dial.ge.144000000_8) then
           nbm_need=.true.
           do nbm_i=1,nbm_nknown
              if(len_trim(hiscall).ge.3) then
                 if(index(' '//nbm_period_msgs(nbm_i)//' ',' '//trim(hiscall)//' ').gt.0 .or.   &
                      index(nbm_period_msgs(nbm_i),'<'//trim(hiscall)//'>').gt.0) nbm_need=.false.
              else
                 if(abs(nbm_period_freqs(nbm_i)-params%nfqso).le.10.0) nbm_need=.false.
              endif
           enddo
           if(nbm_need) then
              call timer('ft8drift',0)
              call my_ft8%decode_drift(ft8_decoded,id2,params%nQSOProgress,params%nfqso,  &
                   params%nftx,params%ndepth,ncontest,logical(params%lft8apon),          &
                   logical(params%lapcqonly),params%napwid,mycall,hiscall,nbm_rate,nbm_found)
              call timer('ft8drift',1)
           endif
        endif
        ! IC8TEM-Claude (12/12, voce 370, IC8TEM: «la proposta 2 deve girare dopo i primi 4 motori di decodifica»):
        ! passaggio di riparazione degli impulsi (linea retta al posto dell'azzeramento; l'LPC, NBM_BLANK_FILL=2, non ha
        ! dato di piu' nelle prove; riferimento locale con tetto di
        ! durata). Gira per ultimo, dopo il passaggio principale, MTD/a8, NB2 con azzeramento e recupero del drift,
        ! e aggiunge solo i messaggi che nessuno di quelli ha trovato. Senza impulsi non costa niente.
        ! IC8TEM-Claude (12/12, revisione delle unioni 1.10.0): con impulsi questo passaggio costa quanto il primo
        ! NB2 (1-2 s sui PC a 2 core) e non aveva tempo limite. Come il passaggio principale (timestamp/tseq), parte
        ! solo entro 0,5 s dal confine del periodo (tseq 15,5; tseq va da 10 a 25) e il ciclo dei candidati in
        ! decode_blanked si ferma a tseq 16,0. Da disco o in riprova nessun limite.
        nbm_tseq=0.d0
        if(nbm_nb.eq.1 .and. .not.nbm_nolimit) nbm_tseq=nbm_period_age()   ! IU1DOF: vedi sopra
        if(nbm_nb.eq.1 .and. (nbm_nolimit .or. nbm_tseq.lt.15.5d0)) then
           if(nbm_period_utc.eq.params%nutc) nbm_nknown=nbm_period_n
           call timer('ft8nb2r ',0)
           call my_ft8%decode_blanked(ft8_decoded,id2,params%nQSOProgress,params%nfqso,      &
                params%nftx,params%nfa,params%nfb,params%ndepth,ncontest,                  &
                logical(params%lft8apon),logical(params%lapcqonly),params%napwid,mycall,   &
                hiscall,nbm_period_msgs,nbm_nknown,nbm_blank_opt('NBM_BLANK_FILL',1),      &
                nbm_blank_opt('NBM_BLANK_REF',1),nbm_blk,nbm_found,nbm_nolimit)
           call timer('ft8nb2r ',1)
        endif
     endif

     ! IC8TEM-Claude (10/12, voce 117): SuperFox anche in FT8 normale. Solo se la finestra lo chiede (bit 25),
     ! nei periodi pari a periodo intero, mai in Fox/Hound (li' c'e' gia' il decoder ufficiale) ne' nelle
     ! riprove o in EME. Le righe vanno in nbm_superfox.txt (lib/nbm_sfprobe.f90), non in Attivita' di banda.
     ! Il bit 25 arriva solo nell'ultima decodifica del periodo; con l'FT8 MTD questa e' a nzhsym 48, 49 o 50.
     if(iand(params%nexp_decode,nbm_sfprobe_flag).ne.0 .and. params%nmode.eq.8 .and. params%nzhsym.ge.48 &
          .and. params%b_even_seq .and. .not.params%b_superfox .and. ncontest.ne.6 .and. ncontest.ne.7    &
          .and. .not.params%nagain .and. params%emedelay.eq.0.0) then
        ! IC8TEM-Claude (12/12, registro di IU1DOF, i7-2600 8 thread, 40 m affollato): la prova gira nella finale prima
        ! del segnale di fine e allungava solo i periodi pari di 2-4,5 s (tutti i 15 aumenti del livello di carico su
        ! :00/:30): il regolatore toglieva sensibilita' e cicli e il motore sensibile restava sempre sospeso. Come NB2,
        ! la prova parte solo se la finale ha finito presto (entro 1 s dal confine del periodo); da disco sempre
        nbm_tseq=15.d0
        if(.not.logical(params%ndiskdat)) nbm_tseq=nbm_period_age()
        nbm_sfok=logical(params%ndiskdat) .or. nbm_tseq.lt.16.0d0
     else
        nbm_sfok=.false.
     endif
     if(nbm_sfok) then
        call timer('sfprobe ',0)
        call nbm_sfprobe_run(knowledge,trim(temp_dir),params%yymmdd,params%nutc,id2)
        call timer('sfprobe ',1)
     endif

     ! IC8TEM-Claude (15/12, IC8TEM: «WSJT-X b8 in aggiunta»): dopo il multithread gira anche il decoder di WSJT-X
     ! 3.3.0-beta8 e aggiunge solo le righe nuove (run_b8_extra). IC8TEM-Claude (16/12, voce 439, revisione 2.2):
     ! per ultimo, dopo NB2, la riparazione degli impulsi e la prova SuperFox, cosi' non toglie loro tempo.
     if(params%lmultift8 .and. params%nmode.eq.8 .and. params%nzhsym.ge.48 .and.          &
          .not.params%b_superfox .and. ncontest.ne.6 .and. ncontest.ne.7 .and.          &
          .not.logical(params%nagainfil)) call run_b8_extra()

     ! IC8TEM-Claude (31/12, voce 889): l'audio ripulito per la fase tardiva, e la fase tardiva che lo legge
     if(params%nmode.eq.8 .and. params%nzhsym.ge.48 .and. .not.params%b_superfox .and. ncontest.ne.6 .and.  &
          ncontest.ne.7 .and. .not.logical(params%nagainfil) .and. .not.logical(params%nagain)) then
        if(params%lmultift8) then
           call save_clean_audio()
        else
           call run_late_clean()
        endif
     endif

     j=0
     if(ncontest.eq.6) then
        ! Fox mode: save decoded Hound calls for possible selection by FoxOp
        n=params%nutc
        n30=(3600*(n/10000) + 60*mod((n/100),100) + mod(n,100))/30
        if(n30.lt.n30z) nwrap=nwrap+2880    !New UTC day, handle the wrap
        n30z=n30
        n30=n30+nwrap

        if(context%render_legacy) rewind 19
        if(nfox.eq.0) then
           if(context%render_legacy) endfile 19
           if(context%render_legacy) rewind 19
        else
           do i=1,nfox
              n=n30fox(i)
              nage=min(99,mod(n30-n+288000,2880))
              if(nage.le.4) then
                 j=j+1
                 c2fox(j)=c2fox(i)
                 g2fox(j)=g2fox(i)
                 nsnrfox(j)=nsnrfox(i)
                 nfreqfox(j)=nfreqfox(i)
                 n30fox(j)=n
                 ! nage=min(99,mod(n30-n+288000,2880))
                 if(len(trim(g2fox(j))).eq.4) then
                    call azdist(mygrid,g2fox(j)//'  ',0.d0,nAz,nEl,nDmiles, &
                         nDkm,nHotAz,nHotABetter)
                 else
                    nDkm=9999
                 endif
                 if(context%render_legacy) write(19,1004) c2fox(j),g2fox(j),nsnrfox(j),nfreqfox(j), &
                      nDkm,nage
1004             format(a12,1x,a4,i5,i6,i7,i3)
                 fox_km(j)=nDkm
                 fox_age(j)=nage
              endif
           enddo
           nfox=j
           if(context%render_legacy) flush(19)
        endif
        ! The same records as an event (lib/streaming_side.f90).
        if(context%render_legacy) call side_fox_callers(params%nutc,j,c2fox,g2fox,nsnrfox, &
             nfreqfox,fox_km,fox_age)
     endif


800 ndecoded=my_ft8%decoded+my_ft8var%decodedvar
  ! IC8TEM-Claude (6/12, benchmark dei decoder): riepilogo del periodo per la GUI (sovrascritto a ogni passata)
  if(params%nmode.eq.8) call nbm_src_write(trim(temp_dir),params%nutc,params%nzhsym)
  if(params%lmultift8 .and. params%nmode.eq.8) then
     if(params%nzhsym.eq.41) ndec41=0
     if(params%nzhsym.eq.46) ndec46=ndecoded
     if(params%nzhsym.eq.47) ndec47=ndecoded
     if(params%nzhsym.eq.48) ndec48=ndecoded
     if(params%nzhsym.eq.49) ndec49=ndecoded
     if(params%nzhsym.eq.50) then
        ndecoded=ndec41+ndec46+ndec47+ndec48+ndec49+ndecoded
     endif
  elseif(params%nmode.eq.8 .and. params%nzhsym.eq.41) then
     ndec41=ndecoded
  elseif(params%nmode.eq.8 .and. params%nzhsym.eq.47) then
     ndec47=ndecoded
  elseif(params%nmode.eq.8 .and. params%nzhsym.eq.50) then
     ndecoded=ndec41+ndec47+ndecoded
  endif
  if(params%nmode.ne.8 .or. params%nzhsym.eq.50 .or. &
       (params%lmultift8 .and. params%nmode.eq.8 .and. params%nzhsym.gt.45) .or. &
       .not.params%ndiskdat) then !ft8md
     call set_decode_completion(completion,nsynced,ndecoded,navg0)
     call write_decode_progress(active_progress_generation)
  endif
  if(context%render_legacy) close(13)
  if(ncontest.eq.6 .and. context%render_legacy) close(19)
  end associate


  contains
  ! IC8TEM-Claude (31/12, voce 889, IC8TEM: «Sì, mettila»): il multithread lascia l'audio ripulito alla fase tardiva
  subroutine save_clean_audio()
    character(len=512) :: path
    integer :: n
    if(.not.state%mtd_residual_ready) return
    path=late_clean_file(trim(temp_dir),params%nutc)
    if(len_trim(path).eq.0) return
    n=0
    if(nbm_period_utc.eq.params%nutc) n=nbm_period_n
    call late_clean_write(path,params%nutc,dd8(1:180000),nbm_period_msgs(1:n),nbm_period_freqs(1:n),nbm_period_dts(1:n))
  end subroutine save_clean_audio

  ! La beta8 tardiva sull'audio ripulito (NBM_FT8_CLEAN = file), dopo la lettura normale: solo righe nuove, col filtro di
  ! paese e locatore di nbm_plaus. NBM_FT8_CLEAN_A7=1: anche il seguito dei QSO di 30 s prima (a7). Senza a8: la frequenza
  ! del DX l'ha gia' provata la lettura normale
  subroutine run_late_clean()
    character(len=512) :: path
    character(len=4) :: ev
    character(len=37), allocatable :: known(:)
    integer(2), allocatable :: iw(:)
    type(late_rows), allocatable :: now,prev
    integer :: st,n
    logical :: lnew,ltry                 ! il decoder le cambia
    call get_environment_variable('NBM_FT8_CLEAN',path,status=st)
    if(st.ne.0 .or. len_trim(path).eq.0) return
    allocate(iw(180000),now,prev)
    if(.not.late_clean_read(path,params%nutc,iw,now,prev)) return
    call get_environment_variable('NBM_FT8_CLEAN_A7',ev,status=st)
    state%my_ft8%extra_a7=st.eq.0 .and. ev.eq.'1' .and. prev%nutc.ge.0
    n=0
    if(nbm_period_utc.eq.params%nutc) n=nbm_period_n
    known=[character(len=37) :: now%msg(1:now%n),nbm_period_msgs(1:n)]
    ! la tabella della a7 come nel decoder principale: prima il periodo di 30 s fa, poi questo (extra_begin controlla i 30 s)
    call state%my_ft8%extra_begin(prev%nutc,prev%msg,prev%freq,prev%dt,prev%n)
    call state%my_ft8%extra_begin(params%nutc,known,[now%freq(1:now%n),nbm_period_freqs(1:n)],              &
         [now%dt(1:now%n),nbm_period_dts(1:n)],size(known))
    state%my_ft8%nknown_extra=size(known)
    call move_alloc(known,state%my_ft8%known_extra)
    ! di solito 0,6 s; oltre i 2 si ferma, se no su un PC al limite il regolatore metterebbe in pausa tutta la fase tardiva
    state%my_ft8%extra_deadline=nbm_period_age()+2.d0
    state%my_ft8%extra_stopped=.false.
    state%my_ft8%extra_mode=.true.
    state%my_ft8%extra_strict=.true.
    state%my_ft8%ndec_early=0
    state%my_ft8%audio_ready=.false.
    lnew=.true.
    ltry=.false.
    write(*,'(a)') '<AudioRipulito>'   ! nbm::late::countBatch: da qui solo righe nuove
    call timer('ft8clnl ',0)
    call state%my_ft8%decode(ft8_decoded,iw,params%nQSOProgress,params%nfqso,params%nftx,lnew,params%nutc,   &
         params%nfa,params%nfb,50,params%ndepth,0.0,ncontest,.false.,logical(params%lft8apon),ltry,          &
         logical(params%lapcqonly),params%napwid,mycall,hiscall,hisgrid,params%ndiskdat)
    call timer('ft8clnl ',1)
    state%my_ft8%extra_deadline=0.d0
    state%my_ft8%extra_stopped=.false.
    state%my_ft8%nknown_extra=0
    state%my_ft8%extra_mode=.false.
    state%my_ft8%extra_strict=.false.
    state%my_ft8%extra_a7=.true.
    state%my_ft8%audio_ready=.false.
  end subroutine run_late_clean

  subroutine run_b8_extra()
! IC8TEM-Claude (15/12, IC8TEM: «WSJT-X b8 in aggiunta», «mi serve autoadattivita'»): il decoder FT8 di
! WSJT-X 3.3.0-beta8 gira dopo il multithread e aggiunge solo le righe nuove. Due giri:
!   1. sul residuo del multithread (i segnali gia' decodificati sono sottratti): costa meno e trova di piu';
!   2. sull'audio originale del periodo, se resta tempo: trova righe in parte diverse dal giro 1.
! IC8TEM-Claude (16/12, voce 439, revisione avversaria): rifatto.
!  - Gira per ultimo nella finale, dopo NB2, la riparazione degli impulsi e la prova SuperFox: non toglie loro
!    tempo (revisione 2.2).
!  - Modo (NBM_B8ADD, oppure <temp_dir>/nbm_b8add.cfg, che prevale):
!      0 spento: e' il modo di serie (misure del 16/12 qui sotto);
!      1 anche in aria: ritarda la fine della finale (fino a 16 s dall'inizio del periodo), quindi la scelta della
!        Multi Answer/W2 e la fase tardiva (revisione 2.5); solo per chi lo vuole provare;
!      2 solo da disco (file aperti, riprove da disco, prove). In aria la decodifica finale finisce dove
!        finiva: il decoder della beta8 sullo stesso audio c'e' gia', fuori dalla finale, nella fase tardiva della
!        GUI (widgets/mainwindow_late.cpp, accesa di serie).
!    Misure del 16/12 (voce 439), da disco, rc9 spento: C 415 -> 452/667 vere, DN 286 -> 343/488, nessuna falsa
!    in piu' sui sintetici; ma su r15 (15 file veri del 15/12) +273 righe con almeno 10 false sicure (AP con il
!    mio call come «IC8TEM 4G1CYL R AL43» a2, «IW1FWJ F1PBZ R+47» a7, «I52ELD/P M37JSF CO83») e CPU +45%.
!    Regola della voce 439: di serie nessuna falsa in piu' della 1.10.0, quindi di serie spento; resta per le prove.
!    NBM_B8ADD_SRC (prove): 0 solo audio originale, 1 solo residuo, 2 residuo e poi originale (di serie).
!  - Riprova dell'operatore in aria: niente b8 (revisione 2.4).
!  - In aria (modo 1) ogni giro parte solo se la sua durata media ci sta prima di 16 s; la stima scende del 20% a
!    ogni periodo in cui il giro salta, cosi' dopo un'interruzione b8 riprova (revisione 2.0); un'interruzione
!    registra la durata misurata; le corse da disco non toccano la stima. Con 1 solo core non parte; se nelle
!    ultime 4 volte e' stato interrotto 3 volte salta 4 periodi.
!  - Tabella a7: prima dei giri extra_begin la ruota (solo se e' del periodo di 30 s prima) e ci mette le righe
!    gia' emesse, cosi' a7 non cerca il seguito delle stazioni gia' decodificate (revisione 2.1, 2.6, 2.7); il
!    blocco a7 si fa solo nel primo giro e rispetta il limite di tempo (revisione 2.3).
!  - Tabella degli hash: b8 ridecodifica anche le stazioni gia' decodificate e, a ogni unpack, riscrive i loro
!    nominativi negli hash a 12 bit (una sola voce per hash): sulle registrazioni del 15/12 «<HA7TM> EG40RKV RR73»
!    usciva «<SQ9OZJ> ...». Si salva la tabella prima di b8, la si rimette dopo e ci si aggiungono solo i
!    nominativi delle righe nuove di b8.
    use prog_args, only: temp_dir
    use packjt77, only: pack77_for_state
    implicit none
    integer, save :: nmode=-1
    integer, save :: nsrc=-1
    real*8, save :: est(2)=0.d0          ! durata media dei due giri in aria (s)
    integer, save :: nstop_hist=0        ! bit delle ultime 4 volte: 1 = interrotto dal limite
    integer, save :: nskip=0
    real*8, parameter :: DEADLINE=16.d0
    integer(2), allocatable :: iwres(:)
    type(pack77_state) :: kn_save
    real*8 :: age,dur
    integer :: lu,ios,mcfg,st,ncores,igiro,i,i3,n3,nbefore,nsecp,ispc
    character(len=37) :: m37
    integer(8) :: c0,c1,crate
    logical :: ex,lnew,ltry,ldisk,lstopped,lran
    character(len=8) :: ev
    character(len=77) :: c77

    if(nmode.lt.0) then
       nmode=0
       call get_environment_variable('NBM_B8ADD',ev,status=st)
       if(st.eq.0) then
          read(ev,*,iostat=ios) mcfg
          if(ios.eq.0) nmode=mcfg
       endif
       nsrc=2
       call get_environment_variable('NBM_B8ADD_SRC',ev,status=st)
       if(st.eq.0) then
          read(ev,*,iostat=ios) mcfg
          if(ios.eq.0) nsrc=mcfg
       endif
    endif
    mcfg=nmode
    inquire(file=trim(temp_dir)//'/nbm_b8add.cfg',exist=ex)
    if(ex) then
       open(newunit=lu,file=trim(temp_dir)//'/nbm_b8add.cfg',status='old',action='read',iostat=ios)
       if(ios.eq.0) then
          read(lu,*,iostat=ios) mcfg
          if(ios.ne.0) mcfg=nmode
          close(lu)
       endif
    endif
    if(mcfg.le.0) return
    ldisk=logical(params%ndiskdat)
    if(.not.ldisk) then
       if(mcfg.ne.1) return                 ! di serie (2): in aria niente, vedi sopra
       if(logical(params%nagain)) return    ! riprova dell'operatore in aria
       ncores=1
!$     ncores=omp_get_num_procs()
       if(ncores.lt.2) return
       if(nskip.gt.0) then
          nskip=nskip-1
          return
       endif
       if(popcnt(iand(nstop_hist,15)).ge.3) then
          nskip=4
          nstop_hist=0
          return
       endif
    endif

    nbefore=0
    if(nbm_period_utc.eq.params%nutc) nbefore=nbm_period_n
    kn_save=knowledge
    ! tabella a7: rotazione e righe gia' emesse nel periodo, prima dei giri
    call state%my_ft8%extra_begin(params%nutc,nbm_period_msgs(1:nbefore),nbm_period_freqs(1:nbefore), &
         nbm_period_dts(1:nbefore),nbefore)
    lstopped=.false.
    lran=.false.
    do igiro=1,2
       if(igiro.eq.1 .and. nsrc.eq.0) cycle
       if(igiro.eq.2 .and. nsrc.eq.1) cycle
       if(igiro.eq.1 .and. .not.state%mtd_residual_ready) cycle
       if(ldisk) then
          state%my_ft8%extra_deadline=0.d0
       else
          age=nbm_period_age()
          if(age.ge.DEADLINE) exit
          if(age+est(igiro).ge.DEADLINE) then
             est(igiro)=0.8d0*est(igiro)       ! revisione 2.0: la prossima volta forse ci sta
             cycle
          endif
          state%my_ft8%extra_deadline=DEADLINE
       endif
       ! righe gia' emesse nel periodo (multithread, NB2 e giro 1): non si ripetono
       if(allocated(state%my_ft8%known_extra)) deallocate(state%my_ft8%known_extra)
       state%my_ft8%nknown_extra=0
       if(nbm_period_utc.eq.params%nutc .and. nbm_period_n.gt.0) then
          allocate(state%my_ft8%known_extra(nbm_period_n))
          state%my_ft8%known_extra=nbm_period_msgs(1:nbm_period_n)
          state%my_ft8%nknown_extra=nbm_period_n
       endif
       state%my_ft8%extra_stopped=.false.
       state%my_ft8%extra_mode=.true.
       state%my_ft8%extra_a7=.not.lran       ! blocco a7 solo nel primo giro che gira
       state%my_ft8%ndec_early=0         ! niente decodifiche anticipate di b8: parte dall'audio intero
       state%my_ft8%audio_ready=.false.
       lnew=.true.
       ltry=.false.                      ! a8 l'ha gia' provato il multithread
       call system_clock(c0,crate)
       call timer('ft8b8add',0)
       if(igiro.eq.1) then
          allocate(iwres(180000))
          iwres=int(nint(max(-32767.0,min(32767.0,dd8(1:180000)))),2)
          call state%my_ft8%decode(ft8_decoded,iwres,params%nQSOProgress,params%nfqso, &
               params%nftx,lnew,params%nutc,params%nfa,params%nfb,50,params%ndepth,     &
               0.0,ncontest,.false.,logical(params%lft8apon),ltry,                      &
               logical(params%lapcqonly),params%napwid,mycall,hiscall,hisgrid,          &
               params%ndiskdat)
          deallocate(iwres)
       else
          call state%my_ft8%decode(ft8_decoded,id2,params%nQSOProgress,params%nfqso,   &
               params%nftx,lnew,params%nutc,params%nfa,params%nfb,50,params%ndepth,     &
               0.0,ncontest,.false.,logical(params%lft8apon),ltry,                      &
               logical(params%lapcqonly),params%napwid,mycall,hiscall,hisgrid,          &
               params%ndiskdat)
       endif
       call timer('ft8b8add',1)
       call system_clock(c1)
       dur=dble(c1-c0)/dble(max(1_8,crate))
       lran=.true.
       if(ldisk) cycle                       ! da disco la stima non cambia
       if(state%my_ft8%extra_stopped) then
          lstopped=.true.
          est(igiro)=max(est(igiro),dur)     ! interrotto: almeno la durata misurata
          exit
       endif
       if(est(igiro).le.0.d0) then
          est(igiro)=dur
       else
          est(igiro)=0.7d0*est(igiro)+0.3d0*dur
       endif
    enddo

    ! tabella degli hash: quella di prima piu' i nominativi delle righe nuove di b8
    knowledge=kn_save
    if(nbm_period_utc.eq.params%nutc) then
       do i=nbefore+1,nbm_period_n
          if(index(nbm_period_msgs(i),'<...>').gt.0) cycle
          i3=-1; n3=-1
          call pack77_for_state(knowledge,nbm_period_msgs(i),i3,n3,c77)
       enddo
    endif
    ! IC8TEM-Claude (16/12): le righe nuove di b8 entrano anche nella storia del multithread (even/odd di
    ! ft8_mod1), che al periodo dopo dello stesso turno le cerca con FT8SD come fa con le sue. Filtri come quelli
    ! del multithread (ft8_decodevar): niente hash, niente '/', non le righe che cominciano col proprio call.
    ! IC8TEM-Claude (17/12, voce 460, verifica 451 R2-4): il multithread controlla anche i3 (i3=0/3 e testo libero
    ! restano fuori da soli: genft8sdvar li rifiuta) ma non ha righe a7. Le a7 di b8 (iaptype 7, ft8_decode) sono le
    ! piu' a rischio di falsi (es. «IW1FWJ F1PBZ R+47»): non entrano nella storia, altrimenti FT8SD le cercherebbe
    ! al periodo dopo.
    nsecp=mod(params%nutc,100)
    if(lran .and. nbm_period_utc.eq.params%nutc .and. mod(nsecp,15).eq.0) then
       do i=nbefore+1,nbm_period_n
          m37=nbm_period_msgs(i)
          if(nbm_period_ap(i).eq.7) cycle         ! voce 460: righe a7 di b8
          if(index(m37,'<').gt.0) cycle
          if(index(m37,'/').gt.0 .and. m37(1:3).ne.'CQ ') cycle
          ispc=index(m37,' ')
          if(ispc.le.1) cycle
          if(m37(1:ispc-1).eq.trim(mycall)) cycle
          if(nmsg.ge.size(even)) exit
          nmsg=nmsg+1
          if(nsecp.eq.0 .or. nsecp.eq.30) then
             even(nmsg)%msg=m37; even(nmsg)%freq=nbm_period_freqs(i)
             even(nmsg)%dt=nbm_period_dts(i); even(nmsg)%lstate=.true.
          else
             odd(nmsg)%msg=m37; odd(nmsg)%freq=nbm_period_freqs(i)
             odd(nmsg)%dt=nbm_period_dts(i); odd(nmsg)%lstate=.true.
          endif
       enddo
    endif
    ! IC8TEM-Claude (16/12, voce 439): scritto dopo la regione parallela, da un thread solo: nessuna corsa con
    ! i thread del multithread (le tabelle dei modelli FT8SD sono comunque una per thread).
    if(lran .and. .not.ldisk) then
       nstop_hist=iand(ishft(nstop_hist,1),15)
       if(lstopped) nstop_hist=ior(nstop_hist,1)
    endif
    state%my_ft8%extra_deadline=0.d0
    state%my_ft8%nknown_extra=0
    state%my_ft8%extra_stopped=.false.
    state%my_ft8%extra_mode=.false.
    state%my_ft8%extra_a7=.true.
  end subroutine run_b8_extra

  subroutine run_ft8_mtd_a8_decode()
    implicit none

    real f1,xdt,fbest,xsnr,plog,qual
    integer nsnr,iaptype
    character(len=6) dxgrid
    character(len=37) msg37
    type(ft8_signal_evidence) :: evidence

    if(.not.params%lft8apon) return
    if(ncontest.eq.6 .or. ncontest.eq.7) return
    if(len(trim(hiscall)).lt.3 .or. len(trim(hisgrid4)).lt.4) return
    if(.not.ltry_a8) return

    f1=nfqso
    dxgrid=hisgrid4
    call timer('ft8_a8d ',0)
    call ft8_a8d(dd8,mycall,hiscall,dxgrid,f1,xdt,fbest,xsnr,plog,msg37, &
         active_progress_generation,knowledge,evidence,a8_requested_threads)
    call timer('ft8_a8d ',1)

    if(msg37(1:1).ne.' ') then
       if(associated(state%my_ft8var%callback)) then
          nsnr=nint(xsnr)
          iaptype=8
          qual=1.0
          if(plog.lt.-147.0) qual=0.16
          nbm_last_sens=.false.   ! voce 391: la riga a8 non viene dal motore sensibile
          call state%my_ft8var%callback(nsnr,xdt,fbest,msg37,iaptype,qual,evidence)
       endif
    endif
  end subroutine run_ft8_mtd_a8_decode

  end subroutine run_ft8_kernel
end module ft8_engine_kernel
