program test_nbm_bp174
! IC8TEM-Claude (24/12, voce 744): bpdecode174_91var, che usa i cicli veloci di lib/nbm_bp174.f90, contro
! la forma di partenza (in fondo a questo file) con la tanh calcolata in doppia precisione e arrotondata.
! Parola, messaggio, numero di errori e di giri devono essere uguali in ogni caso.
! uso: test_nbm_bp174 [casi]   (di serie 4000)
  implicit none
  integer, parameter :: N=174
  integer nc,ic,i,j,it1,it2,nh1,nh2,nbad,nok,seme(64)
  integer*1 msg(77),c(N),ap(N),m1(77),m2(77),c1(N),c2(N)
  real llr(N),u(2),s,g
  character(len=20) a
  nc=4000
  if(command_argument_count().ge.1) then
    call get_command_argument(1,a); read(a,*) nc
  endif
  seme=20261224; call random_seed(put=seme)
  nbad=0; nok=0
  do ic=1,nc
    do i=1,77
      call random_number(u(1)); msg(i)=0; if(u(1).gt.0.5) msg(i)=1
    enddo
    call encode174_91var(msg,c)
    call random_number(u(1)); s=0.5+0.5*u(1)
    ap=0
    do i=1,N
      call random_number(u); g=sqrt(-2*log(1-u(1)))*cos(6.2831853*u(2))
      llr(i)=2.83*((2*c(i)-1)+s*g)/sqrt(1+s*s)
    enddo
    if(mod(ic,4).eq.0) then
      j=29; if(mod(ic,8).eq.0) j=58
      ap(1:j)=1; g=maxval(abs(llr))*1.01
      do i=1,j; llr(i)=g*(2*c(i)-1); enddo
    endif
    if(mod(ic,16).eq.1) llr=nint(llr)
    if(mod(ic,16).eq.3) llr=llr*20            ! valori grandi: tanh e platanh a fondo scala
    m1=0; m2=0
    call bprif(llr,ap,30,m1,c1,nh1,it1)
    call bpdecode174_91var(llr,ap,30,m2,c2,nh2,it2)
    if(nh1.ge.0) nok=nok+1
    if(nh1.ne.nh2 .or. it1.ne.it2 .or. any(c1.ne.c2) .or. any(m1.ne.m2)) then
      nbad=nbad+1
      if(nbad.le.5) print *,'DIVERSO caso',ic,nh1,nh2,it1,it2
    endif
  enddo
  print '(a,i7,a,i7,a,i5)','casi',nc,'  decodificati',nok,'  diversi',nbad
  if(nbad.ne.0) error stop 'test_nbm_bp174 failed'
  if(nok.lt.nc/10 .or. nok.gt.nc-nc/10) error stop 'test inputs do not exercise the decoder'
end program

subroutine bprif(llr,apmask,maxiterations,message77,cw,nharderror,iter)
!
! A log-domain belief propagation decoder for the (174,91) code.
!


integer, parameter:: N=174, K=91, M=N-K
integer*1 cw(N)
integer*1, intent(in) :: apmask(N)
integer*1 decoded(K)
integer*1 message77(77)
integer nrw(M),ncw
integer Nm(7,M)   
integer Mn(3,N)  ! 3 checks per bit
integer synd(M)
real tov(3,N)
real toc(7,M)
real tanhtoc(7,M)
real zn(N)
real, intent(in) :: llr(N)
real Tmn

include "../../../lib/ft8var/ldpc_174_91_c_reordered_parity.f90"

nclast=0
decoded=0
toc=0
tov=0
tanhtoc=0
! initialize messages to checks
do j=1,M
  do i=1,nrw(j)
    toc(i,j)=llr((Nm(i,j)))
  enddo
enddo

ncnt=0

do iter=0,maxiterations

! Update bit log likelihood ratios (tov=0 in iteration 0).
  do i=1,N
    if( apmask(i) .ne. 1 ) then
      zn(i)=llr(i)+sum(tov(1:ncw,i))
    else
      zn(i)=llr(i)
    endif
  enddo

! Check to see if we have a codeword (check before we do any iteration).
  cw=0
  where( zn .gt. 0. ) cw=1
  ncheck=0
  do i=1,M
    synd(i)=sum(cw(Nm(1:nrw(i),i)))
    if( mod(synd(i),2) .ne. 0 ) ncheck=ncheck+1
  enddo
  if( ncheck .eq. 0 ) then ! we have a codeword - if crc is good, return it
    decoded=cw(1:K)
    call chkcrc14a(decoded,nbadcrc)
    nharderror=count( (2*cw-1)*llr .lt. 0.0 )
    if(nbadcrc.eq.0) then
      message77=decoded(1:77)
      return
    endif
  endif

  if( iter.gt.0 ) then  ! this code block implements an early stopping criterion
    nd=ncheck-nclast
    if( nd .lt. 0 ) then ! # of unsatisfied parity checks decreased
      ncnt=0  ! reset counter
    else
      ncnt=ncnt+1
    endif
    if( ncnt .ge. 5 .and. iter .ge. 10 .and. ncheck .gt. 15) then
      nharderror=-1
      return
    endif
  endif
  nclast=ncheck

! Send messages from bits to check nodes 
  do j=1,M
    do i=1,nrw(j)
      ibj=Nm(i,j)
      toc(i,j)=zn(ibj)  
      do kk=1,ncw ! subtract off what the bit had received from the check
        if( Mn(kk,ibj) .eq. j ) then  
          toc(i,j)=toc(i,j)-tov(kk,ibj)
        endif
      enddo
    enddo
  enddo

! send messages from check nodes to variable nodes
  do i=1,M
    tanhtoc(1:7,i)=real(tanh(dble(-toc(1:7,i)/2)))
  enddo

  do j=1,N
    do i=1,ncw
      ichk=Mn(i,j)  ! Mn(:,j) are the checks that include bit j
      Tmn=product(tanhtoc(1:nrw(ichk),ichk),mask=Nm(1:nrw(ichk),ichk).ne.j)
      call platanh(-Tmn,y)
      tov(i,j)=2*y
    enddo
  enddo

enddo
nharderror=-1
return
end subroutine bprif
