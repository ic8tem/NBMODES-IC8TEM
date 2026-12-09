! IC8TEM-Claude (9/12, voce 89): onda TX precalcolata (ex common/foxcom/wave(NWAVE), 55 MB).
! Stava nel common foxcom: 55 MB impegnati a ogni avvio anche senza trasmettere. Ora si alloca alla prima
! richiesta con calloc (stessi zeri della .bss, pagine non toccate finche' non servono) e non si libera mai:
! la usano il Fox, SuperFox, Multi Answer, FT4, CW, i modi MS e il Modulator/TCI che la leggono.
! Da C/C++: float * nbm_foxwave (void) (commons.h), nbm_foxwave_if_allocated () per azzerarla solo se c'e'.
module nbm_foxwave_mod
  use, intrinsic :: iso_c_binding, only: c_ptr, c_null_ptr, c_associated, c_f_pointer, c_size_t
  implicit none
  private
  public :: NBM_NWAVE, nbm_foxwave, nbm_foxwave_if_allocated, nbm_foxwave_wave

  integer, parameter :: NBM_NWAVE=(85+2)*41472*4   ! come il vecchio NWAVE (Q65-300 a 48 kHz)

  interface
     function c_calloc(n,s) bind(C,name='calloc') result(p)
       import :: c_ptr, c_size_t
       integer(c_size_t), value :: n, s
       type(c_ptr) :: p
     end function c_calloc
  end interface

  type(c_ptr), save :: buf = c_null_ptr

contains

  function nbm_foxwave() bind(C,name='nbm_foxwave') result(p)
    type(c_ptr) :: p
    if(.not.c_associated(buf)) then
       buf=c_calloc(int(NBM_NWAVE,c_size_t),4_c_size_t)
       if(.not.c_associated(buf)) error stop 'nbm_foxwave: memoria esaurita'
    endif
    p=buf
  end function nbm_foxwave

  function nbm_foxwave_if_allocated() bind(C,name='nbm_foxwave_if_allocated') result(p)
    type(c_ptr) :: p
    p=buf
  end function nbm_foxwave_if_allocated

  function nbm_foxwave_wave() result(w)
    real, pointer, contiguous :: w(:)
    call c_f_pointer(nbm_foxwave(),w,[NBM_NWAVE])
  end function nbm_foxwave_wave

end module nbm_foxwave_mod
