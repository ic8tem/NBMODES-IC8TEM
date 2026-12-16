! ft8var_rc9.f90 - parti del decoder FT8 di JTDX 2.2.160-rc9 portate nel motore multithread.
!
! IC8TEM-Claude (15/12, porting rc9 in ft8var): la rc9 non ha un sorgente pubblico; queste routine
! sono ricostruite dal binario jtdxjt9 (ft8_remove_tone 0x55b8b0, ft8_downsample 0x531190, ft8b
! 0x430d20). JTDX e' GPLv3 (UA3DJY, ES1JA e team JTDX); il porting resta GPLv3.
!
! Cosa c'e' qui:
!  - rc9_prepare: una volta per periodo, prima della regione parallela: fondo spettrale (sbase,
!    lo stesso di WSJT-X), stato del periodo (audio dal vivo o no, campioni ricevuti) e tabelle;
!  - rc9_remove_tone: toglie fino a 2 portanti dal segmento di spettro di un candidato. Di norma un
!    notch su c1; sul thread QSO, vicino alla frequenza RX, una sola volta per periodo, sottrae
!    invece la portante dall'audio;
!  - rc9_tail_last: indice dell'ultimo campione a 200 Hz ricevuto, per attenuare la coda nelle
!    decodifiche anticipate.
!
! Differenze volute rispetto al binario:
!  1. la frequenza del tono da sottrarre e' calcolata dall'inizio vero del segmento (f0-6.94 Hz);
!     la rc9 usa ancora f0-5.75, l'inizio della versione 2022, e sbaglia di circa +1.2 Hz;
!  2. la rc9 sottrae dal dd8 globale; qui si sottrae dal residuo del worker QSO, che poi ricalcola
!     il proprio spettro. mtd_invalidate_spectrum toglie anche la generazione del residuo del worker,
!     quindi al passo successivo mtd_publish_worker riparte dal residuo canonico: l'effetto vale solo per
!     i candidati restanti di quel passo sul thread QSO;
!  4. (16/12, voce 439, revisione) il candidato che fa la sottrazione ha comunque il notch su c1 (c1 era gia'
!     copiato prima della sottrazione); la sottrazione si fa solo se la portante e' fuori dalla banda del
!     segnale (f0-3..f0+47 Hz) e mai col filtro largo NFILT 1800 (a 6,25 Hz attenua ancora di 0,55: toglieva
!     anche i toni FT8 vicini); il fondo spettrale si calcola solo alla prima sottrazione del periodo.
!  3. la coda: la rc9 lo fa solo per tre valori di kin (169344, 158976, 176256) e usa una dt che nel
!     binario sembra non inizializzata; qui si usa kin/60 per qualunque decodifica anticipata e la
!     dt del candidato.

module ft8var_rc9

  implicit none
  private

  public :: rc9_prepare, rc9_remove_tone, rc9_xbase, rc9_tail_last, rc9_enabled, rc9_tone, rc9_freq

  integer, parameter :: NMAXRT=180000
  integer, parameter :: NH1=1920
  integer, parameter :: NFILTB=3200, NFILTC=3500
  integer, parameter :: LB=NFILTB/2, LC=NFILTC/2
  real, parameter :: taper7(7)=(/0.9045085,0.6545085,0.3454915,0.0,0.3454915,0.6545085,0.9045085/)
  real, parameter :: widlim(8)=(/0.30,0.34,0.39,0.44,0.52,0.61,0.72,0.83/)
  integer, parameter :: notchhw(9)=(/4,6,10,14,20,25,30,33,39/)

