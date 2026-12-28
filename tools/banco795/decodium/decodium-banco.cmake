# Voce 795: aggiunge «decodium-banco» alla compilazione di Decodium senza modificare i suoi sorgenti.
#   cmake -S <sorgenti Decodium> -B <cartella> -DCMAKE_PROJECT_wsjtx_INCLUDE=<questo file> ...
#   cmake --build <cartella> --target decodium_banco -j 3
# Il target si crea a fine configurazione, quando le loro librerie esistono gia'. Stessi pezzi di decodium_rx_terminal.
set (BANCO795_CPP "${CMAKE_CURRENT_LIST_DIR}/decodium-banco.cpp")
function (banco795_aggiungi)
  add_executable (decodium_banco "${BANCO795_CPP}" Decoder/decodedtext.cpp Detector/FT8DecodeWorker.cpp)
  set_target_properties (decodium_banco PROPERTIES OUTPUT_NAME decodium-banco)
  link_wsjtx_cycle_group (decodium_banco wsjt_qt wsjt_cxx wsjt_fort)
  if (MINGW)
    target_link_options (decodium_banco PRIVATE -Wl,--stack,67108864)
  endif ()
endfunction ()
cmake_language (DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL banco795_aggiungi)
