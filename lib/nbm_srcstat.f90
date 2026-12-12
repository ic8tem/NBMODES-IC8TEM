! SPDX-License-Identifier: GPL-3.0-or-later
! IC8TEM-Claude (6/12, IC8TEM: «benchmark che mi indichi: data e ora del periodo, banda, modo, numero di
! decodifiche totali, numero di decodifiche provenienti dalle tre passate di wsjtx 3.3.0 b8, numero di
! decodifiche provenienti da sd decoder, numero di decodifiche provenienti da ldpc»).
! Conta da quale decoder viene ogni riga FT8 emessa nel periodo e a ogni decodifica scrive il riepilogo
! in <temp_dir>/nbm_ft8_sources.txt, che la GUI legge a fine periodo (widgets/NbmDecoderBench.cpp).
!   totale        = ogni riga emessa (stesso punto di nbm_period_note in decoder_callbacks.f90)
!   B8P1..B8P3    = passate 1-3 del decoder FT8 di WSJT-X 3.3.0-beta8 (lib/ft8_decode.f90, 1 thread)
!   LDPC          = BP + OSD del decoder multithread (lib/ft8var, da JTDX)
!   SLDPC         = superldpc di Decodium (nbm_sldpc), quando BP e OSD non bastano
!   SD            = decoder SD (ft8sdvar, ft8sd1var, ft8mf1var, ft8mfcqvar del multithread)
!   S             = decoder FT8S (ft8svar) del multithread
!   altre (calcolate) = totale - somma: recupero del drift, NB2, a7, a8
! Nessuna scelta del decoder dipende da questi numeri: servono solo al benchmark.
module nbm_srcstat
  implicit none
  private
  public :: nbm_src_note_total, nbm_src_note, nbm_src_write, nbm_last_sldpc, nbm_last_sens
  public :: NBM_SRC_B8P1, NBM_SRC_B8P2, NBM_SRC_B8P3, NBM_SRC_LDPC, NBM_SRC_SLDPC, NBM_SRC_SD, NBM_SRC_S

  integer, parameter :: NBM_SRC_B8P1=1, NBM_SRC_B8P2=2, NBM_SRC_B8P3=3, NBM_SRC_LDPC=4, &
       NBM_SRC_SLDPC=5, NBM_SRC_SD=6, NBM_SRC_S=7, NBM_SRC_N=7

  integer, save :: src_utc=-1
  integer, save :: src_total=0
  integer, save :: src_count(NBM_SRC_N)=0

  ! vero se l'ultima parola di codice accettata da ft8bvar l'ha trovata superldpc (un valore per thread)
  logical, save :: nbm_last_sldpc=.false.
!$omp threadprivate(nbm_last_sldpc)

  ! IC8TEM-Claude (12/12, voce 391): vero se l'ultima parola di codice l'ha trovata il motore sensibile
  ! (FT8 ft8bvar, FT4 ft4_decode): la riga esce con «?» (decoder_callbacks.f90). Un valore per thread.
  logical, save :: nbm_last_sens=.false.
!$omp threadprivate(nbm_last_sens)

contains

  ! ogni riga emessa; un periodo nuovo (nutc diverso) azzera i conteggi
  subroutine nbm_src_note_total(nutc)
    integer, intent(in) :: nutc
    if(nutc.ne.src_utc) then
       src_utc=nutc
       src_total=0
       src_count=0
    endif
    src_total=src_total+1
  end subroutine nbm_src_note_total

  ! da chiamare subito DOPO la callback della riga (che ha gia' aggiornato il periodo)
  subroutine nbm_src_note(isrc)
    integer, intent(in) :: isrc
    if(isrc.ge.1 .and. isrc.le.NBM_SRC_N) src_count(isrc)=src_count(isrc)+1
  end subroutine nbm_src_note

  ! riga unica: nutc nzhsym totale b8p1 b8p2 b8p3 ldpc sldpc sd s altre
  ! (periodo senza decodifiche: tutti zero)
  subroutine nbm_src_write(dir,nutc,nzhsym)
    character(len=*), intent(in) :: dir
    integer, intent(in) :: nutc,nzhsym
    integer :: lu,ios,ntot,nc(NBM_SRC_N)
    if(nutc.eq.src_utc) then
       ntot=src_total
       nc=src_count
    else
       ntot=0
       nc=0
    endif
    open(newunit=lu,file=trim(dir)//'/nbm_ft8_sources.txt',status='replace', &
         action='write',iostat=ios)
    if(ios.ne.0) return
    write(lu,'(i6.6,1x,i3,9(1x,i5))',iostat=ios) nutc,nzhsym,ntot,nc,max(0,ntot-sum(nc))
    close(lu)
  end subroutine nbm_src_write

end module nbm_srcstat
