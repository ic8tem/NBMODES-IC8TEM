! NBMODES-IC8TEM (G3, display meteor scatter stile MSHV): decodifica MSK144 della zona cliccata
! su un ping. Clic sinistro = finestra stretta, clic destro = finestra doppia: mskrtd (lo stesso
! decoder in tempo reale di hspec) su finestre di 7168 campioni a passi di mezzo blocco che
! coprono [t0, t1], profondita' piena. Restituisce fino a 20 righe nel formato di mskrtd.
subroutine nbm_msk144_pick(id2,npts,t0,t1,nutc0,ntol,nrxfreq,ndepth,pcoeffs,      &
     mycall,hiscall,datadir,lines,nlines)
  use nbm_mskavg, only: nbm_msk_pick_call
  use nbm_mskmobile, only: nbm_msk_mobile_line   ! voce 828
  use nbm_mskunder, only: nbm_msk_under_line     ! voce 902
  integer*2 id2(npts)
  integer npts,nutc0,ntol,nrxfreq,ndepth,nlines
  real t0,t1
  real*8 pcoeffs(5)
  character*(*) mycall,hiscall,datadir
  character*80 lines(20)
  character*80 line0
  logical*1 bshmsg,btrain,bswl
  integer k,ka,kb,i
  real tsec
  logical dupe
! IC8TEM-Claude (29/12, voce 828): le righe della fase mobile vanno in coda a quelle di oggi e solo se il messaggio e' nuovo.
! Portano una «m» nella colonna 80, dopo la fine del testo (char(0)): il display MS le riconosce
  character*80 more(20)
  integer nmore,mob
  character*80 line1

  nlines=0
  nmore=0
  bshmsg=.true.
  btrain=.false.
  bswl=.false.
  ka=max(7168,int(t0*12000.0)+1792)
  ka=896*(ka/896)
  kb=min(npts,int(t1*12000.0)+7168)
  do k=ka,kb,1792
     if(k.lt.7168 .or. k.gt.npts) cycle
     if(sum(abs(int(id2(k-7167:k)))).eq.0) cycle
     tsec=(k-7168)/12000.0
     line0(1:1)=char(0)
! IC8TEM-Claude (9/12, voce 96): il clic gira in un thread a parte mentre hspec chiama mskrtd sul periodo in
! corso. Senza lock le due chiamate si mescolavano (cdat e' 'save'): uscivano righe del periodo nuovo con l'ora
! di quello cliccato (log di IC8FAX del 9/12, «161630 CQ IK8IUQ» che stava nel periodo 161700). Lock per finestra,
! non per tutto il clic: il tempo reale aspetta al piu' una chiamata. nbm_msk_pick_call = stato in copia.
     call nbm_mskrtd_lock()
     nbm_msk_pick_call=1
     call mskrtd(id2(k-7167:k),nutc0,tsec,ntol,nrxfreq,ndepth,mycall,hiscall,   &
          bshmsg,btrain,pcoeffs,bswl,datadir,line0)
     nbm_msk_pick_call=0
     mob=nbm_msk_mobile_line
     line1=nbm_msk_under_line   ! voce 902: in coda, come le righe della fase mobile
     call nbm_mskrtd_unlock()
     if(line1(1:1).ne.char(0) .and. nmore.lt.20) then
        nmore=nmore+1
        more(nmore)=line1
     endif
     if(line0(1:1).eq.char(0)) cycle
     if(mob.ne.0) then
        if(nmore.lt.20) then
           nmore=nmore+1
           more(nmore)=line0
           more(nmore)(80:80)=merge('a','m',mob.eq.2)   ! voce 900: «a» = letta coi due nominativi noti
        endif
        cycle
     endif
     dupe=.false.
     do i=1,nlines
        if(lines(i)(26:62).eq.line0(26:62)) dupe=.true.
     enddo
     if(dupe .or. nlines.ge.20) cycle
     nlines=nlines+1
     lines(nlines)=line0
  enddo
  do k=1,nmore
     dupe=.false.
     do i=1,nlines
        if(lines(i)(25:61).eq.more(k)(25:61)) dupe=.true.
     enddo
     if(dupe .or. nlines.ge.20) cycle
     nlines=nlines+1
     lines(nlines)=more(k)
     if(lines(nlines)(80:80).ne.'a') lines(nlines)(80:80)='m'
  enddo
end subroutine nbm_msk144_pick
