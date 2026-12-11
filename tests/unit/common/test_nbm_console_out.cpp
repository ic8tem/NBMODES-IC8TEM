// IC8TEM-Claude (11/12, voce 310, IC8TEM: «i comandi ... mi servono per test se l'installatore è ok», «Sì, fallo»):
// --version, --help e --view-cfg scrivono su file o pipe quando l'uscita e' rediretta, cosi' la prova
// dell'installatore si fa da uno script. Si prova con maniglie vere di Windows: file (UTF-8), pipe (codepage OEM,
// anche un testo grande letto da un altro thread, la pipe si riempie), NUL e maniglia nulla (nessuna redirezione:
// resta la finestra), a capo CR LF e l'uscita standard del processo sostituita per un momento.
#include <QtTest>

#include <QFile>
#include <QTemporaryDir>

#include <thread>

#include "widgets/NbmConsoleOut.hpp"

#ifdef Q_OS_WIN
#include <windows.h>
#endif

using nbm::console::Target;

class TestNbmConsoleOut : public QObject
{
  Q_OBJECT

private:
  QTemporaryDir m_dir;

#ifdef Q_OS_WIN
  static HANDLE createFile (QString const& path)
  {
    return CreateFileW (reinterpret_cast<LPCWSTR> (path.utf16 ()), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                        FILE_ATTRIBUTE_NORMAL, nullptr);
  }

  static QByteArray readAll (QString const& path)
  {
    QFile f {path};
    return f.open (QIODevice::ReadOnly) ? f.readAll () : QByteArray {};
  }

  static QString fromOem (QByteArray const& b)
  {
    int const n = MultiByteToWideChar (CP_OEMCP, 0, b.constData (), b.size (), nullptr, 0);
    QString s (n, Qt::Uninitialized);
    MultiByteToWideChar (CP_OEMCP, 0, b.constData (), b.size (), reinterpret_cast<wchar_t *> (s.data ()), n);
    return s;
  }
#endif

private slots:
  void initTestCase ()
  {
    QVERIFY (m_dir.isValid ());
  }

  void lineEndings ()
  {
    QCOMPARE (nbm::console::encode (QStringLiteral ("NBMODES-IC8TEM 1.9.0"), Target::File),
              QByteArray {"NBMODES-IC8TEM 1.9.0\r\n"});
    QCOMPARE (nbm::console::encode (QStringLiteral ("a\nb\r\nc\n"), Target::File), QByteArray {"a\r\nb\r\nc\r\n"});
    QCOMPARE (nbm::console::encode (QString {}, Target::File), QByteArray {"\r\n"});
    QCOMPARE (nbm::console::encode (QStringLiteral ("Istanza è sì"), Target::File),
              QStringLiteral ("Istanza è sì\r\n").toUtf8 ());
  }

