module nbm_ft8_late_clean
! IC8TEM-Claude (31/12, voce 889, IC8TEM: «Sì, mettila»): fase tardiva anche sull'audio ripulito. Il multithread, finita la
! decodifica finale, lascia in un file quello che resta dell'audio tolti i segnali letti; il decoder tardivo (un altro
! processo) lo rilegge in coda al suo lavoro. Cosi' la finale non aspetta (era il difetto di NBM_B8ADD, voce 439).
! File: ora del periodo (intero hhmmss), 180000 campioni a 16 bit e due elenchi di righe: quelle gia' uscite in questo periodo e
! quelle del periodo di 30 s prima. Senza il secondo la a7 (il seguito dei QSO gia' sentiti) nel processo tardivo, nuovo a ogni
! periodo, non puo' lavorare: dava 55 delle 90 righe misurate. Un file di un altro periodo, o ancora a meta', non si usa.
  use, intrinsic :: iso_fortran_env, only: int16
  implicit none
  private
  public :: late_clean_write,late_clean_read,late_clean_file,late_rows

  integer, parameter :: NX=180000,NR=200           ! 200 come la tabella della a7
  type :: late_rows
     integer :: nutc=-1,n=0
     character(len=37) :: msg(NR)=' '
     real :: freq(NR)=0.,dt(NR)=0.
  end type late_rows
  type(late_rows), save :: last(0:1),before(0:1)   ! periodi pari e dispari: l'ultimo scritto e quello prima

contains

  ! Dove scrivere, vuoto = no. Lo accende la finestra con <cartella>/nbm_late_clean.cfg: 1 = nbm_ft8_clean.raw;
  ! 2 = un file per periodo, solo per le misure (tools/banco888/giro.ps1 -Pulito)
  function late_clean_file(dir,nutc) result(path)
    character(len=*), intent(in) :: dir
    integer, intent(in) :: nutc
    character(len=512) :: path
    integer :: lu,ios,k
    path=' '
    open(newunit=lu,file=trim(dir)//'/nbm_late_clean.cfg',status='old',action='read',iostat=ios)
    if(ios.ne.0) return
    read(lu,*,iostat=ios) k
    close(lu)
    if(ios.ne.0) return
    if(k.eq.1) path=trim(dir)//'/nbm_ft8_clean.raw'
    if(k.eq.2) write(path,'(a,i6.6,a)') trim(dir)//'/nbm_ft8_clean_',nutc,'.raw'
  end function late_clean_file

  subroutine late_clean_write(path,nutc,dd,msg,freq,dt)
    character(len=*), intent(in) :: path
    integer, intent(in) :: nutc
    real, intent(in) :: dd(NX),freq(:),dt(:)
    character(len=37), intent(in) :: msg(:)
    type(late_rows) :: now
    integer(int16), allocatable :: iw(:)
    integer :: lu,ios,j
    now%nutc=nutc
    now%n=min(NR,size(msg))
    now%msg(1:now%n)=msg(1:now%n); now%freq(1:now%n)=freq(1:now%n); now%dt(1:now%n)=dt(1:now%n)
    j=mod(nutc/5,2)                    ! come jseq della a7
    if(last(j)%nutc.ne.nutc) before(j)=last(j)
    last(j)=now
    allocate(iw(NX))
    iw=int(nint(max(-32767.0,min(32767.0,dd))),int16)
    open(newunit=lu,file=trim(path),status='replace',access='stream',form='unformatted',action='write',iostat=ios)
    if(ios.eq.0) then                  ! se no disco pieno o file in uso: questo periodo senza
       write(lu,iostat=ios) nutc,iw,now,before(j)
       close(lu,iostat=ios)
    endif
  end subroutine late_clean_write

  logical function late_clean_read(path,nutc,iw,now,prev)
    character(len=*), intent(in) :: path
    integer, intent(in) :: nutc
    integer(int16), intent(out) :: iw(NX)
    type(late_rows), intent(out) :: now,prev
    integer :: lu,ios,n
    late_clean_read=.false.
    open(newunit=lu,file=trim(path),status='old',access='stream',form='unformatted',action='read',iostat=ios)
    if(ios.ne.0) return
    read(lu,iostat=ios) n,iw,now,prev
    if(ios.eq.0) late_clean_read=n.eq.nutc .and. min(now%n,prev%n).ge.0 .and. max(now%n,prev%n).le.NR
    close(lu)
  end function late_clean_read

end module nbm_ft8_late_clean
