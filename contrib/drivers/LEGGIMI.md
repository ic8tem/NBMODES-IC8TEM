# Driver di altri produttori inclusi negli installatori (voce 537, 19/12/2026)

IC8TEM, 19/12/2026, dopo la segnalazione di IK0NHT sull'IC-7610 diretto («mi ha ridetto che non li trovava»):
«incamera questi driver che faranno parte del tuo installatore». Prima di farlo gli e' stato detto che le licenze
qui sotto non danno a NBMODES il permesso di ridistribuirli; la sua scelta: «Includili lo stesso».

Nessuno di questi file e' software libero e nessuno e' coperto dalla GPL di NBMODES: sono distribuiti accanto al
programma, non dentro. NBMODES non avvia da solo nessun installatore di driver.

## Cosa c'e' e dove va

| Cartella | Cosa | Versione | Dove va installato |
|---|---|---|---|
| `ftdi-d3xx/windows-x64`, `windows-x86` | FTD3XXWU.dll, libreria D3XX di FTDI per il driver WinUSB di Windows (FT600/FT601) | WinUSB D3XX 1.4.0.6 (5/8/2026), pacchetto `Winusb_D3XX_Release_1.4.0.6.zip` | accanto a `nbmodes.exe` (solo quella della larghezza del programma) |
| `ftdi-d3xx/linux-x86_64`, `linux-x86_32` | libftd3xx.so, libreria D3XX di FTDI per Linux | 1.1.8, `libftd3xx-linux-x86_64-1.1.8.tgz` e `-x86_32-` | `lib/libftd3xx.so` (.deb, Arch, AppImage, tar.gz) |
| `ftdi-d3xx/LICENCE-FTDI-D3XX.txt` | licenza FTDI, tolta dall'intestazione di `FTD3XXWU.inf` dello stesso pacchetto (punto 3.1.6: avviso di copyright su ogni copia) | 2000-2025 | `drivers/` (Windows), `share/doc/.../drivers` (Linux) |
| `ftdi-d3xx/99-icom-ic7610-d3xx.rules` | regola udev per la porta [USB 2] dell'IC-7610 (USB 0c26:0029), scritta per NBMODES | - | `/usr/lib/udev/rules.d` nei pacchetti .deb e Arch x86_64 (voce 557) e documentazione; con AppImage e tar.gz si copia a mano in /etc/udev/rules.d |
| `icom-ic7610-usb-iq` | «IC-7610 USB I/Q Package for HDSDR» di Icom (setup32.exe, setup64.exe, InstallShield) | 1.00, `Ic7610_usb_iq_ver100.zip` | `drivers/` (Windows), da avviare a mano |
| `icom-cp210x` | driver Silicon Labs CP210x della porta seriale (CAT) delle radio Icom, `Win7_81_10` (6.7.5) e `Win10` (10.1.2) | CD-301501-004 di Icom | `drivers/` (Windows), da avviare a mano |

Dalla voce 566 (22/12/2026) il pacchetto Windows a 64 bit non installa i driver a 32 bit (`setup32.exe`,
`CP210xVCPInstaller_x86.exe`, cartelle `x86`): gira solo su Windows a 64 bit. Quello a 32 bit li ha tutti.

Non inclusi: `d3xx-osx.1.1.8.dmg` (macOS: da questo PC Windows non si apre il .dmg senza installare altri programmi) e
`CD-301501-003.zip` (stesso driver CP210x, versione 6.6.1 del 2012, sostituita dalla 004).

## Cose da sapere

- **IC-7610 su Windows:** il pacchetto USB I/Q di Icom installa il driver FTDIBUS3 e una FTD3XX.dll per HDSDR. La
  FTD3XXWU.dll inclusa funziona solo se la radio usa il driver WinUSB di Windows: il file `FTD3XXWU.inf` di FTDI
  copre solo 0403:601E, 601F e FFFF, non l'IC-7610 (0c26:0029). Con il driver di Icom serve la **FTD3XX.dll classica
  della stessa larghezza di NBMODES** (64 bit con NBMODES a 64 bit): NBMODES la cerca dappertutto (voce 537) e, se
  manca, lo dice. Prima prova la FTD3XX.dll, poi la FTD3XXWU.dll.
