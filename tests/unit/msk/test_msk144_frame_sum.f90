! SPDX-License-Identifier: GPL-3.0-or-later
! NBMODES voce 9e: the "sum frames within a ping" switch (nbm_msk_set_single).
! A strong ping decodes with the switch on and off, noise never decodes, and
! over a set of weak pings the single-frame decoder never finds more than the
! default one (the sum only adds tries inside the same ping).
program test_msk144_frame_sum
  implicit none
  integer, parameter :: NPTS = 15*12000
  integer*2 :: id2(NPTS)
  real :: sig(NPTS)
  integer :: itone(144), itype, i, k, nsum, nsingle, ip
  character*37 :: msg, msgsent
  real*8 :: phi, twopi, dphi0, dphi1

  twopi = 8.d0*atan(1.d0)
  msg = 'K1ABC W9XYZ EN37'
  itype = 1
  call genmsk_128_90(msg, 0, msgsent, itone, itype)
  dphi0 = twopi*(1500.d0 - 500.d0)/12000.d0
  dphi1 = twopi*(1500.d0 + 500.d0)/12000.d0
  phi = 0.d0
  k = 0
  do while (k .lt. NPTS)
    do i = 1, 144
      do ip = 1, 6
        k = k + 1
        if (k .gt. NPTS) exit
        sig(k) = cos(phi)
        if (itone(i) .eq. 0) then
          phi = mod(phi + dphi0, twopi)
        else
          phi = mod(phi + dphi1, twopi)
        endif
      enddo
    enddo
  enddo

  ! strong ping
  call make(12.0, 0.3)
  call check(decodes(0), 'strong ping, sum on')
  call check(decodes(1), 'strong ping, sum off')

  ! noise only
  call make(-99.0, 0.3)
  call check(.not. decodes(0), 'noise, sum on')
  call check(.not. decodes(1), 'noise, sum off')

  ! weak pings: single frames never beat the default decoder
  nsum = 0
  nsingle = 0
  do i = 1, 12
    call make(1.0 + 0.25*i, 0.3)
    if (decodes(0)) nsum = nsum + 1
    if (decodes(1)) nsingle = nsingle + 1
  enddo
  write(*,'(a,i0,a,i0,a)') 'weak pings: sum on ', nsum, ', sum off ', nsingle, ' of 12'
  call check(nsingle .le. nsum, 'single frames do not beat the frame sum')

  call nbm_msk_set_single(0)
  print *, 'MSK144 frame-sum switch tests passed'

contains

  subroutine make(snrdb, width)
    real, intent(in) :: snrdb, width
    real :: amp, t, fac, gran
    integer :: j
    amp = 0.0
    if (snrdb .gt. -90.0) amp = sqrt(2.0)*10.0**(0.05*snrdb)
    do j = 1, NPTS
      t = (j/12000.0 - 1.0)/width
      fac = 0.0
      if (t .ge. 0.0 .and. t .le. 10.0) fac = 2.718*t*exp(-t)
      id2(j) = nint(30.0*(fac*amp*sig(j) + sqrt(6000.0/2500.0)*gran()))
    enddo
  end subroutine make

  logical function decodes(nsingle_)
    integer, intent(in) :: nsingle_
    character*80 :: lines(20)
    real*8 :: pcoeffs(5)
    integer :: nlines, n
    real :: t0, t1
    n = nsingle_
    call nbm_msk_set_single(n)
    pcoeffs = 0.d0
    t0 = 1.0
    t1 = 1.3
    call nbm_msk144_pick(id2, NPTS, t0, t1, 0, 200, 1500, 3, pcoeffs, &
         'IC8TEM      ', 'OK1XYZ      ', '.', lines, nlines)
    decodes = .false.
    do n = 1, nlines
      if (index(lines(n), 'W9XYZ') .gt. 0) decodes = .true.
    enddo
  end function decodes

  subroutine check(condition, label)
    logical, intent(in) :: condition
    character(len=*), intent(in) :: label
    if (.not. condition) then
      write(*,'(a)') 'FAILED: '//label
      error stop 1
    endif
  end subroutine check

end program test_msk144_frame_sum
