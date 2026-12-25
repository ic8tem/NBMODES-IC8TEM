module q65

  use q65_callers, only: Q65_MAX_CODEWORDS

  use, intrinsic :: iso_c_binding
  use fftw3
  use packjt77, only: pack77_state,unpack77_for_state
  use q65_codec, only: q65_enc,q65_intrinsics_ff,q65_intrinsics_narrow,q65_dec,q65_dec_fullaplist

  integer, parameter :: NSTEP=8
  real, parameter :: PLOG_MIN=-242.0
! NBMODES-IC8TEM: spread shape used by the fast-fading metric.
! 0=Gaussian, 1=Lorentzian (WSJT-X default), 2=both (Lorentzian first).
! -1 = not yet set: read NBM_Q65_FADE from the environment (jt9/tests).
  integer, save :: q65_fade_mode=-1
! NBMODES-IC8TEM: bin merging for very wide spreads (24 GHz and up).
! q65_merge_opt: -1 unset (env NBM_Q65_MERGE), 0 off, 1 on.
! q65_mfac: current merge factor (1 = normal WSJT-X path).
  integer, save :: q65_merge_opt=-1
  integer, save :: q65_mfac=1
! IC8TEM-Claude (23/12, voce 716): prove spente di base, solo da ambiente (-1 = non ancora letto).
! NBM_Q65_BESSEL: 1 = prima dei modelli con evanescenza si prova la metrica di Bessel (tono in un bin solo), 2 = anche con la lista.
! NBM_Q65_RAW: 1 = sincronismo sugli spettri lisciati, energie dei simboli da quelli non lisciati; 2 = niente lisciatura
  integer, save :: q65_bessel_mode=-1
  integer, save :: q65_raw_mode=-1
  integer, parameter :: isync(22) = [1,9,12,13,15,22,23,26,27,33,35, &
       38,46,50,55,60,62,66,69,74,76,85]
  type :: q65_state
    integer :: iz0=0
    integer :: jz0=0
    integer :: ibwa=0
    integer :: ibwb=0
    integer :: ncw=0
    integer :: nsps=0
    integer :: mode_q65=0
    integer :: nfa=0
    integer :: nfb=0
    integer :: nqd=0
    integer :: idfbest=0
    integer :: idtbest=0
    integer :: ibw=0
    integer :: ndistbest=0
    integer :: maxiters=0
    integer :: max_drift=0
    integer :: istep=0
    integer :: nsmo=0
    integer :: lag1=0
    integer :: lag2=0
    integer :: npasses=0
    integer :: iseq=0
    integer :: ncand=0
    integer :: nrc=0
    integer :: i0=0
    integer :: j0=0
    integer :: LL0=0
    integer :: nhist=0,curve_average_count=0
    real :: df=0.
    real :: dtstep=0.
    real :: dtdec=0.
    real :: f0dec=0.
    real :: ftol=0.
    real :: plog=0.
    real :: drift=0.
    real :: curve_dt=0.
    integer :: apsym0(58)
    integer :: aph10(10)
    integer :: apmask1(78)
    integer :: apsymbols1(78)
    integer :: apmask(13)
    integer :: apsymbols(13)
    integer :: codewords(63,Q65_MAX_CODEWORDS)
    integer :: navg(0:1)
    integer :: nf0(100)
    real :: candidates(20,3)
    real :: sync(85)
    real, pointer :: s1(:,:)=>null()
    real, pointer :: s1w(:,:)=>null()
    real, pointer :: s1a(:,:,:)=>null()
    real, pointer :: ccf2(:)=>null()
    real, pointer :: ccf2_avg(:)=>null()
    logical :: lnewdat=.false.,spectra_valid=.false.,analytic_valid=.false.,legacy_output=.true.
! IC8TEM-Claude (11/12, voce 194): media fra periodi accesa (bit 16 di ndepth); spenta = niente s1a
    logical :: avg_on=.true.
! IC8TEM-Claude (11/12, voce 194): bordo alto (Hz) degli array iz x jz, fissato una volta per decodifica
    real :: top_hz=0.                     !0 = non fissato: 5000 Hz come WSJT-X
