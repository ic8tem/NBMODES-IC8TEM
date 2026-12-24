subroutine decode174_91(llr,Keff,maxosd,norder,apmask,message91,cw,ntype,nharderror,dmin)
!
! A hybrid bp/osd decoder for the (174,91) code.
!
! maxosd<0: do bp only
! maxosd=0: do bp and then call osd once with channel llrs
! maxosd>1: do bp and then call osd maxosd times with saved bp outputs
! norder  : osd decoding depth
!
   integer, parameter:: N=174, K=91, M=N-K
   integer*1 cw(N),apmask(N)
   integer*1 nxor(N),hdec(N)
   integer*1 message91(91),m96(96)
   integer nrw(M),ncw
   integer Nm(7,M)
   integer Mn(3,N)  ! 3 checks per bit
   real tov(3,N)
   integer nslot(7,M)
   real zn(N),zsum(N),zsave(N,3)
   real llr(N)

   include "ldpc_174_91_c_parity.f90"

   maxiterations=30
   nosd=0
   if(maxosd.gt.3) maxosd=3
   if(maxosd.eq.0) then ! osd with channel llrs
      nosd=1
      zsave(:,1)=llr
   elseif(maxosd.gt.0) then !
      nosd=maxosd
   elseif(maxosd.lt.0) then ! just bp
      nosd=0
   endif

   tov=0
   call nbm_bp174_slots(Mn,Nm,nrw,nslot)

   ncnt=0
   nclast=0
   zsum=0.0
   do iter=0,maxiterations
! Update bit log likelihood ratios (tov=0 in iteration 0).
      call nbm_bp174_bits(llr,apmask,tov,zn)   ! lib/nbm_bp174.f90
      zsum=zsum+zn
      if(iter.gt.0 .and. iter.le.maxosd) then
         zsave(:,iter)=zsum
      endif

! Check to see if we have a codeword (check before we do any iteration).
      call nbm_bp174_syndrome(zn,Nm,nrw,cw,ncheck)
      if( ncheck .eq. 0 ) then ! we have a codeword - if crc is good, return it
         m96=0
         m96(1:77)=cw(1:77)
         m96(83:96)=cw(78:91)
         call get_crc14(m96,96,nbadcrc)
         nharderror=count( (2*cw-1)*llr .lt. 0.0 )
         if(nbadcrc.eq.0) then
            message91=cw(1:91)
            hdec=0
            where(llr .ge. 0) hdec=1
            nxor=ieor(hdec,cw)
            dmin=sum(nxor*abs(llr))
            ntype=1
            return
         endif
      endif

  if( iter.gt.0 ) then  ! this code block implements an early stopping criterion
!      if( iter.gt.10000 ) then  ! this code block implements an early stopping criterion
         nd=ncheck-nclast
         if( nd .lt. 0 ) then ! # of unsatisfied parity checks decreased
            ncnt=0  ! reset counter
         else
            ncnt=ncnt+1
         endif
!    write(*,*) iter,ncheck,nd,ncnt
         if( ncnt .ge. 5 .and. iter .ge. 10 .and. ncheck .gt. 15) then
            nharderror=-1
            exit
         endif
      endif
      nclast=ncheck

      call nbm_bp174_checks(Nm,nrw,nslot,zn,tov)   ! lib/nbm_bp174.f90

   enddo   ! bp iterations

   do i=1,nosd
      zn=zsave(:,i)
      call osd174_91(zn,Keff,apmask,norder,message91,cw,nharderror,dminosd)
      if(nharderror.gt.0) then
         hdec=0
         where(llr .ge. 0) hdec=1
         nxor=ieor(hdec,cw)
         dmin=sum(nxor*abs(llr))
         ntype=2
         return
      endif
   enddo

   ntype=0
   nharderror=-1
   dminosd=0.0

   return
end subroutine decode174_91
