! NBMODES-IC8TEM: prova da riga di comando della pulizia MS (ZAP e NB2) sui WAV MSK144.
! Uso: nbm_msk144_bench file.wav zap(0/1) nb(0/1) [t0 t1]  ->  righe decodificate e conteggio
! (t0 t1 in secondi: decodifica solo quella zona, come il clic sul ping o la scelta della rete N1)
! NBM_MSK_SINGLE=1 nell'ambiente: solo trame singole (voce 9e)
! NBM_BENCH_NTOL=<Hz> nell'ambiente: F Tol (di serie 200), NBM_BENCH_RX=<Hz>: frequenza Rx (di serie 1500) (voce 93)
program nbm_msk144_bench
  integer*2, allocatable :: id2(:),cl(:)
  character*256 fname
  character*8 arg
  character*80 lines(20)
  real*8 pcoeffs(5)
  integer nzap,nnb,npts,nlines,ires,i,nhdr,ntol,nrx
  real tz0,tz1
  call getarg(1,fname)
  call getarg(2,arg); read(arg,*) nzap
  call getarg(3,arg); read(arg,*) nnb
  open(10,file=trim(fname),access='stream',status='old')
  inquire(10,size=i)
  npts=(i-44)/2
  allocate(id2(npts),cl(npts))
  nhdr=44
  read(10,pos=nhdr+1) id2
  close(10)
  pcoeffs=0.d0
! voce 9e: NBM_MSK_SINGLE=1 nell'ambiente = somma delle trame dentro il ping spenta (solo trame singole)
  arg=' '
  call get_environment_variable('NBM_MSK_SINGLE',arg)
  if(arg(1:1).eq.'1') then
     call nbm_msk_set_single(1)
     write(*,'(a)') 'somma delle trame dentro il ping: SPENTA (solo trame singole)'
  endif
  call nbm_mscleaner_reset()
  do i=1,npts,3584
     n=min(3584,npts-i+1)
     call nbm_mscleaner_process(id2(i),cl(i),n,nzap,nnb,ires)
  enddo
  ntol=200
  nrx=1500
  arg=' '
  call get_environment_variable('NBM_BENCH_NTOL',arg)
  if(len_trim(arg).gt.0) read(arg,*) ntol
  arg=' '
  call get_environment_variable('NBM_BENCH_RX',arg)
  if(len_trim(arg).gt.0) read(arg,*) nrx
  tz0=0.0
  tz1=real(npts)/12000.0
  if(iargc().ge.5) then
     call getarg(4,arg); read(arg,*) tz0
     call getarg(5,arg); read(arg,*) tz1
  endif
  call nbm_msk144_pick(cl,npts,tz0,tz1,0,ntol,nrx,3,pcoeffs,      &
       'IC8TEM      ','OK1XYZ      ','.',lines,nlines)
  do i=1,nlines
     write(*,'(a)') trim(lines(i))
  enddo
  write(*,'(a,i3,a,i2)') 'DECODIFICHE ',nlines,'  ultimo stato pulizia ',ires
end program nbm_msk144_bench
