module ft8_mtd_residual

  use iso_fortran_env, only : int64
  use iso_c_binding, only: c_loc,c_associated
  use ft8_coarse_cache, only: coarse_cache_reset

  implicit none

  integer, parameter, public :: mtd_residual_samples=180000
  integer, parameter, public :: mtd_spectrum_bins=96001
  integer, parameter, public :: mtd_max_subtractions_per_worker=460
  integer, parameter, public :: mtd_subtraction_passes=5
  integer, parameter, public :: mtd_commit_current=1
  integer, parameter, public :: mtd_commit_independent=2
  integer, parameter, public :: mtd_commit_conflict=3
  integer, parameter, public :: mtd_commit_duplicate=4
  integer, parameter, public :: mtd_commit_fallback=5
  integer, parameter :: mtd_frame_samples=151680
  real, parameter :: mtd_interaction_bandwidth=50.0

  type, public :: ft8_subtraction_descriptor
     integer :: tones(79)=0
     real :: frequency=0.0
     real :: dt=0.0
     integer :: frequency_bin=0
     integer :: start_sample=0
     integer :: clipped_start=0
     integer :: clipped_end=-1
     integer(int64) :: epoch=0_int64
     integer :: pass=0
     integer(int64) :: commit_generation=0_int64
  end type ft8_subtraction_descriptor

  real, allocatable, target, save, public :: mtd_worker_residual(:,:)
  complex, allocatable, save, public :: mtd_worker_spectrum(:,:)

  real, allocatable, save :: canonical_residual(:)
  real, allocatable, save :: post_pass3_residual(:)
  real, allocatable, save :: subtraction_delta(:,:)
  type(ft8_subtraction_descriptor), allocatable, save :: history(:)
  integer(int64), allocatable, save :: worker_generation(:)
  integer(int64), allocatable, save :: worker_epoch(:)
  integer(int64), allocatable, save :: worker_spectrum_generation(:)
  integer(int64), allocatable, save :: worker_spectrum_epoch(:)
! IC8TEM-Claude (16/12, voce 439, revisione 3.1): residuo del worker cambiato fuori dai commit (sottrazione di una
! portante di ft8var_rc9): al passo dopo si riparte dal residuo canonico e niente cache del sync grossolano
  logical, allocatable, save :: worker_dirty(:)
! IC8TEM-Claude (23/12, voce 690): con piu' thread ogni sottrazione resta al thread che l'ha trovata fino alla fine
! della passata; li', con tutti fermi, mtd_merge_pass le applica al residuo comune sempre nello stesso ordine. Prima
! ognuno vedeva quelle degli altri appena arrivavano: un segnale al limite cambiava di 1 dB o mancava secondo i tempi.
! Si somma la correzione gia' calcolata dal thread. Solo se vicino al bordo basso della fetta il thread ha tolto un
! segnale che ne tocca uno tolto dal vicino (o lo stesso), quelle del bordo si ricalcolano sul residuo comune.
  real, parameter :: mtd_border_width=60.0   ! banda di interazione (50 Hz) piu' lo spostamento fine del candidato
  logical, save :: deferred_commits=.false.
  real, allocatable, save :: worker_change(:,:),border_change(:,:)
  type(ft8_subtraction_descriptor), allocatable, save :: pending(:,:)
  logical, allocatable, save :: pending_border(:,:)
  integer, allocatable, save :: pending_count(:),worker_spectrum_count(:)
  real, allocatable, save :: worker_low(:)
  integer, save :: active_workers=0
  integer, save :: coarse_team_size=0
  logical, save :: coarse_frame_active=.false.
  integer(int64), save :: canonical_generation=0_int64
  integer(int64), save :: current_epoch=0_int64
  integer, save :: history_count=0

  interface
     subroutine subtractft8var(residual,itone,f0,dt,delta)
       real, intent(inout) :: residual(180000)
       integer, intent(in) :: itone(79)
       real, intent(in) :: f0,dt
       real, intent(out), optional :: delta(151680)
     end subroutine subtractft8var
     subroutine wsjt_tsan_acquire_ft8_mtd() bind(C)
     end subroutine wsjt_tsan_acquire_ft8_mtd
     subroutine wsjt_tsan_release_ft8_mtd() bind(C)
     end subroutine wsjt_tsan_release_ft8_mtd
  end interface

