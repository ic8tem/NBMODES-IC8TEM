! IC8TEM-Claude (23/12, voce 676): JT65 deep search without a DX call finds an EME station whose callsign lies
! after the first 10000 entries of an alphabetical CALL3.TXT, thanks to CALL3-EME.txt.
! With an argument (a folder holding a real CALL3.TXT) it only measures time and list sizes.
program test_jt65_eme_calls
  use jt65_host_support, only: load_jt65_calls
  use jt65_mod, only: fallback_workspace
  use prog_args, only: data_dir
  use packjt, only: packmsg
  implicit none
  interface
     subroutine hint65(s3,mrs,mrs2,nadd,nflip,mycall,hiscall,hisgrid,qual,decoded)
       real :: s3(64,63)
       integer :: mrs(63),mrs2(63),nadd,nflip
       character(len=6) :: mycall,hiscall,hisgrid
       real :: qual
       character(len=22) :: decoded
     end subroutine
  end interface
  character(len=12), allocatable :: calls(:)
  character(len=4), allocatable :: grids(:)
  character(len=22) :: decoded
  integer :: unit,i,j,ios

  if(command_argument_count()>0) then
     call get_command_argument(1,data_dir)
     call measure()
     stop
  endif

  data_dir='.'
  open(newunit=unit,file='CALL3-EME.txt',status='replace')
  close(unit,status='delete')
  open(newunit=unit,file='CALL3.TXT',status='replace')
  write(unit,'(a)') '// CALL3 finto, in ordine alfabetico'
  do i=1,20000
     write(unit,'(a,i0,3a1,a)') 'A',mod(i,10),(achar(65+mod(i/26**j/10,26)),j=0,2),',JN70CN,,,'
  enddo
  write(unit,'(a)') 'W7GJ,DN27UB,,,'
  close(unit)

  call search(decoded)
  if(size(calls)/=10000) error stop 'without the EME list: 10000 entries, as before'
  if(decoded/=' ') error stop 'W7GJ cannot be known without the EME list'

  open(newunit=unit,file='CALL3-EME.txt',status='replace')
  write(unit,'(a)') '// elenco EME'
  write(unit,'(a)') 'DK5EW,JN48MB,,,'
  write(unit,'(a)') 'W7GJ,DN27UB,,,'
  close(unit)
  call search(decoded)
  if(size(calls)/=10000) error stop 'never more than 10000 entries'
  if(calls(1)/='DK5EW'.or.grids(2)/='DN27') error stop 'EME callsigns come first'
  if(calls(3)(:1)/='A') error stop 'CALL3.TXT fills the rest'
  if(decoded/='CQ W7GJ DN27') error stop 'deep search must find W7GJ'

  open(newunit=unit,file='CALL3.TXT',status='old',iostat=ios)
  if(ios==0) close(unit,status='delete')
  call search(decoded)
  if(size(calls)/=2.or.decoded/='CQ W7GJ DN27') error stop 'EME list alone'
  open(newunit=unit,file='CALL3-EME.txt',status='old')
  close(unit,status='delete')
  call search(decoded)
  if(size(calls)/=0) error stop 'no files, no callsigns'
  print '(a)','PASS'

contains

  ! Loads the lists as the decoder does, then searches a weak CQ from W7GJ.
  subroutine search(text)
    character(len=22), intent(out) :: text
    real :: s3(64,63),qual
    integer :: mrs(63),mrs2(63)

    call load_jt65_calls(calls,grids)
    fallback_workspace%calls=calls
    fallback_workspace%grids=grids
    fallback_workspace%call_revision=fallback_workspace%call_revision+1
    call weak_signal(s3,mrs,mrs2)
    call hint65(s3,mrs,mrs2,1,1,'IC8TEM','      ','      ',qual,text)
  end subroutine search

  ! Noise plus the codeword at a level where many symbols have a stronger wrong tone.
  subroutine weak_signal(s3,mrs,mrs2)
    real, intent(out) :: s3(64,63)
    integer, intent(out) :: mrs(63),mrs2(63)
    character(len=22) :: msg
    integer :: dgen(12),sym(63),itype,iz,k,state
    real :: column(64)

    msg='CQ W7GJ DN27'
    call fmtmsg(msg,iz)
    call packmsg(msg,dgen,itype)
    call rs_encode(dgen,sym)
    call interleave63(sym,1)
    call graycode(sym,63,1,sym)
    state=4711
    do k=1,63
       do i=1,64
          state=mod(state*1103+12345,65536)
          s3(i,k)=-log((state+1.)/65537.)
       enddo
       s3(sym(k)+1,k)=s3(sym(k)+1,k)+3.
       column=s3(:,k)
       mrs(k)=maxloc(column,1)-1
       column(mrs(k)+1)=-1.
       mrs2(k)=maxloc(column,1)-1
    enddo
  end subroutine weak_signal

  subroutine measure()
    real :: s3(64,63),qual,t0,t1,t2,t3
    integer :: mrs(63),mrs2(63)
    call cpu_time(t0)
    call load_jt65_calls(calls,grids)
    call cpu_time(t1)
    fallback_workspace%calls=calls
    fallback_workspace%grids=grids
    fallback_workspace%call_revision=fallback_workspace%call_revision+1
    call weak_signal(s3,mrs,mrs2)
    call hint65(s3,mrs,mrs2,1,1,'IC8TEM','      ','      ',qual,decoded)
    call cpu_time(t2)
    call hint65(s3,mrs,mrs2,1,1,'IC8TEM','      ','      ',qual,decoded)
    call cpu_time(t3)
    print '(a,i0,2a)','nominativi ',size(calls),', ultimo ',calls(size(calls))
    print '(3(a,f8.4),a,f7.2,2a)','lettura ',t1-t0,' s, prima ricerca ',t2-t1,' s, le altre ',t3-t2,' s, MB messaggi ', &
         (size(fallback_workspace%symbols2)+22.*size(fallback_workspace%messages))/1e6,' trovato: ',decoded
  end subroutine measure
end program test_jt65_eme_calls
