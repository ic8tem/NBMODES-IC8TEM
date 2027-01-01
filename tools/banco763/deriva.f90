! Voce 763: banco veloce del recupero della deriva, senza il decoder intero. Per ogni WAV: fase seguita (888) e poi deriva.
!   deriva <elenco di file .wav o .res>    variabili: DP_SYNC DP_MARG DP_MAXC
! Una riga «#file secondi888 secondi763 candidati», poi le righe: sigla 8 o d, dB, DT, Hz, messaggio, margine, deriva.
program deriva
  use nbm_ft8_phase_pass, only: fp_pass,fp_line,FP_MAXNEW
  use nbm_ft8_drift_pass
  use packjt77, only: pack77_state
  use ft8_codec_context, only: get_ft8_codec_state
  implicit none
  character(len=300) :: elenco,f
  character(len=37) :: known(400)
  real, allocatable :: dd(:)
  integer*2 :: head(22)
  integer*2, allocatable :: iw(:)
  integer :: ios,i,n,nl,nd,k
  real :: t0,t1,t2,rates(DP_MAXNEW),x
  character(len=20) :: v
  type(fp_line) :: l8(FP_MAXNEW),ld(DP_MAXNEW)
  type(pack77_state), pointer :: codec
  allocate(dd(180000),iw(180000))
  codec => get_ft8_codec_state()
  call get_environment_variable('DP_SYNC',v,status=ios); if(ios.eq.0) read(v,*) dp_syncmin
  call get_environment_variable('DP_MARG',v,status=ios); if(ios.eq.0) read(v,*) dp_minmargin
  call get_environment_variable('DP_MAXC',v,status=ios); if(ios.eq.0) then; read(v,*) x; dp_maxcand=nint(x); endif
  call get_command_argument(1,elenco)
  open(10,file=trim(elenco),status='old')
  do
     read(10,'(a)',iostat=ios) f
     if(ios.ne.0) exit
     open(11,file=trim(f),access='stream',form='unformatted',status='old')
     n=0
     if(index(f,'.wav').gt.0) then
        read(11) head,iw
        dd=iw
     else
        read(11) dd,n
        read(11) known(1:n)
     endif
     close(11)
     call cpu_time(t0)
     call fp_pass(dd,200,4000,1500,known,n,codec,l8,nl,0.)
     call cpu_time(t1)
     do i=1,nl
        if(l8(i)%limite) cycle
        n=n+1
        known(n)=l8(i)%msg
     enddo
     call dp_pass(dd,200,4000,known,n,codec,ld,rates,nd,0.)
     call cpu_time(t2)
     k=index(f,'/',back=.true.)
     write(*,'(a,a,2f8.3,i5)') '#',trim(f(k+1:)),t1-t0,t2-t1,dp_ncand
     do i=1,nl
        if(.not.l8(i)%limite) write(*,'(a,i4,f5.1,i5,1x,a37,f7.1,f7.2)') '8',nint(l8(i)%snr),l8(i)%dt-0.5,nint(l8(i)%freq),l8(i)%msg,l8(i)%margin,0.
     enddo
     do i=1,nd
        write(*,'(a,i4,f5.1,i5,1x,a37,f7.1,2f7.2)') 'd',nint(ld(i)%snr),ld(i)%dt-0.5,nint(ld(i)%freq),ld(i)%msg,ld(i)%margin,rates(i),ld(i)%sync
     enddo
  enddo
end program deriva