contains

  subroutine mtd_prepare(input_residual,nworkers,cooperative)
    real, intent(in) :: input_residual(:)
    integer, intent(in) :: nworkers
    logical, intent(in), optional :: cooperative

    if(size(input_residual).ne.mtd_residual_samples) error stop &
         'MTD residual has an unexpected sample count'
    if(nworkers.lt.1) error stop 'MTD requires at least one worker'

    ! Reset only while no worker can access the frame cache.
    call coarse_cache_reset()
    coarse_frame_active=.true.
    coarse_team_size=0
    if(present(cooperative)) then
       if(cooperative) coarse_team_size=nworkers
    endif
    call ensure_capacity(nworkers)
    deferred_commits=coarse_team_size.gt.1
    if(deferred_commits) then
       pending_count(1:nworkers)=0
       worker_spectrum_count(1:nworkers)=0
       worker_change(:,1:nworkers)=0.0
       border_change(:,1:nworkers)=0.0
       ! Senza le fette (mtd_set_range) tutto vale come bordo.
       worker_low(1:nworkers)=huge(1.0)
    endif
!$omp critical(ft8_mtd_canonical)
    call wsjt_tsan_acquire_ft8_mtd()
    active_workers=nworkers
    current_epoch=current_epoch+1_int64
    canonical_generation=0_int64
    history_count=0
    canonical_residual=input_residual
    post_pass3_residual=input_residual
    worker_generation(1:active_workers)=-1_int64
    worker_epoch(1:active_workers)=current_epoch
    worker_spectrum_generation(1:active_workers)=-1_int64
    worker_spectrum_epoch(1:active_workers)=current_epoch
    worker_dirty(1:active_workers)=.false.
    call wsjt_tsan_release_ft8_mtd()
!$omp end critical(ft8_mtd_canonical)
  end subroutine mtd_prepare

  subroutine ensure_capacity(nworkers)
    integer, intent(in) :: nworkers
    integer :: current_workers,history_capacity

    current_workers=0
    if(allocated(mtd_worker_residual)) current_workers=size(mtd_worker_residual,2)
    if(current_workers.ge.nworkers) return

    if(allocated(worker_change)) deallocate(worker_change)
    if(allocated(border_change)) deallocate(border_change)
    if(allocated(pending)) deallocate(pending)
    if(allocated(pending_border)) deallocate(pending_border)
    if(allocated(pending_count)) deallocate(pending_count)
    if(allocated(worker_spectrum_count)) deallocate(worker_spectrum_count)
    if(allocated(worker_low)) deallocate(worker_low)
    if(nworkers.gt.1) allocate(worker_change(mtd_residual_samples,nworkers), &
         border_change(mtd_residual_samples,nworkers), &
         pending(mtd_max_subtractions_per_worker,nworkers), &
         pending_border(mtd_max_subtractions_per_worker,nworkers))
    allocate(pending_count(nworkers),worker_spectrum_count(nworkers), &
         worker_low(nworkers))
    pending_count=0
    worker_spectrum_count=0

    if(allocated(mtd_worker_residual)) deallocate(mtd_worker_residual)
    if(allocated(mtd_worker_spectrum)) deallocate(mtd_worker_spectrum)
    if(allocated(subtraction_delta)) deallocate(subtraction_delta)
    if(allocated(history)) deallocate(history)
    if(allocated(worker_generation)) deallocate(worker_generation)
    if(allocated(worker_epoch)) deallocate(worker_epoch)
    if(allocated(worker_spectrum_generation)) deallocate(worker_spectrum_generation)
    if(allocated(worker_spectrum_epoch)) deallocate(worker_spectrum_epoch)
    if(allocated(worker_dirty)) deallocate(worker_dirty)
    if(.not.allocated(canonical_residual)) allocate(canonical_residual(mtd_residual_samples))
    if(.not.allocated(post_pass3_residual)) allocate(post_pass3_residual(mtd_residual_samples))

    history_capacity=mtd_subtraction_passes*mtd_max_subtractions_per_worker*nworkers
    allocate(mtd_worker_residual(mtd_residual_samples,nworkers))
    allocate(mtd_worker_spectrum(0:mtd_spectrum_bins-1,nworkers))
    allocate(subtraction_delta(mtd_frame_samples,nworkers))
    allocate(history(history_capacity))
    allocate(worker_generation(nworkers))
    allocate(worker_epoch(nworkers))
    allocate(worker_spectrum_generation(nworkers))
    allocate(worker_spectrum_epoch(nworkers))
    allocate(worker_dirty(nworkers))
    worker_dirty=.false.
  end subroutine ensure_capacity

  subroutine mtd_set_range(worker,nfa)
