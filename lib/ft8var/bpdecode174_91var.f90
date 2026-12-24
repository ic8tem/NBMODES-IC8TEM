subroutine bpdecode174_91var(llr,apmask,maxiterations,message77,cw,nharderror,iter)
!
! A log-domain belief propagation decoder for the (174,91) code.
!
use iso_c_binding, only: c_loc,c_size_t
use crc
integer, parameter:: N=174, K=91, M=N-K
integer*1 cw(N)
integer*1, intent(in) :: apmask(N)
integer*1 decoded(K)
integer*1 message77(77)
integer nrw(M),ncw
integer Nm(7,M)   
integer Mn(3,N)  ! 3 checks per bit
real tov(3,N)
integer nslot(7,M)
real zn(N)
real, intent(in) :: llr(N)
include "ldpc_174_91_c_reordered_parity.f90"

nclast=0
decoded=0
tov=0
call nbm_bp174_slots(Mn,Nm,nrw,nslot)

ncnt=0

do iter=0,maxiterations

! Update bit log likelihood ratios (tov=0 in iteration 0).
  call nbm_bp174_bits(llr,apmask,tov,zn)   ! lib/nbm_bp174.f90

! Check to see if we have a codeword (check before we do any iteration).
  call nbm_bp174_syndrome(zn,Nm,nrw,cw,ncheck)
! write(*,*) 'number of unsatisfied parity checks ',ncheck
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
!  if( iter.gt.10000 ) then  ! this code block implements an early stopping criterion
    nd=ncheck-nclast
    if( nd .lt. 0 ) then ! # of unsatisfied parity checks decreased
      ncnt=0  ! reset counter
    else
      ncnt=ncnt+1
    endif
!    write(*,*) iter,ncheck,nd,ncnt
    if( ncnt .ge. 5 .and. iter .ge. 10 .and. ncheck .gt. 15) then
      nharderror=-1
      return
    endif
  endif
  nclast=ncheck

  call nbm_bp174_checks(Nm,nrw,nslot,zn,tov)   ! lib/nbm_bp174.f90

enddo
nharderror=-1
return
end subroutine bpdecode174_91var
