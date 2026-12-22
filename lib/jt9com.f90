  use, intrinsic :: iso_c_binding, only: c_int, c_int64_t, c_short, c_float, c_char, c_bool
  include 'constants.f90'

  integer(c_int), parameter :: DECODER_IPC_VERSION = 4
  integer(c_int), parameter :: DECODER_IPC_IDLE = 0
  integer(c_int), parameter :: DECODER_IPC_READY = 1
  integer(c_int), parameter :: DECODER_IPC_DECODING = 2
  integer(c_int), parameter :: DECODER_IPC_COMPLETE = 3
  integer(c_int), parameter :: DECODER_IPC_SHUTDOWN = 999

  !
  ! these structures must be kept in sync with ../commons.h
  !
  type, bind(C) :: decoder_ipc_control
     integer(c_int) :: generation
     integer(c_int) :: state
     integer(c_int) :: version
     integer(c_int) :: progress
  end type decoder_ipc_control

  type, bind(C) :: decoder_ipc_field_layout
     integer(c_int) :: offset, bytes
  end type decoder_ipc_field_layout

  type, bind(C) :: decoder_ipc_layout
     integer(c_int) :: magic, protocol_version, header_bytes, payload_bytes
     integer(c_int) :: logical_bytes, payload_offset, capabilities
     integer(c_int) :: int_bytes, short_bytes, float_bytes, bool_bytes, char_bytes
     integer(c_int) :: endian_marker, field_count
     type(decoder_ipc_field_layout) :: fields(96)
  end type decoder_ipc_layout

  include 'jt9com_params.f90'   ! voce 550: params_block sta li'

  type, bind(C) :: dec_data
     real(c_float) :: ss(184,NSMAX)
     real(c_float) :: savg(NSMAX)
     real(c_float) :: sred(5760)
     integer(c_short) :: id2(NMAX)
     type(params_block) :: params
  end type dec_data

  type, bind(C) :: decoder_input_metadata
     integer(c_int64_t) :: input_id
     integer(c_int64_t) :: analysis_id
     integer(c_int) :: attempt_no
     integer(c_int) :: valid_samples
  end type decoder_input_metadata

  type, bind(C) :: shared_dec_data
     type(decoder_ipc_control) :: control
     type(decoder_ipc_layout) :: layout
     type(dec_data) :: payload
     type(decoder_input_metadata) :: metadata
  end type shared_dec_data