! Voce 690: inizio della fetta di frequenza del thread. Il primo non ha vicini sotto.
    integer, intent(in) :: worker,nfa

    call assert_worker(worker)
    worker_low(worker)=real(nfa)
    if(worker.eq.1) worker_low(worker)=-huge(1.0)
  end subroutine mtd_set_range

  subroutine mtd_merge_pass()
! Voce 690: fine passata. Lo chiama un solo thread mentre gli altri aspettano alla barriera.
    integer :: worker,i
    logical :: refit

    if(.not.deferred_commits) return
!$omp critical(ft8_mtd_canonical)
    call wsjt_tsan_acquire_ft8_mtd()
    do worker=1,active_workers
       if(pending_count(worker).eq.0) cycle
       refit=touches_previous_workers(worker)
       call add_change(worker_change(:,worker))
       if(.not.refit) call add_change(border_change(:,worker))
       border_change(:,worker)=0.0
       do i=1,pending_count(worker)
          if(.not.(refit .and. pending_border(i,worker))) call record_commit(pending(i,worker))
       enddo
       if(.not.refit) cycle
       do i=1,pending_count(worker)
          if(.not.pending_border(i,worker)) cycle
          if(history_contains_duplicate(pending(i,worker))) cycle
          call subtractft8var(canonical_residual,pending(i,worker)%tones, &
               pending(i,worker)%frequency,pending(i,worker)%dt)
          call record_commit(pending(i,worker))
       enddo
    enddo
    ! Anche se tutto era un doppione il thread ha cambiato la sua copia: deve ripartire dal residuo comune.
    if(any(pending_count(1:active_workers).gt.0)) canonical_generation=canonical_generation+1_int64
    pending_count(1:active_workers)=0
    worker_spectrum_count(1:active_workers)=0
    call wsjt_tsan_release_ft8_mtd()
!$omp end critical(ft8_mtd_canonical)
  end subroutine mtd_merge_pass

  subroutine add_change(change)
    real, intent(inout) :: change(mtd_residual_samples)

    canonical_residual=canonical_residual+change
    change=0.0
  end subroutine add_change

  logical function touches_previous_workers(worker) result(touches)
    integer, intent(in) :: worker
    integer :: i,k,other

    touches=.false.
    do i=1,pending_count(worker)
       if(.not.pending_border(i,worker)) cycle
       do other=1,worker-1
          do k=1,pending_count(other)
             touches=mtd_descriptors_conflict(pending(i,worker),pending(k,other))
             if(touches) return
          enddo
       enddo
    enddo
  end function touches_previous_workers

  subroutine defer_subtraction(worker,descriptor,residual,outcome)