- **Windows 7:** la FTD3XXWU.dll chiede `api-ms-win-devices-config-l1-1-1.dll` (Windows 8.1/10), quindi su Windows 7
  non si carica; il registro verboso lo dice con l'errore di Windows.
- **setup64.exe di Icom:** e' un InstallShield con il contenuto cifrato; senza avviarlo non si vede se installa anche
  una FTD3XX.dll a 64 bit. Se lo fa in System32, in Program Files\Icom… o nel DriverStore, NBMODES la trova.
- **Linux:** la libftd3xx 1.1.8 chiede solo glibc 2.8 e libpthread/librt. Per aprire la radio senza root serve la
  regola udev (manuale, «IC-7610 diretto»): dalla voce 557 i pacchetti .deb e Arch la installano. NBMODES prova prima una libftd3xx del sistema, poi questa.
- **Strip:** il pacchetto Arch (strip di makepkg) e forse l'AppImage (linuxdeploy) tolgono i simboli di debug dalla
  libftd3xx.so: il file installato non ha lo SHA-256 qui sotto. La licenza FTDI (3.1.3) vieta modifiche al Software:
  e' un rischio in piu', da sapere.
- **FTD3XXWU.dll e IC-7610:** non esporta FT_SetVIDPID e il suo INF copre solo 0403:601E/601F/FFFF: con l'IC-7610
  (0c26:0029) non e' stata provata e probabilmente serve solo con un INF WinUSB adattato alla radio.

## Licenze (lette il 19/12/2026)

- **FTDI** (`LICENCE-FTDI-D3XX.txt`): 1.3 la distribuzione e' concessa a chi vende o distribuisce un dispositivo con
  un componente FTDI originale, insieme al dispositivo; 3.1.3 il Software non va combinato con altri programmi; 3.1.7
  non va messo a disposizione di terzi. Il `Readme.docx` dello stesso pacchetto WinUSB dice ai clienti di
  distribuire la FTD3XXWU.dll insieme all'applicazione, ma non cambia la licenza.
- **Silicon Labs CP210x** (`SLAB_License_Agreement_VCP_Windows.txt` in ogni cartella): ridistribuzione ai propri
  clienti solo con INF e XML modificati (con il proprio VID/PID), mai come prodotto a se', e solo a chi accetta una
  licenza d'uso altrettanto protettiva (il programma di installazione dpinst la mostra).
- **Icom:** la licenza del pacchetto USB I/Q sta dentro l'installatore cifrato e non e' stata letta.

Rischio accettato da IC8TEM il 19/12/2026. Se un produttore chiede di toglierli: `-DNBM_BUNDLE_VENDOR_DRIVERS=OFF`
in CMake e via questa cartella.