! IC8TEM-Claude (16/12, voce 439): di serie spento. Misure da disco su C, DN, N (sintetici) e r15 (15 file veri):
! con 7 (tutto) C 415 -> 419, DN 286 -> 285 con la falsa «CQ RP7LJR NP02», r15 -81/+81 righe rispetto a rc9
! spento; con 1 (solo portanti) DN 285 e la stessa falsa; con 2 C 414, r15 -13/+2. Anche sugli 81 WAV del 15/12
! (22:48-23:15) confrontati con l'ALL.TXT di NBMODES ufficiale la rc9 accesa ritrova l'1% in meno (sotto -20 dB
! 92% -> 87%). Resta per le prove: menu Decodifica (nbm_rc9.cfg) o NBM_RC9.
  integer, parameter :: RC9_DEFAULT=0
  ! interruttore generale: .false. riporta ft8var al comportamento di prima
  logical, save :: rc9_enabled=RC9_DEFAULT.ne.0
! IC8TEM-Claude (16/12, voce 439): NBM_RC9 e' una maschera delle parti, per le prove: 1 portanti (segmento
! f0-6.94..f0+56.94 e remove_tone), 2 ricerca in frequenza a passi di 0.5 Hz, 4 coda nelle anticipate. 0 spento.
  logical, save :: rc9_tone=iand(RC9_DEFAULT,1).ne.0,rc9_freq=iand(RC9_DEFAULT,2).ne.0, &
       rc9_tail=iand(RC9_DEFAULT,4).ne.0
  integer, save :: rc9_envmask=RC9_DEFAULT   ! NBM_RC9 (o di serie), se la GUI non ha scritto nbm_rc9.cfg
  logical, save :: lbuf=.false.              ! buffer e filtri della parte portanti pronti

  real, save :: sbase(NH1)=0.
  logical, save :: lbase=.false.          ! sbase valido per questo periodo
  integer, save :: nfa_base=200,nfb_base=4000   ! banda per il fondo, calcolato solo se serve
  logical(1), save :: lsubtone=.true.     ! sottrazione della portante ancora disponibile
  logical, save :: llive=.false.          ! audio dal vivo (non da disco, non riprova filtrata)
  integer, save :: nkin=NMAXRT            ! campioni ricevuti

  complex, save :: filtb_lo(LB),filtb_hi(LB),filtc_lo(LC),filtc_hi(LC)
  complex, allocatable, save :: cref(:),cfilt(:)   ! buffer fissi: four2avar tiene i piani per indirizzo
  logical, save :: linit=.false.

contains

  subroutine rc9_prepare(dd,nfa,nfb,kin,live)
! da chiamare fuori dalla regione parallela (o in un omp single), prima di mtd_prepare
    use prog_args, only: temp_dir
    real, intent(in) :: dd(NMAXRT)   ! dd8: il fondo si calcola da li' in rc9_xbase, solo se serve
    integer, intent(in) :: nfa,nfb,kin
    logical, intent(in) :: live
    integer st,ios,m,mask,lu,mcfg
    character(len=8) :: ev
    logical ex

    if(.not.linit) then
! NBM_RC9=0 spegne la parte rc9 (per i confronti A/B senza ricompilare); 1, 2, 4 e somme: solo quelle parti
      call get_environment_variable('NBM_RC9',ev,status=st)
      if(st.eq.0) then
        read(ev,*,iostat=ios) m
        if(ios.eq.0) rc9_envmask=m
      endif
      linit=.true.
    endif
