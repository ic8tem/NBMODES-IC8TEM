! IC8TEM-Claude (23/12, voce 690): con piu' thread il residuo comune non deve dipendere da chi arriva prima.
! Le stesse sottrazioni (due segnali che si toccano a cavallo fra due fette, un doppione e uno lontano) arrivano in due
! ordini diversi. Col vecchio sistema (senza cooperative) i due residui sono diversi: e' il difetto. Con le sottrazioni
! messe da parte fino a fine passata devono essere uguali bit per bit, e a meta' passata un thread non deve vedere
! quello che hanno tolto gli altri.
program test_ft8_mtd_order
  use ft8_mtd_residual
  use ft8_mod1, only : endcorr
  implicit none
  real, allocatable :: source(:),forward(:),backward(:),untouched(:)
  integer :: i,tones_a(79),tones_b(79)

  allocate(source(mtd_residual_samples),forward(mtd_residual_samples),backward(mtd_residual_samples), &
       untouched(mtd_residual_samples))
  endcorr=1.0
  do i=1,79
     tones_a(i)=mod(i*3,8)
     tones_b(i)=mod(i*5+2,8)
  enddo
  do i=1,mtd_residual_samples
     source(i)=100.0*sin(6.2831853*real(mod(i*1000,12000))/12000.0+0.3) &
          +60.0*sin(6.2831853*real(mod(i*1020,12000))/12000.0+1.1)+real(mod(i*7919,41)-20)
  enddo

  call run_order(.false.,.false.,forward)
  call run_order(.false.,.true.,backward)
  if(all(forward.eq.backward)) error stop 'il caso di prova non mostra il difetto del vecchio sistema'
  print '(a,es10.3)','vecchio sistema, differenza massima fra i due ordini: ',maxval(abs(forward-backward))

  call run_order(.true.,.false.,forward)
  call run_order(.true.,.true.,backward)
  if(any(forward.ne.backward)) error stop 'il residuo dipende dall''ordine di arrivo dei thread'
  if(maxval(abs(forward-source)).lt.1.0) error stop 'le sottrazioni non sono arrivate al residuo comune'

  call test_isolation()
  call test_without_ranges()
  call test_single_worker()
  print '(a)','test_ft8_mtd_order: ok'

contains

  subroutine prepare(cooperative)
    logical, intent(in) :: cooperative
    integer :: worker

    call mtd_prepare(source,3,cooperative=cooperative)
    call mtd_set_range(1,200)
    call mtd_set_range(2,1011)
    call mtd_set_range(3,1901)
    do worker=1,3
       call mtd_publish_worker(worker)
    enddo
  end subroutine prepare

  subroutine run_order(cooperative,reversed,actual)
    logical, intent(in) :: cooperative,reversed
    real, intent(out) :: actual(:)
    integer :: k,worker

    call prepare(cooperative)
    do k=1,3
       worker=merge(4-k,k,reversed)
       select case(worker)
       case(1)
          call mtd_commit_subtraction(1,1,tones_a,1000.0,0.5,mtd_worker_residual(:,1))
          call mtd_commit_subtraction(1,1,tones_b,600.0,0.4,mtd_worker_residual(:,1))
       case(2)
          call mtd_commit_subtraction(2,1,tones_b,1020.0,0.6,mtd_worker_residual(:,2))
          call mtd_commit_subtraction(2,1,tones_a,1000.0,0.5,mtd_worker_residual(:,2))
       case(3)
          call mtd_commit_subtraction(3,1,tones_a,2500.0,0.1,mtd_worker_residual(:,3))
       end select
    enddo
    call mtd_finish(actual)
  end subroutine run_order

  subroutine test_isolation()
    logical :: newdat1,rebuild
    integer :: outcome

    call prepare(.true.)
    call mtd_mark_spectrum_current(1)
    call mtd_mark_spectrum_current(2)
    untouched=mtd_worker_residual(:,2)
    call mtd_commit_subtraction(1,1,tones_a,1000.0,0.5,mtd_worker_residual(:,1))
    newdat1=.false.
    call mtd_refresh_candidate(2,1015.0,newdat1,rebuild)
    if(rebuild .or. any(mtd_worker_residual(:,2).ne.untouched)) error stop &
         'a meta'' passata un thread vede le sottrazioni di un altro'
    call mtd_refresh_candidate(1,1015.0,newdat1,rebuild)
    if(.not.rebuild) error stop 'il thread non ricalcola lo spettro dopo una sua sottrazione vicina'
    call mtd_mark_spectrum_current(1)
    newdat1=.false.
    call mtd_refresh_candidate(1,1015.0,newdat1,rebuild)
    if(rebuild) error stop 'spettro gia'' ricalcolato e rifatto senza motivo'
    call mtd_merge_pass()
    call mtd_publish_worker(1,newdat1)
    if(.not.newdat1) error stop 'dopo l''unione serve lo spettro nuovo'
    call mtd_publish_worker(2)
    if(any(mtd_worker_residual(:,1).ne.mtd_worker_residual(:,2))) error stop &
         'alla passata dopo i thread non partono dallo stesso residuo'
    if(all(mtd_worker_residual(:,2).eq.untouched)) error stop 'l''unione ha perso una sottrazione'
    ! Lo stesso segnale ritrovato nella tappa dopo della stessa passata non si toglie due volte.
    call mtd_commit_subtraction(2,1,tones_a,1000.0,0.5,mtd_worker_residual(:,2),outcome)
    if(outcome.ne.mtd_commit_duplicate) error stop 'doppione della stessa passata tolto due volte'
    call mtd_finish(forward)
  end subroutine test_isolation

  subroutine test_without_ranges()
    ! Un solo segnale: il residuo comune e' quello della sottrazione diretta.
    backward=source
    call subtractft8var(backward,tones_a,1000.0,0.5)
    call mtd_prepare(source,2,cooperative=.true.)
    call mtd_publish_worker(1)
    call mtd_publish_worker(2)
    call mtd_commit_subtraction(2,1,tones_a,1000.0,0.5,mtd_worker_residual(:,2))
    call mtd_finish(forward)
    if(any(forward.ne.backward)) error stop 'senza fette la sottrazione unita e'' diversa da quella diretta'
  end subroutine test_without_ranges

  subroutine test_single_worker()
    integer :: outcome

    call mtd_prepare(source,1,cooperative=.true.)
    call mtd_publish_worker(1)
    call mtd_commit_subtraction(1,1,tones_a,1000.0,0.5,mtd_worker_residual(:,1),outcome)
    call mtd_merge_pass()
    call mtd_finish(forward)
    if(outcome.ne.mtd_commit_current .or. any(forward.ne.backward)) error stop &
         'con un solo thread la sottrazione e'' cambiata'
  end subroutine test_single_worker

end program test_ft8_mtd_order
