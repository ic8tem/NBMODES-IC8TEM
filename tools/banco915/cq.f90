! Voce 915: il solo confronto coi CQ recenti, su audio rimasto dopo la beta8 (.res) o grezzo (.wav).
!   cq <elenco>      elenco: «F file», poi per ogni stazione «E hz dt CQ ...»; «P» prima di F = togli prima quello che trova la 888
! Una riga per stazione provata: file, hz, dt, punteggio, rapporto, messaggio. Alla fine di ogni file: «#», secondi, stazioni.
program cq
  use nbm_ft8_recent_cq
  use nbm_ft8_phase_pass, only: fp_pass,fp_line,FP_MAXNEW
  use packjt77, only: pack77_state
  use ft8_codec_context, only: get_ft8_codec_state
  implicit none
  character(len=300) :: arg,l,f
  character(len=37) :: known(400)
  real, allocatable :: dd(:)
  real :: sbase(1920),cand(3,1000),t0,t1
  integer*2 :: head(22)
  integer*2, allocatable :: iw(:)
  integer :: ios,n,nl,i,ne,ncand,maxc
  logical :: prima,newdat,aperto
  type(rq_entry) :: e
  type(rq_line) :: r
  type(fp_line) :: lines(FP_MAXNEW)
  type(pack77_state), pointer :: codec
  allocate(dd(180000),iw(180000))
  codec => get_ft8_codec_state()
  call get_command_argument(1,arg)
  open(10,file=trim(arg),status='old')
  prima=.false.; aperto=.false.; ne=0; t0=0.; f=' '
  do
     read(10,'(a)',iostat=ios) l
     if(ios.ne.0 .or. l(1:2).eq.'F ') then
        if(aperto) then
           call cpu_time(t1)
           write(*,'(a,a,f8.4,i4)') '#',trim(f(index(f,'/',back=.true.)+1:)),t1-t0,ne
        endif
        if(ios.ne.0) exit
        f=l(3:); aperto=.true.; ne=0
        open(11,file=trim(f),access='stream',form='unformatted',status='old')
        n=0
        if(index(f,'.wav').gt.0) then
           read(11) head,iw
           dd=iw
        else
           read(11) dd,n
           read(11) known(1:n)
        endif
        close(11)
        if(prima) call fp_pass(dd,200,4000,1500,known,n,codec,lines,nl,0.)
        if(prima) then
           do i=1,nl
              write(*,'(a,a37,l2)') '=',lines(i)%msg,lines(i)%limite
           enddo
        endif
        maxc=1000
        call sync8(dd,180000,200,4000,1.3,1500,maxc,cand,ncand,sbase)
        newdat=.true.
        call cpu_time(t0)
     else if(l(1:1).eq.'P') then
        prima=.true.
     else if(l(1:2).eq.'E ') then
        i=index(l,' CQ ')
        read(l(3:i),*) e%freq,e%dt
        e%msg=l(i+1:)
        call rq_try(dd,newdat,e,sbase,codec,r)
        ne=ne+1
        write(*,'(f7.1,f6.2,f9.2,f6.1,1x,a)') r%freq,r%dt-0.5,r%score,r%snr,e%msg
     endif
  enddo
end program cq
