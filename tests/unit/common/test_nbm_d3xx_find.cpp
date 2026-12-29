// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (19/12, voce 537, IK0NHT: «quando ho avviato il programma poco fa mi ha ridetto che non li trovava»):
// ricerca della FTD3XX.dll per l'IC-7610 diretto (Audio/NbmD3xxFind.hpp): campo Machine dell'intestazione PE, elenco
// ordinato dei percorsi, cartelle trovate cercando, righe di registro e messaggi per l'operatore. Niente radio, niente
// DLL vera: le intestazioni PE si scrivono a mano in una cartella temporanea.
#include "Audio/NbmD3xxFind.hpp"

#include <QTemporaryDir>
#include <QtTest>

using namespace nbm::d3xx;

namespace
{
  // intestazione minima: «MZ», a 0x3C la posizione di «PE\0\0», poi Machine
  QByteArray peHead (quint16 machine, quint32 peOffset = 0x80, int size = 0x200)
  {
    QByteArray b (size, '\0');
    b[0] = 'M';
    b[1] = 'Z';
    for (int i = 0; i < 4; ++i) b[0x3c + i] = char ((peOffset >> (8 * i)) & 0xff);
    if (peOffset + 6 <= quint32 (size))
      {
        b[int (peOffset)] = 'P';
        b[int (peOffset) + 1] = 'E';
        b[int (peOffset) + 4] = char (machine & 0xff);
        b[int (peOffset) + 5] = char (machine >> 8);
      }
    return b;
  }

  void writeFile (QString const& path, QByteArray const& data)
  {
    QDir {}.mkpath (QFileInfo {path}.absolutePath ());
    QFile f {path};
    QVERIFY (f.open (QIODevice::WriteOnly));
    f.write (data);
  }
}

class TestNbmD3xxFind : public QObject
{
  Q_OBJECT

private slots:
  void peMachineReadsTheHeader ()
  {
    QCOMPARE (peMachine (peHead (0x014c)), PeMachine::X86);
    QCOMPARE (peMachine (peHead (0x8664)), PeMachine::X64);
    QCOMPARE (peMachine (peHead (0xaa64)), PeMachine::Arm64);
    QCOMPARE (peMachine (peHead (0x01c4)), PeMachine::Other);          // ARMv7
    QCOMPARE (peMachine (peHead (0x8664, 0xe8)), PeMachine::X64);     // posizione tipica dei linker Microsoft
  }

  void peMachineRejectsBadFiles ()
  {
    QCOMPARE (peMachine (QByteArray {}), PeMachine::NotPe);
    QCOMPARE (peMachine (QByteArray ("MZ")), PeMachine::NotPe);
    QCOMPARE (peMachine (QByteArray (0x200, 'x')), PeMachine::NotPe);   // niente «MZ»
    auto noSig = peHead (0x8664);
    noSig[0x80] = 'N';
    QCOMPARE (peMachine (noSig), PeMachine::NotPe);
    QCOMPARE (peMachine (peHead (0x8664, 0x1fc)), PeMachine::NotPe);   // «PE» troppo vicino alla fine
    QCOMPARE (peMachine (peHead (0x8664, 0x10)), PeMachine::NotPe);    // dentro l'intestazione MZ
    QCOMPARE (peMachine (peHead (0x8664, 0xfffffff0u)), PeMachine::NotPe);   // fuori dal file, niente trabocchi
  }

  void peMachineOfFileOnDisk ()
  {
    QTemporaryDir t;
    QVERIFY (t.isValid ());
    QCOMPARE (peMachineOfFile (t.filePath ("manca.dll")), PeMachine::Missing);
    writeFile (t.filePath ("a32/FTD3XX.dll"), peHead (0x014c));
    writeFile (t.filePath ("a64/FTD3XX.dll"), peHead (0x8664));
    writeFile (t.filePath ("vuota/FTD3XX.dll"), QByteArray {});
    QCOMPARE (peMachineOfFile (t.filePath ("a32/FTD3XX.dll")), PeMachine::X86);
    QCOMPARE (peMachineOfFile (t.filePath ("a64/FTD3XX.dll")), PeMachine::X64);
    QCOMPARE (peMachineOfFile (t.filePath ("vuota/FTD3XX.dll")), PeMachine::NotPe);
  }