! Voce 690: toglie il segnale dalla copia del thread e lo mette da parte per mtd_merge_pass.
    integer, intent(in) :: worker
    type(ft8_subtraction_descriptor), intent(in) :: descriptor
    real, intent(inout) :: residual(mtd_residual_samples)
    integer, intent(out) :: outcome
    integer :: i,n
    logical :: border

    ! Lo storico cambia solo in mtd_merge_pass, a thread fermi: qui si puo' leggere senza chiudere la sezione.
    outcome=mtd_commit_duplicate
    if(history_contains_duplicate(descriptor)) return
    do i=1,pending_count(worker)
       if(mtd_same_signal(pending(i,worker),descriptor)) return
    enddo
    n=pending_count(worker)+1
    if(n.gt.mtd_max_subtractions_per_worker) error stop 'MTD pending subtraction capacity exceeded'
    border=descriptor%frequency.lt.worker_low(worker)+mtd_border_width
    call fit_subtraction(worker,residual,descriptor)
    if(border) then
       call note_change(border_change(:,worker),subtraction_delta(:,worker),descriptor)
    else
       call note_change(worker_change(:,worker),subtraction_delta(:,worker),descriptor)
    endif
    pending(n,worker)=descriptor
    pending_border(n,worker)=border
    pending_count(worker)=n
    outcome=mtd_commit_current
  end subroutine defer_subtraction

  subroutine note_change(change,delta,descriptor)
    real, intent(inout) :: change(mtd_residual_samples)
    real, intent(in) :: delta(mtd_frame_samples)
    type(ft8_subtraction_descriptor), intent(in) :: descriptor
    integer :: j

    do j=descriptor%clipped_start,descriptor%clipped_end
       change(j)=change(j)+delta(j-descriptor%start_sample+1)
    enddo
  end subroutine note_change

  subroutine mtd_publish_worker(worker,spectrum_required)
    integer, intent(in) :: worker
    logical, intent(out), optional :: spectrum_required
    logical :: keep_residual,keep_spectrum

    call assert_worker(worker)
!$omp critical(ft8_mtd_canonical)
    call wsjt_tsan_acquire_ft8_mtd()
    keep_residual=present(spectrum_required).and.worker_generation(worker).ge.0_int64.and. &
         worker_epoch(worker).eq.current_epoch.and.worker_generation(worker).eq.canonical_generation.and. &
         .not.worker_dirty(worker)
    keep_spectrum=keep_residual.and.worker_spectrum_generation(worker).ge.0_int64.and. &
         worker_spectrum_epoch(worker).eq.current_epoch.and. &
         worker_spectrum_generation(worker).eq.canonical_generation
    if(.not.keep_residual) then
       mtd_worker_residual(:,worker)=canonical_residual
       worker_dirty(worker)=.false.
    endif
    worker_generation(worker)=canonical_generation
    worker_epoch(worker)=current_epoch
    if(.not.keep_spectrum) then
       worker_spectrum_generation(worker)=-1_int64
       worker_spectrum_epoch(worker)=current_epoch
    endif
    if(present(spectrum_required)) spectrum_required=.not.keep_spectrum
    call wsjt_tsan_release_ft8_mtd()
!$omp end critical(ft8_mtd_canonical)
  end subroutine mtd_publish_worker

  subroutine mtd_refresh_candidate(worker,frequency,newdat1,rebuild_spectrum)
    integer, intent(in) :: worker
    real, intent(in) :: frequency
    logical, intent(inout) :: newdat1
    logical, intent(out) :: rebuild_spectrum
    integer :: i
    logical :: refresh_residual

    call assert_worker(worker)
    if(deferred_commits) then
       ! Voce 690: a passata in corso contano solo le sottrazioni fatte da questo thread.
       if(worker_spectrum_epoch(worker).ne.worker_epoch(worker)) newdat1=.true.
       if(.not.newdat1) newdat1=any(abs(pending(worker_spectrum_count(worker)+1: &
            pending_count(worker),worker)%frequency-frequency).lt.mtd_interaction_bandwidth)
       rebuild_spectrum=newdat1
       return
    endif
