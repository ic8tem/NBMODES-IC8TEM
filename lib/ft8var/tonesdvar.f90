subroutine tonesdvar(msgd,lcq,nthr,knowledge)
! IC8TEM-Claude (16/12, voce 439, revisione 1.0): nthr = thread del chiamante; i modelli vanno nella sua copia

  use packjt77, only: pack77_state
  use ft8_codec_context, only: get_ft8_codec_state
  use ft8var_codec_context, only: genft8sdvar_for_state

  use ft8_mod1, only : csyncsd,csyncsdcq,itone76,idtone76,msgsd76, &
       idtone76_valid,csyncsd_valid,csyncsdcq_valid
  complex, allocatable :: csig0(:)
  character, intent(in) :: msgd*37
  character msg37*37,msgsent37*37,c1*14,c2*14,grid*6
  character*4 rpt(75)
  integer itone(79),itone1(79)
  integer*1 msgbits(77)
  logical(1), intent(in) :: lcq
  integer, intent(in) :: nthr
  logical(1) lgrid,lr73,valid_first
  type(pack77_state), target, optional, intent(inout) :: knowledge
  type(pack77_state), pointer :: codec

  data rpt/'+09 ','+08 ','+07 ','+06 ','+05 ','+04 ','+03 ','+02 ','+01 ','+00 ', &
           '-01 ','-02 ','-03 ','-04 ','-05 ','-06 ','-07 ','-08 ','-09 ','-10 ', &
           '-11 ','-12 ','-13 ','-14 ','-15 ','-16 ','-17 ','-18 ','-19 ','-20 ', &
           '-21 ','-22 ','-23 ','-24 ','-25 ','-26 ','R+09','R+08','R+07','R+06', &
           'R+05','R+04','R+03','R+02','R+01','R+00','R-01','R-02','R-03','R-04', &
           'R-05','R-06','R-07','R-08','R-09','R-10','R-11','R-12','R-13','R-14', &
           'R-15','R-16','R-17','R-18','R-19','R-20','R-21','R-22','R-23','R-24', &
           'R-25','R-26','RRR ','RR73','73  '/

! taken from ft8_mod1
!    integer itone76(76,79),idtone76(76,58)
!    character*37 msgsd76(76)
!    complex csyncsd(0:18,32),csyncsdcq(0:71,32)

  codec => get_ft8_codec_state()
  if(present(knowledge)) codec => knowledge
  lgrid=.false.; lr73=.false.
  valid_first=.false.
  idtone76(1:76,1:58,nthr)=0
  itone76(1:76,1:79,nthr)=0
  idtone76_valid(1:76,nthr)=.false.
  if(lcq) then
    csyncsdcq_valid(nthr)=.false.
  else
    csyncsd_valid(nthr)=.false.
  endif

  if(lcq) then
    msg37=msgd
    i3=-1; n3=-1
! IC8TEM-Claude (16/12, voce 439, revisione 1.2): per i CQ i modelli si confrontano in ft8mfcqvar/ft8sdvar/ft8sd1var,
! che non accettano gli hash ne' i3=4: come prima di efd311439 qui niente allow_hashed, cosi' per un CQ i3=4
! non si genera una forma d'onda che nessuno usa
    call genft8sdvar_for_state(codec,msg37,i3,n3,msgsent37,msgbits,itone)
    if(i3.lt.0) return
  else
    c1=' '; c2=' '
    ispc1=index(msgd,' '); ispc2=index(msgd((ispc1+1):),' ')+ispc1; ispc3=index(msgd((ispc2+1):),' ')+ispc2;
! IC8TEM-Claude (15/12, call composti senza DX call): '<' + 11 caratteri + '>' = 13, non entrava in c1/c2 da 12
    if(len(msgd(1:ispc1-1)).le.14 .and. len(msgd(ispc1+1:ispc2-1)).le.14) then
      c1=msgd(1:ispc1-1); c2=msgd(ispc1+1:ispc2-1)
    endif
    if(index(msgd,' RR73').gt.0 .or. index(msgd,' 73').gt.0) lr73=.true.
    if(.not.lr73 .and. (ispc3-ispc2).eq.5 .and. msgd(ispc2+1:ispc2+2).ne.'R+' .and. msgd(ispc2+1:ispc2+2).ne.'R-') &
      lgrid=.true.
    if(lgrid) then; grid=msgd(ispc2+1:ispc3-1); if(len_trim(grid).ne.4) grid='AA00'
    else; grid='AA00'
    endif
    do i=1,75
      msg37='                                     '
      msg37=trim(c1)//' '//trim(c2)//' '//trim(rpt(i))
      msgsd76(i,nthr)=msg37
      i3=-1; n3=-1
      call genft8sdvar_for_state(codec,msg37,i3,n3,msgsent37,msgbits,itone,allow_hashed=.true.)
      if(i3.lt.0) cycle
! IC8TEM-Claude (15/12, call composti senza DX call): il riferimento di sincronismo e' il primo modello valido,
! non per forza '+09' (con un nominativo non standard alcune righe non sono codificabili e restano escluse)
      if(.not.valid_first) then
        itone1=itone
        valid_first=.true.
      endif
      idtone76(i,1:29,nthr)=itone(8:36)
      idtone76(i,30:58,nthr)=itone(44:72)
      itone76(i,1:79,nthr)=itone(1:79)
      idtone76_valid(i,nthr)=.true.
    enddo
      msg37='                                     '
      msg37=trim(c1)//' '//trim(c2)//' '//trim(grid)
      msgsd76(76,nthr)=msg37
      i3=-1; n3=-1
      call genft8sdvar_for_state(codec,msg37,i3,n3,msgsent37,msgbits,itone,allow_hashed=.true.)
      if(i3.ge.0) then
        idtone76(76,1:29,nthr)=itone(8:36)
        idtone76(76,30:58,nthr)=itone(44:72)
        itone76(76,1:79,nthr)=itone(1:79)
        idtone76_valid(76,nthr)=.true.
      endif
  endif

  if(.not.lcq .and. .not.valid_first) return
  allocate(csig0(151680))
  m=13441 ! 7*1920+1
  if(lcq) then
    call gen_ft8wavevar(itone,79,1920,2.0,12000.0,0.0,csig0,xjunk,1,151680)
    do i=0,57
      if(i.eq.29) m=m+13440
      do j=1,32; csyncsdcq(i,j,nthr)=csig0(m); m=m+60; enddo
    enddo
    csyncsdcq_valid(nthr)=.true.
  else
    call gen_ft8wavevar(itone1,79,1920,2.0,12000.0,0.0,csig0,xjunk,1,151680)
    do i=0,18
      do j=1,32; csyncsd(i,j,nthr)=csig0(m); m=m+60; enddo
    enddo
    csyncsd_valid(nthr)=.true.
  endif
 
  return
end subroutine tonesdvar