! IC8TEM-Claude (22/12, voce 564): finestre strette multiple accese; allora la media ha un conto dei periodi per ogni
! bin (peso della somma e periodi dall'ultima pulizia), perche' si pulisce solo dove un chiamante e' stato decodificato
    logical :: windows=.false.,spectra_only=.false.
    logical :: list_done(0:1)=.false.          !su RX +- F Tol la lista ha gia' risposto alle finestre: periodo solo, media
    integer :: read_count=-1                   !>=0: la ricerca normale con la lista forse non avrebbe risposto, e allora il
    real :: read_hz(100)=0.                    !sincronismo piu' forte si prova, se non e' di una riga gia' letta (read_hz)
    logical :: singles_done=.true.             !i sincronismi di questo periodo da solo sono gia' stati provati
    integer, allocatable :: bin_weight(:,:),bin_count(:,:)
    character(len=37) :: history(100)
    complex, allocatable :: symbol_fft(:),analytic(:)
    complex, allocatable :: analytic_full(:)       !voce 780: come analytic, ma fino a 6000 Hz; nasce solo se serve
    logical :: full_valid=.false.
    logical :: bessel_on=.false.                   !voce 716: scelta del menu (NBM_Q65_BESSEL vale per le prove)
    logical :: bessel=.false.                      !voce 716: l'ultima decodifica riuscita viene dalla metrica di Bessel
    real, allocatable :: raw(:,:)                  !voce 716: spettri non lisciati (solo NBM_Q65_RAW=1)
    real, allocatable :: prepared(:,:),symbol_energies(:,:),correlation(:),list_correlation(:,:),best_list(:)
    real, allocatable :: timing(:),spectrum_average(:),snr_spectrum(:)
    integer, allocatable :: ordering(:),birdie_histogram(:)
    type(pack77_state), pointer :: knowledge=>null()
    integer(c_int64_t) :: symbol_plan=0,analytic_forward=0,analytic_inverse=0
    integer :: symbol_length=0,analytic_length=0,planning=-1
  end type
  type(q65_state), pointer :: q65_work=>null()
  type(q65_state), target, save :: legacy_work
  integer, pointer :: iz0=>null()
  integer, pointer :: jz0=>null()
  integer, pointer :: ibwa=>null()
  integer, pointer :: ibwb=>null()
  integer, pointer :: ncw=>null()
  integer, pointer :: nsps=>null()
  integer, pointer :: mode_q65=>null()
  integer, pointer :: nfa=>null()
  integer, pointer :: nfb=>null()
  integer, pointer :: nqd=>null()
  integer, pointer :: idfbest=>null()
  integer, pointer :: idtbest=>null()
  integer, pointer :: ibw=>null()
  integer, pointer :: ndistbest=>null()
  integer, pointer :: maxiters=>null()
  integer, pointer :: max_drift=>null()
  integer, pointer :: istep=>null()
  integer, pointer :: nsmo=>null()
  integer, pointer :: lag1=>null()
  integer, pointer :: lag2=>null()
  integer, pointer :: npasses=>null()
  integer, pointer :: iseq=>null()
  integer, pointer :: ncand=>null()
  integer, pointer :: nrc=>null()
  integer, pointer :: i0=>null()
  integer, pointer :: j0=>null()
  integer, pointer :: LL0=>null()
  integer, pointer :: nhist=>null()
  real, pointer :: df=>null()
  real, pointer :: dtstep=>null()
  real, pointer :: dtdec=>null()
  real, pointer :: f0dec=>null()
  real, pointer :: ftol=>null()
  real, pointer :: plog=>null()
  real, pointer :: drift=>null()
  real, pointer :: curve_dt=>null()
  integer, pointer :: apsym0(:)=>null()
  integer, pointer :: aph10(:)=>null()
  integer, pointer :: apmask1(:)=>null()
  integer, pointer :: apsymbols1(:)=>null()
  integer, pointer :: apmask(:)=>null()
  integer, pointer :: apsymbols(:)=>null()
  integer, pointer :: codewords(:,:)=>null()
  integer, pointer :: navg(:)=>null()
  integer, pointer :: nf0(:)=>null()
  real, pointer :: candidates(:,:)=>null()
  real, pointer :: sync(:)=>null()
  real, pointer :: s1(:,:)=>null()
  real, pointer :: s1w(:,:)=>null()
  real, pointer :: s1a(:,:,:)=>null()
  real, pointer :: ccf2(:)=>null()
  real, pointer :: ccf2_avg(:)=>null()
  logical, pointer :: lnewdat=>null()

contains


integer function q65_fft_flags() result(flags)
  integer npatience,nthreads
  common/patience/npatience,nthreads
  flags=FFTW_ESTIMATE
  if(npatience==1) flags=FFTW_ESTIMATE_PATIENT
  if(npatience==2) flags=FFTW_MEASURE
  if(npatience==3) flags=FFTW_PATIENT
  if(npatience==4) flags=FFTW_EXHAUSTIVE
end function

subroutine q65_check_planning()
  use fftw_tsan, only: wsjt_tsan_acquire_fftw, wsjt_tsan_release_fftw
  integer npatience,nthreads
  common/patience/npatience,nthreads
  if(q65_work%planning==npatience) return
  !$omp critical(fftw)
  call wsjt_tsan_acquire_fftw()
  if(q65_work%symbol_plan/=0) call sfftw_destroy_plan(q65_work%symbol_plan)
  if(q65_work%analytic_forward/=0) call sfftw_destroy_plan(q65_work%analytic_forward)
  if(q65_work%analytic_inverse/=0) call sfftw_destroy_plan(q65_work%analytic_inverse)
  call wsjt_tsan_release_fftw()
  !$omp end critical(fftw)
  q65_work%symbol_plan=0
  q65_work%analytic_forward=0
  q65_work%analytic_inverse=0
  q65_work%planning=npatience
  q65_work%spectra_valid=.false.
  q65_work%analytic_valid=.false.
  q65_work%full_valid=.false.
end subroutine

logical function q65_above_cut(f0) result(above)

! IC8TEM-Claude (25/12, voce 780): il tono piu' alto di un segnale con sincronismo a f0 (e con la deriva di adesso) passa i
! 3000 Hz? Li' q65_analytic taglia, come WSJT-X: chi sta tutto sotto usa quel segnale, identico a prima.
  real, intent(in) :: f0

  above=f0 + 64.5*mode_q65*df + 0.5*abs(drift) .gt. 3000.0

end function q65_above_cut

subroutine q65_analytic(iwave,npts,full)

! Senza full: analytic, fino a 3000 Hz. Con full (voce 780): analytic_full, fino a 6000 Hz, cioe' tutto quello che c'e'
! nell'audio a 12000 campioni/s. Il segnale e' complesso a 6000 campioni/s: 0-6000 Hz ci stanno senza ripiegarsi.
  use fftw_tsan, only: wsjt_tsan_acquire_fftw, wsjt_tsan_release_fftw
  integer, intent(in) :: npts
  integer(c_int16_t), intent(in) :: iwave(npts)
  logical, intent(in) :: full
  integer nfft2,flags
  real fac
  call q65_check_planning()
  if(q65_work%analytic_length/=npts) then
     !$omp critical(fftw)
     call wsjt_tsan_acquire_fftw()
     if(q65_work%analytic_forward/=0) call sfftw_destroy_plan(q65_work%analytic_forward)
     if(q65_work%analytic_inverse/=0) call sfftw_destroy_plan(q65_work%analytic_inverse)
     call wsjt_tsan_release_fftw()
     !$omp end critical(fftw)
     q65_work%analytic_forward=0
     q65_work%analytic_inverse=0
     if(allocated(q65_work%analytic)) deallocate(q65_work%analytic)
     allocate(q65_work%analytic(0:npts-1))
     q65_work%analytic_length=npts
     q65_work%analytic_valid=.false.
     if(allocated(q65_work%analytic_full)) deallocate(q65_work%analytic_full)
     q65_work%full_valid=.false.
  endif
  if(full .and. q65_work%full_valid) return
  if(.not.full .and. q65_work%analytic_valid) return
  nfft2=npts/2
  flags=q65_fft_flags()
  if(q65_work%analytic_forward==0) then
     !$omp critical(fftw)
     call wsjt_tsan_acquire_fftw()
     call sfftw_plan_dft_1d(q65_work%analytic_forward,npts,q65_work%analytic, &
          q65_work%analytic,FFTW_FORWARD,flags)
     call sfftw_plan_dft_1d(q65_work%analytic_inverse,nfft2,q65_work%analytic, &
          q65_work%analytic,FFTW_BACKWARD,flags)
     call wsjt_tsan_release_fftw()
     !$omp end critical(fftw)
  endif
  fac=2.0/(32767.0*npts)
  q65_work%analytic=fac*iwave
  call sfftw_execute(q65_work%analytic_forward)
  if(full) then
     call q65_limit_lines(q65_work%analytic,npts,nfft2/2+1,nfft2-1)
  else
     q65_work%analytic(nfft2/2+1:nfft2-1)=0.
  endif
  q65_work%analytic(0)=0.5*q65_work%analytic(0)
  call sfftw_execute(q65_work%analytic_inverse)
  q65_work%analytic_valid=.not.full
  if(full) then
     if(.not.allocated(q65_work%analytic_full)) allocate(q65_work%analytic_full(0:nfft2-1))
     q65_work%analytic_full=q65_work%analytic(0:nfft2-1)
     q65_work%full_valid=.true.
  endif
end subroutine

subroutine q65_limit_lines(c,npts,k1,k2)

! IC8TEM-Claude (25/12, voce 780, revisione): sopra i 3000 Hz il taglio toglieva anche le portanti. Senza taglio una molto
! forte (da +27 dB) si sparge sui toni buoni piu' in basso, e righe che si leggevano si perdevano. Nello spettro di tutto
! il periodo una portante sta in poche righe altissime, un Q65 no (100 righe per tono): ogni riga si ferma a 1000 volte il
! livello mediano dei suoi 100 Hz. Un Q65 fino a circa +15 dB non viene toccato.
  integer, intent(in) :: npts,k1,k2
  complex, intent(inout) :: c(0:npts-1)
  integer, parameter :: NPART=500
  real, parameter :: TOP=1000.0
  real part(NPART),level,p
  integer nblock,j1,j2,step,n,j

  nblock=npts/120                                !100 Hz
  do j1=k1,k2,nblock
     j2=min(k2,j1+nblock-1)
     step=max(1,(j2-j1+1)/NPART)
     n=0
     do j=j1,j2,step
        if(n.ge.NPART) exit
        n=n+1
        part(n)=real(c(j))**2 + aimag(c(j))**2
     enddo
     call pctile(part,n,50,level)
     if(level.le.0.) cycle
     do j=j1,j2
        p=real(c(j))**2 + aimag(c(j))**2
        if(p.gt.TOP*level) c(j)=c(j)*sqrt(TOP*level/p)
     enddo
  enddo

end subroutine q65_limit_lines

subroutine q65_blank_outside(s3,LL,f)

! IC8TEM-Claude (25/12, voce 780): righe di s3 (da spec64, tono di sincronismo a f) fuori da 0-6000 Hz: li' lo spettro
! ricomincia dall'altra parte e si leggerebbe l'audio di un'altra frequenza. Al livello medio del rumore non dicono niente.
  integer, intent(in) :: LL
  real, intent(inout) :: s3(LL,63)
  real, intent(in) :: f
  real, parameter :: NOISE=1.673                 !media del rumore quando il 45% delle celle sta sotto 1 (spec64)
  real fi
  integer i

  do i=1,LL
     fi=f + (i-65+mode_q65)*df
     if(fi.lt.0.0 .or. fi.ge.6000.0) s3(i,:)=NOISE
  enddo

end subroutine q65_blank_outside

subroutine q65_unpack(c77,nrx,decoded,success)
  use packjt77, only: unpack77
  character(len=77), intent(in) :: c77
  integer, intent(in) :: nrx
  character(len=37), intent(out) :: decoded
  logical, intent(out) :: success
  if(associated(q65_work)) then
     if(associated(q65_work%knowledge)) then
        call unpack77_for_state(q65_work%knowledge,c77,nrx,decoded,success)
        return
     endif
  endif
  call unpack77(c77,nrx,decoded,success)
end subroutine

subroutine q65_select(state)
  type(q65_state), target, intent(inout) :: state
  q65_work=>state
  iz0=>state%iz0
  jz0=>state%jz0
  ibwa=>state%ibwa
  ibwb=>state%ibwb
  ncw=>state%ncw
  nsps=>state%nsps
  mode_q65=>state%mode_q65
  nfa=>state%nfa
  nfb=>state%nfb
  nqd=>state%nqd
  idfbest=>state%idfbest
  idtbest=>state%idtbest
  ibw=>state%ibw
  ndistbest=>state%ndistbest
  maxiters=>state%maxiters
  max_drift=>state%max_drift
  istep=>state%istep
  nsmo=>state%nsmo
  lag1=>state%lag1
  lag2=>state%lag2
  npasses=>state%npasses
  iseq=>state%iseq
  ncand=>state%ncand
  nrc=>state%nrc
  i0=>state%i0
  j0=>state%j0
  LL0=>state%LL0
  nhist=>state%nhist
  df=>state%df
  dtstep=>state%dtstep
  dtdec=>state%dtdec
  f0dec=>state%f0dec
  ftol=>state%ftol
  plog=>state%plog
  drift=>state%drift
  curve_dt=>state%curve_dt
  apsym0=>state%apsym0
  aph10=>state%aph10
  apmask1=>state%apmask1
  apsymbols1=>state%apsymbols1
  apmask=>state%apmask
  apsymbols=>state%apsymbols
  codewords=>state%codewords
  navg=>state%navg
  nf0=>state%nf0
  candidates=>state%candidates
  sync=>state%sync
  s1=>state%s1
  s1w=>state%s1w
  s1a=>state%s1a
  ccf2=>state%ccf2
  ccf2_avg=>state%ccf2_avg
  lnewdat=>state%lnewdat
end subroutine

subroutine q65_initialize_state(state)
  type(q65_state), intent(inout) :: state
  state%apsym0=0
  state%aph10=0
  state%apmask1=0
  state%apsymbols1=0
  state%apmask=0
  state%apsymbols=0
  state%codewords=0
  state%navg=0
  state%nf0=0
  state%history=''
  state%candidates=0.
  state%sync=-22.0/63.0
  state%sync(isync)=1.
end subroutine

subroutine q65_release_state(state)
  use fftw_tsan, only: wsjt_tsan_acquire_fftw, wsjt_tsan_release_fftw
  type(q65_state), intent(inout) :: state
  !$omp critical(fftw)
  call wsjt_tsan_acquire_fftw()
  if(state%symbol_plan/=0) call sfftw_destroy_plan(state%symbol_plan)
  if(state%analytic_forward/=0) call sfftw_destroy_plan(state%analytic_forward)
  if(state%analytic_inverse/=0) call sfftw_destroy_plan(state%analytic_inverse)
  call wsjt_tsan_release_fftw()
  !$omp end critical(fftw)
  state%symbol_plan=0
  state%analytic_forward=0
  state%analytic_inverse=0
  if(associated(state%s1)) deallocate(state%s1)
  if(associated(state%s1w)) deallocate(state%s1w)
  if(associated(state%s1a)) deallocate(state%s1a)
  if(associated(state%ccf2)) deallocate(state%ccf2)
  if(associated(state%ccf2_avg)) deallocate(state%ccf2_avg)
end subroutine


subroutine q65_dec0(iavg,iwave,ntrperiod,nfqso,ntol,lclearave,  &
     emedelay,xdt,f0,snr1,width,dat4,snr2,idec,stageno)

! Top-level routine in q65 module
!   - Compute symbol spectra
!   - Attempt sync and q3 decode using all 85 symbols
!   - If that fails, try sync with 22 symbols and standard q[0124] decode
  
! Input:  iavg                   0 for single-period decode, 1 for average
!         iwave(0:nmax-1)        Raw data
!         ntrperiod              T/R sequence length (s)
!         nfqso                  Target frequency (Hz)
!         ntol                   Search range around nfqso (Hz)
!         lclearave              Flag to clear the accumulating array
!         emedelay               Extra delay for EME signals
! Output: xdt                    Time offset from nominal (s)
!         f0                     Frequency of sync tone
!         snr1                   Relative SNR of sync signal
!         width                  Estimated Doppler spread
!         dat4(13)               Decoded message as 13 six-bit integers
!         snr2                   Estimated SNR of decoded signal
!         idec                   Flag for decoding results
!            -1  No decode
!             0  No AP
!             1  "CQ        ?    ?"
!             2  "Mycall    ?    ?"
!             3  "MyCall HisCall ?"

  use packjt77
  use timer_module, only: timer

  parameter (LN=2176*63)           !LN=LL*NN; LL=64*(mode_q65+2), NN=63
  integer*2 iwave(0:12000*ntrperiod-1)   !Raw data
  integer dat4(13)
  character*37 decoded
  real, allocatable :: s3m(:,:)
  integer izfull,navgkeep(0:1)
  real fmax
  logical keepavg
  real, pointer :: s1aold(:,:,:)
  logical lclearave,listed,uneven,enough
  real, pointer :: s3(:,:),ccf1(:)

  integer w3t
  integer w3f
  integer mm
  integer stageno

  NN=63

! Set some parameters and allocate storage for large arrays
  irc=-2
  nrc=-2
  idec=-1
  snr1=0.
  dat4=0
  LL=64*(2+mode_q65)
  nfft=nsps
  df=12000.0/nfft                        !Freq resolution = baud
  istep=nsps/NSTEP
  iz=5000.0/df                           !Uppermost frequency bin, at 5000 Hz
! IC8TEM-Claude (11/12, voce 194 = proposta Q2 di studi/PROPOSTE-Q65.md, IC8TEM: «Q1 Q2 Q5 Q7 sono d'accordo»):
! s1, s1a, prepared e s1w (iz x jz) arrivavano sempre a 5000 Hz: nel Q65-300 sono 47 MB l'uno (picco del
! decoder 331 MB misurato sul WAV 300A del 10/12). La ricerca pero' sta fra nfa e nfb (q65_ccf_22) o attorno
! a nfqso+-ntol, e oltre iz ogni indice viene gia' scartato: basta arrivare al bordo alto (o a nfqso+ntol)
! piu' il segnale stesso (s3: 64 bin sotto, 64*(2+mode) sopra, fino a x4 con i bin uniti) e la deriva.
! Arrotondato a 1000 Hz, cosi' cambiare di poco il bordo del waterfall non riparte la media.
! Le curve di sincronismo ccf2 e ccf2_avg (piccole) restano a 5000 Hz: il valore «sync» resta identico.
  izfull=iz
! top_hz lo calcola q65_decode una volta per decodifica (le chiamate per i candidati cambiano nfqso e non devono
! cambiare iz: si azzererebbe la media); la riga sotto copre comunque l'nfqso di questa chiamata
  fmax=5000.0
  if(q65_work%top_hz.gt.0.0) fmax=max(q65_work%top_hz, q65_top_hz(nfqso+ntol,ntol,mode_q65,df))
  if(fmax.lt.5000.0) iz=nint(fmax/df)
  if(max_drift.ne.50 .and. associated(s1w)) then   !voce 194: s1w serve solo con Max Drift 50
     deallocate(s1w)
     q65_work%s1w=>s1w
  endif
  ! Cover every complete symbol FFT window in the received period.
  ! Keep jz odd: q65_symspec interpolates even columns between odd ones.
  jz=(ntrperiod*12000-nsps)/istep + 1
  ftol=ntol
  ia=ntol/df
  ia2=max(ia,10*mode_q65,nint(100.0/df))
!  nsmo=int(0.7*mode_q65*mode_q65)
  nsmo=int(0.5*mode_q65*mode_q65)
  if(nsmo.lt.1) nsmo=1

  if(allocated(q65_work%symbol_energies)) then
     if(size(q65_work%symbol_energies,1)/=LL) deallocate(q65_work%symbol_energies)
  endif
  if(.not.allocated(q65_work%symbol_energies)) allocate(q65_work%symbol_energies(-64:LL-65,63))
  if(allocated(q65_work%correlation)) then
     if(size(q65_work%correlation)/=2*ia2+1) deallocate(q65_work%correlation)
  endif
  if(.not.allocated(q65_work%correlation)) allocate(q65_work%correlation(-ia2:ia2))
  s3=>q65_work%symbol_energies
  ccf1=>q65_work%correlation
  if(LL.ne.LL0 .or. iz.ne.iz0 .or. jz.ne.jz0 .or. lclearave) then
! voce 194 (revisione): se cambia solo il bordo alto (RX o waterfall spostati) la media e il conteggio restano:
! si copiano le righe comuni di s1a nell'array nuovo (prima iz era fisso a 5000 Hz e non si perdeva nulla)
     keepavg=LL.eq.LL0 .and. jz.eq.jz0 .and. .not.lclearave
     navgkeep=navg
     nullify(s1aold)
     if(associated(s1)) deallocate(s1)
     allocate(s1(iz,jz))
     if(associated(s1a)) then
        if(keepavg .and. q65_work%avg_on) then
           s1aold=>s1a
           nullify(s1a)
        else
           deallocate(s1a)
        endif
     endif
     if(q65_work%avg_on) then              !voce 194: s1a (2 x iz x jz) solo con la media accesa
        allocate(s1a(iz,jz,0:1))
        s1a=0.
        if(associated(s1aold)) then
           s1a(1:min(iz,iz0),:,:)=s1aold(1:min(iz,iz0),:,:)
           deallocate(s1aold)
        endif
     endif
     if(associated(ccf2)) deallocate(ccf2)
     allocate(ccf2(izfull))
     if(associated(ccf2_avg)) deallocate(ccf2_avg)
     allocate(ccf2_avg(izfull))
     s1=0.
     navg=0
     if(keepavg) navg=navgkeep
     LL0=LL
     iz0=iz
     jz0=jz
     q65_work%s1=>s1
     q65_work%s1a=>s1a
     q65_work%ccf2=>ccf2
     q65_work%ccf2_avg=>ccf2_avg
     ccf2=0.
     ccf2_avg=0.
     q65_work%spectra_valid=.false.
     lclearave=.false.
  endif
! voce 194: media accesa o spenta fra un periodo e l'altro (s1a nasce vuota o si libera)
  if(q65_work%avg_on .and. .not.associated(s1a)) then
     allocate(s1a(iz,jz,0:1))
     s1a=0.
     navg=0
     q65_work%s1a=>s1a
  else if(.not.q65_work%avg_on .and. associated(s1a)) then
     deallocate(s1a)
     q65_work%s1a=>s1a
  endif
  ccf1=0.
  if(iavg.eq.0) ccf2=0.
  dtstep=nsps/(NSTEP*12000.0)                 !Step size in seconds
  lag1=-1.0/dtstep
  lag2=1.0/dtstep + 0.9999
  if(nsps.ge.3600 .and. emedelay.gt.0) lag2=5.5/dtstep + 0.9999  !Include EME
  if(ntrperiod.eq.15 .and. nsps.ge.900 .and. emedelay.gt.0) lag2=4/dtstep + 0.9999  !EME Q65-15
  j0=0.5/dtstep
  if(nsps.ge.7200) j0=1.0/dtstep              !Nominal start-signal index

  s3=0.
!  if(iavg.eq.0 .and. lnewdat) then
  call q65_check_planning()
  if(iavg.eq.0) then
     call timer('q65_syms',0)
! Compute symbol spectra with NSTEP time bins per symbol
     if(.not.q65_work%spectra_valid) then
        call q65_symspec(iwave,ntrperiod*12000,iz,jz,s1)
        if(allocated(q65_work%prepared)) then
           if(any(shape(q65_work%prepared)/=shape(s1))) deallocate(q65_work%prepared)
        endif
        if(.not.allocated(q65_work%prepared)) allocate(q65_work%prepared(iz,jz))
        q65_work%prepared=s1
        q65_work%spectra_valid=.true.
     else
        s1=q65_work%prepared
     endif
     call timer('q65_syms',1)
!     lnewdat=.false.
  else if(associated(s1a)) then
     s1=s1a(:,:,iseq)
  endif
  if(q65_work%spectra_only) return              !voce 564: servono solo spettri e media (decode_windows)

  i0=nint(nfqso/df)                             !Target QSO frequency
  dat4=0
  better=0.                                     !NBMODES: definito anche senza ccf_85
  listed=.false.
  if(iavg.le.1) listed=q65_work%list_done(iavg) !voce 564: la lista l'hanno gia' provata le finestre
  if(ncw.gt.0 .and. iavg.le.1 .and. .not.listed) then
! Try list decoding via "Deep Likelihood".
     call timer('ccf_85  ',0)
! Try to synchronize using all 85 symbols
     call q65_ccf_85(s1,iz,jz,nfqso,ia,ia2,ipk,jpk,f0,xdt,imsg_best,   &
          better,ccf1)
     call timer('ccf_85  ',1)

     if(better.ge.1.10 .or. mode_q65.ge.8) then
        call timer('list_dec',0)
        if(q65_raw_mode.eq.1 .and. iavg.eq.0) then                  !voce 716
           call q65_dec_q3(q65_work%raw,iz,jz,s3,LL,ipk,jpk,snr2,dat4,idec,decoded)
        else
        call q65_dec_q3(s1,iz,jz,s3,LL,ipk,jpk,snr2,dat4,idec,decoded)
        endif
        call timer('list_dec',1)
     endif
! If idec=3 we have a q3 decode.  Continue to compute sync curve for plotting.
  endif

! Get 2d CCF and ccf2 using sync symbols only
  if(iavg.eq.0) then
     call timer('ccf_22a ',0)
     call q65_ccf_22(s1,iz,jz,nfqso,ntol,ipk,jpk,f0a,xdta,ccf2)
     ccf2(iz+1:izfull)=0.                  !voce 194: come ccf2(ib:)=0 di q65_ccf_22 fino a 5000 Hz
     call timer('ccf_22a ',1)
  endif

! Get 2d CCF and ccf2_avg using sync symbols only
  if(iavg.ge.1) then
     call timer('ccf_22b ',0)
     uneven=.false.
     if(q65_work%windows) call q65_even_noise(s1,iz,jz,uneven)      !voce 564
     call q65_ccf_22(s1,iz,jz,nfqso,ntol,ipk,jpk,f0a,xdta,ccf2_avg)
     ccf2_avg(iz+1:izfull)=0.
     if(uneven) s1=s1a(:,:,iseq)
     call timer('ccf_22b ',1)
  endif
  if(idec.lt.0) then
     f0=f0a
     xdt=xdta
  endif

! Estimate rms on ccf2 baseline
  call q65_sync_curve(ccf2,1,izfull,rms2)
  smax=maxval(ccf2)
  snr1=0.
  if(rms2.gt.0) snr1=smax/rms2

  if(idec.le.0) then
! The q3 decode attempt failed. Copy synchronized symbol energies from s1
! into s3 and prepare to try a more general decode.
     if(q65_raw_mode.eq.1 .and. iavg.eq.0) then                     !voce 716
        call q65_s1_to_s3(q65_work%raw,iz,jz,ipk,jpk,LL,mode_q65,sync,s3)
     else
     call q65_s1_to_s3(s1,iz,jz,ipk,jpk,LL,mode_q65,sync,s3)
     endif
  endif

  smax=maxval(ccf1)

! Estimate frequency spread
  i1=-9999
  i2=-9999
  do i=-ia,ia
     if(i1.eq.-9999 .and. ccf1(i).ge.0.5*smax) i1=i
     if(i2.eq.-9999 .and. ccf1(-i).ge.0.5*smax) i2=-i
  enddo
  width=df*(i2-i1)
  if(ncw.eq.0) ccf1=0.
  call q65_sync_curve(ccf2_avg,1,izfull,rms1)
  call q65_sync_curve(ccf2,1,izfull,rms2)
  curve_dt=xdt
  q65_work%curve_average_count=navg(iseq)
  if(q65_work%legacy_output) call q65_write_red(izfull,xdt,ccf2_avg,ccf2)

! voce 564 (listed): se la lista ha gia' risposto non si prova altro qui, come quando risponde la ricerca qui sopra
  enough=listed
  if(listed .and. q65_work%read_count.ge.0) enough=any(abs(q65_work%read_hz(1:q65_work%read_count)-f0)  &
       .le.(0.5*mode_q65+1.1)*df)
  if(idec.lt.0 .and. (iavg.eq.0 .or. iavg.eq.2) .and. .not.enough) then
     call q65_dec_q012(s3,LL,snr2,dat4,idec,decoded)
  endif

! NBMODES-IC8TEM: if nothing decoded, retry with merged bins (x2, x4)
! so spreads wider than the WSJT-X tables/window (~230 Hz B90, +/-64
! bins) are still covered. Off in "WSJT-X puro".
  if(idec.lt.0) call q65_merge_init()
! NBMODES (fix 2): solo con spread largo davvero (>200 Hz) o sottomodi D/E, non in 60B a 432 MHz
  if(idec.lt.0 .and. q65_merge_opt.eq.1 .and. mode_q65.ge.2 .and. .not.enough .and.  &
       (width.gt.200.0 .or. mode_q65.ge.8)) then
     mode0=mode_q65
     do mm=2,4,2
        if(mm.gt.mode0) exit
        q65_mfac=mm
        mode_q65=mode0/mm
        LLm=64*(2+mode_q65)
        if(allocated(s3m)) deallocate(s3m)
        allocate(s3m(-64:LLm-65,63))
! NBMODES (fix 1): la decodifica a lista solo con un buon aggancio su tutti gli 85 simboli, come WSJT-X
        if(ncw.gt.0 .and. iavg.le.1 .and. better.ge.1.10) then
           call q65_dec_q3(s1,iz,jz,s3m,LLm,ipk,jpk,snr2,dat4,idec,decoded)
        endif
        if(idec.lt.0 .and. (iavg.eq.0 .or. iavg.eq.2)) then
           call q65_s1_to_s3(s1,iz,jz,ipk,jpk,LLm,mode_q65,sync,s3m)
           call q65_dec_q012(s3m,LLm,snr2,dat4,idec,decoded)
        endif
        mode_q65=mode0
        q65_mfac=1
        if(idec.ge.0) exit
     enddo
     mode_q65=mode0
     q65_mfac=1
  endif

  if(idec.lt.0 .and. max_drift.eq.50 .and. stageno.eq.5) then

     if(associated(s1w)) then
        if(any(shape(s1w)/=[iz,jz])) deallocate(s1w)
     endif
     if(.not.associated(s1w)) allocate(s1w(iz,jz))
     q65_work%s1w=>s1w
	 
     s1w=s1
     do w3t=1,jz
        do w3f=1,iz
           ! Drift is measured over the 85-symbol transmission.
           mm=w3f + nint(drift*w3t/(85*NSTEP*df))
           if(mm.ge.1 .and. mm.le.iz) then
              s1w(w3f,w3t)=s1(mm,w3t)
           endif
        end do
     end do

     if(ncw.gt.0 .and. iavg.le.1) then
        ! Try list decoding via "Deep Likelihood".
        call timer('ccf_85  ',0)
        ! Try to synchronize using all 85 symbols
        call q65_ccf_85(s1w,iz,jz,nfqso,ia,ia2,ipk,jpk,f0,xdt,imsg_best,   &
             better,ccf1)
        call timer('ccf_85  ',1)

! nsubmode  is Tone-spacing indicator, 0-4 for A-E: a 0; b 1; c 2; d 3; e 4.
! and mode_q65=2**nsubmode
        if(better.ge.1.10) then
           !     if(better.ge.1.04 .or. mode_q65.ge.8) then
           !     if(better.ge.1.10 .or. mode_q65.ge.8) then  ORIGINAL
           call timer('list_dec',0)
           call q65_dec_q3(s1w,iz,jz,s3,LL,ipk,jpk,snr2,dat4,idec,decoded)
           call timer('list_dec',1)
        endif ! if(better.ge.1.10)
     endif    ! if(ncw.gt.0 .and. iavg.le.1)
     ! If idec=3 we have a q3 decode.  Continue to compute sync curve for plotting.

     if(idec.eq.3) then
        idec=5
     endif

  endif        ! if(idec.lt.0 .and. max_drift.eq.50 .and. stageno.eq.5)

  return
end subroutine q65_dec0

real function q65_top_hz(fhigh,ntol,mode_q65,df)

! IC8TEM-Claude (11/12, voce 194): bordo alto (Hz, a passi di 1000) degli array iz x jz del Q65.
! fhigh = frequenza piu' alta dove si cerca il segnale (bordo del waterfall o RX+F Tol).
! Sopra servono: F Tol, il segnale (64 bin sotto, 64*(2+modo) sopra, fino a x4 coi bin uniti, la deriva)
! e la finestra del rumore di q65_snr (2*nsum; il margine fino a 5000/3 Hz serviva alla «fix 6», tolta con la voce 558;
! almeno 100 Hz o 20*modo bin) piu' i toni (65*modo bin). Revisione: senza questo l'SNR cambiava.
  integer fhigh,ntol,mode_q65
  real df,fnoise
  fnoise=max(min(3.0*ntol,5000.0/3.0),100.0,20.0*mode_q65*df)
  q65_top_hz=1000.0*ceiling((real(fhigh+ntol) + fnoise + (4*64 + 132*mode_q65 + 64)*df + 100.0)/1000.0)
  return
end function q65_top_hz

subroutine q65_clravg

! Clear the averaging array to start a new average.

  if(associated(s1a)) s1a(:,:,iseq)=0.
  navg(iseq)=0
  
  return
end subroutine q65_clravg

subroutine q65_symspec(iwave,nmax,iz,jz,s1)
  use fftw_tsan, only: wsjt_tsan_acquire_fftw, wsjt_tsan_release_fftw

! Compute symbol spectra with NSTEP time-steps per symbol.
  
  integer*2 iwave(0:nmax-1)              !Raw data
  real s1(iz,jz)
  complex, pointer :: c0(:)
  integer flags

  nfft=nsps
  if(.not.allocated(q65_work%symbol_fft)) allocate(q65_work%symbol_fft(0:41472))
  c0=>q65_work%symbol_fft
  call q65_check_planning()
  if(q65_work%symbol_length/=nfft.or.q65_work%symbol_plan==0) then
     !$omp critical(fftw)
     call wsjt_tsan_acquire_fftw()
     if(q65_work%symbol_plan/=0) call sfftw_destroy_plan(q65_work%symbol_plan)
     flags=q65_fft_flags()
     call sfftw_plan_dft_r2c_1d(q65_work%symbol_plan,nfft,c0,c0,flags)
     call wsjt_tsan_release_fftw()
     !$omp end critical(fftw)
     q65_work%symbol_length=nfft
  endif
  call q65_trials_init()                      !voce 716
  if(q65_raw_mode.eq.1) then
     if(allocated(q65_work%raw)) then
        if(any(shape(q65_work%raw)/=shape(s1))) deallocate(q65_work%raw)
     endif
     if(.not.allocated(q65_work%raw)) allocate(q65_work%raw(iz,jz))
  endif
  fac=1/32767.0
  do j=1,jz,2                     !Compute symbol spectra at 2*step size
     i1=(j-1)*istep
     i2=i1+nsps-1
     k=-1
     do i=i1,i2,2          !Load iwave data into complex array c0, for r2c FFT
        xx=0.
        yy=0.
        if(i<nmax) xx=iwave(i)
        if(i+1<nmax) yy=iwave(i+1)
        k=k+1
        c0(k)=fac*cmplx(xx,yy)
     enddo
     c0(k+1:nfft-1)=0.
     call sfftw_execute(q65_work%symbol_plan)
     do i=1,iz
        s1(i,j)=real(c0(i))**2 + aimag(c0(i))**2
     enddo
! For large Doppler spreads, should we smooth the spectra here?
     if(nsmo.le.1) nsmo=0
     if(q65_raw_mode.eq.1) then                                      !voce 716
        q65_work%raw(:,j)=s1(:,j)
        if(j.ge.3) q65_work%raw(:,j-1)=0.5*(q65_work%raw(:,j-2)+q65_work%raw(:,j))
     endif
     if(q65_raw_mode.eq.2) nsmo=0
     do i=1,nsmo
        call smo121(s1(1:iz,j),iz)
     enddo
! Interpolate to fill in the skipped-over spectra.
     if(j.ge.3) s1(1:iz,j-1)=0.5*(s1(1:iz,j-2)+s1(1:iz,j))
  enddo
  if(lnewdat) then
     navg(iseq)=navg(iseq) + 1           !voce 194: il conteggio resta anche senza media (come WSJT-X)
     if(associated(s1a)) then            !voce 194: senza media niente s1a
        if(q65_work%windows) then           !voce 564: peso diverso per ogni bin (pulizia per finestra)
           call q65_average_bins(s1,iz,jz)
        else
        ntc=min(navg(iseq),4)               !Averaging time constant in sequences
        u=1.0/ntc
        s1a(:,:,iseq)=u*s1 + (1.0-u)*s1a(:,:,iseq)
        endif
     endif
   endif

  return
end subroutine q65_symspec

subroutine q65_average_bins(s1,iz,jz)

! IC8TEM-Claude (22/12, voce 564): somma il periodo nella media come sopra (costante di tempo 4 periodi), ma col conto
! dei periodi di ogni bin: dove q65_clear_band ha appena pulito si riparte da 1, il resto della banda va avanti.

  real s1(iz,jz)
  real u(iz)
  integer, allocatable :: keep(:,:)
  integer nkeep

  if(allocated(q65_work%bin_weight)) then
     if(size(q65_work%bin_weight,1).ne.iz) then     !cambiato il bordo alto (voce 194): le righe comuni restano
        nkeep=min(iz,size(q65_work%bin_weight,1))
        allocate(keep(iz,0:1))
        keep=0
        keep(1:nkeep,:)=q65_work%bin_weight(1:nkeep,:)
        call move_alloc(keep,q65_work%bin_weight)
        allocate(keep(iz,0:1))
        keep=0
        keep(1:nkeep,:)=q65_work%bin_count(1:nkeep,:)
        call move_alloc(keep,q65_work%bin_count)
     endif
  else                                              !finestre appena accese: fin qui la somma era uguale per tutti
     allocate(q65_work%bin_weight(iz,0:1),q65_work%bin_count(iz,0:1))
     q65_work%bin_weight(:,0)=navg(0)
     q65_work%bin_weight(:,1)=navg(1)
     q65_work%bin_weight(:,iseq)=navg(iseq)-1
     q65_work%bin_count=q65_work%bin_weight
  endif
  if(navg(iseq).le.1) then                          !media appena azzerata (Clear Avg, modo o periodo cambiati)
     q65_work%bin_weight(:,iseq)=0
     q65_work%bin_count(:,iseq)=0
  endif
  q65_work%bin_weight(:,iseq)=q65_work%bin_weight(:,iseq)+1
  q65_work%bin_count(:,iseq)=q65_work%bin_count(:,iseq)+1
  u=1.0/min(q65_work%bin_weight(:,iseq),4)
  do j=1,jz
     s1a(1:iz,j,iseq)=u*s1(1:iz,j) + (1.0-u)*s1a(1:iz,j,iseq)
  enddo

  return
end subroutine q65_average_bins

subroutine q65_clear_band(i1,i2)

! IC8TEM-Claude (22/12, voce 564): azzera la media solo nei bin i1..i2 (la banda del corrispondente appena decodificato)

  integer, intent(in) :: i1,i2
  integer k1,k2

  if(.not.associated(s1a) .or. .not.allocated(q65_work%bin_weight)) return
  k1=max(1,i1)
  k2=min(size(s1a,1),size(q65_work%bin_weight,1),i2)
  if(k2.lt.k1) return
  s1a(k1:k2,:,iseq)=0.
  q65_work%bin_weight(k1:k2,iseq)=0
  q65_work%bin_count(k1:k2,iseq)=0

  return
end subroutine q65_clear_band

subroutine q65_clear_signal(dat4,ic,lag,nb)

! IC8TEM-Claude (22/12, voce 564): toglie dalla media i soli toni di un segnale appena letto (ic = bin, lag = passo di
! tempo, nb = bin per lato). Nel Pile-up i chiamanti si sovrappongono: pulendo tutta la banda di uno ripartirebbe da capo
! la media di chi gli sta sopra (revisione)

  use q65_windows, only: q65_erase_signal
  integer, intent(in) :: dat4(13),ic,lag,nb
  integer codeword(63)

  if(.not.associated(s1a)) return
  call q65_enc(dat4,codeword)
  call q65_erase_signal(s1a(:,:,iseq),size(s1a,1),size(s1a,2),ic,lag,j0,mode_q65,codeword,nb)

  return
end subroutine q65_clear_signal

subroutine q65_even_noise(s1,iz,jz,uneven)

! IC8TEM-Claude (22/12, voce 564): per la ricerca del sincronismo sulla media dopo una pulizia per banda. Dove i periodi
! sono meno il rumore oscilla di piu' e darebbe tanti candidati finti, ognuno con i suoi tentativi: gli scarti dal livello
! di ogni bin si stringono quanto basta. Dove c'e' un periodo solo quella media e' il periodo stesso: si cerca soltanto se
! i suoi sincronismi non sono ancora stati provati (singles_done).

  use q65_windows, only: q65_average_gain
  integer, intent(in) :: iz,jz
  real, intent(inout) :: s1(iz,jz)
  logical, intent(out) :: uneven
  real gain(iz),level(iz)
  integer j

  uneven=.false.
  if(.not.associated(s1a) .or. .not.allocated(q65_work%bin_count)) return
  if(size(q65_work%bin_count,1).ne.iz) return
  if(all(q65_work%bin_count(:,iseq).eq.q65_work%bin_count(1,iseq))) return
  uneven=.true.
  call q65_average_gain(q65_work%bin_count(:,iseq),iz,gain)
  if(q65_work%singles_done) then
     where(q65_work%bin_count(:,iseq).lt.2) gain=0.
  endif
  level=sum(s1,2)/jz
  do j=1,jz
     s1(:,j)=level+gain*(s1(:,j)-level)
  enddo

  return
end subroutine q65_even_noise

integer function q65_periods_at(f)

! Periodi sommati nella media alla frequenza f: con le finestre accese contano dall'ultima pulizia di quella finestra

  real, intent(in) :: f
  integer i

  q65_periods_at=navg(iseq)
  if(.not.q65_work%windows .or. .not.allocated(q65_work%bin_count)) return
  i=max(1,min(size(q65_work%bin_count,1),nint(f/df)))
  q65_periods_at=q65_work%bin_count(i,iseq)

  return
end function q65_periods_at

subroutine q65_dec_q3(s1,iz,jz,s3,LL,ipk,jpk,snr2,dat4,idec,decoded)

! Copy synchronized symbol energies from s1 into s3, then attempt a q3 decode.

  character*37 decoded
  integer dat4(13)
  real s1(iz,jz)
  real s3(-64:LL-65,63)

  call q65_s1_to_s3(s1,iz,jz,ipk,jpk,LL,mode_q65,sync,s3)

  nsubmode=0
  if(mode_q65.eq.2) nsubmode=1
  if(mode_q65.eq.4) nsubmode=2
  if(mode_q65.eq.8) nsubmode=3
  if(mode_q65.eq.16) nsubmode=4
  if(mode_q65.eq.32) nsubmode=5
  baud=12000.0/nsps

  if(q65_bessel_mode.ge.2 .and. q65_mfac.eq.1) then                 !voce 716
     call q65_dec1(s3,nsubmode,-1.0,esnodb,irc,dat4,decoded)
     nrc=irc
     if(irc.ge.0) then
        snr2=esnodb - db(2500.0/baud) + 3.0
        idec=3
        return
     endif
  endif

  do ibw=ibwa,ibwb
     b90=1.72**ibw
     b90ts=b90/(baud*q65_mfac)
     call q65_dec1(s3,nsubmode,b90ts,esnodb,irc,dat4,decoded)
     nrc=irc
     if(irc.ge.0) then
        snr2=esnodb - db(2500.0/baud) + 3.0     !Empirical adjustment
        idec=3
        exit
     endif
  enddo

  return
end subroutine q65_dec_q3

subroutine q65_dec_q012(s3,LL,snr2,dat4,idec,decoded)

! Do separate passes attempting q0, q1, q2 decodes.
  
  character*37 decoded
  character*78 c78
  integer dat4(13)
  real s3(-64:LL-65,63)
  logical lapcqonly

  nsubmode=0
  if(mode_q65.eq.2) nsubmode=1
  if(mode_q65.eq.4) nsubmode=2
  if(mode_q65.eq.8) nsubmode=3
  if(mode_q65.eq.16) nsubmode=4
  if(mode_q65.eq.32) nsubmode=5   ! voce 730, da WSJT-X e7cf287ec: come in q65_dec_q3
  
  baud=12000.0/nsps
  iaptype=0
  nQSOprogress=0    !### TEMPORARY  ? ###
  ncontest=0
  lapcqonly=.false.
  
  do ipass=0,npasses                  !Loop over AP passes
     apmask=0                         !Try first with no AP information
     apsymbols=0
     if(ipass.ge.1) then
        ! Subsequent passes use AP information appropiate for nQSOprogress
        call q65_ap(nQSOprogress,ipass,ncontest,.false.,lapcqonly,iaptype, &
             apsym0,apmask1,apsymbols1)
        write(c78,1050) apmask1
1050    format(78i1)
        read(c78,1060) apmask
1060    format(13b6.6)
        write(c78,1050) apsymbols1
        read(c78,1060) apsymbols
     endif

     if((q65_work%bessel_on .or. q65_bessel_mode.ge.1) .and. q65_mfac.eq.1) then              !voce 716
        call q65_dec2_narrow(s3,nsubmode,esnodb,irc,dat4,decoded)
        nrc=irc
        if(irc.ge.0) then
           snr2=esnodb - db(2500.0/baud) + 3.0
           idec=iaptype
           go to 100
        endif
     endif

     do ibw=ibwa,ibwb
        b90=1.72**ibw
        b90ts=b90/(baud*q65_mfac)
        call q65_dec2(s3,nsubmode,b90ts,esnodb,irc,dat4,decoded)
        nrc=irc
        if(irc.ge.0) then
           snr2=esnodb - db(2500.0/baud) + 3.0     !Empirical adjustment
           idec=iaptype
           go to 100
        endif
     enddo
  enddo

100 return
end subroutine q65_dec_q012

subroutine q65_ccf_85(s1,iz,jz,nfqso,ia,ia2,ipk,jpk,f0,xdt,imsg_best,   &
     better,ccf1)

! Attempt synchronization using all 85 symbols, in advance of an
! attempt at q3 decoding.  Return ccf1 for the "red sync curve".
  
  real s1(iz,jz)
  real, pointer :: ccf(:,:),best(:)
  real ccf1(-ia2:ia2)
  integer ijpk(2)
  integer itone(85)

  if(allocated(q65_work%list_correlation)) then
     if(size(q65_work%list_correlation,1)/=2*ia2+1) deallocate(q65_work%list_correlation)
  endif
  if(.not.allocated(q65_work%list_correlation)) allocate(q65_work%list_correlation(-ia2:ia2,-53:214))
  if(.not.allocated(q65_work%best_list)) allocate(q65_work%best_list(Q65_MAX_CODEWORDS))
  ccf=>q65_work%list_correlation
  best=>q65_work%best_list(:ncw)
  ipk=0
  jpk=0
  ccf_best=0.
  imsg_best=-1
  do imsg=1,ncw
     i=1
     k=0
     do j=1,85
        if(j.eq.isync(i)) then
           i=i+1
           itone(j)=0
        else
           k=k+1
           itone(j)=codewords(k,imsg) + 1
        endif
     enddo

! Compute 2D ccf using all 85 symbols in the list message
     ccf=0.
     iia=200.0/df

     do lag=lag1,lag2
        do k=1,85
           j=j0 + NSTEP*(k-1) + 1 + lag
           if(j.ge.1 .and. j.le.jz) then
              do i=-ia2,ia2
                 ii=i0+mode_q65*itone(k)+i
                 if(ii.ge.iia .and. ii.le.iz) ccf(i,lag)=ccf(i,lag) + s1(ii,j)
              enddo
           endif
        enddo
     enddo

     ccfmax=maxval(ccf(-ia:ia,:))
     if(ccfmax.gt.ccf_best) then
        ccf_best=ccfmax
        ijpk=maxloc(ccf(-ia:ia,:))
        ipk=ijpk(1)-ia-1
        jpk=ijpk(2)-53-1
        f0=nfqso + ipk*df
        xdt=jpk*dtstep
        imsg_best=imsg
        ccf1=ccf(:,jpk)
     endif
     best(imsg)=ccfmax
  enddo  ! imsg

  better=0.
  if(imsg_best.gt.0) then
     best(imsg_best)=0.
     if(maxval(best)>0.) better=ccf_best/maxval(best)
  endif

  return
end subroutine q65_ccf_85

subroutine q65_ccf_22(s1,iz,jz,nfqso,ntol,ipk,jpk,f0,xdt,ccf2)

! Attempt synchronization using only the 22 sync symbols.  Return ccf2
! for the "orange sync curve".

  real s1(iz,jz)
  real ccf2(iz)                               !Orange sync curve
  real tmp(20,3)
  real, pointer :: xdt2(:),s1avg(:)
  integer, pointer :: indx(:)

  if(allocated(q65_work%timing)) then
     if(size(q65_work%timing)<iz) deallocate(q65_work%timing,q65_work%spectrum_average,q65_work%ordering)
  endif
  if(.not.allocated(q65_work%timing)) then
     allocate(q65_work%timing(iz),q65_work%spectrum_average(iz),q65_work%ordering(iz))
  endif
  xdt2=>q65_work%timing(:iz)
  s1avg=>q65_work%spectrum_average(:iz)
  indx=>q65_work%ordering(:iz)

  ia=max(nfa,100)/df
  ib=min(nfb,4900)/df
  if(max_drift.ne.0) then
     ia=max(nint(100/df),nint((nfqso-ntol)/df))
     ib=min(nint(4900/df),nint((nfqso+ntol)/df))
  endif
  if(ia.ge.ib) ia=ib-ntol/df
  ia=max(1,ia)
  ib=min(iz,ib)
  if(ia>ib) then
     ipk=0
     jpk=0
     f0=nfqso
     xdt=0.
     drift=0.
     ncand=0
     candidates=0.
     ccf2=0.
     return
  endif

  do i=ia,ib
     s1avg(i)=sum(s1(i,1:jz))
  enddo

  ccfbest=0.
  ibest=0
  lagpk=0
  lagbest=0
  idrift_max=0
  idrift_best=0

  do i=ia,ib
     ccfmax=0.
     do lag=lag1,lag2
        do idrift=-max_drift,max_drift
           ccft=0.
           do kk=1,22
              k=isync(kk)
              ii=i + nint(idrift*(k-43)/85.0)
              if(ii.lt.1 .or. ii.gt.iz) cycle
              n=NSTEP*(k-1) + 1
              j=n+lag+j0
              if(j.ge.1 .and. j.le.jz) ccft=ccft + s1(ii,j)
           enddo  ! kk
           ccft=ccft - (22.0/jz)*s1avg(i)
           if(ccft.gt.ccfmax) then
              ccfmax=ccft
              lagpk=lag
              idrift_max=idrift
           endif
        enddo  ! idrift
     enddo  ! lag

     ccf2(i)=ccfmax
     xdt2(i)=lagpk*dtstep

     if(ccfmax.gt.ccfbest .and. abs(i*df-nfqso).le.ftol) then
        ccfbest=ccfmax
!        snrbest=snr  ! snrbest not used. snr may be uninitialized.
        ibest=i
        lagbest=lagpk
        idrift_best=idrift_max
     endif
  enddo  ! i

! Parameters for the top candidate:
  ipk=ibest - i0
  jpk=lagbest
  f0=nfqso + ipk*df
  xdt=jpk*dtstep
  drift=df*idrift_best
  ccf2(:ia)=0.
  ccf2(ib:)=0.

! Save parameters for best candidates
  jzz=ib-ia+1
  call indexx(ccf2(ia:ib),jzz,indx)

  call pctile(ccf2(ia:ib),jzz,50,ave)
  call pctile(ccf2(ia:ib),jzz,84,base)
  rms=base-ave
  ncand=0
  candidates=0.
  if(rms<=0.) return
  maxcand=20
  do j=1,20
     k=jzz-j+1
     if(k.lt.1 .or. k.gt.iz) cycle
     i=indx(k)+ia-1
     f=i*df
     i3=max(1, i-mode_q65)
     i4=min(iz,i+mode_q65)
     biggest=maxval(ccf2(i3:i4))
     if(ccf2(i).ne.biggest) cycle
     snr=(ccf2(i)-ave)/rms
     if(snr.lt.6.0) exit
     ncand=ncand+1
     candidates(ncand,1)=snr
     candidates(ncand,2)=xdt2(i)
     candidates(ncand,3)=f
     if(ncand.ge.maxcand) exit
  enddo

! Resort the candidates back into frequency order
  tmp(1:ncand,1:3)=candidates(1:ncand,1:3)
  candidates=0.
  call indexx(tmp(1:ncand,3),ncand,indx)
  do i=1,ncand
     candidates(i,1:3)=tmp(indx(i),1:3)
  enddo

  return
end subroutine q65_ccf_22

subroutine q65_merge_init()
  character*8 cenv
  integer ist
  if(q65_merge_opt.ge.0) return
  q65_merge_opt=1
  call get_environment_variable('NBM_Q65_MERGE',cenv,status=ist)
  if(ist.eq.0 .and. cenv(1:1).eq.'0') q65_merge_opt=0
end subroutine q65_merge_init

subroutine q65_fade_init()
  character*8 cenv
  integer ist
  if(q65_fade_mode.ge.0) return
  q65_fade_mode=1
  call get_environment_variable('NBM_Q65_FADE',cenv,status=ist)
  if(ist.eq.0) then
     if(cenv(1:1).eq.'g' .or. cenv(1:1).eq.'G' .or. cenv(1:1).eq.'0') q65_fade_mode=0
     if(cenv(1:1).eq.'b' .or. cenv(1:1).eq.'B' .or. cenv(1:1).eq.'2') q65_fade_mode=2
  endif
end subroutine q65_fade_init

subroutine q65_trials_init()
! IC8TEM-Claude (23/12, voce 716): interruttori delle prove, spenti di base
  character*8 cenv
  integer ist
  if(q65_bessel_mode.lt.0) then
     q65_bessel_mode=0
     call get_environment_variable('NBM_Q65_BESSEL',cenv,status=ist)
     if(ist.eq.0 .and. (cenv(1:1).eq.'1' .or. cenv(1:1).eq.'2')) q65_bessel_mode=ichar(cenv(1:1))-ichar('0')
  endif
  if(q65_raw_mode.lt.0) then
     q65_raw_mode=0
     call get_environment_variable('NBM_Q65_RAW',cenv,status=ist)
     if(ist.eq.0 .and. (cenv(1:1).eq.'1' .or. cenv(1:1).eq.'2')) q65_raw_mode=ichar(cenv(1:1))-ichar('0')
  endif
end subroutine q65_trials_init

subroutine q65_dec2_narrow(s3,nsubmode,esnodb,irc,dat4,decoded)

! IC8TEM-Claude (23/12, voce 716): come q65_dec2, con la metrica di Bessel sul bin centrale di ogni tono (nessun allargamento)

  use packjt77
  real s3(64*(2+2**nsubmode),63)
  real s3prob(0:63,63)
  integer dat4(13)
  character c77*77,decoded*37
  logical unpk77_success

  decoded='                                     '
  dat4=0
  esnodb=0.
  irc=-1
  if(maxval(s3)<=0.) return
  call q65_intrinsics_narrow(s3,nsubmode,s3prob)
  call q65_dec(s3,s3prob,APmask,APsymbols,maxiters,esnodb,dat4,irc)
  if(sum(dat4).le.0) irc=-2
  if(irc.lt.0) return
  q65_work%bessel=.true.
  write(c77,1000) dat4(1:12),dat4(13)/2
1000 format(12b6.6,b5.5)
  call q65_unpack(c77,0,decoded,unpk77_success)

  return
end subroutine q65_dec2_narrow

subroutine q65_dec1(s3,nsubmode,b90ts,esnodb,irc,dat4,decoded)

! Attmpt a full-AP list decode.

  use packjt77
  real s3(64*(2+2**nsubmode),63)
  real s3prob(0:63,63)                   !Symbol-value probabilities
  integer dat4(13)
  character c77*77,decoded*37
  logical unpk77_success

  call q65_fade_init()
  do ifm=1,merge(2,1,q65_fade_mode.eq.2)
  nFadingModel=q65_fade_mode
  if(q65_fade_mode.eq.2) nFadingModel=2-ifm   !1 then 0
  decoded='                                     '
  if(ncw<=0.or.maxval(s3)<=0.) then
     dat4=0
     esnodb=0.
     irc=-1
     return
  endif
  if(b90ts.lt.0.) then                                              !voce 716
     call q65_intrinsics_narrow(s3,nsubmode,s3prob)
  else
  call q65_intrinsics_ff(s3,nsubmode,b90ts,nFadingModel,s3prob)
  endif
  call q65_dec_fullaplist(s3,s3prob,codewords,ncw,esnodb,dat4,plog,irc)
  if(sum(dat4).le.0) irc=-2
! NBMODES (fix 5): con la modalita' "entrambe" il secondo modello di fading deve superare
! una soglia piu' alta, perche' ogni prova in piu' e' una possibilita' in piu' di falso
  plog_min_eff=PLOG_MIN
  if(q65_fade_mode.eq.2 .and. ifm.eq.2) plog_min_eff=PLOG_MIN+20.0
  if(irc.ge.0 .and. plog.gt.plog_min_eff) then
     write(c77,1000) dat4(1:12),dat4(13)/2
1000 format(12b6.6,b5.5)
     call q65_unpack(c77,0,decoded,unpk77_success) !Unpack to get msgsent
     q65_work%bessel=b90ts.lt.0.
  else
     irc=-1
  endif
  nrc=irc
  if(irc.ge.0) exit
  enddo

  return
end subroutine q65_dec1

subroutine q65_dec2(s3,nsubmode,b90ts,esnodb,irc,dat4,decoded)

! Attempt a q0, q1, or q2 decode using spcified AP information.

  use packjt77
  real s3(64*(2+2**nsubmode),63)
  real s3prob(0:63,63)                   !Symbol-value probabilities
  integer dat4(13)
  character c77*77,decoded*37
  logical unpk77_success

  call q65_fade_init()
  do ifm=1,merge(2,1,q65_fade_mode.eq.2)
  nFadingModel=q65_fade_mode
  if(q65_fade_mode.eq.2) nFadingModel=2-ifm   !1 then 0
  decoded='                                     '
  dat4=0
  esnodb=0.
  irc=-1
  if(maxval(s3)<=0.) return
  call q65_intrinsics_ff(s3,nsubmode,b90ts,nFadingModel,s3prob)
  call q65_dec(s3,s3prob,APmask,APsymbols,maxiters,esnodb,dat4,irc)
  if(sum(dat4).le.0) irc=-2
  nrc=irc
  if(irc.ge.0) exit
  enddo
  if(irc.ge.0) then
     q65_work%bessel=.false.
     write(c77,1000) dat4(1:12),dat4(13)/2
1000 format(12b6.6,b5.5)
     call q65_unpack(c77,0,decoded,unpk77_success) !Unpack to get msgsent
  endif

  return
end subroutine q65_dec2

subroutine q65_s1_to_s3(s1,iz,jz,ipk,jpk,LL,mode_q65,sync,s3)

! Copy synchronized symbol energies from s1 (or s1a) into s3.

  real s1(iz,jz)
  real s3(-64:LL-65,63)
  real sync(85)                          !sync vector
  
  if(q65_mfac.gt.1) then
! NBMODES-IC8TEM: merged bins. Merged bin i' is centred on s1 bin
! c0+i'*m and averages m adjacent bins (fix 4: no overlap),
! so tone centres stay aligned and the +/-64-bin window becomes +/-64*m.
     m=q65_mfac
     mh=m/2
     ic0=i0+ipk+mode_q65*m
     j=j0+jpk-7
     n=0
     do k=1,85
        j=j+8
        if(sync(k).gt.0.0) cycle
        n=n+1
        s3(:,n)=0.
        if(j.lt.1 .or. j.gt.jz) cycle
        do ii=-64,LL-65
           ic=ic0+ii*m
           xs=0.
! NBMODES (fix 3, 4): m bin adiacenti senza sovrapposizione e media, cosi' il rumore resta
! a 1.0 come nei bin normali (metrica del fading e filtro dei birdie corretti)
           nb=0
           do id=-mh,mh-1
              if(ic+id.lt.1 .or. ic+id.gt.iz) cycle
              xs=xs+s1(ic+id,j)
              nb=nb+1
           enddo
           if(nb.gt.0) xs=xs/nb
           s3(ii,n)=xs
        enddo
     enddo
     call q65_bzap(s3,LL)
     return
  endif

  i1=i0+ipk-64 + mode_q65
  i2=i1+LL-1
! IC8TEM-Claude (25/12, voce 780): se la finestra passa il bordo alto (5000 Hz) prima non si copiava niente e il segnale era
! perso. Si copia quello che c'e'; ai toni piu' alti si da' il livello medio, che per il decoder non dice niente
  if(i1.ge.1 .and. i2.gt.iz .and. i1+LL/2.le.iz) then
     nin=iz-i1+1
     n=0
     j=j0+jpk-7
     do k=1,85
        j=j+8
        if(sync(k).gt.0.0) cycle
        n=n+1
        if(j.lt.1 .or. j.gt.jz) cycle
        s3(-64:nin-65,n)=s1(i1:iz,j)
        s3(nin-64:LL-65,n)=sum(s1(i1:iz,j))/nin
     enddo
  endif
  if(i1.ge.1 .and. i2.le.iz) then
     j=j0+jpk-7
     n=0
     do k=1,85
        j=j+8
        if(sync(k).gt.0.0) then
           cycle
        endif
        n=n+1
        if(j.ge.1 .and. j.le.jz) s3(-64:LL-65,n)=s1(i1:i2,j)
     enddo
  endif
  call q65_bzap(s3,LL)                   !Zap birdies
  
  return
end subroutine q65_s1_to_s3

subroutine q65_write_red(iz,xdt,ccf2_avg,ccf2)

! Write data for the red and orange sync curves to LU 17.

  real ccf2_avg(iz)
  real ccf2(iz)

  i1=max(1,nint(nfa/df))
  i2=min(iz,int(nfb/df))
  y0=minval(ccf2(i1:i2))
  y0_avg=minval(ccf2_avg(i1:i2))
  g=0.4
  g_avg=0.
  if(navg(iseq).ge.2) g_avg=g
  rewind 17
  write(17,1000) xdt,g_avg*minval(ccf2_avg),g_avg*maxval(ccf2_avg)
  do i=i1,i2
     freq=i*df
     y1=g_avg*(ccf2_avg(i)-y0_avg)
     y2=g*(ccf2(i)-y0)
     write(17,1000) freq,y1,y2
1000 format(f10.3,2f15.6)
  enddo
  flush(17)

  return
end subroutine q65_write_red

subroutine q65_sync_curve(ccf1,ia,ib,rms1)

! Condition the red or orange sync curve for plotting.

  real ccf1(ia:ib)

  ic=(ib-ia)/8;
  nsum=2*(ic+1)

  base1=(sum(ccf1(ia:ia+ic)) + sum(ccf1(ib-ic:ib)))/nsum
  ccf1=ccf1-base1
  sq=dot_product(ccf1(ia:ia+ic),ccf1(ia:ia+ic)) +         &
       dot_product(ccf1(ib-ic:ib),ccf1(ib-ic:ib))
  rms1=0.
  if(nsum.gt.0) rms1=sqrt(sq/nsum)
  if(rms1.gt.0.0) ccf1=ccf1/rms1
!  smax1=maxval(ccf1)
!  if(smax1.gt.10.0) ccf1=10.0*ccf1/smax1

  return
end subroutine q65_sync_curve

subroutine q65_bzap(s3,LL)

  parameter (NBZAP=15)
  real s3(-64:LL-65,63)
  integer ipk1(1)
  integer, pointer :: hist(:)

  if(allocated(q65_work%birdie_histogram)) then
     if(size(q65_work%birdie_histogram)<LL) deallocate(q65_work%birdie_histogram)
  endif
  if(.not.allocated(q65_work%birdie_histogram)) allocate(q65_work%birdie_histogram(-64:LL-65))
  hist(-64:)=>q65_work%birdie_histogram(-64:LL-65)
  hist=0
  do j=1,63
     ipk1=maxloc(s3(:,j))
     i=ipk1(1) - 65
     hist(i)=hist(i)+1
  enddo
  if(maxval(hist).gt.NBZAP) then
     do i=-64,LL-65
        if(hist(i).gt.NBZAP) s3(i,1:63)=1.0
     enddo
  endif

  return
end subroutine q65_bzap

subroutine q65_snr(dat4,dtdec,f0dec,mode_q65,snr2)

! Estimate SNR of a decoded transmission by aligning the spectra of
! all 85 symbols.
  
  integer dat4(13)
  integer codeword(63)
  integer itone(85)
  real, pointer :: spec(:)

  if(allocated(q65_work%snr_spectrum)) then
     if(size(q65_work%snr_spectrum)<iz0) deallocate(q65_work%snr_spectrum)
  endif
  if(.not.allocated(q65_work%snr_spectrum)) allocate(q65_work%snr_spectrum(iz0))
  spec=>q65_work%snr_spectrum(:iz0)
  call q65_enc(dat4,codeword)
  i=1
  k=0
  do j=1,85
     if(j.eq.isync(i)) then
        i=i+1
        itone(j)=0
     else
        k=k+1
        itone(j)=codeword(k) + 1
     endif
  enddo

  spec=0.
  lagpk=nint(dtdec/dtstep)
  do k=1,85
     j=j0 + NSTEP*(k-1) + 1 + lagpk
     if(j.ge.1 .and. j.le.jz0) then
        do i=1,iz0
           ii=i+mode_q65*itone(k)
           if(ii.ge.1 .and. ii.le.iz0) spec(i)=spec(i) + s1(ii,j)
        enddo
     endif
  enddo

  i0=nint(f0dec/df)
! IC8TEM-Claude (22/12, voce 558, DK5EW: «NBMODES seems SNR not adjusted, dB report much different»; Q65-60A EME,
! CQ HG80BAY: MSHV -19/-22/-20, NBMODES -3/-14/-14). Finestra di nuovo fissa, come WSJT-X e MSHV. La «fix 6» la
! allargava con «width», ma senza nominativo DX ccf1 e' tutta zero e width vale l'intera ricerca (2 x F Tol); con
! il DX e' la meta' altezza di una curva col fondo di rumore dentro. Il rumore diventava cosi' «segnale» (fino a
! +-833 Hz). Con spread di 100-300 Hz (60D, 60E) la finestra fissa da' gia' l'SNR giusto.
! Rumore preso solo dai lati liberi (vicino al bordo della banda la finestra non si sovrappone al segnale).
  nsum=max(10*mode_q65,nint(50.0/df))
  ia=max(1,i0-2*nsum)
  ib=min(iz0,i0+2*nsum)
  nlow=0
  nhigh=0
  sum1=0.
  sum2=0.
  if(i0-2*nsum.ge.1) then
     sum1=sum(spec(ia:ia+nsum-1))
     nlow=nsum
  endif
  if(i0+2*nsum.le.iz0) then
     sum2=sum(spec(ib-nsum+1:ib))
     nhigh=nsum
  endif
  if(nlow+nhigh.eq.0) then                !finestra piu' larga della banda: come WSJT-X
     sum1=sum(spec(ia:ia+nsum-1))
     sum2=sum(spec(ib-nsum+1:ib))
     nlow=nsum
     nhigh=nsum
  endif
  avg=(sum1+sum2)/float(nlow+nhigh)
  spec=spec/avg                          !Baseline level is now 1.0
  smax=maxval(spec(ia:ib))
  sig_area=sum(spec(ia+nsum:ib-nsum)-1.0)
  w_equiv=sig_area/(smax-1.0)
  snr2=db(max(1.0,sig_area)) - db(2500.0/df)

  return