! IC8TEM-Claude (16/12, IC8TEM: «permettimi di scegliere nelle opzioni di decodifica il motore JTDX spinto»):
! la voce del menu Decodifica scrive <temp_dir>/nbm_rc9.cfg (1 acceso, 0 spento), riletto a ogni decodifica;
! se il file non c'e' (decoder da riga di comando) vale NBM_RC9, se no spento.
! Voce 439: nel file 1 vuol dire tutta la rc9 (maschera 7); da 2 a 7 e' la maschera delle parti, come NBM_RC9.
    mask=rc9_envmask
    inquire(file=trim(temp_dir)//'/nbm_rc9.cfg',exist=ex)
    if(ex) then
      open(newunit=lu,file=trim(temp_dir)//'/nbm_rc9.cfg',status='old',action='read',iostat=ios)
      if(ios.eq.0) then
        read(lu,*,iostat=ios) mcfg
        if(ios.eq.0) then
          mask=mcfg
          if(mcfg.eq.1) mask=7
        endif
        close(lu)
      endif
    endif
    rc9_tone=iand(mask,1).ne.0
    rc9_freq=iand(mask,2).ne.0
    rc9_tail=iand(mask,4).ne.0
    rc9_enabled=rc9_tone .or. rc9_freq .or. rc9_tail
! solo se serve la parte delle portanti, e una volta sola: buffer (2,9 MB), filtri e piani FFT da 180000 punti
    if(rc9_tone .and. .not.lbuf) then
      allocate(cref(NMAXRT),cfilt(NMAXRT))
      call make_filter(NFILTB,LB,filtb_lo,filtb_hi)
      call make_filter(NFILTC,LC,filtc_lo,filtc_hi)
! IC8TEM-Claude (16/12, voce 439, revisione 3.2): i due piani di four2avar su cfilt si fanno qui, a vuoto. Con
! '-w 1' FFTW pianifica misurando e azzera l'array: alla prima sottrazione vera cfilt, gia' filtrato, veniva
! azzerato e la sottrazione toglieva zero.
      cfilt=0.
      call four2avar(cfilt,NMAXRT,1,-1,1)
      cfilt=0.
      call four2avar(cfilt,NMAXRT,1,1,1)
      lbuf=.true.
    endif
    llive=live
    nkin=max(0,min(kin,NMAXRT))
    lsubtone=.true.
    lbase=.false.
! IC8TEM-Claude (16/12, voce 439, revisione 3.3): il fondo spettrale (93 FFT) si calcola solo alla prima
! sottrazione del periodo (rc9_xbase), non a ogni decodifica dentro l'omp single con gli altri thread fermi
    nfa_base=nfa; nfb_base=nfb
  end subroutine rc9_prepare

  real function rc9_xbase(f)
! livello di fondo alla frequenza f, come in WSJT-X/JTDX: 10**(0.1*(sbase(nint(f/3.125))-40))
! da chiamare dentro la critical(ft8var_rc9_subtone): calcola il fondo alla prima chiamata del periodo
! dall'audio del periodo (dd8, che nella regione parallela non cambia: i thread sottraggono dai residui)
    use ft8_mod1, only : dd8
    real, intent(in) :: f
    integer i,ia,ib
    rc9_xbase=0.
    if(.not.rc9_enabled) return
    if(.not.lbase) then
! get_spectrum_baseline puo' cambiare nfa/nfb: gli passo delle copie
      ia=nfa_base; ib=nfb_base
      call get_spectrum_baseline(dd8,ia,ib,sbase)
      lbase=.true.
    endif
    i=max(1,min(NH1,nint(f/3.125)))
    rc9_xbase=10.0**(0.1*(sbase(i)-40.0))
  end function rc9_xbase

  integer function rc9_tail_last(xdt)
! -1 se non serve; altrimenti l'ultimo indice di c0 (200 Hz) coperto da audio ricevuto.
! xdt e' la dt del candidato nella convenzione di ft8b (0.5 s di anticipo gia' inclusi a parte).
    real, intent(in) :: xdt
    integer nlast
    rc9_tail_last=-1
    if(.not.rc9_tail .or. .not.llive .or. nkin.ge.NMAXRT .or. nkin.le.0) return
    nlast=nkin/60
    if(nint((xdt+0.5)*200.0)+2536.gt.nlast) rc9_tail_last=nlast
  end function rc9_tail_last

  subroutine make_filter(nfilt,l,flo,fhi)
    use four2a_patience, only: patience_override
    integer, intent(in) :: nfilt,l
    complex, intent(out) :: flo(l),fhi(l)
    complex, allocatable :: cw(:)
    real, allocatable :: window(:)
    real pi,sumw
    integer j
    integer patience
    pi=4.0*atan(1.0)
    allocate(window(-nfilt/2:nfilt/2),cw(NMAXRT))
    do j=-nfilt/2,nfilt/2
      window(j)=cos(pi*j/nfilt)**2
    enddo
    sumw=sum(window)
    cw=0.
    cw(1:nfilt+1)=window/sumw
    cw=cshift(cw,nfilt/2+1)
! IC8TEM-Claude (16/12, voce 439, revisione 3.2): FFTW_ESTIMATE non tocca l'array (con '-w 1' FFTW misurava e
! azzerava cw: filtri a zero per tutta la sessione al primo avvio senza wisdom)
    patience=patience_override
    patience_override=0
    call four2a(cw,NMAXRT,1,-1,1)
    patience_override=patience
    cw=cw/real(NMAXRT)
    flo=cw(1:l)
    fhi=cw(NMAXRT-l+1:NMAXRT)
    deallocate(window,cw)
  end subroutine make_filter

  subroutine rc9_remove_tone(c1,n,fbase,f0,nfqso,lqsothread,residual,subtracted)