  void processMachineMatchesBuild ()
  {
    QCOMPARE (processMachine (), sizeof (void *) == 8 ? PeMachine::X64 : PeMachine::X86);
    QCOMPARE (bitsText (PeMachine::X86), QStringLiteral ("32"));
    QCOMPARE (bitsText (PeMachine::X64), QStringLiteral ("64"));
  }

  void candidateOrderAndDuplicates ()
  {
    // revisione: barre «/» (QDir::fromNativeSeparators cambia «\\» solo su Windows; il test gira anche su Linux e macOS)
    auto const l = candidateFiles ("D:/Radio/ftd3xx.DLL", "C:/Program Files/NBMODES-IC8TEM/bin", "C:/Windows/System32",
                                   {"C:/Program Files", "C:/Program Files (x86)", "c:/program files"},
                                   {"C:/Program Files (x86)/HDSDR", "C:/Program Files/Icom/IQ", "C:/Program Files/Icom/IQ/"});
    QStringList const want {
      "D:/Radio/ftd3xx.DLL",
      "C:/Program Files/NBMODES-IC8TEM/bin/FTD3XX.dll",
      "C:/Windows/System32/FTD3XX.dll",
      "C:/Program Files/HDSDR/FTD3XX.dll",
      "C:/Program Files/FTDI/D3XX/FTD3XX.dll",
      "C:/Program Files (x86)/HDSDR/FTD3XX.dll",
      "C:/Program Files (x86)/FTDI/D3XX/FTD3XX.dll",
      "C:/Program Files/Icom/IQ/FTD3XX.dll"};
    QCOMPARE (l, want);
#if defined (Q_OS_WIN)
    // su Windows le barre rovesciate dell'operatore valgono come «/», e le virgolette di «Copia come percorso» si tolgono
    QCOMPARE (candidateFiles ("\"D:\\Radio\\ftd3xx.DLL\"", {}, "C:\\Windows\\System32", {}, {}),
              (QStringList {"D:/Radio/ftd3xx.DLL", "C:/Windows/System32/FTD3XX.dll"}));
#endif
  }

  void userDllMustBeFtd3xx ()
  {
    // revisione: una DLL ExtIO rimasta nel campo (anche la sorgente ExtIO consiglia l'«IC-7610 diretto») non si prova
    QVERIFY (candidateFiles ("C:/Program Files (x86)/HDSDR/ExtIO_IC7610.dll", {}, {}, {}, {}).isEmpty ());
    QVERIFY (isFtd3xxName ("C:/x/FTD3XX.dll"));
    QVERIFY (isFtd3xxName ("C:/x/ftd3xx_64.DLL"));
    QVERIFY (!isFtd3xxName ("C:/x/ExtIO_IC7610.dll"));
    QVERIFY (!isFtd3xxName ("C:/ftd3xx/altro.dll"));
    QCOMPARE (cleanUserPath ("  \"C:/a b/FTD3XX.dll\" "), QStringLiteral ("C:/a b/FTD3XX.dll"));
    QCOMPARE (candidateFiles ("\"C:/a b/FTD3XX.dll\"", {}, {}, {}, {}), QStringList {"C:/a b/FTD3XX.dll"});
    QVERIFY (userPathNote ({}).isEmpty ());
    QVERIFY (userPathNote ("C:/a/FTD3XX.dll").isEmpty ());
    QVERIFY (userPathNote ("C:/HDSDR/ExtIO_IC7610.dll").contains ("non e' una FTD3XX.dll"));
    QVERIFY (userPathNote ("localhost:40001").contains ("ignorato"));
    // niente lettura del disco per .wav, opzioni e percorsi di rete
    QVERIFY (!mayBeDir ("C:/iq/registrazione.wav"));
    QVERIFY (!mayBeDir ("192.168.1.20:1234 gain=30"));
    QVERIFY (!mayBeDir ("//nas/radio"));
    QVERIFY (mayBeDir ("C:/FTDI/D3XX 1.3.0.10"));
  }

