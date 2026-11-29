! NBMODES-IC8TEM: prova da riga di comando della pulizia MS (ZAP e NB2) sui WAV MSK144.
! Uso: nbm_msk144_bench file.wav zap(0/1) nb(0/1)  ->  righe decodificate e conteggio
program nbm_msk144_bench
  integer*2, allocatable :: id2(:),cl(:)
  character*256 fname
  character*8 arg
  character*80 lines(20)
  real*8 pcoeffs(5)
  integer nzap,nnb,npts,nlines,ires,i,nhdr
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
  call nbm_mscleaner_reset()
  do i=1,npts,3584
     n=min(3584,npts-i+1)
     call nbm_mscleaner_process(id2(i),cl(i),n,nzap,nnb,ires)
  enddo
  call nbm_msk144_pick(cl,npts,0.0,real(npts)/12000.0,0,200,1500,3,pcoeffs,      &
       'IC8TEM      ','OK1XYZ      ','.',lines,nlines)
  do i=1,nlines
     write(*,'(a)') trim(lines(i))
  enddo
  write(*,'(a,i3,a,i2)') 'DECODIFICHE ',nlines,'  ultimo stato pulizia ',ires
end program nbm_msk144_bench