!$omp critical(ft8_mtd_canonical)
    call wsjt_tsan_acquire_ft8_mtd()
    refresh_residual=worker_epoch(worker).ne.current_epoch
    if(.not.refresh_residual) then
       do i=1,history_count
          if(history(i)%epoch.ne.current_epoch .or. &
               history(i)%commit_generation.le.worker_generation(worker)) cycle
          if(abs(history(i)%frequency-frequency).lt.mtd_interaction_bandwidth) then
             refresh_residual=.true.
             exit
          endif
       enddo
    endif
    if(refresh_residual) then
       mtd_worker_residual(:,worker)=canonical_residual
       worker_dirty(worker)=.false.
       worker_generation(worker)=canonical_generation
       worker_epoch(worker)=current_epoch
       newdat1=.true.
    endif
    if(worker_spectrum_epoch(worker).ne.worker_epoch(worker)) newdat1=.true.
    if(.not.newdat1) then
       do i=1,history_count
          if(history(i)%epoch.ne.worker_epoch(worker) .or. &
               history(i)%commit_generation.le.worker_spectrum_generation(worker) .or. &
               history(i)%commit_generation.gt.worker_generation(worker)) cycle
          if(abs(history(i)%frequency-frequency).lt.mtd_interaction_bandwidth) then
             newdat1=.true.
             exit
          endif
       enddo
    endif
    rebuild_spectrum=newdat1
    call wsjt_tsan_release_ft8_mtd()
!$omp end critical(ft8_mtd_canonical)
  end subroutine mtd_refresh_candidate

  subroutine mtd_invalidate_spectrum(worker)
! IC8TEM-Claude (15/12, porting rc9): il residuo del worker e' cambiato fuori dal sistema dei commit
! (sottrazione di una portante di ft8var_rc9): al prossimo candidato lo spettro va ricalcolato.
    integer, intent(in) :: worker

    call assert_worker(worker)
    worker_spectrum_generation(worker)=-1_int64
    worker_spectrum_epoch(worker)=-1_int64     ! mtd_refresh_candidate confronta l'epoca: forza newdat1
    worker_dirty(worker)=.true.                ! revisione 3.1: al passo dopo si riparte dal residuo canonico
  end subroutine mtd_invalidate_spectrum

  subroutine mtd_mark_spectrum_current(worker)
    integer, intent(in) :: worker

    call assert_worker(worker)
    worker_spectrum_generation(worker)=worker_generation(worker)
    worker_spectrum_epoch(worker)=worker_epoch(worker)
    worker_spectrum_count(worker)=pending_count(worker)
  end subroutine mtd_mark_spectrum_current

  subroutine mtd_commit_subtraction(worker,ipass,itone,f0,dt,residual,final_outcome)
    integer, intent(in) :: worker,ipass,itone(79)
    real, intent(in) :: f0,dt
    real, intent(inout) :: residual(mtd_residual_samples)
    integer, intent(out), optional :: final_outcome
    type(ft8_subtraction_descriptor) :: descriptor
    integer(int64) :: base_generation,base_epoch
    integer :: outcome

    call assert_worker(worker)
    call mtd_make_descriptor(descriptor,ipass,itone,f0,dt)
    base_generation=worker_generation(worker)
    base_epoch=worker_epoch(worker)
    descriptor%epoch=base_epoch
    if(deferred_commits) then
       call defer_subtraction(worker,descriptor,residual,outcome)
       if(present(final_outcome)) final_outcome=outcome
       return
    endif
    call fit_subtraction(worker,residual,descriptor)
    call mtd_try_commit_delta(worker,residual,descriptor,base_epoch, &
         base_generation,subtraction_delta(:,worker),outcome)
    if(outcome.ne.mtd_commit_conflict) then
       if(present(final_outcome)) final_outcome=outcome
       return
    endif

    base_generation=worker_generation(worker)
    base_epoch=worker_epoch(worker)
    descriptor%epoch=base_epoch
    call fit_subtraction(worker,residual,descriptor)
    call mtd_try_commit_delta(worker,residual,descriptor,base_epoch, &
         base_generation,subtraction_delta(:,worker),outcome)
    if(outcome.ne.mtd_commit_conflict) then
       if(present(final_outcome)) final_outcome=outcome
       return
    endif

