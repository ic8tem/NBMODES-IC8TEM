! Voce 914: banco del confronto diretto con le risposte del DX.
!   risposte <elenco>              ogni riga: file|hz|mio|dx|etichetta     (file .res del banco 888 o .wav), in ordine di file
!   risposte sim <n> <seme>        segnali fatti qui: per ogni livello e canale, letti da questo confronto, dalla a8 (locatore
!                                  noto) e dal passaggio a fase seguita
!   risposte rumore <n> <seme>     solo rumore
! Uscita: una riga per prova con forza, stacco, S/N, Hz, ritardo, messaggio.
program risposte
  use nbm_ft8_dxlist
  use nbm_ft8_phase_pass
  use ft8_decode, only: ft8_a8d
  use packjt77, only: pack77_state
  use ft8_codec_context, only: get_ft8_codec_state
  implicit none
  integer, parameter :: NMAX=180000,NW=79*1920
  type(pack77_state), pointer :: codec
  character(len=300) :: arg,linea,f,prima,et
  character(len=12) :: mio,dx
  real, allocatable :: dd(:)
  integer*2 :: head(22)
  integer*2, allocatable :: iw(:)
  type(dx_result) :: r
  integer :: ios,n,seme,p1,p2,p3,p4,nf
  real :: hz,t0,t1
  allocate(dd(NMAX),iw(NMAX))
  codec => get_ft8_codec_state()
  call get_environment_variable('DX_PROVE',arg,status=ios)
  if(ios.eq.0) read(arg,*) dx_prove
  call get_environment_variable('DX_COLPO',arg,status=ios)
  if(ios.eq.0) read(arg,*) dx_colpo
  call get_command_argument(1,arg)
  if(arg.eq.'sim' .or. arg.eq.'rumore') then
     call get_command_argument(2,linea); read(linea,*) n
     call get_command_argument(3,linea); read(linea,*) seme
     call semina(seme)
     if(arg.eq.'sim') call sim(n)
     if(arg.eq.'rumore') call rumore(n)
     stop
  endif
  open(10,file=trim(arg),status='old')
  prima=' '
  do
     read(10,'(a)',iostat=ios) linea
     if(ios.ne.0) exit
     p1=index(linea,'|'); p2=p1+index(linea(p1+1:),'|'); p3=p2+index(linea(p2+1:),'|'); p4=p3+index(linea(p3+1:),'|')
     f=linea(1:p1-1); read(linea(p1+1:p2-1),*) hz; mio=linea(p2+1:p3-1); dx=linea(p3+1:p4-1); et=linea(p4+1:)
     if(f.ne.prima) then
        open(11,file=trim(f),access='stream',form='unformatted',status='old')
        if(index(f,'.wav').gt.0) then
           read(11) head,iw
           dd=iw
        else
           read(11) dd
        endif
        close(11)
        prima=f
     endif
     nf=nint(hz)
     call cpu_time(t0)
     call dx_compare(dd,nf,mio,dx,codec,r)
     call cpu_time(t1)
     write(*,'(f7.1,f7.1,f6.1,f8.1,f6.2,f7.3,f7.4,i2,a,a37,a,a)') r%forza,r%stacco,r%snr,r%freq,r%dt-0.5,t1-t0,r%potenza,r%posto,'|',r%msg,'|',trim(et)
  enddo
contains
  subroutine semina(k)
    integer, intent(in) :: k
    integer, allocatable :: s(:)
    integer :: m,i
    call random_seed(size=m); allocate(s(m))
    s=[(k*7919+i*104729,i=1,m)]
    call random_seed(put=s)
  end subroutine semina

  subroutine fondo()
    integer :: k
    real :: u,v
    do k=1,NMAX,2
       call random_number(u); call random_number(v)
       u=100.*sqrt(-2.*log(1.-u))
       dd(k)=u*cos(6.2831853*v); dd(k+1)=u*sin(6.2831853*v)
    enddo
  end subroutine fondo

  subroutine rumore(n)
    integer, intent(in) :: n
    integer :: i,j
    character(len=12) :: d(4)
    d=[character(len=12) :: 'JA1XYZ','VK9DX','PJ4/K1ABC','K1ABC/P']
    do i=1,n
       call fondo()
       do j=1,8
          mio='IC8TEM'; dx=d(mod(j,4)+1)
          call cpu_time(t0)
          call dx_compare(dd,300*j+100,mio,dx,codec,r)
          call cpu_time(t1)
          write(*,'(f7.1,f7.1,f6.1,f8.1,f6.2,f7.3,f7.4,i2,a,a37,a)') r%forza,r%stacco,r%snr,r%freq,r%dt-0.5,t1-t0,r%potenza,r%posto,'|',r%msg,'|rumore'
       enddo
    enddo
  end subroutine rumore

