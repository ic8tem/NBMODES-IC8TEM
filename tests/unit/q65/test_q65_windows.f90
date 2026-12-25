module q65_windows_callback

  use q65_decode, only: q65_decoder
  implicit none

  integer, parameter :: MAXD=60
  integer :: ndecodes=0
  character(len=37) :: messages(MAXD)=' '
  real :: freqs(MAXD)=0.
  integer :: kinds(MAXD)=0

contains

  subroutine capture(this,nutc,snr1,nsnr,dt,freq,decoded,idec,nused,ntrperiod,iflagdec)
    class(q65_decoder), intent(inout) :: this
    integer, intent(in) :: nutc,nsnr,idec,nused,ntrperiod,iflagdec
    real, intent(in) :: snr1,dt,freq
    character(len=37), intent(in) :: decoded
    if(ndecodes.ge.MAXD) return
    ndecodes=ndecodes+1
    messages(ndecodes)=decoded
    freqs(ndecodes)=freq
    kinds(ndecodes)=idec
  end subroutine capture

  integer function times(message)
    character(len=*), intent(in) :: message
    times=count(messages(1:ndecodes).eq.message)
  end function times

end module q65_windows_callback

program test_q65_windows

! IC8TEM-Claude (22/12, voce 564, ex 175/195). IC8TEM: «q65 avevo in testa di creare un sistema per abbassare l'ftol al
! minimo e creare un ascolto multiplo di spettro audio spezzettato». Q65 a finestre strette multiple:
! i conti del modulo q65_windows, poi periodi interi 60A dal decoder vero (q65_decoder%decode_pcm, la strada del motore).

  use iso_fortran_env, only: int16,int64
  use q65_windows_callback
  use q65_windows
  use q65_decode, only: q65_decoder,q65_options
  use q65_callers, only: Q65_MAX_CALLERS
  use types, only: q3list
  use prog_args, only: data_dir,temp_dir
  implicit none

  integer, parameter :: NTR=60,NSPS=7200,NPTS=NTR*12000
  integer(int16), allocatable :: iwave(:)
  type(q65_decoder) :: decoder
  type(q65_options) :: options
  type(q3list) :: callers(Q65_MAX_CALLERS)
  integer(int64) :: input_id=0
  integer :: nfail=0,nseed,i
  integer, allocatable :: seed(:)
  character(len=*), parameter :: STRONG='K1JT W9XYZ EN37',WEAK='K1JT G4BCD IO91',NEWCALL='K1JT PA3STU JO22'

  data_dir='.'
  temp_dir='.'
  call random_seed(size=nseed)
  allocate(seed(nseed),iwave(300*12000))
  seed=[(56431+977*i,i=1,nseed)]
  call random_seed(put=seed)

  call check_plan()
  call check_spectra()
  call check_average_noise()
  call check_near_strong()
  call check_same_station()
  call check_same_frequency()
  call check_new_message()
  call check_gone()
  call check_caller_listed()
  call check_average_kept()
  call check_clean_bands()
  call check_budget()
  call check_dx_covered()
  call check_strongest_first()
  call check_late_work()
  call check_time_shared()
  call check_not_used()
  call check_noise()
  call check_known_always()
  call check_average_others()
  call check_average_covers()

  call decoder%destroy()
  if(nfail.ne.0) then
     print '(a,i0)', 'prove fallite: ',nfail
     error stop 'Q65: finestre strette multiple'
  endif
  print '(a)', 'Q65 windows collaudo passed'

contains

  subroutine verify(ok,label)
    logical, intent(in) :: ok
    character(len=*), intent(in) :: label
    print '(a,a)', merge('ok     ','ERRORE ',ok),label
    if(.not.ok) nfail=nfail+1
  end subroutine verify

  real function gauss()
    real :: u1,u2
    call random_number(u1)
    call random_number(u2)
    if(u1.lt.1.e-30) u1=1.e-30
    gauss=sqrt(-2.0*log(u1))*cos(6.2831853*u2)
  end function gauss

! ---- modulo: tabella delle finestre

  subroutine check_plan()
    integer, parameter :: periods(5)=[15,30,60,120,300],nsps_of(5)=[1800,3600,7200,16000,41472]
    integer :: ip,is,half,step
    real :: tone
    logical :: wide,overlap
    wide=.true.
    overlap=.true.
    do ip=1,5
       do is=0,5
          call q65_window_plan(periods(ip),is,half,step)
          tone=12000.0/nsps_of(ip)*2**is
          if(half.lt.5 .or. half.lt.2.9*12000.0/nsps_of(ip)) wide=.false.
          if(half.lt.1.4*tone .and. is.le.4) wide=.false.     ! F: solo in tabella, il segnale non sta nella banda
          if(step.lt.1 .or. step.ge.2*half) overlap=.false.
       enddo
    enddo
    call verify(wide,'tabella: almeno 5 Hz, 3 passi di frequenza e una volta e mezza i toni')
    call verify(overlap,'tabella: le finestre vicine si sovrappongono')
    call q65_window_plan(45,0,half,step)
    call verify(half.eq.0,'tabella: periodo che il Q65 non ha, nessuna finestra')
  end subroutine check_plan

