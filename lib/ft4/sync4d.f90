subroutine sync4d(cd0,i0,ctwk,itwk,sync)

! Compute sync power for a complex, downsampled FT4 signal.

  include 'ft4_params.f90'
  parameter(NP=NMAX/NDOWN,NSS=NSPS/NDOWN)
  complex cd0(0:NP-1)
  complex csynca(2*NSS),csyncb(2*NSS),csyncc(2*NSS),csyncd(2*NSS)
  complex csync2(2*NSS)
  complex ctwk(2*NSS)
  complex z1,z2,z3,z4
  logical first
  integer icos4a(0:3),icos4b(0:3),icos4c(0:3),icos4d(0:3)
  data icos4a/0,1,3,2/
  data icos4b/1,0,2,3/
  data icos4c/2,3,1,0/
  data icos4d/3,2,0,1/
  data first/.true./
  save first,twopi,csynca,csyncb,csyncc,csyncd,fac

  p(z1)=(real(z1*fac)**2 + aimag(z1*fac)**2)**0.5          !Statement function for power

  if( first ) then
    twopi=8.0*atan(1.0)
    k=1
    phia=0.0
    phib=0.0
    phic=0.0
    phid=0.0
    do i=0,3
      dphia=2*twopi*icos4a(i)/real(NSS) 
      dphib=2*twopi*icos4b(i)/real(NSS) 
      dphic=2*twopi*icos4c(i)/real(NSS) 
      dphid=2*twopi*icos4d(i)/real(NSS) 
      do j=1,NSS/2
        csynca(k)=cmplx(cos(phia),sin(phia)) 
        csyncb(k)=cmplx(cos(phib),sin(phib)) 
        csyncc(k)=cmplx(cos(phic),sin(phic)) 
        csyncd(k)=cmplx(cos(phid),sin(phid)) 
        phia=mod(phia+dphia,twopi)
        phib=mod(phib+dphib,twopi)
        phic=mod(phic+dphic,twopi)
        phid=mod(phid+dphid,twopi)
        k=k+1
      enddo
    enddo
    first=.false.
    fac=1.0/(2.0*NSS)
  endif

  i1=i0                            !four Costas arrays
  i2=i0+33*NSS
  i3=i0+66*NSS
  i4=i0+99*NSS

  z1=0.
  z2=0.
  z3=0.
  z4=0.

  if(itwk.eq.1) csync2=ctwk*csynca      !Tweak the frequency
  z1=0.
  if(i1.ge.0 .and. i1+4*NSS-1.le.NP-1) then
    z1=sum(cd0(i1:i1+4*NSS-1:2)*conjg(csync2))
  elseif( i1.lt.0 ) then
    npts=(i1+4*NSS-1)/2
    if(npts.le.16) then
      z1=0.
    else
      z1=sum(cd0(0:i1+4*NSS-1:2)*conjg(csync2(2*NSS-npts:)))
    endif
  endif

  if(itwk.eq.1) csync2=ctwk*csyncb      !Tweak the frequency
  if(i2.ge.0 .and. i2+4*NSS-1.le.NP-1) z2=sum(cd0(i2:i2+4*NSS-1:2)*conjg(csync2))

  if(itwk.eq.1) csync2=ctwk*csyncc      !Tweak the frequency
  if(i3.ge.0 .and. i3+4*NSS-1.le.NP-1) z3=sum(cd0(i3:i3+4*NSS-1:2)*conjg(csync2))

  if(itwk.eq.1) csync2=ctwk*csyncd      !Tweak the frequency
  z4=0.
  if(i4.ge.0 .and. i4+4*NSS-1.le.NP-1) then
    z4=sum(cd0(i4:i4+4*NSS-1:2)*conjg(csync2))
  elseif( i4+4*NSS-1.gt.NP-1 ) then
    npts=(NP-1-i4+1)/2
    if(npts.le.16) then
      z4=0.
    else
      z4=sum(cd0(i4:i4+2*npts-1:2)*conjg(csync2(1:npts)))
    endif
  endif

  sync = p(z1) + p(z2) + p(z3) + p(z4)

  return
end subroutine sync4d

