! NBMODES-IC8TEM - voce 9e (8/12, IC8TEM: interruttore, di serie acceso): somma delle trame MSK144 dentro lo
! stesso ping. Acceso (nbm_msk_single=0) = come WSJT-X: msk144spd/msk40spd provano anche le medie di 2-3 trame,
! mskrtd quelle di 4/5/7 trame in Normale/Profonda. Spento (nbm_msk_single=1) = solo trame singole.
! Fra un ping e l'altro e fra un periodo e l'altro non c'e' mai media in nessuno dei due casi.
! Solo ricezione: il protocollo in aria non cambia.
module nbm_mskavg
  integer :: nbm_msk_single=0
  ! voce 96 (9/12): 1 mentre nbm_msk144_pick chiama mskrtd (clic del display MS): mskrtd lavora su una copia
  ! dello stato del tempo reale. Si legge e si scrive solo con il lock di nbm_mskrtd_lock.c tenuto.
  integer :: nbm_msk_pick_call=0
end module nbm_mskavg

subroutine nbm_msk_set_single(n)
  use nbm_mskavg
  integer n
  nbm_msk_single=0
  if(n.ne.0) nbm_msk_single=1
end subroutine nbm_msk_set_single