  void candidateUserPathKinds ()
  {
    QTemporaryDir t;
    QVERIFY (t.isValid ());
    // una cartella: si cerca la DLL dentro
    auto const dir = candidateFiles (t.path (), {}, {}, {}, {});
    QCOMPARE (dir, QStringList {QDir::cleanPath (t.path ()) + "/FTD3XX.dll"});
    // un .wav della sorgente «file», un indirizzo TCI o rtl_tcp, una cartella che non c'e': ignorati
    QVERIFY (candidateFiles ("C:/iq/registrazione.wav", {}, {}, {}, {}).isEmpty ());
    QVERIFY (candidateFiles ("localhost:40001", {}, {}, {}, {}).isEmpty ());
    QVERIFY (candidateFiles ("192.168.1.20:1234 gain=30", {}, {}, {}, {}).isEmpty ());
    QVERIFY (candidateFiles (t.filePath ("non-esiste"), {}, {}, {}, {}).isEmpty ());
    QVERIFY (candidateFiles ("   ", {}, {}, {}, {}).isEmpty ());
  }

  void dirsWithDllFindsIcomAndDriverStore ()
  {
    QTemporaryDir t;
    QVERIFY (t.isValid ());
    writeFile (t.filePath ("pf/Icom/IC-7610 USB IQ/FTD3XX.dll"), peHead (0x014c));
    writeFile (t.filePath ("pf/Icom/IC-7610 USB IQ/x64/FTD3XX.dll"), peHead (0x8664));
    // IC8TEM-Claude (19/12, voce 537, pacchetto di assistenza delle 20:09): il pacchetto Icom mette la DLL in
    // C:\Program Files (x86)\HDSDR\ExtIO_IC7610\FTD3XX.dll, una sottocartella che la 1.11.0 non guardava
    writeFile (t.filePath ("pf/HDSDR/ExtIO_IC7610/FTD3XX.dll"), peHead (0x014c));
    writeFile (t.filePath ("pf/Altro/FTD3XX.dll"), peHead (0x8664));                        // fuori dai filtri
    writeFile (t.filePath ("pf/FTDI/a/b/c/d/FTD3XX.dll"), peHead (0x8664));                 // troppo in fondo
    writeFile (t.filePath ("ds/ftdibus3.inf_amd64_1234abcd/FTD3XX.dll"), peHead (0x8664));
    writeFile (t.filePath ("ds/usbport.inf_amd64_5678/FTD3XX.dll"), peHead (0x8664));      // altro driver
    auto const pf = dirsWithDll (t.filePath ("pf"), {"Icom*", "FTDI*", "HDSDR*"}, 3);
    QCOMPARE (pf.size (), 3);
    QVERIFY (pf.at (0).endsWith ("HDSDR/ExtIO_IC7610"));
    QVERIFY (pf.at (1).endsWith ("Icom/IC-7610 USB IQ"));
    QVERIFY (pf.at (2).endsWith ("Icom/IC-7610 USB IQ/x64"));
    auto const ds = dirsWithDll (t.filePath ("ds"), {"ftdibus3*", "ftd3xx*"}, 3);
    QCOMPARE (ds.size (), 1);
    QVERIFY (ds.at (0).endsWith ("ftdibus3.inf_amd64_1234abcd"));
    QVERIFY (dirsWithDll (t.filePath ("manca"), {"Icom*"}, 3).isEmpty ());
    QVERIFY (dirsWithDll ({}, {"Icom*"}, 3).isEmpty ());
  }