! ---- modulo: spettri inventati, due segnali con messaggi diversi

  subroutine check_spectra()
    integer, parameter :: IZ=600,JZ=1000,J0=50,LAG=3,MODE=1
    real, allocatable :: raw(:,:),s(:,:),map(:,:),before(:,:)
    logical, allocatable :: use_bin(:)
    real, parameter :: even(IZ)=1.0
    integer :: word1(63),word2(63),word3(63),k,nb,ic,il,ibest,lagbest,iw,both(63,3)
    real :: u,ave,rms,data1,data2,data3,wrong,sync,z,level,rest,rest2,table(0:63,63)
    logical :: ok
    allocate(raw(IZ,JZ),s(IZ,JZ),before(IZ,JZ),map(IZ,0:10),use_bin(IZ))
    do k=1,63
       call random_number(u)
       word1(k)=min(63,int(64*u))
       call random_number(u)
       word2(k)=min(63,int(64*u))
    enddo
    call add_noise(raw)
    call add_tones(raw,J0,word1,200,LAG,30.0)   ! forte
    call add_tones(raw,J0,word2,230,LAG,2.5)    ! debole, 30 passi piu' su: i toni si incrociano
    use_bin=.true.
    call q65_flatten(raw,IZ,JZ,use_bin,s,ok)
    level=sum(s(400:599,:))/size(s(400:599,:))
    call verify(ok .and. abs(level-1.0).lt.0.05 .and. abs(sum(s(20:120,:))/size(s(20:120,:))-1.0).lt.0.05, &
         'spettri: rumore uguale a 1 anche col filtro della radio')
    call q65_sync_map(s,IZ,JZ,1,IZ,1,IZ,0,10,J0,map)
    call q65_map_level(map,size(map),ave,rms)
    call q65_window_peak(map,1,IZ,0,10,195,205,MODE,ic,il,z)
    call verify(ic.eq.200 .and. il.eq.LAG,'sincronismo: il forte nella sua finestra')
    both(:,1)=0
    both(:,2)=word1
    both(:,3)=word2
    call q65_window_list(s,IZ,JZ,map,1,IZ,0,10,J0,225,235,MODE,both,2,3,ave,rms,-1.0,ibest,lagbest,iw,z)
    call verify(ibest.eq.230 .and. lagbest.eq.LAG .and. iw.eq.3,'lista: il debole nella sua finestra, col suo messaggio')
    before=s
    ic=200
    il=LAG
    call q65_remove_signal(s,IZ,JZ,ic,il,J0,MODE,word1,nb,rest)
    call verify(count(s.ne.before).le.85*15*(2*nb+1),'tolto il forte: cambiano solo le sue celle')
    call q65_word_evidence(s,IZ,JZ,230,LAG,J0,MODE,word2,1.0,even,data2,sync,table)
    call q65_word_evidence(s,IZ,JZ,230,LAG,J0,MODE,word1,1.0,even,wrong,sync,table)
    call q65_word_evidence(s,IZ,JZ,200,LAG,J0,MODE,word1,1.0,even,data1,sync,table)
    print '(a,3f8.1)', '       certezza: messaggio vero, sbagliato, forte gia'' tolto',data2,wrong,data1
    call verify(data2.gt.30.0 .and. wrong.lt.12.0,'certezza: alta col messaggio vero, bassa con uno sbagliato')
    call verify(data1.lt.12.0,'tolto il forte: non si rilegge')
    call q65_sync_map(s,IZ,JZ,1,IZ,1,IZ,0,10,J0,map)
    call q65_map_level(map,size(map),ave,rms)
    call verify((map(200,LAG)-ave)/rms.lt.4.0 .and. (map(230,LAG)-ave)/rms.gt.6.0, &
         'tolto il forte: sparisce il suo sincronismo e resta quello del debole')
! La stessa stazione con un altro finale: 9 simboli dei nominativi uguali, piu' qualcuno per caso (qui 25 in tutto). Con
! un segnale debole la certezza da sola e' alta anche per il messaggio sbagliato: lo ferma il distacco dagli altri
    word3=word1
    word3(1:9)=word2(1:9)
    word3(20:35)=word2(20:35)
    both(:,2)=word2
    both(:,3)=word3
    call add_noise(raw)
    call add_tones(raw,J0,word2,200,LAG,4.5)
    call q65_flatten(raw,IZ,JZ,use_bin,s,ok)
    call q65_word_evidence(s,IZ,JZ,200,LAG,J0,MODE,word3,1.0,even,data3,sync,table)
    z=max(q65_shared_evidence(table,word3),q65_rival_evidence(table,word3,both,3))
    call q65_word_evidence(s,IZ,JZ,200,LAG,J0,MODE,word2,1.0,even,data2,sync,table)
    u=max(q65_shared_evidence(table,word2),q65_rival_evidence(table,word2,both,3))
    print '(a,4f8.1)', '       distacco: messaggio sbagliato, vero',data3,data3-z,data2,data2-u
    call verify(data3.gt.27.0 .and. data3-z.lt.3.0 .and. data2-u.gt.30.0, &
         'distacco: ferma il messaggio che somiglia a quello vero, non quello vero')
