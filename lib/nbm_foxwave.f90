! IC8TEM-Claude (9/12, voce 89): onda TX precalcolata (ex common/foxcom/wave(NWAVE), 55 MB).
! Stava nel common foxcom: 55 MB impegnati a ogni avvio anche senza trasmettere. Ora si alloca alla prima
! richiesta con calloc (stessi zeri della .bss, pagine non toccate finche' non servono) e non si libera mai:
! la usano il Fox, SuperFox, Multi Answer, FT4, CW, i modi MS e il Modulator/TCI che la leggono.
! Da C/C++: float * nbm_foxwave (void) (commons.h), nbm_foxwave_if_allocated () per azzerarla solo se c'e'.
! IC8TEM-Claude (20/12, voce 550, G1): su Windows una calloc da 57,7 MB impegna tutta l'area subito, anche se FT8 ne
! scrive 2,4 MB e FT4 1 MB: nei registri di IC8TEM la memoria impegnata della GUI saliva di 52-57 MB alla prima
! trasmissione e restava cosi'. La GUI ora registra con nbm_foxwave_set_allocator un'allocazione «pigra» (voce 481 A9,
! NbmLazyAlloc.hpp: area riservata e impegnata a pezzi da 1 MB solo dove si legge o si scrive). Gli altri programmi
! (decoder, prove) non registrano niente e restano con calloc: nessun collegamento nuovo fra le librerie.
module nbm_foxwave_mod
  use, intrinsic :: iso_c_binding, only: c_ptr, c_null_ptr, c_associated, c_f_pointer, c_size_t, &
       c_funptr, c_null_funptr, c_f_procpointer
  implicit none
  private
  public :: NBM_NWAVE, nbm_foxwave, nbm_foxwave_if_allocated, nbm_foxwave_wave, nbm_foxwave_set_allocator

  integer, parameter :: NBM_NWAVE=(85+2)*41472*4   ! come il vecchio NWAVE (Q65-300 a 48 kHz)

  interface
     function c_calloc(n,s) bind(C,name='calloc') result(p)
       import :: c_ptr, c_size_t
       integer(c_size_t), value :: n, s
       type(c_ptr) :: p
     end function c_calloc
  end interface

  abstract interface
     ! deve restituire n byte a zero, oppure NULL se manca memoria (mai un'eccezione C++)
     function zero_alloc_if(n) bind(C) result(p)
       import :: c_ptr, c_size_t
       integer(c_size_t), value :: n
       type(c_ptr) :: p
     end function zero_alloc_if
  end interface

  type(c_ptr), save :: buf = c_null_ptr
  type(c_funptr), save :: alloc_fn = c_null_funptr

contains

  ! voce 550: da chiamare prima della prima richiesta; dopo non cambia piu' niente (l'onda c'e' gia')
  subroutine nbm_foxwave_set_allocator(f) bind(C,name='nbm_foxwave_set_allocator')
    type(c_funptr), value :: f
    if(.not.c_associated(buf)) alloc_fn=f
  end subroutine nbm_foxwave_set_allocator

  function nbm_foxwave() bind(C,name='nbm_foxwave') result(p)
    type(c_ptr) :: p
    procedure(zero_alloc_if), pointer :: fa
    if(.not.c_associated(buf)) then
       if(c_associated(alloc_fn)) then
          call c_f_procpointer(alloc_fn,fa)
          buf=fa(int(NBM_NWAVE,c_size_t)*4_c_size_t)
       endif
       if(.not.c_associated(buf)) buf=c_calloc(int(NBM_NWAVE,c_size_t),4_c_size_t)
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
