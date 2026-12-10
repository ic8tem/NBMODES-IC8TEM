! IC8TEM-Claude (10/12, voce 117): prova SuperFox in FT8 normale (lib/nbm_sfprobe.f90).
! Un SuperFox finto fatto con il trasmettitore ufficiale (sftx_for_state + sfox_wave_for_tones, come la TX del
! Fox), portato a 12 kHz, con rumore: la prova deve scrivere i messaggi in nbm_superfox.txt. Rumore da solo e
! rumore con portanti vicino ai 750 Hz: il file deve restare vuoto (nessun SuperFox inventato).
! Con un argomento scrive anche il WAV del SuperFox finto (per la prova a vista in --test-mode).
program test_nbm_sfprobe
  use packjt77, only: pack77_state
  use sfox_tx, only: sftx_for_state, sfox_wave_for_tones
  use nbm_sfprobe, only: nbm_sfprobe_run
  implicit none
  integer, parameter :: nsym=151, nsps=4096, nwave=(nsym+2)*nsps, npts=180000
  type(pack77_state) :: knowledge
  character(len=40) :: cmsg(5)
  integer :: itone(nsym), pack_error, nslots, i, n, nseed, nlines
  integer, allocatable :: seed(:)
  real, allocatable :: wave(:)
  real :: noise(npts), u1, u2
  integer*2 :: iwave(npts)
  character(len=200) :: wavname
  character(len=200) :: lines(20)
  real, parameter :: sigma=300.0, pi=3.14159265

  call random_seed(size=nseed)
  allocate(seed(nseed))
  seed=117
  call random_seed(put=seed)
  do i=1,npts
     call random_number(u1)
     call random_number(u2)
     noise(i)=sigma*sqrt(-2.0*log(max(u1,1.0e-12)))*cos(2.0*pi*u2)
  enddo

  ! 1. SuperFox finto: K1JT risponde a quattro Hound
  cmsg=' '
  cmsg(1)='K1RAA K1JT -01'
  cmsg(2)='K1RAB K1JT -02'
  cmsg(3)='K1RAC K1JT RR73'
  cmsg(4)='K1RAD K1JT -04'
  nslots=4
  call sftx_for_state(knowledge,'0000000000',nslots,cmsg,itone,pack_error)
  if(pack_error.ne.0) error stop 'SuperFox finto: sfox_pack rifiuta i messaggi'
  allocate(wave(nwave))
  call sfox_wave_for_tones(itone,wave)
  ! 48 kHz -> 12 kHz (segnale fra 750 e 2300 Hz), inizio a 0,5 s, SNR circa -12 dB in 2500 Hz
  iwave=0
  do i=1,nwave/4
     n=6000+i
     if(n.gt.npts) exit
     iwave(n)=nint(60.0*wave(4*i-3))
  enddo
  do i=1,npts
     iwave(i)=nint(min(32000.0,max(-32000.0,real(iwave(i))+noise(i))))
  enddo
  if(command_argument_count().ge.1) then
     call get_command_argument(1,wavname)
     call write_wav(trim(wavname),iwave)
  endif
  call probe(iwave,nlines,lines)
  do i=1,nlines
     print '(a)', trim(lines(i))
  enddo
  if(nlines.lt.4) error stop 'SuperFox finto non decodificato dalla prova'
  if(.not.found('K1RAA K1JT -01')) error stop 'manca K1RAA K1JT -01'
  if(.not.found('K1RAC K1JT RR73')) error stop 'manca K1RAC K1JT RR73'

  ! 2. solo rumore: nessuna riga
  do i=1,npts
     iwave(i)=nint(noise(i))
  enddo
  call probe(iwave,nlines,lines)
  if(nlines.ne.0) error stop 'rumore: SuperFox inventato'

  ! 3. rumore e portanti (una proprio sui 750 Hz della sincronia): nessuna riga
  do i=1,npts
     iwave(i)=nint(noise(i) + 200.0*sin(2.0*pi*750.0*i/12000.0) + 150.0*sin(2.0*pi*812.5*i/12000.0) &
          + 150.0*sin(2.0*pi*1500.0*i/12000.0))
  enddo
  call probe(iwave,nlines,lines)
  if(nlines.ne.0) error stop 'portanti: SuperFox inventato'

  print '(a)', 'test_nbm_sfprobe: SuperFox riconosciuto, nessuna riga su rumore e portanti'

contains

  logical function found(text)
    character(len=*), intent(in) :: text
    integer :: j
    found=.false.
    do j=1,nlines
       if(index(lines(j),text).gt.0) found=.true.
    enddo
  end function found

  subroutine probe(iw,nl,ls)
    integer*2, intent(inout) :: iw(npts)
    integer, intent(out) :: nl
    character(len=200), intent(out) :: ls(20)
    type(pack77_state) :: k
    integer :: lu, ios
    character(len=200) :: line
    call nbm_sfprobe_run(k,'.',261210,120000,iw)
    nl=0
    ls=' '
    open(newunit=lu,file='./nbm_superfox.txt',status='old',action='read',iostat=ios)
    if(ios.ne.0) error stop 'la prova non ha scritto nbm_superfox.txt'
    do
       read(lu,'(a)',iostat=ios) line
       if(ios.ne.0) exit
       if(len_trim(line).eq.0) cycle
       nl=nl+1
       if(nl.le.20) ls(nl)=line
    enddo
    close(lu,status='delete')
    nl=min(nl,20)
  end subroutine probe

  subroutine write_wav(name,iw)
    character(len=*), intent(in) :: name
    integer*2, intent(in) :: iw(npts)
    integer :: lu
    integer(kind=4) :: nbytes
    nbytes=2*npts
    open(newunit=lu,file=name,access='stream',form='unformatted',status='replace')
    write(lu) 'RIFF', int(36+nbytes,4), 'WAVE', 'fmt ', int(16,4), int(1,2), int(1,2), &
         int(12000,4), int(24000,4), int(2,2), int(16,2), 'data', nbytes
    write(lu) iw
    close(lu)
  end subroutine write_wav
end program test_nbm_sfprobe
