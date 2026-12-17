module nbm_plaus
! IC8TEM-Claude (16/12, IC8TEM: «si aggiungi contro righe false»): controllo di plausibilita' per le righe che
! WSJT-X b8 aggiunge al multithread (lib/ft8_engine_kernel.f90, run_b8_extra). Una riga si scarta se:
!  - un nominativo non corrisponde a nessun prefisso di cty.dat (e non e' fra gli esatti «=»);
!  - chi trasmette il locatore (il nominativo prima del locatore, anche dopo CQ) sta in un paese il cui centro
!    in cty.dat (o il centro del suo prefisso, <lat/lon>) e' a piu' di 4500 km dal centro del locatore;
!  - un nominativo e' della Corea del Nord (P5), quasi sempre una decodifica falsa.
! I nominativi con «/» o fra parentesi angolari non si controllano. Senza cty.dat il controllo non scarta niente.
! Soglia: nell'ALL.TXT di NBMODES ufficiale di dicembre 2026 (15.553 coppie nominativo+locatore diverse) la distanza
! massima delle coppie vere e' 4101 km (UA0F in QN16 dal centro della Russia asiatica); oltre 4500 km restano 16
! coppie, quasi tutte viste una sola volta e chiaramente false (es. DL0GYX PD23, WO5KPI KB43, 4R9GD AJ81).
! Sugli 81 WAV del 15/12 scarta YF8VIQ 6A7BPT AO38 (10.377 km) e CQ EZ9WHA KJ05 (5196 km).
! NBM_B8ADD_PLAUS=0 lo spegne (per i confronti A/B).
! IC8TEM-Claude (17/12, voce 460, verifica 451 R2-2): la Russia asiatica (prefisso principale UA9) va dagli Urali a
! Chukotka e senza <lat/lon> tutti i suoi prefissi cadono sul centro 55.88N 84.08E: Kamchatka (QO93) e' a 4580 km,
! Chukotka (RP64-AP56) a 4590-5200 km, le Curili (QN44) a 4600 km, quindi righe vere scartate. Per questa entita' e
! solo per locatori del Nord-Est (latitudine da 43N, Shikotan compresa, longitudine oltre 140E o, dopo l'antimeridiano, oltre 150W) la
! soglia e' 5500 km. Un nominativo UA0 con un locatore europeo (JN61, 5200 km), giapponese (PM95, 4670 km) o cinese
! resta con la soglia di 4500 km, quindi scartato.
  implicit none
  private
  public :: nbm_plaus_ok

  integer, parameter :: LC=16
  real, parameter :: DMAX=4500.0, DMAX_EAST=5500.0
  character(len=LC), allocatable, save :: key(:)
  real, allocatable, save :: klat(:),klon(:)
  logical(1), allocatable, save :: kexact(:),kp5(:),kwide(:)
  integer, save :: nkey=0
  logical, save :: loaded=.false., lenabled=.true.

contains

  logical function nbm_plaus_ok(msg)
    character(len=*), intent(in) :: msg
    character(len=37) :: w(12)
    integer :: nw,i,k
    real :: glat,glon,d,dmaxk

    nbm_plaus_ok=.true.
    if(.not.loaded) then
!$omp critical(nbm_plaus_load)
       ! IC8TEM-Claude (17/12, voce 460, verifica 451 R2-7): «caricato» solo a tabella finita (prima veniva messo
       ! all'inizio di load: un secondo thread avrebbe potuto leggere la tabella a meta')
       if(.not.loaded) then
          call load()
          loaded=.true.
       endif
!$omp end critical(nbm_plaus_load)
    endif
    if(.not.lenabled .or. nkey.le.0) return
    call words(msg,w,nw)
    if(nw.lt.2) return
    do i=1,nw
       if(.not.is_call(w(i))) cycle
       k=lookup(w(i))
       if(k.le.0 .or. kp5(max(k,1))) then
          nbm_plaus_ok=.false.; return
       endif
    enddo
    if(nw.ge.3 .and. is_grid(w(nw))) then
       if(is_call(w(nw-1))) then
          k=lookup(w(nw-1))
          glon=(ichar(w(nw)(1:1))-65)*20.0-180.0+(ichar(w(nw)(3:3))-48)*2.0+1.0
          glat=(ichar(w(nw)(2:2))-65)*10.0-90.0+(ichar(w(nw)(4:4))-48)+0.5
          d=gcdist(klat(k),klon(k),glat,glon)
          dmaxk=DMAX
          if(kwide(k) .and. glat.ge.43.0 .and. (glon.gt.140.0 .or. glon.lt.-150.0)) dmaxk=DMAX_EAST   ! voce 460
          if(d.gt.dmaxk) nbm_plaus_ok=.false.
       endif
    endif
  end function nbm_plaus_ok

  subroutine words(msg,w,nw)
    character(len=*), intent(in) :: msg
    character(len=37), intent(out) :: w(12)
    integer, intent(out) :: nw
    integer :: i,j,n
    nw=0; w=' '
    n=len_trim(msg); i=1
    do while(i.le.n .and. nw.lt.12)
       if(msg(i:i).eq.' ') then
          i=i+1; cycle
       endif
       j=i
       do while(j.lt.n)
          if(msg(j+1:j+1).eq.' ') exit
          j=j+1
       enddo
       nw=nw+1; w(nw)=msg(i:min(j,i+36))
       i=j+1
    enddo
  end subroutine words

  logical function is_grid(s)
    character(len=*), intent(in) :: s
    is_grid=.false.
    if(len_trim(s).ne.4) return
    if(s(1:4).eq.'RR73') return
    is_grid=s(1:1).ge.'A' .and. s(1:1).le.'R' .and. s(2:2).ge.'A' .and. s(2:2).le.'R' .and. &
         s(3:3).ge.'0' .and. s(3:3).le.'9' .and. s(4:4).ge.'0' .and. s(4:4).le.'9'
  end function is_grid

! un nominativo da controllare: 3-11 caratteri, solo lettere e cifre, almeno una lettera e una cifra, non un
! locatore e non un rapporto (i rapporti hanno + o -, quindi non passano). Esclusi «/», «<...>» e le parole senza
! cifre (CQ, DE, QRZ, DX, POTA, RRR, ...)
  logical function is_call(s)
    character(len=*), intent(in) :: s
    integer :: i,n
    logical :: ld,ll
    is_call=.false.
    n=len_trim(s)
    if(n.lt.3 .or. n.gt.11) return
    if(is_grid(s)) return
    if(s(1:n).eq.'RR73') return
    ld=.false.; ll=.false.
    do i=1,n
       if(s(i:i).ge.'0' .and. s(i:i).le.'9') then
          ld=.true.
       else if(s(i:i).ge.'A' .and. s(i:i).le.'Z') then
          ll=.true.
       else
          return
       endif
    enddo
    is_call=ld .and. ll
  end function is_call

! indice del nominativo esatto («=» in cty.dat) o del prefisso piu' lungo, 0 se non c'e'
  integer function lookup(c)
    character(len=*), intent(in) :: c
    integer :: n,k
    lookup=0
    n=min(len_trim(c),LC)
    k=bsearch(c(1:n),.true.)
    if(k.gt.0) then
       lookup=k; return
    endif
    do while(n.ge.1)
       k=bsearch(c(1:n),.false.)
       if(k.gt.0) then
          lookup=k; return
       endif
       n=n-1
    enddo
  end function lookup

! voce con testo s ed esatta (o no) come chiesto; a parita' di testo prefisso ed esatto sono vicini
  integer function bsearch(s,lexact)
    character(len=*), intent(in) :: s
    logical, intent(in) :: lexact
    character(len=LC) :: t
    integer :: lo,hi,mid,j
    bsearch=0
    t=s
    lo=1; hi=nkey
    do while(lo.le.hi)
       mid=(lo+hi)/2
       if(key(mid).eq.t) then
          j=mid
          do while(j.gt.1)
             if(key(j-1).ne.t) exit
             j=j-1
          enddo
          do while(j.le.nkey)
             if(key(j).ne.t) exit
             if(kexact(j).eqv.logical(lexact,1)) then
                bsearch=j; return
             endif
             j=j+1
          enddo
          return
       else if(llt(key(mid),t)) then
          lo=mid+1
       else
          hi=mid-1
       endif
    enddo
  end function bsearch

  real function gcdist(la1,lo1,la2,lo2)
    real, intent(in) :: la1,lo1,la2,lo2
    real, parameter :: rad=0.017453293
    real :: x
    x=sin(la1*rad)*sin(la2*rad)+cos(la1*rad)*cos(la2*rad)*cos((lo1-lo2)*rad)
    gcdist=6371.0*acos(max(-1.0,min(1.0,x)))
  end function gcdist

  subroutine load()
    use prog_args, only: data_dir, share_dir
    character(len=512) :: fname,line
    character(len=8) :: ev
    character(len=LC), allocatable :: tk(:)
    real, allocatable :: tla(:),tlo(:)
    logical(1), allocatable :: tex(:),tp5(:),twd(:)
    integer :: lu,ios,st,n,nmax,i,j,k,ic,ie
    real :: elat,elon,plat,plon
    logical :: ex,ep5,ewd
    character(len=64) :: tok

    call get_environment_variable('NBM_B8ADD_PLAUS',ev,status=st)
    if(st.eq.0) lenabled=(trim(ev).ne.'0')
    if(.not.lenabled) return
    fname=trim(data_dir)//'/cty.dat'
    inquire(file=trim(fname),exist=ex)
    if(.not.ex) then
       fname=trim(share_dir)//'/cty.dat'
       inquire(file=trim(fname),exist=ex)
    endif
    if(.not.ex) return
    open(newunit=lu,file=trim(fname),status='old',action='read',iostat=ios)
    if(ios.ne.0) return
    nmax=40000
    allocate(tk(nmax),tla(nmax),tlo(nmax),tex(nmax),tp5(nmax),twd(nmax))
    n=0; elat=0.; elon=0.; ep5=.false.; ewd=.false.
    do
       read(lu,'(a)',iostat=ios) line
       if(ios.ne.0) exit
       if(len_trim(line).eq.0) cycle
       if(line(1:1).ne.' ') then
! riga del paese: nome: CQ: ITU: continente: lat: lon (positiva a ovest): fuso: prefisso principale:
          call header(line,elat,elon,ep5,ewd)
          cycle
       endif
       i=1
       do while(i.le.len_trim(line))
          j=i
          do while(j.le.len_trim(line))
             if(line(j:j).eq.',' .or. line(j:j).eq.';') exit
             j=j+1
          enddo
          tok=adjustl(line(i:j-1))
          i=j+1
          if(len_trim(tok).eq.0) cycle
          plat=elat; plon=elon
          ic=index(tok,'<')
          if(ic.gt.0) then
             ie=index(tok(ic:),'>')+ic-1
             k=index(tok(ic:ie),'/')+ic-1
             if(ie.gt.ic .and. k.gt.ic) then
                read(tok(ic+1:k-1),*,iostat=ios) plat
                if(ios.ne.0) plat=elat
                read(tok(k+1:ie-1),*,iostat=ios) plon
                if(ios.eq.0) then
                   plon=-plon
                else
                   plon=elon
                endif
             endif
          endif
          k=scan(tok,'([<{~')
          if(k.gt.0) tok=tok(1:k-1)
          if(len_trim(tok).eq.0) cycle
          if(n.ge.nmax) exit
          n=n+1
          tex(n)=tok(1:1).eq.'='
          if(tex(n)) then
             tk(n)=tok(2:)
          else
             tk(n)=tok
          endif
          tla(n)=plat; tlo(n)=plon; tp5(n)=ep5; twd(n)=ewd
       enddo
    enddo
    close(lu)
    if(n.le.0) return
    call sortkeys(tk,tla,tlo,tex,tp5,twd,n)
    allocate(key(n),klat(n),klon(n),kexact(n),kp5(n),kwide(n))
    key=tk(1:n); klat=tla(1:n); klon=tlo(1:n); kexact=tex(1:n); kp5=tp5(1:n); kwide=twd(1:n)
    nkey=n
  end subroutine load

  subroutine header(line,elat,elon,ep5,ewd)
    character(len=*), intent(in) :: line
    real, intent(inout) :: elat,elon
    logical, intent(out) :: ep5,ewd
    integer :: i,k,nf,p(9),ios
    character(len=16) :: pp
    nf=0; k=0
    do i=1,len_trim(line)
       if(line(i:i).eq.':') then
          nf=nf+1
          if(nf.le.9) p(nf)=i
       endif
    enddo
    ep5=.false.; ewd=.false.
    if(nf.lt.8) return
    read(line(p(4)+1:p(5)-1),*,iostat=ios) elat
    read(line(p(5)+1:p(6)-1),*,iostat=ios) elon
    elon=-elon
    pp=adjustl(line(p(7)+1:p(8)-1))
    if(pp(1:1).eq.'*') pp=pp(2:)
    ep5=trim(pp).eq.'P5'
    ewd=trim(pp).eq.'UA9'                ! voce 460: Russia asiatica
  end subroutine header

! ordinamento per testo (heapsort); a parita' di testo il prefisso prima del nominativo esatto
  subroutine sortkeys(tk,tla,tlo,tex,tp5,twd,n)
    integer, intent(in) :: n
    character(len=LC), intent(inout) :: tk(:)
    real, intent(inout) :: tla(:),tlo(:)
    logical(1), intent(inout) :: tex(:),tp5(:),twd(:)
    integer :: i,last
    do i=n/2,1,-1
       call sift(i,n)
    enddo
    do last=n,2,-1
       call swap(1,last)
       call sift(1,last-1)
    enddo
  contains
    logical function less(a,b)
      integer, intent(in) :: a,b
      if(tk(a).eq.tk(b)) then
         less=(.not.tex(a)) .and. tex(b)
      else
         less=llt(tk(a),tk(b))
      endif
    end function less
    subroutine sift(s,e)
      integer, intent(in) :: s,e
      integer :: r,c
      r=s
      do
         c=2*r
         if(c.gt.e) exit
         if(c+1.le.e) then
            if(less(c,c+1)) c=c+1
         endif
         if(less(r,c)) then
            call swap(r,c); r=c
         else
            exit
         endif
      enddo
    end subroutine sift
    subroutine swap(a,b)
      integer, intent(in) :: a,b
      character(len=LC) :: t
      real :: x
      logical(1) :: l
      t=tk(a); tk(a)=tk(b); tk(b)=t
      x=tla(a); tla(a)=tla(b); tla(b)=x
      x=tlo(a); tlo(a)=tlo(b); tlo(b)=x
      l=tex(a); tex(a)=tex(b); tex(b)=l
      l=tp5(a); tp5(a)=tp5(b); tp5(b)=l
      l=twd(a); twd(a)=twd(b); twd(b)=l
    end subroutine swap
  end subroutine sortkeys

end module nbm_plaus