  void logLines ()
  {
    Tried t;
    t.path = "C:/x/FTD3XX.dll";
    QVERIFY (triedLine (t).endsWith ("-> non trovata"));
    t.machine = processMachine () == PeMachine::X64 ? PeMachine::X86 : PeMachine::X64;
    QVERIFY (triedLine (t).contains ("larghezza sbagliata"));
    t.machine = PeMachine::Arm64;
    QVERIFY (triedLine (t).contains ("altro processore (ARM64)"));
    t.machine = processMachine ();
    QVERIFY (triedLine (t).contains ("non caricata"));
    t.error = "errore 126";
    QVERIFY (triedLine (t).contains ("non caricata (errore 126)"));
    t.loaded = true;
    QVERIFY (triedLine (t).contains ("senza le funzioni"));
    t.functions = true;
    QVERIFY (triedLine (t).endsWith (", caricata"));
  }

  void messages ()
  {
    auto const own = bitsText (processMachine ());
    auto const other = processMachine () == PeMachine::X64 ? PeMachine::X86 : PeMachine::X64;
    QList<Tried> tried;
    // niente di niente: i passi da fare
    auto m = failureMessage (tried, "C:/NB/bin");
    QVERIFY (m.startsWith ("FTDI D3XX driver not found"));
    QVERIFY (m.contains (own + "-bit FTD3XX.dll"));
    QVERIFY (m.contains (QDir::toNativeSeparators ("C:/NB/bin")));
    // solo la DLL dell'altra larghezza (il caso di IK0NHT: quella a 32 bit di HDSDR con NBMODES a 64 bit)
    Tried hd;
    hd.path = "C:/Program Files (x86)/HDSDR/FTD3XX.dll";
    hd.machine = other;
    Tried arm;
    arm.path = "C:/Windows/System32/DriverStore/FileRepository/ftdibus3.inf_arm64_1/FTD3XX.dll";
    arm.machine = PeMachine::Arm64;
    Tried none;
    none.path = "C:/NB/bin/FTD3XX.dll";
    tried << none << arm;
    // revisione: una DLL ARM64 non e' «l'altra larghezza»: resta il messaggio con i passi
    QVERIFY (failureMessage (tried, "C:/NB/bin").startsWith ("FTDI D3XX driver not found"));
    tried << hd;
    m = failureMessage (tried, "C:/NB/bin");
    QVERIFY (m.startsWith ("Found FTD3XX.dll (" + bitsText (other) + "-bit)"));
    QVERIFY (m.contains (QDir::toNativeSeparators (hd.path)));
    QVERIFY (m.contains ("needs the " + own + "-bit FTD3XX.dll"));
    // una della larghezza giusta che non si carica vale piu' di una dell'altra larghezza
    Tried bad;
    bad.path = "C:/Windows/System32/FTD3XX.dll";
    bad.machine = processMachine ();
    tried << bad;
    m = failureMessage (tried, "C:/NB/bin");
    QVERIFY (m.contains ("could not be loaded"));
    // e una caricata ma senza le funzioni ancora di piu'
    Tried old = bad;
    old.loaded = true;
    tried << old;
    QVERIFY (failureMessage (tried, "C:/NB/bin").contains ("does not contain the D3XX functions"));
  }