! canale 1: rumore bianco; canale 2: evanescenza alla Rayleigh, 0,5 Hz di larghezza
  subroutine sim(n)
    integer, intent(in) :: n
    character(len=37) :: m(6),sent
    character(len=12) :: mycall,dxcall
    character(len=6) :: grid
    character(len=37) :: known(1),mb
    type(fp_line) :: lines(FP_MAXNEW)
    complex, allocatable :: cw(:)
    real, allocatable :: d2(:)
    real :: snr,amp,f,xj,fb,xs,pl,xdt,u,fa(16),ph(16),x,y,t
    complex :: g
    integer :: i,lv,can,itone(79),i3,n3,k,nl,j,q,a8,fp,off,nfq
    integer*1 :: bits(77)
    allocate(cw(NW),d2(NMAX))
    m=[character(len=37) :: 'IC8TEM JA1XYZ -15','IC8TEM JA1XYZ R-18','IC8TEM JA1XYZ RR73','IC8TEM JA1XYZ 73','IC8TEM JA1XYZ RRR', &
         'IC8TEM JA1XYZ -07']
    known=' '
    do can=1,2
       do lv=-20,-29,-1
          if(can.eq.2) then
             if(lv.gt.-20 .or. mod(lv,2).ne.0) cycle
          endif
          do i=1,n
             call fondo()
             i3=-1; n3=-1
             call genft8(m(mod(i,6)+1),i3,n3,sent,bits,itone)
             call random_number(u); f=700.+1500.*u
             call random_number(u); off=6000+nint((u-0.3)*12000.)
             call gen_ft8wave(itone,79,1920,2.0,12000.0,f,cw,xj,1,NW)
             snr=lv
             amp=100.*sqrt(2.*2500./6000.*10.**(snr/10.))
             if(can.eq.2) then
                do q=1,16
                   call random_number(x); call random_number(y)
                   fa(q)=0.25*sqrt(-2.*log(1.-x))*cos(6.2831853*y)
                   call random_number(x); ph(q)=6.2831853*x
                enddo
             endif
             g=1.
             do k=1,NW
                if(can.eq.2 .and. mod(k,240).eq.1) then
                   t=k/12000.; g=0.
                   do q=1,16
                      g=g+cmplx(cos(6.2831853*fa(q)*t+ph(q)),sin(6.2831853*fa(q)*t+ph(q)))/4.
                   enddo
                endif
                j=off+k
                if(j.ge.1 .and. j.le.NMAX) dd(j)=dd(j)+amp*real(cw(k)*g)
             enddo
             call random_number(u); nfq=nint(f+6.*(u-0.5))
             mio='IC8TEM'; dx='JA1XYZ'
             call dx_compare(dd,nfq,mio,dx,codec,r)
             mycall=mio; dxcall=dx; grid='PM95'; fb=nfq
             d2=dd
             call ft8_a8d(d2,mycall,dxcall,grid,fb,xdt,x,xs,pl,mb,0)
             a8=0
             if(mb.ne.' ') a8=merge(1,-1,mb.eq.sent)
             if(pl.lt.-147. .and. a8.ne.0) a8=a8*2      ! «?»
             d2=dd
             call fp_pass(d2,200,4000,1500,known,0,codec,lines,nl,0.)
             fp=0
             do j=1,nl
                if(lines(j)%msg.eq.sent .and. .not.lines(j)%limite) fp=1
             enddo
             write(*,'(f7.1,f7.1,f6.1,f8.1,f6.2,f7.3,f7.4,i2,a,a37,a,i2,i4,3i3)') r%forza,r%stacco,r%snr,r%freq-f,  &
                  r%dt-off/12000.,0.,r%potenza,r%posto,'|',r%msg,'|sim ',can,lv,merge(1,0,r%msg.eq.sent),a8,fp
          enddo
       enddo
    enddo
  end subroutine sim
end program risposte
