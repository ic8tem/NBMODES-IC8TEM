subroutine plotsave(swide,nw,nh,irow)

  real, dimension(:,:), allocatable :: sw,sw_old
  real swide(0:nw-1)
  integer mw,mh,j,ihead
  data nw0/-1/,nh0/-1/,ihead/0/
  save nw0,nh0,sw,ihead
! IC8TEM-Claude (12/12, voce 397 C9, IC8TEM: «Decodifica più leggera»): sw e' un anello. Prima a ogni riga nuova
! della cascata si spostava giu' tutto l'archivio (2048 x nh reali, qualche MB copiato a riga sui PC con Windows 7);
! ora si scrive solo la riga nuova e si sposta la testa. ihead = colonna fisica della riga logica 0 (la piu'
! recente); la riga logica irow sta in mod(ihead+irow,nh): chi legge riceve gli stessi dati di prima.

  if(irow.eq.-99) then
     if(allocated(sw)) deallocate(sw)
     ihead=0
     go to 900
  endif

  if(nw.ne.nw0 .or. nh.ne.nh0 .or. (.not.allocated(sw))) then
     if(allocated(sw)) then
! Resize: keep the overlapping history instead of blanking the waterfall.
        call move_alloc(sw,sw_old)
        allocate(sw(0:nw-1,0:nh-1))
        sw=0.
        mw=min(nw,nw0)
        mh=min(nh,nh0)
! Le righe logiche 0..mh-1 (le piu' recenti) tornano in ordine nelle colonne 0..mh-1, testa a 0: come prima.
        do j=0,mh-1
           sw(0:mw-1,j)=sw_old(0:mw-1,mod(ihead+j,nh0))
        enddo
        deallocate(sw_old)
     else
        allocate(sw(0:nw-1,0:nh-1))
        sw=0.
     endif
     ihead=0
     nw0=nw
     nh0=nh
  endif
  df=12000.0/16384
! Archivio senza righe (finestra alta pochi pixel): niente da scrivere ne' da leggere (prima: scrittura fuori limiti)
  if(nh.lt.1) go to 900
  if(irow.lt.0) then
! Push a new row of data into sw: la testa sale di una riga e la riga piu' vecchia viene sovrascritta
     ihead=mod(ihead-1+nh,nh)
     sw(0:nw-1,ihead)=swide
  else
! Return the saved "irow" as swide(), for a waterfall replot.
     swide=sw(0:nw-1,mod(ihead+irow,nh))
  endif

900 return
end subroutine plotsave