! Due stazioni proprio sulla stessa frequenza: i simboli di sincronismo sono nelle stesse celle. Tolta la prima, quello
! della seconda si deve vedere ancora
    call add_noise(raw)
    call add_tones(raw,J0,word1,200,LAG,12.0)
    call add_tones(raw,J0,word2,200,LAG,12.0)
    call q65_flatten(raw,IZ,JZ,use_bin,s,ok)
    ic=200
    il=LAG
    call q65_remove_signal(s,IZ,JZ,ic,il,J0,MODE,word1,nb,rest2)
    call q65_sync_map(s,IZ,JZ,1,IZ,1,IZ,0,10,J0,map)
    call q65_map_level(map,size(map),ave,rms)
    print '(a,2f8.1)', '       energia di troppo: uno solo, in due',rest,rest2
    call verify((map(200,LAG)-ave)/rms.gt.6.0 .and. rest2.gt.4.0 .and. rest2.gt.2.0*rest, &
         'stessa frequenza: tolto uno, il sincronismo dell''altro resta')
! Media: si tolgono i toni di un segnale solo, il resto non si tocca
    before=raw
    data1=q65_word_level(raw,IZ,JZ,200,LAG,J0,MODE,word1)
    data2=q65_word_level(raw,IZ,JZ,200,LAG,J0,MODE,word2)
    call q65_erase_signal(raw,IZ,JZ,200,LAG,J0,MODE,word1,1)
    wrong=q65_word_level(raw,IZ,JZ,200,LAG,J0,MODE,word2)
    data3=q65_word_level(raw,IZ,JZ,200,LAG,J0,MODE,word1)
    print '(a,4f8.1,i8)', '       energia nella media, prima e dopo',data1,data3,data2,wrong,count(raw.ne.before)
    call verify(data1.gt.6.0 .and. data3.lt.0.8 .and. wrong.gt.0.8*data2 .and. count(raw.ne.before).le.85*17*3, &
         'media: tolto un segnale, quello che gli sta sopra resta')
! Di uno forte non deve restare niente, nemmeno mezzo secondo prima o dopo: al periodo dopo si rileggerebbe
    call add_noise(raw)
    call add_tones(raw,J0,word1,200,LAG,300.0)
    call q65_erase_signal(raw,IZ,JZ,200,LAG,J0,MODE,word1,1)
    data1=maxval([(q65_word_level(raw,IZ,JZ,200,LAG+k,J0,MODE,word1),k=-8,8)])
    print '(a,f8.1)', '       energia nella media dopo la pulizia, segnale forte',data1
    call verify(data1.lt.0.8,'media: tolto un segnale forte, non ne resta niente nemmeno spostato nel tempo')
  end subroutine check_spectra

! Media con bande pulite da poco: li' i periodi sono meno e il rumore oscilla di piu'. Dopo la correzione oscilla uguale
  subroutine check_average_noise()
    integer, parameter :: NB=8,NS=20000,NPER(NB)=[1,2,3,4,5,8,12,30]
    real, allocatable :: a(:),x(:)
    real :: gain(NB),spread(NB)
    integer :: k,n
    allocate(a(NS),x(NS))
    call q65_average_gain(NPER,NB,gain)
    do k=1,NB
       a=0.
       do n=1,NPER(k)                          ! stessa somma di q65_average_bins
          call random_number(x)
          x=-log(max(x,1.e-30))
          a=a+(x-a)/min(n,4)
       enddo
       spread(k)=gain(k)*sqrt(sum((a-1.0)**2)/NS)
    enddo
    call verify(maxval(spread).lt.1.05*minval(spread),'media: stesso rumore dove si e'' pulito da poco e altrove')
    call verify(gain(1).lt.0.4 .and. gain(NB).gt.0.999,'media: si stringe solo dove i periodi sono pochi')
  end subroutine check_average_noise

! Rumore degli spettri inventati, con una pendenza di 100 volte come un filtro radio
  subroutine add_noise(x)
    real, intent(out) :: x(:,:)
    real :: u
    integer :: i,j
    do j=1,size(x,2)
       do i=1,size(x,1)
          call random_number(u)
          x(i,j)=-log(max(u,1.e-30))*10.0**(-2.0*i/size(x,1))
       enddo
    enddo
  end subroutine add_noise

