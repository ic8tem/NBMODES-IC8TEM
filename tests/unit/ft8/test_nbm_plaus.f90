program test_nbm_plaus
! IC8TEM-Claude (17/12, voce 460, verifica 451 R2-2): controllo di plausibilita' delle righe di b8 in aggiunta
! (lib/nbm_plaus.f90) con il cty.dat del sorgente (primo argomento: la cartella che lo contiene). La Russia
! asiatica ha il centro a 55.88N 84.08E: Kamchatka, Chukotka e Curili oltre 4500 km sono righe vere; un nominativo
! UA0 con un locatore europeo o giapponese resta falso, come la riga falsa di Turkmenistan citata nel modulo.
  use prog_args, only: data_dir, share_dir
  use nbm_plaus, only: nbm_plaus_ok
  implicit none
  character(len=500) :: dir
  integer :: nfail

  nfail=0
  call get_command_argument(1,dir)
  if(len_trim(dir).eq.0) dir='.'
  data_dir=dir
  share_dir=dir
  call check('CQ RA0ZAA QO93',.true.)         ! Kamchatka, 4582 km
  call check('CQ RA0KAA AP56',.true.)         ! Chukotka (Uelen), 5120 km, oltre l'antimeridiano
  call check('CQ RA0FAA QN44',.true.)         ! Curili, 4606 km
  call check('CQ RA0FAA QN33',.true.)         ! Shikotan, 4555 km (43.5N)
  call check('CQ RA0AAA BP40',.false.)        ! Alaska, 6202 km: oltre anche la soglia larga
  call check('CQ RA9AAA KN95',.true.)         ! entro 4500 km come prima
  call check('CQ RA0AAA JN61',.false.)        ! Russia asiatica con locatore italiano, 5202 km
  call check('CQ RA0AAA PM95',.false.)        ! con locatore giapponese, 4670 km (sotto 43N)
  call check('CQ EZ9WHA KJ05',.false.)        ! la riga falsa del 15/12 resta scartata
  call check('CQ IC8TEM JN70',.true.)
  call check('IC8TEM RA0ZAA QO93',.true.)
  call check('CQ P5ABC PM38',.false.)         ! Corea del Nord
  if(nfail.ne.0) then
     write(*,'(a,i0,a)') 'test_nbm_plaus: ',nfail,' controlli falliti'
     stop 1
  endif
  write(*,'(a)') 'test_nbm_plaus: tutto giusto'

contains

  subroutine check(msg,want)
    character(len=*), intent(in) :: msg
    logical, intent(in) :: want
    logical :: got
    got=nbm_plaus_ok(msg)
    if(got.neqv.want) then
       nfail=nfail+1
       write(*,'(3a,l1,a,l1)') 'FALLITO: ',msg,' atteso ',want,' ottenuto ',got
    endif
  end subroutine check

end program test_nbm_plaus
