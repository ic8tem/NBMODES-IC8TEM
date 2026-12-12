MODULE prog_args
  CHARACTER(len=80) :: shm_key
  CHARACTER(len=500) :: ipc_lock_path = ''
  CHARACTER(len=500) :: exe_dir = '.', data_dir = '.', temp_dir = '.',    &
       share_dir = '.' !ft8md added share_dir
  LOGICAL :: lquiet = .false.
  ! IC8TEM-Claude (12/12, IC8TEM: <<ok, poi fai anche la tabella hash su disco>>): vero solo nel decoder
  ! principale (-s, memoria condivisa): salva e ricarica la tabella degli hash in data_dir/nbm_hashcalls.txt.
  ! Le decodifiche da file (fase tardiva, prove, test) non la scrivono mai.
  LOGICAL :: persist_hash = .false.
END MODULE prog_args