! Un segnale negli spettri inventati: 85 toni che salgono e scendono in un simbolo (8 passi), con la pendenza del rumore
  subroutine add_tones(x,j0,word,ifirst,lag,power)
    real, intent(inout) :: x(:,:)
    integer, intent(in) :: j0,word(63),ifirst,lag
    real, intent(in) :: power
    integer, parameter :: isync(22)=[1,9,12,13,15,22,23,26,27,33,35,38,46,50,55,60,62,66,69,74,76,85]
    integer :: m,j,jj,i,k,kd
    k=1
    kd=0
    do m=1,85
       i=ifirst
       if(m.eq.isync(k)) then
          k=min(22,k+1)
       else
          kd=kd+1
          i=ifirst+word(kd)+1
       endif
       jj=8*(m-1)+1+lag+j0
       do j=max(1,jj-7),min(size(x,2),jj+7)
          x(i,j)=x(i,j)+power*(1.0-abs(j-jj)/8.0)**2*10.0**(-2.0*i/size(x,1))
       enddo
    enddo
  end subroutine add_tones

! ---- decoder: periodi interi

  subroutine make_period(text,freq,snr)
    character(len=*), intent(in) :: text(:)
    real, intent(in) :: freq(:),snr(:)
    real, allocatable :: x(:)
    character(len=37) :: msg,sent
    integer :: itone(85),i3,n3,i,k,n,isym
    real :: amp
    real*8 :: phi,twopi
    twopi=6.283185307179586d0
    allocate(x(NPTS))
    do i=1,NPTS
       x(i)=100.0*gauss()
    enddo
    do n=1,size(text)
       msg=text(n)
       call genq65(msg,0,sent,itone,i3,n3,0)
       if(sent.ne.msg) error stop 'genq65 ha cambiato il messaggio'
       amp=sqrt(2.0*100.0**2*2500.0/6000.0*10.0**(0.1*snr(n)))
       phi=0.d0
       do k=1,85*NSPS
          i=k+12000
          isym=(k-1)/NSPS+1
          phi=phi+twopi*(dble(freq(n))+itone(isym)*12000.d0/NSPS)/12000.d0
          if(phi.gt.twopi) phi=phi-twopi
          x(i)=x(i)+amp*real(cos(phi))
       enddo
    enddo
    iwave=0_int16
    iwave(1:NPTS)=nint(max(-32767.0,min(32767.0,x)),int16)
  end subroutine make_period

  subroutine new_session(known)
    integer, intent(in) :: known
    call decoder%initialize()
    call decoder%reset()
    callers=q3list('','',0,0,0)
    callers(1)=q3list('W9XYZ','EN37',1000000,900,0)
    callers(2)=q3list('G4BCD','IO91',1000000,950,0)
    call decoder%set_callers(callers,known)
    options=q65_options()
    options%period=NTR
    options%receive_frequency=1200
    options%tolerance=1000
    options%low_frequency=300
    options%high_frequency=2500
    options%effort=3
    options%contest=1
    options%pileup=.true.
    options%mycall='K1JT'
    options%now=1000000
  end subroutine new_session

  subroutine run_period(sequence)
    integer, intent(in) :: sequence
    integer :: status
    options%utc=10000*(2*sequence/60)+100*mod(2*sequence,60)
    input_id=input_id+1
    ndecodes=0
    call decoder%decode_pcm(capture,iwave,NPTS,options,input_id,status)
    if(status.ne.0) then
       print *,'stato del decoder ',status
       nfail=nfail+1
    endif
  end subroutine run_period

! Il caso della voce: un debole accanto a un forte. Senza finestre il decoder salta tutto quello che sta sulla banda di
! un segnale gia' letto.
  subroutine check_near_strong()
    integer :: before
    call make_period([character(len=37) :: STRONG,WEAK],[900.0,950.0],[-18.0,-25.0])
    call new_session(2)
    call run_period(0)
    call verify(times(STRONG).eq.1,'spente: il forte si legge come sempre')
    call verify(decoder%windows_done.eq.0 .and. decoder%windows_skipped.eq.0,'spente: nessuna finestra')
    before=ndecodes
    call new_session(2)
    options%windows=.true.
    call run_period(0)
    print '(a,3(i0,a))', '       finestre ',decoder%windows_done,', saltate ',decoder%windows_skipped,', ms ', &
         decoder%windows_ms,' '
    call verify(times(STRONG).eq.1 .and. times(WEAK).eq.1,'accese: forte e debole, una riga sola ciascuno')
    call verify(ndecodes.ge.before .and. ndecodes.eq.2,'accese: niente altro in piu''')
    call verify(all(kinds(1:ndecodes).eq.3),'accese: due chiamanti noti letti con la lista')
    call verify(decoder%windows_done.gt.0 .and. decoder%windows_skipped.eq.0,'accese: tutte le finestre provate')
