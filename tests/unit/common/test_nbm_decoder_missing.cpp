// IC8TEM-Claude (18/12, voce 496 pezzo 4, IC8TEM: «Spiego cosa fare»): decoder o DLL mancanti all'avvio (antivirus),
// regole pure (widgets/NbmDecoderMissing.hpp)
#include <QtTest>

#include "widgets/NbmDecoderMissing.hpp"

using namespace nbm::decmissing;

class TestNbmDecoderMissing : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void cause_ ()
  {
    // eseguibile in quarantena: non parte e non c'e'
    QCOMPARE (cause (true, false, 0, false), Cause::Exe);
    QCOMPARE (cause (false, true, 1, false), Cause::Exe);
    // c'e' ma Windows non lo avvia (antivirus che lo blocca)
    QCOMPARE (cause (true, false, 0, true), Cause::Blocked);
    // DLL mancante: il caricatore esce con 0xC0000135 (anche come int negativo)
    QCOMPARE (cause (false, true, int (0xC0000135u), true), Cause::Dll);
    QCOMPARE (cause (false, true, -1073741515, true), Cause::Dll);
    QCOMPARE (cause (false, true, int (0xC000007Bu), true), Cause::Dll);
    // altre uscite durante l'avvio o dopo: come prima
    QCOMPARE (cause (false, true, 3, true), Cause::None);
    QCOMPARE (cause (false, false, int (0xC0000135u), true), Cause::None);
    QCOMPARE (cause (false, false, 0, false), Cause::None);   // uscita dopo l'avvio: e' il pezzo 1
  }

  void dllMancanti ()
  {
    QStringList present {"libgcc_s_seh-1.dll", "libgfortran-5.dll", "libquadmath-0.dll", "libwinpthread-1.dll",
                         "libstdc++-6.dll", "libgomp-1.dll", "libfftw3f-3.dll", "libfftw3f_threads-3.dll"};
    auto exists = [&present] (QString const& n) {return present.contains (n);};
    QVERIFY (missingDlls (exists).isEmpty ());
    present.removeAll ("libfftw3f-3.dll");
    QCOMPARE (missingDlls (exists), QStringList {"libfftw3f-3.dll"});
    // a 32 bit c'e' libgcc_s_dw2-1.dll al posto di quella seh: non manca niente
    present << "libfftw3f-3.dll";
    present.removeAll ("libgcc_s_seh-1.dll");
    present << "libgcc_s_dw2-1.dll";
    QVERIFY (missingDlls (exists).isEmpty ());
    present.removeAll ("libgcc_s_dw2-1.dll");
    QCOMPARE (missingDlls (exists), QStringList {"libgcc_s_seh-1.dll"});
  }

  void nomeSenzaEstensione ()
  {
    // il decoder si lancia come «nbmodes-decoder»: il file vero ha «.exe» su Windows
    QCOMPARE (exeFile ("C:/NBMODES/bin/nbmodes-decoder", true), QString {"C:/NBMODES/bin/nbmodes-decoder.exe"});
    QCOMPARE (exeFile ("C:/NBMODES/bin/nbmodes-decoder.exe", true), QString {"C:/NBMODES/bin/nbmodes-decoder.exe"});
    QCOMPARE (exeFile ("C:/NB.MODES/bin/nbmodes-wsprd", true), QString {"C:/NB.MODES/bin/nbmodes-wsprd.exe"});
    QCOMPARE (exeFile ("/opt/nbmodes/bin/jt9", false), QString {"/opt/nbmodes/bin/jt9"});
    QCOMPARE (exeFile ("", true), QString {});
  }

  void unaVoltaPerFile ()
  {
    // niente cicli di popup per wsprd lanciato a ogni periodo
    QStringList shown;
    QVERIFY (firstTime (shown, "C:/NBMODES/bin/nbmodes-wsprd.exe"));
    QVERIFY (!firstTime (shown, "C:/NBMODES/bin/nbmodes-wsprd.exe"));
    QVERIFY (!firstTime (shown, "c:/nbmodes/bin/NBMODES-WSPRD.EXE"));
    QVERIFY (firstTime (shown, "C:/NBMODES/bin/nbmodes-decoder.exe"));
  }
};

QTEST_GUILESS_MAIN (TestNbmDecoderMissing)

#include "test_nbm_decoder_missing.moc"
