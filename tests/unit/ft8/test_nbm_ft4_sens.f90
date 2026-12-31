! IC8TEM-Claude (31/12, voce 918, IC8TEM: «motore sensibile più leggero, solo sui segnali più promettenti»): l'elenco dei segnali FT4
! non letti che il motore sensibile riprova: i migliori per sincronismo, uno per frequenza, mai piu' di quanti ne entrano.
! Poi un segnale in ritardo di 1,2 s, da solo: lo legge la ricerca della voce 814, che il giro sensibile non deve scavalcare a
! nessuna profondita'.
module test_ft4_rows
  use ft4_decode, only: ft4_decoder
  use decoder_engine_types, only: ft4_signal_evidence
  implicit none
  integer :: nrows=0
  character(len=37) :: rows(50)=' '
contains
  subroutine row(this,sync,snr,dt,freq,decoded,nap,qual,evidence)
    class(ft4_decoder), intent(inout) :: this
    real, intent(in) :: sync,dt,freq,qual
    integer, intent(in) :: snr,nap
    character(len=37), intent(in) :: decoded
    type(ft4_signal_evidence), intent(in) :: evidence
    nrows=nrows+1
    if(nrows.le.50) rows(nrows)=decoded
  end subroutine row
end module test_ft4_rows

program test_nbm_ft4_sens
  use ft4_decode, only: note_failed,drop_read
  use test_ft4_rows
  implicit none
  integer, external :: nbm_sens
  real :: best(3,4)
  integer :: n

  best=0.; n=0
  if(nbm_sens().ne.1) call ko('di serie il motore deve essere acceso')
  call note_failed(best,n,1000.,1.,1.9)
  if(n.ne.0) call ko('sotto la soglia non si riprova')
  call note_failed(best,n,1000.,1.,2.5)
  call note_failed(best,n,1500.,2.,3.5)
  call note_failed(best,n,2000.,3.,3.0)
  if(n.ne.3 .or. any(best(1,1:3).ne.[1500.,2000.,1000.])) call ko('ordine per sincronismo')
  call note_failed(best,n,1000.,4.,2.2)            ! stessa frequenza, peggio: resta quello di prima
  if(n.ne.3 .or. best(3,3).ne.2.5) call ko('stessa frequenza, peggio')
  call note_failed(best,n,1000.,5.,3.2)            ! stessa frequenza, meglio: sale
  if(n.ne.3 .or. any(best(1,1:3).ne.[1500.,1000.,2000.]) .or. best(2,2).ne.5.) call ko('stessa frequenza, meglio')
  call note_failed(best,n,500.,1.,2.1)
  call note_failed(best,n,700.,1.,2.05)            ! pieno e peggiore di tutti: fuori
  if(n.ne.4 .or. best(1,4).ne.500.) call ko('pieno, il peggiore resta fuori')
  call note_failed(best,n,800.,1.,9.)              ! pieno e migliore: esce l'ultimo
  if(n.ne.4 .or. any(best(1,:).ne.[800.,1500.,1000.,2000.])) call ko('pieno, il migliore entra in testa')
  call drop_read(best,n,1500.)                     ! letto in un altro tratto: esce
  if(n.ne.3 .or. any(best(1,1:3).ne.[800.,1000.,2000.])) call ko('segnale letto')
  call late(1); call late(2); call late(3)
  print *,'ok'
contains
  subroutine late(ndepth)
    use packjt77, only: pack77_state,initialize_pack77_state
    use ft4_codec, only: genft4_for_state
    integer, intent(in) :: ndepth
    integer, parameter :: NMAX=72576,NW=105*576,N0=20400     ! 1,7 s = 0,5 nominali + 1,2
    type(pack77_state) :: codec
    type(ft4_decoder) :: dec
    character(len=37) :: sent
    integer(kind=1) :: bits(77)
    integer :: itone(103),k
    integer*2 :: iw(NMAX)
    real :: w(NW),d(NMAX),a,b
    complex :: c(1)
    call initialize_pack77_state(codec)
    call genft4_for_state(codec,'CQ K1JT FN20                         ',0,sent,bits,itone)
    call gen_ft4wave(itone,103,576,12000.0,1500.0,c,w,0,NW)
    do k=1,NMAX-1,2
       call random_number(a); call random_number(b)
       a=100.*sqrt(-2.*log(1.-a)); d(k)=a*cos(6.2831853*b); d(k+1)=a*sin(6.2831853*b)
    enddo
    d(N0+1:NMAX)=d(N0+1:NMAX)+150.*w(1:NMAX-N0)
    iw=int(nint(d),2)
    nrows=0; rows=' '
    call dec%decode(row,iw,0,800,200,3000,ndepth,.false.,0,'            ','            ',codec)
    print *,'ritardo 1,2 s, profondita',ndepth,'righe',nrows,trim(rows(1))
    if(.not.any(rows.eq.'CQ K1JT FN20')) call ko('segnale in ritardo non letto')
  end subroutine late
  subroutine ko(s)
    character(len=*), intent(in) :: s
    print *,'KO: ',s,n,best
    error stop 1
  end subroutine ko
end program test_nbm_ft4_sens