! Chi chiama per la prima volta non e' nella lista: lo leggono i tentativi senza lista
    call make_period([character(len=37) :: STRONG,NEWCALL],[900.0,950.0],[-18.0,-24.0])
    call new_session(1)
    options%windows=.true.
    call run_period(0)
    call verify(times(STRONG).eq.1 .and. times(NEWCALL).eq.1,'accese: anche un nominativo mai sentito, accanto al forte')
  end subroutine check_near_strong

! Una stazione della lista manda un messaggio che la lista non ha: quelli della lista gli somigliano (gli stessi
! nominativi), e uno di loro passava per certo. Mai una riga sbagliata, e quella giusta come a finestre spente
  subroutine check_same_station()
    character(len=37), parameter :: SHORT='K1JT W9XYZ',REPORT='K1JT W9XYZ -15',NEARBY='K1JT W9XYZ EN36'
    integer :: n,wrong,missed
    wrong=0
    missed=0
    do n=1,3
       call new_session(1)
       options%windows=.true.
       call make_period([merge(SHORT,REPORT,n.ne.3)],[700.0*n],[-24.0])
       call run_period(0)
       wrong=wrong+ndecodes-times(merge(SHORT,REPORT,n.ne.3))
       missed=missed+1-times(merge(SHORT,REPORT,n.ne.3))
    enddo
    call new_session(0)                       ! QSO normale: la lista ha i rapporti e un locatore solo
    options%contest=0
    options%pileup=.false.
    options%hiscall='W9XYZ'
    options%hisgrid='EN37'
    options%tolerance=20
    options%windows=.true.
    call make_period([NEARBY],[1200.0],[-24.0])
    call run_period(0)
    wrong=wrong+ndecodes-times(NEARBY)
    missed=missed+1-times(NEARBY)
    call verify(wrong.eq.0,'stessa stazione, messaggio fuori lista: nessuna riga sbagliata')
    call verify(missed.eq.0,'stessa stazione, messaggio fuori lista: si legge quello vero')
  end subroutine check_same_station

! Un nominativo nuovo chiama proprio sulla frequenza di uno noto: letto il noto, l'altro non si perde
  subroutine check_same_frequency()
    call make_period([character(len=37) :: STRONG,NEWCALL],[900.0,900.0],[-21.0,-19.0])
    call new_session(1)
    options%windows=.true.
    call run_period(0)
    call verify(times(NEWCALL).eq.1,'stessa frequenza di uno noto: il nominativo nuovo si legge')
    call verify(times(STRONG).eq.1 .and. ndecodes.eq.2,'stessa frequenza di uno noto: si legge anche il noto')
  end subroutine check_same_frequency

! Media lunga su un messaggio, poi la stazione ne manda un altro: esce quello di adesso, non quello vecchio
  subroutine check_new_message()
    character(len=37), parameter :: CALLING='CQ W9XYZ EN37'
    integer :: n
    call new_session(1)
    options%windows=.true.
    options%average=.true.
    options%tolerance=20
    do n=0,3
       call make_period([merge(CALLING,'K1JT W9XYZ EN37                      ',n.eq.3)],[900.0],[-20.0])
       call run_period(n)
       if(n.eq.2) call verify(times(STRONG).eq.1,'media lunga: il messaggio che si ripete esce ogni volta')
    enddo
    call verify(times(CALLING).eq.1,'media lunga, messaggio nuovo: esce quello di adesso')
    call verify(times(STRONG).eq.0,'media lunga, messaggio nuovo: quello vecchio non esce')
  end subroutine check_new_message

! La stazione ha smesso: la media se la ricorda ancora, ma la riga gia' data non si ripete
  subroutine check_gone()
    call new_session(1)
    options%windows=.true.
    options%average=.true.
    options%tolerance=20
    call make_period([character(len=37) :: STRONG],[900.0],[-18.0])
    call run_period(0)
    call verify(times(STRONG).eq.1,'stazione che chiama: si legge')
    call make_period([character(len=37) ::],[real ::],[real ::])
    call run_period(1)
    call verify(ndecodes.eq.0,'stazione che ha smesso: la riga di prima non si ripete')
    call make_period([character(len=37) :: STRONG],[900.0],[-18.0])
    call run_period(2)
    call verify(times(STRONG).eq.1,'stazione che torna: si legge di nuovo')
  end subroutine check_gone

! Il DX scritto a mano non e' ancora nell'elenco di chi chiama: letto dalle finestre ci entra, e ci resta
  subroutine check_caller_listed()
    call new_session(1)
    options%windows=.true.
    options%hiscall='G4BCD'
    options%hisgrid='IO91'
    call make_period([character(len=37) :: WEAK],[1200.0],[-20.0])
    call run_period(0)
    call verify(times(WEAK).eq.1 .and. all(kinds(1:ndecodes).eq.3),'DX nuovo: letto con la lista')
    call verify(decoder%caller_count.eq.2,'DX nuovo: entra nell''elenco di chi chiama')
  end subroutine check_caller_listed