! c1(0:n-1)  segmento di spettro del candidato (cxx(ib:it), prima della finestra)
! fbase      frequenza di c1(0) in Hz (ib*0.0625)
! f0         frequenza del candidato
! residual   audio del worker; modificato solo se c'e' la sottrazione
! subtracted .true. se il residuo e' cambiato (lo spettro del worker va ricalcolato)
    integer, intent(in) :: n,nfqso
    complex, intent(inout) :: c1(0:n-1)
    real, intent(in) :: fbase,f0
    logical(1), intent(in) :: lqsothread
    real, intent(inout) :: residual(NMAXRT)
    logical, intent(out) :: subtracted
    real, parameter :: df=0.0625
    real s(0:3199)
    real sw,sx,var,wid,ftone,psum,arg,snrt,xbase
    integer iter,ipk,ipk2,ipkprev,ia,ib,ja,jb,ka,kb,i,j,k,hw
    integer ip(1)
    logical ldo

    subtracted=.false.
    if(.not.rc9_tone .or. n.gt.3200) return
! s(i) corrisponde a c1(i-1): stessa numerazione da 1 della rc9 (s e' 1-based nel binario)
    do i=1,n
      s(i-1)=real(c1(i-1))**2 + aimag(c1(i-1))**2
    enddo
    ipkprev=2048

    do iter=1,2
      if(n-42.lt.42) exit
      ip=maxloc(s(41:n-43)); ipk=ip(1)+41
      if(abs(ipk-ipkprev).le.239) exit           ! stesso picco del giro precedente
      ia=max(1,ipk-50); ib=min(n,ipk+50)
      sw=0.; sx=0.
      do i=ia,ib
        sw=sw+s(i-1); sx=sx+real(i-ipk)*s(i-1)
      enddo
      if(sw.le.0.) exit
      ipk2=nint(sx/sw+real(ipk)); ipkprev=ipk2
      if(ipk2.gt.n .or. ipk2.lt.1) exit
      ja=max(1,ipk2-50); jb=min(n,ipk2+50)
      var=0.
      do i=ja,jb
        var=var+real((i-ipk2)*(i-ipk2))*s(i-1)
      enddo
      var=var/sw
      wid=sqrt(var)*df
      if(wid.gt.1.0) then                         ! non e' un tono puro
        if(iter.eq.1) then
          s(max(1,ipk2-56)-1:min(n,ipk2+56)-1)=0.
          cycle
        endif
        exit
      endif

      ldo=.false.
! IC8TEM-Claude (16/12, voce 439, revisione 3.1): sottrazione solo se la portante e' fuori dalla banda del
! segnale (f0-3..f0+47 Hz): dentro, anche il filtro piu' stretto toglie parte dei toni vicini, per tutti
! i candidati seguenti del worker; li' basta il notch, che tocca solo questo candidato
      ftone=fbase+real(ipk2-1)*df              ! differenza 1 rispetto alla rc9 (vedi testata)
      if(lqsothread .and. abs(f0-real(nfqso)).lt.3.51 .and. &
           (ftone.lt.f0-3.0 .or. ftone.gt.f0+47.0)) then
!$omp critical(ft8var_rc9_subtone)
        if(lsubtone) then
          lsubtone=.false.
          ldo=.true.
        endif
!$omp end critical(ft8var_rc9_subtone)
      endif
      if(ldo) then
        ka=max(1,ipk2-3); kb=min(n,ipk2+3)
        psum=0.
        do k=ka,kb
          psum=psum+s(k-1)
        enddo
!$omp critical(ft8var_rc9_subtone)
        xbase=rc9_xbase(f0)
        snrt=-20.0
        if(xbase.gt.0.) then
          arg=psum/xbase/7.8e9 - 1.0
          if(arg.gt.0.1) snrt=10.0*log10(arg)-27.0
        endif
        call subtract_tone(residual,ftone,snrt)
!$omp end critical(ft8var_rc9_subtone)
        subtracted=.true.
! IC8TEM-Claude (16/12, voce 439, revisione 3.0): niente cycle: c1 era gia' copiato prima della sottrazione,
! quindi anche questo candidato ha il notch qui sotto (prima restava con la portante intera)
      endif

! notch spettrale su c1, centrato su c1(ipk2-1)
      hw=notchhw(9)
      do j=1,8
        if(wid.lt.widlim(j)) then; hw=notchhw(j); exit; endif
      enddo
      do j=-hw,hw
        k=ipk2-1+j
        if(k.lt.0 .or. k.gt.n-1) cycle
        if(j.lt.-hw+3) then
          c1(k)=c1(k)*taper7(j+hw+1)
        else if(j.gt.hw-3) then
          c1(k)=c1(k)*taper7(j-hw+7)
        else
          c1(k)=cmplx(0.0,0.0)
        endif
      enddo
      if(iter.eq.1) s(max(1,ipk2-hw)-1:min(n,ipk2+hw)-1)=0.
      if(ldo .and. iter.eq.1) s(ja-1:jb-1)=0.
    enddo
  end subroutine rc9_remove_tone

  subroutine subtract_tone(dd,ftone,snrt)
! sottrae da dd la portante a ftone Hz (come subtractft8 di WSJT-X, ma con un riferimento a tono
! fisso): filtro scelto dall'SNR della portante (>5 dB: NFILT 3200; altrimenti 3500). Il 1800 della rc9 per
! >17 dB non si usa piu' (16/12, voce 439, revisione 3.1): troppo largo, toglieva anche i toni vicini
    real, intent(inout) :: dd(NMAXRT)
    real, intent(in) :: ftone,snrt
    real pi,dphi,phi
    integer k

    pi=4.0*atan(1.0)
    dphi=ftone*pi/6000.0
    do k=1,NMAXRT
      phi=mod(real(k)*dphi,2.0*pi)
      cref(k)=cmplx(cos(phi),sin(phi))
    enddo
    cfilt=dd*conjg(cref)
    call four2avar(cfilt,NMAXRT,1,-1,1)
    if(snrt.gt.5.0) then
      cfilt(1:LB)=cfilt(1:LB)*filtb_lo
      cfilt(LB+1:NMAXRT-LB)=0.
      cfilt(NMAXRT-LB+1:NMAXRT)=cfilt(NMAXRT-LB+1:NMAXRT)*filtb_hi
    else
      cfilt(1:LC)=cfilt(1:LC)*filtc_lo
      cfilt(LC+1:NMAXRT-LC)=0.
      cfilt(NMAXRT-LC+1:NMAXRT)=cfilt(NMAXRT-LC+1:NMAXRT)*filtc_hi
    endif
    call four2avar(cfilt,NMAXRT,1,1,1)
    cfilt=cfilt*cref
    dd=dd-2.0*real(cfilt)
  end subroutine subtract_tone

end module ft8var_rc9