! IC8TEM-Claude (31/12, voce 814): la ricerca del sincronismo su una griglia di scarti (idf) e di inizi (i), come chiamare
! sync4d punto per punto e tenere il primo massimo, ma piu' svelta: il riferimento girato in frequenza si prepara una volta per
! scarto e le somme di piu' inizi vicini si fanno insieme, ciascuna nello stesso ordine di prima. smax, ibest e idfbest
! entrano coi valori di partenza. Il passo e' 4 (inizi multipli di 4) o 1.
subroutine nbm_sync4d_grid(cd0,ctwk2,idf1,idf2,idfs,ib1,ib2,ibs,smax,ibest,idfbest)
  implicit none
  integer, parameter :: NP=21*3456/18,NSS=576/18,NLMAX=512,NPAD=NP/4+NLMAX
  complex, intent(in) :: cd0(0:NP-1),ctwk2(2*NSS,-16:16)
  integer, intent(in) :: idf1,idf2,idfs,ib1,ib2,ibs
  real, intent(inout) :: smax
  integer, intent(inout) :: ibest,idfbest
  complex, save :: csync(2*NSS,4)
  logical, save :: first=.true.
  integer, parameter :: icos4(0:3,4)=reshape((/0,1,3,2, 1,0,2,3, 2,3,1,0, 3,2,0,1/),(/4,4/))
  complex :: cref(4)
  real :: re4(-NLMAX:NPAD,0:1),im4(-NLMAX:NPAD,0:1),zr(NLMAX),zi(NLMAX),sync(NLMAX),fac,twopi,phi,dphi,sp,cr(4),ci(4)
  integer :: b,i,j,k,l,idf,nl,n0,m,npts
  logical :: passo4,passo1

  if(first) then                           ! stessi conti di sync4d
     twopi=8.0*atan(1.0)
     do b=1,4
        k=1
        phi=0.0
        do i=0,3
           dphi=2*twopi*icos4(i,b)/real(NSS)
           do j=1,NSS/2
              csync(k,b)=cmplx(cos(phi),sin(phi))
              phi=mod(phi+dphi,twopi)
              k=k+1
           enddo
        enddo
     enddo
     first=.false.
  endif
  fac=1.0/(2.0*NSS)
  nl=(ib2-ib1)/ibs+1
  passo4=ibs.eq.4 .and. mod(ib1,4).eq.0 .and. nl.le.NLMAX .and. ib1.ge.-4*NLMAX+4 .and. ib2.ge.ib1 .and. &
       ib2.le.1792
  passo1=ibs.eq.1 .and. ib1.ge.0 .and. ib2.ge.ib1 .and. ib2+103*NSS-1.le.NP-1 .and. nl.le.NLMAX
  if(.not.passo4 .and. .not.passo1) then
     do idf=idf1,idf2,idfs
        do i=ib1,ib2,ibs
           call sync4d(cd0,i,ctwk2(:,idf),1,sp)
           if(sp.gt.smax) then
              smax=sp; ibest=i; idfbest=idf
           endif
        enddo
     enddo
     return
  endif

  if(passo4) then                          ! campioni 4n e 4n+2, zeri fuori dai dati
     re4=0.; im4=0.
     do i=0,NP/4-1
        re4(i,0)=real(cd0(4*i)); im4(i,0)=aimag(cd0(4*i))
        re4(i,1)=real(cd0(4*i+2)); im4(i,1)=aimag(cd0(4*i+2))
     enddo
  endif
  do idf=idf1,idf2,idfs
     sync(1:nl)=0.
     do b=1,4
        n0=ib1+33*NSS*(b-1)
        zr(1:nl)=0.; zi(1:nl)=0.
        do j=1,2*NSS,4                     ! quattro campioni per volta, sommati uno dopo l'altro
           cref=ctwk2(j:j+3,idf)*csync(j:j+3,b)
           cr=real(cref); ci=aimag(cref)
           if(passo4) then
              m=n0/4+(j-1)/2-1
              do l=1,nl
                 zr(l)=(((zr(l)+(re4(m+l,0)*cr(1)+im4(m+l,0)*ci(1)))+(re4(m+l,1)*cr(2)+im4(m+l,1)*ci(2))) &
                      +(re4(m+l+1,0)*cr(3)+im4(m+l+1,0)*ci(3)))+(re4(m+l+1,1)*cr(4)+im4(m+l+1,1)*ci(4))
                 zi(l)=(((zi(l)+(im4(m+l,0)*cr(1)-re4(m+l,0)*ci(1)))+(im4(m+l,1)*cr(2)-re4(m+l,1)*ci(2))) &
                      +(im4(m+l+1,0)*cr(3)-re4(m+l+1,0)*ci(3)))+(im4(m+l+1,1)*cr(4)-re4(m+l+1,1)*ci(4))
              enddo
           else
              do k=1,4
                 m=n0+2*(j+k-2)-1
                 do l=1,nl
                    zr(l)=zr(l)+(real(cd0(m+l))*cr(k)+aimag(cd0(m+l))*ci(k))
                    zi(l)=zi(l)+(aimag(cd0(m+l))*cr(k)-real(cd0(m+l))*ci(k))
                 enddo
              enddo
           endif
        enddo
        do l=1,nl
           i=n0+(l-1)*ibs
           npts=99                         ! ai bordi: con 16 campioni o meno il gruppo non conta, come in sync4d
           if(i.lt.0) npts=(i+4*NSS-1)/2
           if(i+4*NSS-1.gt.NP-1) npts=(NP-i)/2
           if(npts.le.16) then
              zr(l)=0.; zi(l)=0.
           endif
        enddo
        do l=1,nl
           sync(l)=sync(l)+sqrt((zr(l)*fac)**2+(zi(l)*fac)**2)
        enddo
     enddo
     do l=1,nl
        if(sync(l).gt.smax) then
           smax=sync(l); ibest=ib1+(l-1)*ibs; idfbest=idf
        endif
     enddo
  enddo
end subroutine nbm_sync4d_grid
