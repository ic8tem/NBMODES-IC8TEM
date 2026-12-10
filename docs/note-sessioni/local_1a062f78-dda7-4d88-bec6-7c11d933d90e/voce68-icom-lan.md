# Voce 68 – Icom LAN (consegna)

- Ramo locale `icom-lan` (worktree `C:\Users\IC8TEM\Documents\NBMODES-build\src-icomlan`), commit `462243ccf`, partito da `lavoro-locale` e7b3513fd. Nessun push.
- Compilazione: `NBMODES-build/wsjtx-build-icomlan` (nbmodes.exe), prove in `wsjtx-build-icomlan-test`.
- Prove passate: `test_nbm_icomlan` (finta radio UDP) e `test_configuration_radio`. Avvio laytest per 30 s senza problemi.

## File toccati fuori dai file Icom LAN (per l'unione)
- `Configuration.cpp`: 9 agganci piccoli (include, membro `icomlan_box_`, creazione del riquadro dopo setupUi, load/save delle impostazioni, visibilità in set_rig_invariants, apply in accept prima di open_rig, riavvio dell'audio). **Può entrare in conflitto con B7**, ma solo per poche righe.
- `widgets/mainwindow.cpp`: 1 include e 2 righe (IcomLanAudioInput / IcomLanAudioOutput al posto di SdrAudioInput / SoundOutput).
- `Audio/NbmSdrInput.hpp`: tolto `final` da SdrAudioInput.
- `translations/*.ts`: contesti nuovi (IcomLanTransceiver, nbm::IcomLan*) inseriti in ordine alfabetico, non in fondo.
- `CMake/Sources.cmake`, `tests/unit/common/CMakeLists.txt`, `Transceiver/TransceiverFactory.cpp`.

## Nota di compilazione
Dopo un file nuovo con moc nel programma, il primo build incrementale non rigenerava `wsjtx_autogen`: è bastato cancellare `wsjtx_autogen/timestamp` e `CMakeFiles/wsjtx_autogen.dir/ParseCache.txt`.

## Da collaudare con la radio (IC8TEM)
Login e modello riconosciuto; frequenza e modo (USB-D: comando 1A 06); PTT via CAT; livelli audio RX e TX; split (25/0F/26); recupero dopo la caduta della rete; password nel portachiavi di Windows.
