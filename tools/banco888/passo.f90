! Voci 888, 909, 911, 763: il solo passaggio a fase seguita sull'audio rimasto dopo la beta8, salvato una volta (banco).
!   passo <elenco di file .res> ; variabili: FP_SYNC FP_NSYNC FP_ROUNDS FP_OSD FP_MARG FP_MAXC FP_UNSAT
! .res: residuo (180000 real), numero di righe, righe (37 caratteri). Una riga JSON per file, come giro.ps1.
program passo
  use nbm_ft8_phase_pass
  use packjt77, only: pack77_state
  use ft8_codec_context, only: get_ft8_codec_state
  implicit none
  character(len=300) :: elenco,f
  character(len=37) :: known(300)
  real, allocatable :: dd(:)
  integer :: n,ios,i,nl,k
  integer*2 :: head(22)
  integer*2, allocatable :: iw(:)
  real :: t0,t1
  type(fp_line) :: lines(FP_MAXNEW)
  type(pack77_state), pointer :: codec
  allocate(dd(180000),iw(180000))
  codec => get_ft8_codec_state()
  call ev('FP_SYNC',fp_syncmin); call ev('FP_MARG',fp_minmargin)
  call ei('FP_NSYNC',fp_minnsync); call ei('FP_ROUNDS',fp_rounds); call ei('FP_OSD',fp_osd); call ei('FP_MAXC',fp_maxcand)
  call ei('FP_KEFF',fp_keff); call ei('FP_DEEP',fp_ndeep); call ei('FP_UNSAT',fp_maxunsat)
  call get_command_argument(1,elenco)
  open(10,file=trim(elenco),status='old')
  do
     read(10,'(a)',iostat=ios) f
     if(ios.ne.0) exit
     open(11,file=trim(f),access='stream',form='unformatted',status='old')
     n=0
     if(index(f,'.wav').gt.0) then
        read(11) head,iw      ! audio grezzo, per i segnali singoli
        dd=iw
     else
        read(11) dd,n
        read(11) known(1:n)
     endif
     close(11)
     call cpu_time(t0)
     call fp_pass(dd,200,4000,1500,known,n,codec,lines,nl,0.)
     call cpu_time(t1)
     k=index(f,'/',back=.true.)
     write(*,'(a,a,f8.3,2i5)') '#',trim(f(k+1:)),t1-t0,fp_ncand,fp_ntry
     do i=1,nl
        write(*,'(i4,f5.1,i5,1x,a37,f7.1,i4,2i3,f6.2,i4,f7.2)') nint(lines(i)%snr),lines(i)%dt-0.5,nint(lines(i)%freq), &
             lines(i)%msg,lines(i)%margin,lines(i)%nhard,lines(i)%round,lines(i)%iw,lines(i)%sync,lines(i)%nsync,lines(i)%snrs
     enddo
  enddo
contains
  subroutine ev(nome,x)
    character(len=*), intent(in) :: nome
    real, intent(inout) :: x
    character(len=40) :: v
    integer :: st
    call get_environment_variable(nome,v,status=st)
    if(st.eq.0) read(v,*) x
  end subroutine ev
  subroutine ei(nome,x)
    character(len=*), intent(in) :: nome
    integer, intent(inout) :: x
    character(len=40) :: v
    integer :: st
    call get_environment_variable(nome,v,status=st)
    if(st.eq.0) read(v,*) x
  end subroutine ei
end program passo