end subroutine q65_snr

subroutine q65_hist(if0,msg0,dxcall,dxgrid)

! Save the MAXHIST most receent decodes, and their f0 values; or, if
! dxcall is present, look up the most recent dxcall and dxgrid at the
! specified f0.

  parameter (MAXHIST=100)
  integer,intent(in) :: if0                         !Audio freq of decode
  character(len=37),intent(in),optional :: msg0     !Decoded message
  character(len=12),intent(inout),optional :: dxcall  !Second callsign in message
  character(len=6),intent(inout),optional :: dxgrid   !Third word in msg, if grid

  character*6 g1
  character(len=37), pointer :: msg(:)
  logical isgrid                                 !Statement function


  isgrid(g1)=g1(1:1).ge.'A' .and. g1(1:1).le.'R' .and. g1(2:2).ge.'A' .and. &
       g1(2:2).le.'R' .and. g1(3:3).ge.'0' .and. g1(3:3).le.'9' .and.       &
       g1(4:4).ge.'0' .and. g1(4:4).le.'9' .and. g1(1:4).ne.'RR73'

  msg=>q65_work%history
  if(present(dxcall)) go to 100                  !This is a lookup request

  if(nhist.eq.MAXHIST) then
     nf0(1:MAXHIST-1)=nf0(2:MAXHIST)             !List is full, must make room
     msg(1:MAXHIST-1)=msg(2:MAXHIST)
     nhist=MAXHIST-1
  endif
  nhist=nhist+1                                  !Insert msg0 at end of list
  nf0(nhist)=if0
  msg(nhist)=msg0
  go to 900