  void noRedirection ()
  {
    QCOMPARE (nbm::console::targetOf (nullptr), Target::None);
    QVERIFY (!nbm::console::writeTo (nullptr, QStringLiteral ("x")));
#ifdef Q_OS_WIN
    QCOMPARE (nbm::console::targetOf (INVALID_HANDLE_VALUE), Target::None);
    HANDLE nul = CreateFileW (L"NUL", GENERIC_WRITE, FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    QVERIFY (nul != INVALID_HANDLE_VALUE);
    QCOMPARE (nbm::console::targetOf (nul), Target::Null);   // > NUL in uno script: niente da scrivere, niente finestra
    QVERIFY (nbm::console::writeTo (nul, QStringLiteral ("x")));
    CloseHandle (nul);
#endif
  }

  void toFile ()
  {
#ifdef Q_OS_WIN
    auto const path = m_dir.filePath (QStringLiteral ("versione.txt"));
    HANDLE h = createFile (path);
    QVERIFY (h != INVALID_HANDLE_VALUE);
    QCOMPARE (nbm::console::targetOf (h), Target::File);
    QVERIFY (nbm::console::writeTo (h, QStringLiteral ("NBMODES-IC8TEM 1.10.0")));
    QVERIFY (nbm::console::writeTo (h, QStringLiteral ("Cartella dei dati: C:\\Dati\\Città\nRadio (CAT): nessuna")));
    CloseHandle (h);
    QCOMPARE (readAll (path), QStringLiteral ("NBMODES-IC8TEM 1.10.0\r\nCartella dei dati: C:\\Dati\\Città\r\n"
                                              "Radio (CAT): nessuna\r\n").toUtf8 ());
#else
    QSKIP ("solo Windows");
#endif
  }

  void byteOrderMark ()
  {
#ifdef Q_OS_WIN
    // file nuovo con accenti: BOM UTF-8; solo ASCII (--version): niente BOM, «findstr /b NBMODES» deve trovarlo
    auto const accents = m_dir.filePath (QStringLiteral ("percorsi.txt"));
    HANDLE h = createFile (accents);
    QVERIFY (h != INVALID_HANDLE_VALUE);
    QVERIFY (nbm::console::writeTo (h, QStringLiteral ("Prima configurazione fatta: sì")));
    CloseHandle (h);
    QCOMPARE (readAll (accents), QByteArray::fromHex ("efbbbf") + QStringLiteral ("Prima configurazione fatta: sì\r\n").toUtf8 ());
    auto const ascii = m_dir.filePath (QStringLiteral ("ascii.txt"));
    h = createFile (ascii);
    QVERIFY (h != INVALID_HANDLE_VALUE);
    QVERIFY (nbm::console::writeTo (h, QStringLiteral ("NBMODES-IC8TEM 1.10.0")));
    CloseHandle (h);
    QCOMPARE (readAll (ascii), QByteArray {"NBMODES-IC8TEM 1.10.0\r\n"});
#else
    QSKIP ("solo Windows");
#endif
  }

  void readerClosesEarly ()
  {
#ifdef Q_OS_WIN
    // «nbmodes.exe --help | head -5»: il lettore chiude prima della fine. L'uscita era rediretta: true, niente finestra
    HANDLE rd = nullptr, wr = nullptr;
    QVERIFY (CreatePipe (&rd, &wr, nullptr, 4096));
    std::thread reader {[&] {
        char buf[100];
        DWORD n = 0;
        ReadFile (rd, buf, sizeof buf, &n, nullptr);
        CloseHandle (rd);
      }};
    QString big;
    for (int i = 0; i < 5000; ++i) big += QStringLiteral ("Riga %1\n").arg (i);
    bool const ok = nbm::console::writeTo (wr, big);
    reader.join ();
    CloseHandle (wr);
    QVERIFY (ok);
#else
    QSKIP ("solo Windows");
#endif
  }

  void toPipe ()
  {
#ifdef Q_OS_WIN
    HANDLE rd = nullptr, wr = nullptr;
    QVERIFY (CreatePipe (&rd, &wr, nullptr, 4096));   // pipe piccola: il testo grande deve passare a pezzi
    QCOMPARE (nbm::console::targetOf (wr), Target::Pipe);
    QByteArray got;
    std::thread reader {[&] {
        char buf[1000];
        DWORD n = 0;
        while (ReadFile (rd, buf, sizeof buf, &n, nullptr) && n) got.append (buf, int (n));
      }};
    QString big;
    for (int i = 0; i < 5000; ++i) big += QStringLiteral ("Riga %1: è stata scritta\n").arg (i);
    bool const ok = nbm::console::writeTo (wr, QStringLiteral ("Prima configurazione fatta: sì"))
      && nbm::console::writeTo (wr, big);
    CloseHandle (wr);   // il lettore vede la fine
    reader.join ();
    CloseHandle (rd);
    QVERIFY (ok);
    auto const expected = QStringLiteral ("Prima configurazione fatta: sì\r\n") + QString {big}.replace (QStringLiteral ("\n"), QStringLiteral ("\r\n"));
    QCOMPARE (got, nbm::console::encode (QStringLiteral ("Prima configurazione fatta: sì"), Target::Pipe)
                   + nbm::console::encode (big, Target::Pipe));
    // con le codepage OEM dell'Europa occidentale (850, 858, 437) è e ì ci sono: il testo torna uguale
    auto const oem = GetOEMCP ();
    if (oem == 850 || oem == 858 || oem == 437) QCOMPARE (fromOem (got), expected);
    else QCOMPARE (got.size (), nbm::console::encode (expected, Target::Pipe).size ());
#else
    QSKIP ("solo Windows");
#endif
  }

  void standardOutput ()
  {
#ifdef Q_OS_WIN
    // come «nbmodes.exe --version > versione.txt»: l'uscita standard del processo e' un file
    auto const path = m_dir.filePath (QStringLiteral ("stdout.txt"));
    HANDLE h = createFile (path);
    QVERIFY (h != INVALID_HANDLE_VALUE);
    HANDLE const before = GetStdHandle (STD_OUTPUT_HANDLE);
    HANDLE const beforeErr = GetStdHandle (STD_ERROR_HANDLE);
    QVERIFY (SetStdHandle (STD_OUTPUT_HANDLE, h));
    QVERIFY (SetStdHandle (STD_ERROR_HANDLE, nullptr));   // errore non rediretto: niente scritto, si mostrerebbe la finestra
    bool const out = nbm::console::writeIfRedirected (QStringLiteral ("NBMODES-IC8TEM 1.10.0"));
    bool const err = nbm::console::writeIfRedirected (QStringLiteral ("Unknown option 'x'."), true);
    SetStdHandle (STD_OUTPUT_HANDLE, before);
    SetStdHandle (STD_ERROR_HANDLE, beforeErr);
    CloseHandle (h);
    QVERIFY (out);
    QVERIFY (!err);
    QCOMPARE (readAll (path), QByteArray {"NBMODES-IC8TEM 1.10.0\r\n"});
#else
    QVERIFY (!nbm::console::writeIfRedirected (QStringLiteral ("x")));
#endif
  }
};

QTEST_GUILESS_MAIN (TestNbmConsoleOut)

#include "test_nbm_console_out.moc"
