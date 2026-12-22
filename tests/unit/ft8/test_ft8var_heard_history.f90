! IC8TEM-Claude (22/12, voce 577): la casella «AP storico» (params%nhint, lheardhistory) comanda il messaggio sentito nel
! periodo pari o dispari prima: accesa come sempre, spenta niente, riaccesa riparte dalla stessa tabella.
program test_ft8var_heard_history
  use ft8_mod1, only: even,odd,lheardhistory,prepare_ft8_hint_history,get_ft8_period_hint,ft8_period_hint
  implicit none
  type(ft8_period_hint) :: hint

  if(.not.lheardhistory) error stop 'AP history must be on by default'
  odd%lstate=.false.
  even%lstate=.false.
  even(7)%freq=1234.0
  even(7)%dt=0.3
  even(7)%msg='CQ K1ABC FN42'
  even(7)%lstate=.true.
  call prepare_ft8_hint_history(30)

  call get_ft8_period_hint(.true.,.false.,1235.0,0.35,hint)
  if(.not.hint%valid .or. .not.hint%cq .or. hint%message.ne.'CQ K1ABC FN42') error stop 'on: message heard before not found'

  lheardhistory=.false.
  call get_ft8_period_hint(.true.,.false.,1235.0,0.35,hint)
  if(hint%valid .or. hint%cq .or. hint%message.ne.' ') error stop 'off: the hint must be empty'

  lheardhistory=.true.
  call get_ft8_period_hint(.true.,.false.,1235.0,0.35,hint)
  if(.not.hint%valid) error stop 'on again: the table must still be there'
  call get_ft8_period_hint(.false.,.true.,1235.0,0.35,hint)
  if(hint%valid) error stop 'the other parity has no message'
  print '(a)','AP history: ok'
end program test_ft8var_heard_history