100 if(dxcall(1:3).ne.'   ') go to 900
  dxcall='            '                        !This is a lookup request
  dxgrid='      '
! Look for a decode close to if0, starting with most recent ones
  do i=nhist,1,-1                     
     if(abs(nf0(i)-if0).gt.10) cycle
     i1=index(msg(i),' ')
     if(i1.ge.4 .and. i1.le.13) then
        i2=index(msg(i)(i1+1:),' ') + i1
        dxcall=msg(i)(i1+1:i2-1)                 !Extract dxcall
        g1=msg(i)(i2+1:i2+4)
        if(isgrid(g1)) dxgrid=g1(1:4)            !Extract dxgrid
        exit
     endif
  enddo

900 return
end subroutine q65_hist

subroutine q65_hist2(nfreq,msg0,callers,nhist2,persist)

  use types, only: q3list
  use prog_args, only: data_dir
  use q65_callers, only: Q65_MAX_CALLERS,q65_record_caller,q65_save_callers
  implicit none
  integer, intent(in) :: nfreq
  character(len=*), intent(in) :: msg0
  type(q3list), intent(inout) :: callers(Q65_MAX_CALLERS)
  integer, intent(inout) :: nhist2
  logical, intent(in) :: persist
  integer :: status,time

  call q65_record_caller(callers,nhist2,nfreq,msg0,time())
  if(persist) call q65_save_callers(trim(data_dir)//'/tsil.3q',callers,nhist2,status)
end subroutine q65_hist2

end module q65
