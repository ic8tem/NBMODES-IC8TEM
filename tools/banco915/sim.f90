! Voce 915: punteggio del confronto con un CQ dell'elenco («CQ IK0NHT JN61») quando nell'audio c'e' altro. Segnali fatti qui.
!   sim <caso> <prove> <seme> <dB> [fading]
! casi: giusto | altra (CQ di un'altra stazione) | simile (una lettera diversa, stesso locatore) | qso (la stessa stazione, altro
! messaggio) | rumore | portante | nome (stesso nominativo, altro locatore)
program sim
  use nbm_ft8_recent_cq
  use packjt77, only: pack77_state
  use ft8_codec_context, only: get_ft8_codec_state
  implicit none
  integer, parameter :: NMAX=180000,NW=79*1920
  character(len=20) :: caso,a
  character(len=37) :: m,sent
  character(len=1) :: c1
  real, allocatable :: dd(:),wave(:),sc(:)
  real :: db,f,amp,sbase(1920),cand(3,1000),x,fad,dt,z(4),env
  complex :: xj
  integer :: n,i,k,seme,i3,n3,itone(79),ncand,maxc,ns,j,i0
  integer*1 :: bits(77)
  integer, allocatable :: seed(:)
  logical :: newdat
  type(rq_entry) :: e
  type(rq_line) :: r
  type(pack77_state), pointer :: codec
  allocate(dd(NMAX),wave(NW))
  codec => get_ft8_codec_state()
  call get_command_argument(1,caso)
  call get_command_argument(2,a); read(a,*) n
  call get_command_argument(3,a); read(a,*) seme
  call get_command_argument(4,a); read(a,*) db
  fad=0.; call get_command_argument(5,a); if(a.ne.' ') read(a,*) fad
  call random_seed(size=ns); allocate(seed(ns)); seed=915+seme*7919; call random_seed(put=seed)
  allocate(sc(n))
  do i=1,n
     do k=1,NMAX,2
        call random_number(x); f=100.*sqrt(-2.*log(1.-x)); call random_number(x)
        dd(k)=f*cos(6.2831853*x); dd(k+1)=f*sin(6.2831853*x)
     enddo
     e%msg='CQ IK0NHT JN61'
     call random_number(x); f=500.+2500.*x
     call random_number(x); dt=x*0.4-0.1
     select case(caso)
     case('giusto'); m=e%msg
     case('nome');   m='CQ IK0NHT JN'//achar(48+mod(i,6))//achar(48+mod(i*7,10))
     case('simile'); c1=achar(65+mod(i*7,26)); if(c1.eq.'T') c1='X'; m='CQ IK0NH'//c1//' JN61'
     case('qso');    m='DL'//achar(48+mod(i,10))//'ABC IK0NHT -1'//achar(48+mod(i,7)); if(mod(i,3).eq.0) m='K1ABC IK0NHT RR73'
     case default;   m='CQ '//achar(65+mod(i*5,26))//achar(65+mod(i*11,26))//achar(48+mod(i,10))//achar(65+mod(i*3,26))//  &
                       achar(65+mod(i*17,26))//' '//achar(65+mod(i,18))//achar(65+mod(i*5,18))//achar(48+mod(i*3,10))//achar(48+mod(i*7,10))
     end select
     i3=-1; n3=-1
     call genft8(m,i3,n3,sent,bits,itone)
     if(caso.eq.'portante') itone=3
     call gen_ft8wave(itone,79,1920,2.0,12000.0,f,xj,wave,0,NW)
     amp=100.*sqrt(2.*2500./6000.*10.**(0.1*db))
     if(caso.eq.'rumore') amp=0.
     call random_number(z)
     i0=6000+nint(dt*12000.)
     do j=1,NW
        env=1.
        if(fad.gt.0.) env=sqrt(max(0.,1.+0.9*sin(6.2831853*(z(1)+fad*j/12000.))))
        dd(i0+j)=dd(i0+j)+amp*env*wave(j)
     enddo
     call random_number(z)
     e%freq=nint(f+4.*z(1)-2.); e%dt=0.1*nint(10.*(dt+0.1*z(2)-0.05))
     maxc=1000
     if(i.eq.1) call sync8(dd,NMAX,200,4000,1.3,1500,maxc,cand,ncand,sbase)
     newdat=.true.
     call rq_try(dd,newdat,e,sbase,codec,r)
     sc(i)=r%score
     if(caso.eq.'giusto' .and. (abs(r%freq-f).gt.1.5 .or. abs(r%dt-0.5-dt).gt.0.04) .and. r%score.gt.12.) write(*,'(a,4f8.2)') 'fuori posto',f,r%freq,dt,r%score
  enddo
  write(*,'(a8,f6.1,f5.2,i6,a,f8.2,a,9i6)') caso,db,fad,n,' max',maxval(sc),'  >=0,5,8,10,12,15,20,25,30:',(count(sc.ge.x5(k)),k=1,9)
contains
  real function x5(k)
    integer, intent(in) :: k
    real, parameter :: t(9)=(/0.,5.,8.,10.,12.,15.,20.,25.,30./)
    x5=t(k)
  end function x5
end program sim
