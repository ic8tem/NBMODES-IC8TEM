subroutine echo_snr(sa,sb,fspread,blue,red,snrdb,db_err,fpeak,snr_detect)

  parameter (NZ=4096)
  real sa(NZ)
  real sb(NZ)
  real blue(NZ)
  real red(NZ)
  integer ipkv(1)
  equivalence (ipk,ipkv)

  df=12000.0/32768.0
  wh=0.5*fspread+10.0
  i1=nint((1500.0 - 2.0*wh)/df) - 2048
  i2=nint((1500.0 - wh)/df) - 2048
  i3=nint((1500.0 + wh)/df) - 2048
  i4=nint((1500.0 + 2.0*wh)/df) - 2048

  blue=0.
  red=0.
  snrdb=-99.
  db_err=1.8
  fpeak=0.
  snr_detect=0.
  baseline=(sum(sb(i1:i2-1)) + sum(sb(i3+1:i4)))/(i2+i4-i1-i3)
  if(.not.(baseline.gt.0.)) return
  blue=sa/baseline
  red=sb/baseline
  psig=sum(red(i2:i3)-1.0)
  pnoise_2500 = 2500.0/df
  snrdb=db(psig/pnoise_2500)

  smax=0.
  ipk=2048
  mh=max(1,nint(0.2*fspread/df))
  do i=i2,i3
     ssum=sum(red(i-mh:i+mh))
     if(ssum.gt.smax) then
        smax=ssum
        ipk=i
     endif
  enddo
  fpeak=ipk*df - 750.0

  call averms(red(i1:i2-1),i2-i1,-1,ave1,rms1)
  call averms(red(i3+1:i4),i4-i3,-1,ave2,rms2)
  perr=0.707*(rms1+rms2)*sqrt(float(i2-i1+i4-i3))
  if(perr.gt.0.) snr_detect=psig/perr
  db_err=0.8
  if(snrdb.lt.-10.0) db_err=0.8
  if(snrdb.lt.-11.0) db_err=0.9
  if(snrdb.lt.-12.0) db_err=1.0
  if(snrdb.lt.-13.0) db_err=1.1
  if(snrdb.lt.-14.0) db_err=1.2
  if(snrdb.lt.-15.0) db_err=1.3
  if(snrdb.lt.-16.0) db_err=1.4
  if(snrdb.lt.-17.0) db_err=1.5
  if(snrdb.lt.-18.0) db_err=1.6
  if(snrdb.lt.-19.0) db_err=1.7
  if(snrdb.lt.-20.0) db_err=1.8

  return
end subroutine echo_snr

subroutine echo_snr_strong(sb,sw,fspread,snrdb)

! IC8TEM-Claude (25/12, voce 778): corregge l'SNR degli echi forti.
!   sb      spettro medio senza finestra, come in echo_snr (da' il segnale)
!   sw      lo stesso con la finestra, stesso livello di rumore (da' il rumore)
!   snrdb   in ingresso il valore di echo_snr, in uscita quello corretto
! Il rumore si misura dove lo misura echo_snr. 5 Hz piu' in la' ci sono meno
! code dell'eco, ma con un filtro stretto della radio anche meno rumore, e si
! leggerebbe troppo alto: percio' si scende al massimo di quanto spiegano code
! pari a TAIL della potenza dell'eco, e mai piu' di 5 dB (0.3). Con filtri
! larghi quanto l'eco il valore resta comunque troppo alto, come prima e piu'.
! Se il valore letto e' sotto SLOW dB resta quello di sempre, identico. Da SLOW
! a SHIGH si passa gradualmente dall'uno all'altro.
! Limite: un'eco molto piu' larga di fspread si legge ancora bassa.

  parameter (NZ=4096)
  parameter (SLOW=-12.0,SHIGH=-8.0,TAIL=0.005)
  real sb(NZ)
  real sw(NZ)

  if(.not.(snrdb.gt.SLOW)) return
  df=12000.0/32768.0
  wh=0.5*fspread+10.0
  nh=nint(wh/df)
  n1=nint((wh+5.0)/df)                       !Outer noise: from n1+1 to n1+nh bins
  n2=n1+nh
  ic=2048                                    !1500 Hz
  if(n2.gt.ic-1) return

  base=0.5*(sum(sw(ic-2*nh:ic-nh-1)) + sum(sw(ic+nh+1:ic+2*nh)))/nh
  psig=sum(sb(ic-nh:ic+nh)-base)
  outer=0.5*(sum(sw(ic-n2:ic-n1-1)) + sum(sw(ic+n1+1:ic+n2)))/nh
  if(outer.lt.base) base=max(outer,0.3*base,  &
       base-0.5*TAIL*max(psig,0.0)/nh)
  if(.not.(base.gt.0.)) return
  psig=sum(sb(ic-nh:ic+nh)/base-1.0)
  if(.not.(psig.gt.0.)) return
  snrnew=db(psig/(2500.0/df))
  if(snrnew.le.snrdb) return                 !Leakage only lowers the value
  w=min(1.0,(snrdb-SLOW)/(SHIGH-SLOW))
  snrdb=(1.0-w)*snrdb + w*snrnew

  return
end subroutine echo_snr_strong
