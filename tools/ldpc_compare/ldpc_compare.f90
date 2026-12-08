program ldpc_compare

! NBMODES-IC8TEM, voce 76 di docs/COMMIT-MANCANTI.md: solo banco, niente aria.
! Nessun decodificatore del programma viene cambiato: qui si chiamano quelli
! veri (lib/) solo per misurarli.
!
! Confronta il codice LDPC(128,90) di MSK144 (77 bit + CRC13) con il codice
! LDPC(174,91) di FT8/FT4 (77 bit + CRC14) con la stessa scala di rumore:
!   - BPSK +-1 piu' rumore gaussiano, sigma = 1/sqrt(2*R*Eb/N0), R = 77/N
!     (Eb = energia per bit d'informazione, come lib/ldpcsim128_90.f90);
!   - LLR = 2*r/sigma**2 con la sigma vera;
!   - stesso generatore (random_number) e stesso seme per i due codici.
! Decodificatori:
!   BP        128: bpdecode128_90 (max 30 iterazioni);  174: decode174_91 maxosd=-1
!   BP+OSDd   128: BP, poi osd128_90(ndeep=d) sui LLR del canale
!             174: decode174_91(Keff=91, maxosd=0, norder=d) = BP, poi OSD sui
!                  LLR del canale
! Conti per ogni Eb/N0: parole giuste, parole sbagliate accettate (CRC buono ma
! parola diversa = decodifica falsa con segnale), tempo di CPU per parola
! (cpu_time su tutto il blocco di parole: su Windows cpu_time avanza a scatti
! di 15,6 ms e non si puo' misurare una parola sola).
! Poi solo rumore (nessun segnale) per contare le decodifiche false "dal nulla".
!
! Uso: ldpc_compare  ntrials  nnoise  [eb_min eb_max eb_step]
! Uscita: righe CSV su stdout (prefisso "R," per segnale, "F," per solo rumore).

  use packjt77
  implicit none

  integer, parameter :: NA=128, KA=90, NB=174, KB=91
  integer, parameter :: NDEC=5          ! BP, OSD0, OSD1, OSD2, OSD3
  character(len=37) :: msg, msgsent
  character(len=77) :: c77
  character(len=16) :: arg
  character(len=8)  :: decname(NDEC)
  integer*1 :: msgbits(77), cwa(NA), cwb(NB), cwout_a(NA), cwout_b(NB)
  integer*1 :: m77(77), m91(91), apa(NA), apb(NB)
  real, allocatable :: llra(:,:), llrb(:,:)
  real :: ebmin, ebmax, ebstep, eb, sigma, rate, dmin, t0, t1
  real :: snr2500, tcpu(2,NDEC)
  integer :: ntrials, nnoise, i3, n3, itrial, idec, nh, niter, ntype, neb, ieb
  integer :: ngood(2,NDEC), nue(2,NDEC), nfalse(2,NDEC)
  logical :: ok
  integer, allocatable :: seed(:)
  integer :: nseed

  decname=[character(len=8) :: 'BP','BP+OSD0','BP+OSD1','BP+OSD2','BP+OSD3']

  if(iargc().lt.2) then
     print '(a)', 'Uso: ldpc_compare ntrials nnoise [eb_min eb_max eb_step]'
     print '(a)', 'es.: ldpc_compare 500 5000 0.5 5.5 0.5'
     stop
  endif
  call getarg(1,arg); read(arg,*) ntrials
  call getarg(2,arg); read(arg,*) nnoise
  ebmin=1.0; ebmax=7.0; ebstep=0.5
  if(iargc().ge.5) then
     call getarg(3,arg); read(arg,*) ebmin
     call getarg(4,arg); read(arg,*) ebmax
     call getarg(5,arg); read(arg,*) ebstep
  endif

  msg='K1ABC RR73; W9XYZ <KH1/KH7Z> -12'
  i3=0; n3=1
  call pack77(msg,i3,n3,c77)
  call unpack77(c77,0,msgsent,ok)
  read(c77,'(77i1)') msgbits
  call encode_128_90(msgbits,cwa)
  call encode174_91(msgbits,cwb)
  apa=0; apb=0

  print '(a)', '# ldpc_compare: R,codice,decoder,EbN0_dB,SNR2500_MSK_dB,prove,giuste,false,cpu_us_per_parola'
  print '(a)', '#               F,codice,decoder,prove_solo_rumore,false,cpu_us_per_parola'
  neb=nint((ebmax-ebmin)/ebstep)+1
  allocate(llra(NA,max(ntrials,nnoise,1)), llrb(NB,max(ntrials,nnoise,1)))
  do ieb=1,neb
     eb=ebmin+(ieb-1)*ebstep
     ngood=0; nue=0; tcpu=0.
     ! Stesso seme per ogni punto: rumore confrontabile fra i due codici.
     call set_seed(1000+ieb)
     do itrial=1,ntrials
        rate=77.0/NA
        sigma=1.0/sqrt(2.0*rate*10.0**(eb/10.0))
        call noisy(cwa,NA,sigma,llra(:,itrial))
        llra(:,itrial)=2.0*llra(:,itrial)/(sigma*sigma)
        rate=77.0/NB
        sigma=1.0/sqrt(2.0*rate*10.0**(eb/10.0))
        call noisy(cwb,NB,sigma,llrb(:,itrial))
        llrb(:,itrial)=2.0*llrb(:,itrial)/(sigma*sigma)
     enddo
     do idec=1,NDEC
        call cpu_time(t0)
        do itrial=1,ntrials
           call dec128(llra(:,itrial),idec,nh,cwout_a)
           if(nh.ge.0) then
              if(all(cwout_a.eq.cwa)) then
                 ngood(1,idec)=ngood(1,idec)+1
              else
                 nue(1,idec)=nue(1,idec)+1
              endif
           endif
        enddo
        call cpu_time(t1)
        tcpu(1,idec)=t1-t0
        call cpu_time(t0)
        do itrial=1,ntrials
           call dec174(llrb(:,itrial),idec,nh,cwout_b)
           if(nh.ge.0) then
              if(all(cwout_b.eq.cwb)) then
                 ngood(2,idec)=ngood(2,idec)+1
              else
                 nue(2,idec)=nue(2,idec)+1
              endif
           endif
        enddo
        call cpu_time(t1)
        tcpu(2,idec)=t1-t0
     enddo
     do idec=1,NDEC
        snr2500=eb+10.0*log10(77.0/NA*2000.0/2500.0)
        print '(a,a,",",f5.2,",",f6.2,",",i0,",",i0,",",i0,",",f10.1)', 'R,128_90,', &
             trim(decname(idec)), eb, snr2500, ntrials, ngood(1,idec), nue(1,idec), &
             1.e6*tcpu(1,idec)/ntrials
        snr2500=eb+10.0*log10(77.0/NB*2000.0/2500.0)
        print '(a,a,",",f5.2,",",f6.2,",",i0,",",i0,",",i0,",",f10.1)', 'R,174_91,', &
             trim(decname(idec)), eb, snr2500, ntrials, ngood(2,idec), nue(2,idec), &
             1.e6*tcpu(2,idec)/ntrials
     enddo
     flush(6)
  enddo

! Solo rumore: LLR con la stessa scala usata a Eb/N0 = 3 dB (vicino alla soglia).
  if(nnoise.gt.0) then
     nfalse=0; tcpu=0.
     call set_seed(77)
     do itrial=1,nnoise
        rate=77.0/NA
        sigma=1.0/sqrt(2.0*rate*10.0**(3.0/10.0))
        call puro(NA,sigma,llra(:,itrial))
        llra(:,itrial)=2.0*llra(:,itrial)/(sigma*sigma)
        rate=77.0/NB
        sigma=1.0/sqrt(2.0*rate*10.0**(3.0/10.0))
        call puro(NB,sigma,llrb(:,itrial))
        llrb(:,itrial)=2.0*llrb(:,itrial)/(sigma*sigma)
     enddo
     do idec=1,NDEC
        call cpu_time(t0)
        do itrial=1,nnoise
           call dec128(llra(:,itrial),idec,nh,cwout_a)
           if(nh.ge.0) nfalse(1,idec)=nfalse(1,idec)+1
        enddo
        call cpu_time(t1)
        tcpu(1,idec)=t1-t0
        call cpu_time(t0)
        do itrial=1,nnoise
           call dec174(llrb(:,itrial),idec,nh,cwout_b)
           if(nh.ge.0) nfalse(2,idec)=nfalse(2,idec)+1
        enddo
        call cpu_time(t1)
        tcpu(2,idec)=t1-t0
        print '(a,a,",",i0,",",i0,",",f10.1)', 'F,128_90,', trim(decname(idec)), nnoise, &
             nfalse(1,idec), 1.e6*tcpu(1,idec)/nnoise
        print '(a,a,",",i0,",",i0,",",f10.1)', 'F,174_91,', trim(decname(idec)), nnoise, &
             nfalse(2,idec), 1.e6*tcpu(2,idec)/nnoise
        flush(6)
     enddo
  endif
  print '(a)', '# ldpc_compare finito'

contains

  subroutine set_seed(k)
    integer, intent(in) :: k
    integer :: i
    call random_seed(size=nseed)
    if(allocated(seed)) deallocate(seed)
    allocate(seed(nseed))
    seed=[(104729*k+7919*i, i=1,nseed)]
    call random_seed(put=seed)
  end subroutine set_seed

  real function gauss()
    ! Box-Muller con random_number di Fortran (riproducibile col seme).
    real :: u1, u2
    call random_number(u1)
    call random_number(u2)
    if(u1.lt.1.e-30) u1=1.e-30
    gauss=sqrt(-2.0*log(u1))*cos(6.283185307*u2)
  end function gauss

  subroutine noisy(cw,n,sg,r)
    integer, intent(in) :: n
    integer*1, intent(in) :: cw(n)
    real, intent(in) :: sg
    real, intent(out) :: r(n)
    integer :: i
    do i=1,n
       r(i)=2.0*cw(i)-1.0+sg*gauss()
    enddo
  end subroutine noisy

  subroutine puro(n,sg,r)
    integer, intent(in) :: n
    real, intent(in) :: sg
    real, intent(out) :: r(n)
    integer :: i
    do i=1,n
       r(i)=sg*gauss()
    enddo
  end subroutine puro

  subroutine dec128(llr,idec,nh,cw)
    real, intent(in) :: llr(NA)
    integer, intent(in) :: idec
    integer, intent(out) :: nh
    integer*1, intent(out) :: cw(NA)
    real :: l(NA)
    l=llr
    call bpdecode128_90(l,apa,30,m77,cw,nh,niter)
    if(nh.lt.0 .and. idec.ge.2) then
       l=llr
       call osd128_90(l,apa,idec-2,m77,cw,nh,dmin)
    endif
  end subroutine dec128

  subroutine dec174(llr,idec,nh,cw)
    real, intent(in) :: llr(NB)
    integer, intent(in) :: idec
    integer, intent(out) :: nh
    integer*1, intent(out) :: cw(NB)
    real :: l(NB)
    integer :: maxosd, norder
    l=llr
    if(idec.eq.1) then
       maxosd=-1; norder=0
    else
       maxosd=0; norder=idec-2
    endif
    call decode174_91(l,KB,maxosd,norder,apb,m91,cw,ntype,nh,dmin)
  end subroutine dec174

end program ldpc_compare