## SHA-256 dei file

    61e06e0c9d4d203136fc420bd7334ee225c635e6460beec61e37272d1f7890ea ftdi-d3xx/99-icom-ic7610-d3xx.rules
    d3511b0e9872ddfbe6815f8430b86e5065cea9ab10dd3b43cef676bab7b6316c ftdi-d3xx/LICENCE-FTDI-D3XX.txt
    d5528e4f38ff568d2c63429089566364be4e9ed2415f2889747c6cd5f8f344d7 ftdi-d3xx/linux-x86_32/libftd3xx.so.1.1.8
    949445eb019a6fe3e314e54cc45af1b8ddb1fcdf0c377f1144a59143d0a08752 ftdi-d3xx/linux-x86_64/libftd3xx.so.1.1.8
    fc5d7dc539080bdb140f97048166ad9bd3bc6f0f03183208cec283ae696b2d75 ftdi-d3xx/windows-x64/FTD3XXWU.dll
    1a117cc48f3b5f01b88c72c3056b4ca76e4e8b203da87bf07b493afb8fa67dbf ftdi-d3xx/windows-x86/FTD3XXWU.dll
    96b05c01ce7dcfaf4bb4d0c285b8094ce6a9f60ace57c40add201783985ed08f icom-cp210x/Win10/CP210xVCPInstaller_x64.exe
    ad0e8fe92916474e8fca83831521537f81f9cbfb9f19e12b960313bf3421f25d icom-cp210x/Win10/CP210xVCPInstaller_x86.exe
    14c5b4b244115ab8ca012e0bd9d837be6a3fdd532982880a86abc44d72044c9d icom-cp210x/Win10/CP210x_Universal_Windows_Driver_ReleaseNotes.txt
    d423c0202937441271dc0bc445ae3f9e024678cafd3070aaf104f345eef8885e icom-cp210x/Win10/SLAB_License_Agreement_VCP_Windows.txt
    1d5cfd69db4128ad71e3790c518f24b5e24a95048be61fd7213956c99b71ac1d icom-cp210x/Win10/arm/silabser.sys
    214d2cdf3157f0b3855e9477e215109be329a47eebf066a379bcae939bfe694d icom-cp210x/Win10/dpinst.xml
    5dc2bc4b101957b81dfdd2aa74c717737c29d1232d3d6a4501da993d47d80dd4 icom-cp210x/Win10/silabser.cat
    3e556f0f20057ce99fa45eb6d2bdbef386fd566a8bce897f3117085c6d84f01c icom-cp210x/Win10/silabser.inf
    c7e4c383ecb5440a9c94ea90b051a60b22283767a6ad696a8207680b16f6df4f icom-cp210x/Win10/x64/silabser.sys
    a2089a0b13f51c86d23ef7f5d124aa11a5c8341bc3a995e81940df9592c10909 icom-cp210x/Win10/x86/silabser.sys
    01a3b9e1ce2104c58a32cfb199bb4577012f71fcd54d3eeb3483461680d29406 icom-cp210x/Win7_81_10/CP210xVCPInstaller_x64.exe
    8d94e8dd8eed18c8ab2808f6c2186e57aab4c5bcd93628ec1f14cbd330c7b7c2 icom-cp210x/Win7_81_10/CP210xVCPInstaller_x86.exe
    22fecb982248292fb7d4347252106274f036dc100e388343910bf671e93ac009 icom-cp210x/Win7_81_10/SLAB_License_Agreement_VCP_Windows.txt
    baf20fde8e8283f6f21098aeed53d1d8b86c13a99e1816b594f8ce9d6fc83092 icom-cp210x/Win7_81_10/dpinst.xml
    caf430938c3642b56431cf87190bba78f434d3c811fe98433db668e6c177b71e icom-cp210x/Win7_81_10/slabvcp.cat
    1e15991a83937d2f4afa909c88267ad3fecc334306fa139f976ed0ea6db9e32f icom-cp210x/Win7_81_10/slabvcp.inf
    61a35757045c5d748306b512c8c5ed862ce2c3c66cf3f60f5c03189755e615fd icom-cp210x/Win7_81_10/v6-7-5-driver-release-notes.txt
    2bc5dd80c2ccbda9d180ca3e24c68cdc7c57f568a63bd20bf8befd6dd5daac9b icom-cp210x/Win7_81_10/x64/WdfCoInstaller01009.dll
    35878408f5d923682689130ec1dd8bf0e647d7f101052319b329b0cf9bcf9715 icom-cp210x/Win7_81_10/x64/WdfCoInstaller01011.dll
    1cf330037f369236e9c7f9999ff48f8af2f9466641179e4588672eb4391318be icom-cp210x/Win7_81_10/x64/silabser.sys
    be53b49c399c2d3286692955f3296115107266c3d583847bd73523bcb934b8ce icom-cp210x/Win7_81_10/x86/WdfCoInstaller01009.dll
    9a70ea02adfaae191705ea943dc5c8ffa84a4445a53b8d3d2b1912972a82fa7b icom-cp210x/Win7_81_10/x86/WdfCoInstaller01011.dll
    bc53b108a544d2dcdbd195c677d352714522490b6763639c75b5acc168105f41 icom-cp210x/Win7_81_10/x86/silabser.sys
    5d0cf08d5b30a60bf350d5cc8ff1265972328e329abebefd87a68fc9ac29be69 icom-ic7610-usb-iq/setup32.exe
    4a9247c2d0899b7cc4dfaa77dbbae9b024f7ef404e76338ad6cf14a379a4c5c3 icom-ic7610-usb-iq/setup64.exe