!$omp critical(ft8_mtd_canonical)
    call wsjt_tsan_acquire_ft8_mtd()
    descriptor%epoch=current_epoch
    if(history_contains_duplicate(descriptor)) then
       outcome=mtd_commit_duplicate
    else
       ! No caller holds an FFT lock while entering this transaction region.
       call subtractft8var(canonical_residual,descriptor%tones, &
            descriptor%frequency,descriptor%dt)
       call record_commit(descriptor)
       outcome=mtd_commit_fallback
    endif
    residual=canonical_residual
    worker_generation(worker)=canonical_generation
    worker_epoch(worker)=current_epoch
    call wsjt_tsan_release_ft8_mtd()
!$omp end critical(ft8_mtd_canonical)
    if(present(final_outcome)) final_outcome=outcome
  end subroutine mtd_commit_subtraction

  subroutine mtd_capture_generation(worker,epoch,generation)
    integer, intent(in) :: worker
    integer(int64), intent(out) :: epoch,generation

    call assert_worker(worker)
    epoch=worker_epoch(worker)
    generation=worker_generation(worker)
  end subroutine mtd_capture_generation

  subroutine mtd_coarse_snapshot(worker,residual,epoch,generation,valid)
    integer, intent(in) :: worker
    real, target, intent(in) :: residual(:)
    integer(int64), intent(out) :: epoch,generation
    logical, intent(out) :: valid

    valid=.false.
    epoch=-1_int64
    generation=-1_int64
    if(.not.coarse_frame_active) return
    if(worker.lt.1.or.worker.gt.active_workers) return
    if(.not.allocated(mtd_worker_residual)) return
    if(size(residual).ne.mtd_residual_samples) return
    if(.not.c_associated(c_loc(residual(1)),c_loc(mtd_worker_residual(1,worker)))) return
    if(worker_generation(worker).lt.0_int64) return
    if(worker_dirty(worker)) return
    ! Cache keys describe this worker's snapshot, not the latest canonical residual.
    call mtd_capture_generation(worker,epoch,generation)
    valid=.true.
  end subroutine mtd_coarse_snapshot

  integer function mtd_coarse_team_size() result(nworkers)
    nworkers=coarse_team_size
  end function mtd_coarse_team_size

  subroutine mtd_try_commit_delta(worker,residual,descriptor,base_epoch, &
       base_generation,delta,outcome)
    integer, intent(in) :: worker
    real, intent(inout) :: residual(mtd_residual_samples)
    type(ft8_subtraction_descriptor), intent(in) :: descriptor
    integer(int64), intent(in) :: base_epoch,base_generation
    real, intent(in) :: delta(mtd_frame_samples)
    integer, intent(out) :: outcome
    logical :: stale

    call assert_worker(worker)
!$omp critical(ft8_mtd_canonical)
    call wsjt_tsan_acquire_ft8_mtd()
    if(history_contains_duplicate(descriptor)) then
       outcome=mtd_commit_duplicate
    else if(history_has_conflict(base_epoch,base_generation,descriptor)) then
       outcome=mtd_commit_conflict
    else
       stale=base_epoch.ne.current_epoch .or. base_generation.ne.canonical_generation
       call apply_fitted_subtraction(delta,descriptor)
       if(stale) then
          outcome=mtd_commit_independent
       else
          outcome=mtd_commit_current
       endif
    endif
    if(outcome.eq.mtd_commit_conflict .or. outcome.eq.mtd_commit_duplicate .or. &
         outcome.eq.mtd_commit_independent) then
       residual=canonical_residual
       worker_dirty(worker)=.false.
    endif
    worker_generation(worker)=canonical_generation
    worker_epoch(worker)=current_epoch
    call wsjt_tsan_release_ft8_mtd()