! Auto Clear Avg: letto un chiamante, la media dell'altro va avanti. Sulla frequenza del QSO si azzera tutta la banda del
! segnale, altrove si tolgono solo i suoi toni
  subroutine check_average_kept()
    integer :: i1,i2
    real :: level
    call new_session(1)
    options%windows=.true.
    options%average=.true.
    options%auto_clear=.true.
    options%receive_frequency=900
    call make_period([character(len=37) :: STRONG],[900.0],[-18.0])
    call run_period(0)
    call make_period([character(len=37) :: STRONG],[900.0],[-18.0])
    call run_period(1)
    i1=nint(900.0*NSPS/12000.0)
    i2=nint(1800.0*NSPS/12000.0)
    call verify(times(STRONG).eq.1,'media: il chiamante si legge')
    call verify(allocated(decoder%state%bin_count),'media: un conto per ogni frequenza')
    if(.not.allocated(decoder%state%bin_count)) return
    call verify(decoder%state%bin_count(i1,0).eq.0 .and. decoder%state%bin_count(i2,0).eq.2, &
         'Auto Clear Avg: si pulisce solo la banda di chi e'' stato letto')
    options%receive_frequency=1800
    call make_period([character(len=37) :: STRONG],[900.0],[-18.0])
    call run_period(2)
    call make_period([character(len=37) :: STRONG],[900.0],[-18.0])
    call run_period(3)
    level=maxval(decoder%state%s1a(i1,:,0))/(sum(decoder%state%s1a(i1,:,0))/size(decoder%state%s1a,2))
    print '(a,f8.1)', '       sincronismo del segnale letto, nella media dopo la pulizia ',level
    call verify(times(STRONG).eq.1 .and. decoder%state%bin_count(i1,0).eq.2 .and. level.lt.10.0, &
         'Auto Clear Avg: lontano dal QSO si tolgono solo i toni di chi e'' stato letto')
    options%windows=.false.
    call make_period([character(len=37) :: STRONG],[900.0],[-40.0])
    call run_period(4)
    call verify(.not.allocated(decoder%state%bin_count) .and. decoder%state%navg(0).eq.1, &
         'finestre spente: la media pulita a pezzi riparte da capo')
  end subroutine check_average_kept

! Bande pulite a pezzi, ogni periodo in un posto diverso: dalla media non deve uscire niente che nessuno ha trasmesso
  subroutine check_clean_bands()
    real, parameter :: place(6)=[700.0,1500.0,1000.0,2000.0,800.0,1300.0]
    integer :: n,wrong,right
    call new_session(2)
    options%windows=.true.
    options%average=.true.
    options%auto_clear=.true.
    wrong=0
    right=0
    do n=1,6
       call make_period([character(len=37) :: STRONG],place(n:n),[-18.0])
       call run_period(n-1)
       right=right+times(STRONG)
       wrong=wrong+ndecodes-times(STRONG)
    enddo
    call verify(right.eq.6 .and. wrong.eq.0,'media pulita a pezzi: una riga giusta a periodo e nessuna falsa')
  end subroutine check_clean_bands

! Tempo finito: niente di meno di quello che si legge a finestre spente. Un debole gia' noto su RX si legge con la lista,
! un altro lontano da RX come lo legge la decodifica normale
  subroutine check_budget()
    character(len=37) :: before(MAXD)
    integer :: n,nbefore
    logical :: same
    call make_period([character(len=37) :: WEAK,STRONG],[1200.0,1800.0],[-25.0,-20.0])
    call new_session(2)
    options%tolerance=20
    call run_period(0)
    nbefore=ndecodes
    before(1:nbefore)=messages(1:nbefore)
    call new_session(2)
    options%tolerance=20
    options%windows=.true.
    options%window_budget_ms=1
    call run_period(0)
    print '(a,3(i0,a))', '       finestre ',decoder%windows_done,', saltate ',decoder%windows_skipped,', ms ', &
         decoder%windows_ms,' '
    same=nbefore.gt.0
    do n=1,nbefore
       if(times(before(n)).ne.1) same=.false.
    enddo
    call verify(same,'tempo finito: si legge tutto quello che si legge a finestre spente')
    call verify(times(WEAK).eq.1 .and. all(kinds(1:ndecodes).eq.3 .or. messages(1:ndecodes).ne.WEAK), &
         'tempo finito: su RX la lista si prova lo stesso')
    call verify(decoder%windows_skipped.gt.10*decoder%windows_done .and. decoder%windows_done.gt.0, &
         'tempo finito: solo le finestre su RX, le altre si saltano e si contano')
  end subroutine check_budget

