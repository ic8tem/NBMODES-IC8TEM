! NBMODES-IC8TEM (voce 53): copia del decoder FT4 di JTDX, file ft4/agccft4.f90
! Provenienza: https://github.com/jtdx-project/jtdx commit 2a0e2bea8c66c9ca94d2ea8034cf83a68cfa40eb
! Copyright degli autori di JTDX (Igor Chernikov UA3DJY e altri) e di WSJT-X (K1JT, K9AN e altri),
! licenza GNU GPL v3 (stessa di WSJT-X/NBMODES, vedi COPYING). Modifiche NBMODES: nomi con prefisso jx4_
! per convivere col FT4 di WSJT-X, modulo jx4_mod al posto di ft4_mod1, include con percorso.

! This source code file was last time modified by Igor UA3DJY on 20190429
! All changes are shown in the patch file coming together with the full JTDX source code.

subroutine jx4_agcc()

  use jx4_mod, only : jx4dd
  integer, parameter :: NFFT=8192,NSZ=3413 !3413 = NFFT*5000/12000
  real*4 x11(NFFT),w11(NFFT),ss33(NSZ)
  complex c11(0:NFFT/2)
  integer indx(NSZ)
  logical(1) first
  equivalence (x11,c11)
  data first/.true./
  save first,w11

  fac1=7.e-4

  if(first) then ! Compute the FFT window
    twopi=8.d0*atan(1.d0)
    do k=1,NFFT; w11(k)=sin(twopi*(k+2)/16384); enddo
    first=.false.
  endif

  x11=fac1*w11*jx4dd(1:8192); call four2a(c11,NFFT,1,-1,0) !r2c forward FFT
  do i=1,NSZ; s33=ABS(c11(i)); ss33(i)=SQRT(s33); enddo
  call indexx(ss33(1:nsz),nsz,indx)
  smed=ss33(indx(1707)); if(smed.gt.1.E-6) then; s3start=smed; else; s3start=1.0; endif

  x11=fac1*w11*jx4dd(64385:72576); call four2a(c11,NFFT,1,-1,0) !r2c forward FFT
  do i=1,NSZ; s33=ABS(c11(i)); ss33(i)=SQRT(s33); enddo
  call indexx(ss33(1:nsz),nsz,indx)
  smed=ss33(indx(1707)); if(smed.gt.1.E-6) then; s3end=smed; else; s3end=1.0; endif

  jx4dd(1:8192)=jx4dd(1:8192)/s3start; jx4dd(64385:73728)=jx4dd(64385:73728)/s3end

  return
end subroutine jx4_agcc