!$omp end critical(ft8_mtd_canonical)
  end subroutine mtd_try_commit_delta

  subroutine fit_subtraction(worker,residual,descriptor)
    integer, intent(in) :: worker
    real, intent(inout) :: residual(mtd_residual_samples)
    type(ft8_subtraction_descriptor), intent(in) :: descriptor

    call subtractft8var(residual,descriptor%tones, &
         descriptor%frequency,descriptor%dt,subtraction_delta(:,worker))
  end subroutine fit_subtraction

  subroutine apply_fitted_subtraction(delta,descriptor)
    real, intent(in) :: delta(mtd_frame_samples)
    type(ft8_subtraction_descriptor), intent(in) :: descriptor

    integer :: i,j

    do i=1,mtd_frame_samples
       j=descriptor%start_sample+i-1
       if(j.ge.1 .and. j.le.mtd_residual_samples) &
            canonical_residual(j)=canonical_residual(j)+delta(i)
    enddo
    call record_commit(descriptor)
  end subroutine apply_fitted_subtraction

  subroutine record_commit(descriptor)
    type(ft8_subtraction_descriptor), intent(in) :: descriptor

    history_count=history_count+1
    if(history_count.gt.size(history)) error stop 'MTD transaction history capacity exceeded'
    canonical_generation=canonical_generation+1_int64
    history(history_count)=descriptor
    history(history_count)%commit_generation=canonical_generation
  end subroutine record_commit

  logical function history_contains_duplicate(descriptor)
    type(ft8_subtraction_descriptor), intent(in) :: descriptor
    integer :: i

    history_contains_duplicate=.false.
    do i=1,history_count
       if(history(i)%epoch.ne.descriptor%epoch .or. &
            history(i)%pass.ne.descriptor%pass) cycle
       if(mtd_same_signal(history(i),descriptor)) then
          history_contains_duplicate=.true.
          return
       endif
    enddo
  end function history_contains_duplicate

  logical function history_has_conflict(base_epoch,base_generation,descriptor)
    integer(int64), intent(in) :: base_epoch,base_generation
    type(ft8_subtraction_descriptor), intent(in) :: descriptor
    integer :: i

    history_has_conflict=base_epoch.ne.current_epoch .or. &
         descriptor%epoch.ne.current_epoch
    if(history_has_conflict) return
    do i=1,history_count
       if(history(i)%epoch.ne.descriptor%epoch .or. &
            history(i)%commit_generation.le.base_generation) cycle
       if(mtd_descriptors_conflict(history(i),descriptor)) then
          history_has_conflict=.true.
          return
       endif
    enddo
  end function history_has_conflict

  subroutine mtd_make_descriptor(descriptor,ipass,itone,f0,dt)
    type(ft8_subtraction_descriptor), intent(out) :: descriptor
    integer, intent(in) :: ipass,itone(79)
    real, intent(in) :: f0,dt

    descriptor%tones=itone
    descriptor%frequency=f0
    descriptor%dt=dt
    descriptor%frequency_bin=nint(f0/0.0625)
    descriptor%start_sample=mtd_start_sample(dt)
    call mtd_clipped_interval(dt,descriptor%clipped_start,descriptor%clipped_end)
    descriptor%epoch=current_epoch
    descriptor%pass=ipass
    descriptor%commit_generation=0_int64
  end subroutine mtd_make_descriptor

  integer function mtd_start_sample(dt)
    real, intent(in) :: dt

    mtd_start_sample=int(dt*12000.0+1.0)
  end function mtd_start_sample

  subroutine mtd_clipped_interval(dt,first_sample,last_sample)
    real, intent(in) :: dt
    integer, intent(out) :: first_sample,last_sample
    integer :: start_sample

    start_sample=mtd_start_sample(dt)
    first_sample=max(1,start_sample)
    last_sample=min(mtd_residual_samples,start_sample+mtd_frame_samples-1)
  end subroutine mtd_clipped_interval

  logical function mtd_same_signal(left,right)
    type(ft8_subtraction_descriptor), intent(in) :: left,right

    mtd_same_signal=left%frequency_bin.eq.right%frequency_bin .and. &
         left%start_sample.eq.right%start_sample .and. all(left%tones.eq.right%tones)
  end function mtd_same_signal

  logical function mtd_descriptors_conflict(left,right)
    type(ft8_subtraction_descriptor), intent(in) :: left,right
    logical :: overlap

    overlap=left%clipped_start.le.left%clipped_end .and. &
         right%clipped_start.le.right%clipped_end .and. &
         left%clipped_start.le.right%clipped_end .and. &
         right%clipped_start.le.left%clipped_end
    mtd_descriptors_conflict=overlap .and. &
         abs(left%frequency-right%frequency).lt.mtd_interaction_bandwidth
  end function mtd_descriptors_conflict

  subroutine mtd_transform_phase(ipass)
    integer, intent(in) :: ipass

