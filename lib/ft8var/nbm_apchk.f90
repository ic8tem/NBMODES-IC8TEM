! NBM: modo del controllo di coerenza AP (variabile NBM_APCHK: 0 spento, 1 attivo, 2 attivo con traccia)
integer function nbm_apchk_mode()
  implicit none
  integer, save :: mode = -1
  character(len=8) :: v
  integer :: n, st
  if(mode.lt.0) then
     mode=1
     call get_environment_variable('NBM_APCHK',v,n,st)
     if(st.eq.0 .and. n.gt.0) then
        if(v(1:1).eq.'0') mode=0
        if(v(1:1).eq.'2') mode=2
     endif
  endif
  nbm_apchk_mode=mode
end function nbm_apchk_mode