! Il DX risponde piano, e uno piu' forte chiama proprio sulla sua frequenza: a tempo finito si legge come a finestre spente
  subroutine check_dx_covered()
    character(len=37), parameter :: ANSWER='K1JT W9XYZ RR73'
    integer :: n,k,heard(0:1)
    heard=0
    do n=1,3
       call make_period([character(len=37) :: ANSWER,WEAK],[1200.0,1200.0],[-26.0,-23.0])
       do k=0,1
          call new_session(1)
          options%tolerance=50
          options%effort=1
          options%hiscall='W9XYZ'
          options%hisgrid='EN37'
          options%windows=k.eq.1
          options%window_budget_ms=1
          call run_period(0)
          heard(k)=heard(k)+times(ANSWER)
       enddo
    enddo
    print '(a,2i3)', '       DX letto, finestre spente e accese ',heard
    call verify(heard(0).gt.0 .and. heard(1).ge.heard(0),'tempo finito: il DX sotto a uno piu'' forte non si perde')
  end subroutine check_dx_covered

! Pile-up, tempo finito: due noti forti uguali (la ricerca normale con la lista non sceglie) e due nuovi, il piu' forte 32 Hz
! sopra l'altro. A finestre spente il piu' forte si prova per primo; in ordine di frequenza resterebbe coperto dal vicino
  subroutine check_strongest_first()
    character(len=37), parameter :: FIRSTCALL='K1JT ZL2DFG RE66'
    integer :: n,k,heard(0:1)
    heard=0
    do n=1,3
       call make_period([character(len=37) :: STRONG,WEAK,NEWCALL,FIRSTCALL],[700.0,1000.0,1500.0,1532.0], &
            [-23.0,-23.0,-22.5,-20.5])
       do k=0,1
          call new_session(2)
          options%effort=1
          options%windows=k.eq.1
          options%window_budget_ms=1
          call run_period(0)
          heard(k)=heard(k)+times(FIRSTCALL)
       enddo
    enddo
    print '(a,2i3)', '       il piu'' forte, finestre spente e accese ',heard
    call verify(heard(0).gt.0 .and. heard(1).ge.heard(0),'tempo finito: un nuovo piu'' forte di tutti si prova per primo')
  end subroutine check_strongest_first

! IC8TEM-Claude (25/12, voce 784): il DX su RX letto con la lista, tempo finito. La decodifica normale non fa piu' tentativi senza
! lista che a finestre spente: ognuno puo' durare secondi, e la decodifica finiva a TX gia' cominciata
  subroutine check_late_work()
    character(len=37), parameter :: ANSWER='K1JT W9XYZ RR73'
    integer :: n,k,tries(0:1),heard(0:1),more,lost
    more=0
    lost=0
    do n=0,15
       call make_period([character(len=37) :: ANSWER],[1200.0],[-29.0-0.2*n])
       do k=0,1
          call new_session(0)
          options%contest=0                    ! QSO normale, come le preimpostazioni EME
          options%pileup=.false.
          options%tolerance=100
          options%hiscall='W9XYZ'
          options%hisgrid='EN37'
          options%windows=k.eq.1
          options%window_budget_ms=1
          call run_period(0)
          tries(k)=decoder%tried_count
          heard(k)=times(ANSWER)
       enddo
       if(tries(1).gt.tries(0)) more=more+1
       if(heard(1).lt.heard(0)) lost=lost+1
       print '(a,f6.1,a,2i3,a,2i3)', '       ',-29.0-0.2*n,' dB, letto ',heard,', tentativi senza lista ',tries
    enddo
    call verify(more.eq.0,'tempo finito: nessun tentativo in piu'' che a finestre spente')
    call verify(lost.eq.0,'tempo finito: il DX su RX non si perde')
  end subroutine check_late_work

! Il primo giro lascia alla decodifica normale il tempo che ha usato l'ultima volta: la risposta non tarda
  subroutine check_time_shared()
    integer :: done
    call make_period([character(len=37) :: STRONG],[1200.0],[-18.0])
    call new_session(2)
    options%tolerance=20
    options%windows=.true.
    options%window_budget_ms=60000
    call run_period(0)
    done=decoder%windows_done                  ! su un PC lento anche qui il primo giro si ferma (1,5 s)
    call verify(done.gt.0 .and. decoder%normal_ms.gt.0,'tempo che basta: le finestre si provano')
    decoder%normal_ms=59999
    call run_period(1)
    print '(a,3(i0,a))', '       finestre ',decoder%windows_done,', saltate ',decoder%windows_skipped,', ms ', &
         decoder%windows_ms,' '
    call verify(times(STRONG).eq.1 .and. decoder%windows_done.lt.done .and. decoder%windows_skipped.gt.0, &
         'decodifica normale lunga: il primo giro si ferma alle finestre su RX')
  end subroutine check_time_shared

  subroutine check_not_used()
    call make_period([character(len=37) :: STRONG],[1200.0],[-18.0])
    call new_session(2)
    options%windows=.true.
    options%single_decode=.true.
    call run_period(0)
    call verify(decoder%windows_done.eq.0 .and. times(STRONG).eq.1,'Single decode: una frequenza sola, niente finestre')
    options%single_decode=.false.
    options%repeat=.true.
    call run_period(0)
    call verify(decoder%windows_done.eq.0,'decodifica chiesta a mano: niente finestre')
  end subroutine check_not_used

  subroutine check_noise()
    integer :: n,total
    total=0
    call new_session(2)
    options%windows=.true.
    options%average=.true.
    options%effort=1
    do n=0,5
       call make_period([character(len=37) ::],[real ::],[real ::])
       call run_period(n)
       total=total+ndecodes
    enddo
    call verify(total.eq.0,'solo rumore: nessuna riga')
  end subroutine check_noise

