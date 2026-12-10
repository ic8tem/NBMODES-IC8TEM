! IC8TEM-Claude (10/12, voce 117): SuperFox riconosciuto anche in FT8 normale.
! In FT8 normale il decoder SuperFox ufficiale (sfrx_decode) non gira: un SuperFox si vede nel waterfall ma
! non si decodifica. Qui una prova in piu', solo se la finestra la chiede (bit 25 di nexp_decode), solo nei
! periodi pari (il Fox trasmette per primo) e solo a periodo intero: si chiama sfrx_decode cosi' com'e' e le
! righe decodificate NON vanno in Attivita' di banda come FT8 (sembrerebbero messaggi FT8 normali e un doppio
! clic chiamerebbe il Fox in FT8), ma nel file nbm_superfox.txt della cartella temporanea, che la finestra legge
! a fine decodifica (mainwindow_superfox.cpp) e mostra marcate «SuperFox».
! Le righe sono quelle di sfox_unpack: «HHMMSS snr dt df ~  messaggio» (df = scarto dai 750 Hz nominali).
! Ricerca della sincronia: 750 Hz (frequenza audio fissa del SuperFox) +- 200 Hz, come sfrx con fsync/ftol.
! Nessun nuovo calcolo: decodifica e verifica (CRC) sono quelle ufficiali; il file si riscrive a ogni prova
! (vuoto = nessun SuperFox) e la finestra lo legge solo dopo la fine della decodifica del periodo.
module nbm_sfprobe
  use iso_c_binding, only: c_ptr, c_null_ptr
  use packjt77, only: pack77_state
  use sfrx_engine, only: sfrx_decode
  use decoder_engine_types, only: superfox_observation
  implicit none
  private
  public :: nbm_sfprobe_run, nbm_sfprobe_flag

  integer, parameter :: nbm_sfprobe_flag = 33554432   ! bit 25 di nexp_decode (bit 24 = AGCc)
  integer, parameter :: probe_fsync = 750
  integer, parameter :: probe_ftol = 200
  ! newunit da' numeri di unita' negativi (gfortran): file aperto = sink_open, non lu >= 0
  integer, save :: lu = -1
  logical, save :: sink_open = .false.

contains

  subroutine nbm_sfprobe_run(knowledge,dir,nyymmdd,nutc,iwave)
    type(pack77_state), optional, intent(inout) :: knowledge
    character(len=*), intent(in) :: dir
    integer, intent(in) :: nyymmdd,nutc
    integer*2 iwave(180000)
    integer ios,nfqso,ntol

    open(newunit=lu,file=dir//'/nbm_superfox.txt',status='replace',action='write',iostat=ios)
    if(ios.ne.0) then
       sink_open=.false.
       return
    endif
    nfqso=probe_fsync
    ntol=probe_ftol
    sink_open=.true.
    call sfrx_decode(knowledge,probe_sink,c_null_ptr,nyymmdd,nutc,nfqso,ntol,iwave)
    sink_open=.false.
    close(lu)
  end subroutine nbm_sfprobe_run

  subroutine probe_sink(user_context,record)
    type(c_ptr), intent(in) :: user_context
    type(superfox_observation), intent(in) :: record
    if(.not.sink_open .or. record%legacy_line_length.le.0) return
    write(lu,'(a)') record%legacy_line(:record%legacy_line_length)
  end subroutine probe_sink

end module nbm_sfprobe