  // IC8TEM-Claude (22/12, voce 557): libreria su Linux e macOS
  void unixLibraryList ()
  {
    auto const lin = unixCandidates ("", "/opt/nb/bin", false);
    QCOMPARE (lin, (QStringList {"ftd3xx", "/usr/local/lib/libftd3xx.so", "/usr/lib/libftd3xx.so", "/opt/nb/bin/../lib/libftd3xx.so"}));
    auto const mac = unixCandidates ("/Users/x/libftd3xx.1.0.dylib", "/Applications/N.app/Contents/MacOS", true);
    QCOMPARE (mac.first (), QString {"/Users/x/libftd3xx.1.0.dylib"});
    QVERIFY (mac.contains ("/usr/local/lib/libftd3xx.dylib"));
    for (auto const& f : mac) QVERIFY (!f.endsWith (".so"));
    // valori di altre sorgenti nella stessa casella: ignorati
    for (auto const& other : {"C:/x/prova.wav", "192.168.1.20:1234 gain=30", "/x/ExtIO.dll"}) QCOMPARE (unixCandidates (other, "/opt/nb/bin", false), lin);
    QTemporaryDir dir;
    QCOMPARE (unixCandidates (dir.path (), "/opt/nb/bin", false).first (), dir.path () + "/libftd3xx.so");
    QVERIFY (unixMissingMessage (true).contains (".dylib") && !unixMissingMessage (true).contains ("Icom"));
    QVERIFY (unixMissingMessage (false).contains (".so"));
  }

  // IC8TEM-Claude (22/12, voce 557, IK0NHT, IC-7610): driver che Windows ha dato alla porta [USB 2]
  // voce 596: I/Q aperto a radio spenta, poi la radio arriva col suo driver
  void dllForTheDriverThatShowsUpLater ()
  {
    QCOMPARE (waitStep (UsbDriver::NotSeen, false), WaitStep::Keep);
    QCOMPARE (waitStep (UsbDriver::NotSeen, true), WaitStep::Keep);
    QCOMPARE (waitStep (UsbDriver::WinUsb, false), WaitStep::LoadWu);
    QCOMPARE (waitStep (UsbDriver::WinUsb, true), WaitStep::Keep);
    QCOMPARE (waitStep (UsbDriver::D3xx, false), WaitStep::Keep);
    QCOMPARE (waitStep (UsbDriver::D3xx, true), WaitStep::ClassicMissing);
    QCOMPARE (waitStep (UsbDriver::NoDriver, true), WaitStep::Keep);      // Windows sta ancora mettendo il driver
    QCOMPARE (waitStep (UsbDriver::Unknown, false), WaitStep::Keep);
  }

  void usbDriverOfTheRadio ()
  {
    QCOMPARE (usbDriverOf (false, {}), UsbDriver::NotSeen);
    QCOMPARE (usbDriverOf (true, {}), UsbDriver::NoDriver);
    QCOMPARE (usbDriverOf (true, {"usbccgp"}), UsbDriver::NoDriver);        // solo il contenitore di Windows
    QCOMPARE (usbDriverOf (true, {"usbccgp", "FTDIBUS3"}), UsbDriver::D3xx);
    QCOMPARE (usbDriverOf (true, {"WinUSB"}), UsbDriver::WinUsb);
    QCOMPARE (usbDriverOf (true, {"WINUSB", "FTDIBUS3"}), UsbDriver::D3xx);
    QCOMPARE (usbDriverOf (true, {"libusbK"}), UsbDriver::Other);
    QVERIFY (noDeviceMessage (UsbDriver::NotSeen).startsWith ("Windows does not see"));
    auto const noDriver = noDeviceMessage (UsbDriver::NoDriver);
    // guida Icom: radio spenta e cavo staccato finche' il driver non e' installato
    QVERIFY (noDriver.contains ("icom-ic7610-usb-iq") && noDriver.contains (icomSetup ()) && !noDriver.contains ('\n') && noDriver.size () < 200);
    QVERIFY (noDriver.indexOf ("unplug") < noDriver.indexOf ("run setup"));
    QVERIFY (noDeviceMessage (UsbDriver::D3xx).startsWith ("no D3XX device"));
    QVERIFY (usbDriverLine (UsbDriver::WinUsb, "WINUSB").endsWith ("[WINUSB]"));
  }
};

QTEST_GUILESS_MAIN (TestNbmD3xxFind)
#include "test_nbm_d3xx_find.moc"