! Tempo finito: chi e' gia' in elenco si cerca lo stesso attorno alla sua ultima frequenza, anche lontano da RX
  subroutine check_known_always()
    integer :: n,k,heard(0:1)
    heard=0
    do n=1,3
       call make_period([character(len=37) :: WEAK],[952.0],[-28.0])
       do k=0,1
          call new_session(2)
          options%tolerance=20
          options%windows=k.eq.1
          options%window_budget_ms=1
          call run_period(0)
          heard(k)=heard(k)+count(messages(1:ndecodes).eq.WEAK .and. kinds(1:ndecodes).eq.3)
       enddo
    enddo
    print '(a,2i3)', '       noto debole lontano da RX letto con la lista, finestre spente e accese ',heard
    call verify(heard(1).eq.3,'tempo finito: chi e'' gia'' in elenco si cerca lo stesso sulla sua frequenza')
  end subroutine check_known_always

! IC8TEM-Claude (23/12, voce 717): media accesa, finestre spente, niente da leggere su RX. La ricerca sulla media riscriveva
! la lista dei sincronismi, e chi in questo periodo sta in un posto nuovo non si provava piu'. Media spenta: il paragone
  subroutine check_average_others()
    character(len=37), parameter :: WHO(6)=[character(len=37) :: 'CQ DK3WG JO72','CQ OZ9AAR JO46','CQ G4BCD IO91', &
         'CQ W9XYZ EN37','CQ PA3STU JO22','CQ F6ABC JN18']
    real, parameter :: place(6)=[350.0,730.0,1110.0,1620.0,2000.0,2380.0]
    integer :: n,k,i,heard(0:1),wrong
    integer, allocatable :: again(:)
    heard=0
    wrong=0
    allocate(again(nseed))
    call random_seed(get=again)
    do k=0,1
       call random_seed(put=again)              ! gli stessi quattro periodi
       call quiet_session(k.eq.1)
       do n=1,4
          call make_period(WHO,place+40.0*n,[(-22.0,i=1,6)])
          call run_period(n-1)
          wrong=wrong+ndecodes-sum([(times(WHO(i)),i=1,6)])
       enddo
       heard(k)=sum([(times(WHO(i)),i=1,6)])
    enddo
    print '(a,2i3)', '       sei stazioni che si spostano, ultimo periodo, media spenta e accesa ',heard
    call verify(heard(0).eq.6 .and. heard(1).eq.6,'media accesa: le altre stazioni in banda si leggono come a media spenta')
    call verify(wrong.eq.0,'media accesa: nessuna riga falsa')
  end subroutine check_average_others

! Il debole su RX esce solo dalla media; nell'ultimo periodo uno forte chiama 80 Hz sopra, dentro la banda del debole
  subroutine check_average_covers()
    character(len=37), parameter :: FAINT='CQ OZ9AAR JO46',LOUD='CQ DK3WG JO72'
    integer :: n,k,heard(2),alone
    heard=0
    alone=0
    do k=1,3
       call quiet_session(.true.)
       do n=1,4
          if(n.lt.4) call make_period([FAINT],[1500.0],[-28.5])
          if(n.eq.4) call make_period([FAINT,LOUD],[1500.0,1580.0],[-28.5,-20.0])
          call run_period(n-1)
       enddo
       heard=heard+[times(FAINT),times(LOUD)]
       alone=alone+ndecodes-times(FAINT)-times(LOUD)
    enddo
    print '(a,2i3)', '       debole dalla media e forte sopra di lui, ultimo periodo ',heard
    call verify(heard(1).gt.0 .and. heard(2).eq.3 .and. alone.eq.0, &
         'riga della media su RX: non copre chi trasmette adesso sulla sua banda')
  end subroutine check_average_covers

  subroutine quiet_session(average)
    logical, intent(in) :: average
    call new_session(0)
    options%receive_frequency=1500
    options%tolerance=50
    options%low_frequency=200
    options%high_frequency=2800
    options%contest=0
    options%pileup=.false.
    options%eme=.true.
    options%effort=1
    options%average=average
  end subroutine quiet_session

end program test_q65_windows
