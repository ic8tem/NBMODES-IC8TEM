! IC8TEM-Claude (31/12, voce 814): la ricerca svelta del sincronismo FT4 (nbm_sync4d_grid) deve dare lo stesso punto e la stessa forza di
! sync4d chiamata punto per punto, anche ai bordi del periodo.
program test_nbm_ft4_grid
  implicit none
  integer, parameter :: NP=4032
  complex :: cd(0:NP-1),tw(64,-16:16)
  integer, parameter :: tratti(2,7)=reshape([-344,108, 108,560, 560,1012, 1012,1268, -344,1268, -344,1012, 0,736],[2,7])
  integer :: idf,j,n,k,i0
  real :: a,b,ph
  do idf=-16,16
     do j=1,64
        ph=6.2831853*idf*(j-1)*2/(12000./18.)
        tw(j,idf)=cmplx(cos(ph),sin(ph))
     enddo
  enddo
  do n=1,6
     do k=0,NP-1
        call random_number(a); call random_number(b)
        cd(k)=cmplx(a-0.5,b-0.5)
     enddo
     do k=1,7
        call prova(-12,12,3,tratti(1,k),tratti(2,k),4)
     enddo
     do k=1,12                               ! ricerca fine, anche dispari e a cavallo dei bordi
        i0=-344+(k-1)*147
        call prova(-4,4,1,i0-5,i0+5,1)
     enddo
     call prova(-4,4,1,-5,5,1)
     call prova(-4,4,1,728,738,1)
  enddo
  print *,'ok'
contains
  subroutine prova(f1,f2,fs,i1,i2,is)
    integer, intent(in) :: f1,f2,fs,i1,i2,is
    real :: s,s0,s1
    integer :: i,f,ib0,if0,ib1,if1
    s0=-99.; ib0=-1; if0=0
    do f=f1,f2,fs
       do i=i1,i2,is
          call sync4d(cd,i,tw(:,f),1,s)
          if(s.gt.s0) then
             s0=s; ib0=i; if0=f
          endif
       enddo
    enddo
    s1=-99.; ib1=-1; if1=0
    call nbm_sync4d_grid(cd,tw,f1,f2,fs,i1,i2,is,s1,ib1,if1)
    if(ib0.ne.ib1 .or. if0.ne.if1 .or. abs(s1-s0).gt.1.e-5*s0) then
       print *,'KO',i1,i2,is,ib0,ib1,if0,if1,s0,s1
       error stop 1
    endif
  end subroutine prova
end program test_nbm_ft4_grid