!$omp critical(ft8_mtd_canonical)
    call wsjt_tsan_acquire_ft8_mtd()
    if(ipass.eq.4) then
       post_pass3_residual=canonical_residual
       call mtd_forward_half_sample(canonical_residual)
    else if(ipass.eq.7) then
       canonical_residual=post_pass3_residual
       call mtd_backward_half_sample(canonical_residual)
    else
       error stop 'Invalid MTD transform pass'
    endif
    current_epoch=current_epoch+1_int64
    canonical_generation=canonical_generation+1_int64
    call wsjt_tsan_release_ft8_mtd()
!$omp end critical(ft8_mtd_canonical)
  end subroutine mtd_transform_phase

  subroutine mtd_finish(output_residual)
    real, intent(out) :: output_residual(:)

    if(size(output_residual).ne.mtd_residual_samples) error stop &
         'MTD output residual has an unexpected sample count'
    call mtd_merge_pass()
    deferred_commits=.false.
!$omp critical(ft8_mtd_canonical)
    call wsjt_tsan_acquire_ft8_mtd()
    output_residual=canonical_residual
    call wsjt_tsan_release_ft8_mtd()
!$omp end critical(ft8_mtd_canonical)
    coarse_frame_active=.false.
    coarse_team_size=0
    call coarse_cache_reset()
  end subroutine mtd_finish

  subroutine mtd_forward_half_sample(residual)
    real, intent(inout) :: residual(:)
    integer :: i

    if(size(residual).ne.mtd_residual_samples) error stop &
         'MTD forward transform has an unexpected sample count'
    do i=1,mtd_residual_samples-1
       residual(i)=(residual(i)+residual(i+1))/2.0
    enddo
  end subroutine mtd_forward_half_sample

  subroutine mtd_backward_half_sample(residual)
    real, intent(inout) :: residual(:)
    integer :: i

    if(size(residual).ne.mtd_residual_samples) error stop &
         'MTD backward transform has an unexpected sample count'
    do i=mtd_residual_samples,2,-1
       residual(i)=(residual(i-1)+residual(i))/2.0
    enddo
  end subroutine mtd_backward_half_sample

  subroutine assert_worker(worker)
    integer, intent(in) :: worker

    if(worker.lt.1 .or. worker.gt.active_workers) error stop 'Invalid MTD worker index'
  end subroutine assert_worker

end module ft8_mtd_residual
