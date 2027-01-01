// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (1/1/2027, voce 941): elenco dei QSO non inviati: file (anche delle versioni di prima), coda vera con un server
// finto su 127.0.0.1, finestra senza schermo.
#include <QtTest>
#include <QLabel>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QPushButton>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>

#include "NbmFakeHttp.hpp"
#include "widgets/NbmLogUpload.hpp"
#include "widgets/NbmNotSent.hpp"
#include "widgets/NbmNotSentWindow.hpp"

// quella vera sta in WorkedBefore.cpp (vedi test_nbm_log_window)
namespace nbm {QDateTime parseLogResetUtc (QString const&) {return {};}}

using namespace nbm;
using notsent::Entry;
using notsent::Kind;

namespace
{
  auto const kQrz = LogUpload::Service::Qrz;
  QString rec (QString const& call)
  {
    return QStringLiteral ("<call:%1>%2 <mode:3>FT8 <qso_date:8>20270101 <time_on:6>101500 <band:3>20m <eor>").arg (call.size ()).arg (call);
  }
  QByteArray slurp (QString const& path) {QFile f {path}; return f.open (QIODevice::ReadOnly) ? f.readAll () : QByteArray {};}
  void spit (QString const& path, QByteArray const& text) {QFile f {path}; QVERIFY (f.open (QIODevice::WriteOnly)); f.write (text);}
}

class TestNbmNotSent : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void initTestCase ()
  {
    QStandardPaths::setTestModeEnabled (true);
    qputenv ("NBM_TEST_UPLOAD_NOW", "1");
    qputenv ("NBM_TEST_UPLOAD_CRED", "a@b.c|pw|api|chiave");
  }

  // scritti dalle versioni di prima, anche con CRLF: LoTW senza motivo, lo stesso QSO due volte, righe rovinate
  void oldFiles ()
  {
    QTemporaryDir dir;
    auto const up = dir.filePath ("uploads-rifiutati.adi"), lotw = dir.filePath ("lotw-saltati.adi");
    spit (up, "QRZ\t" + rec ("N0AAA").toUtf8 () + "\tRESULT=FAIL&REASON=bad\r\nCLUB\t" + rec ("N0BBB").toUtf8 () + "\tInvalid band\r\nnon si capisce\r\n");
    spit (lotw, rec ("N0CCC").toUtf8 () + "\n" + rec ("N0CCC").toUtf8 () + "\n");
    notsent::Store s {dir.path ()};
    auto const all = s.load ();
    QCOMPARE (all.size (), 3);
    QCOMPARE (all[0].kind, Kind::Qrz);
    QCOMPARE (all[0].record, rec ("N0AAA"));
    QCOMPARE (all[0].reason, QString {"RESULT=FAIL&REASON=bad"});
    QCOMPARE (all[1].kind, Kind::ClubLog);
    QCOMPARE (all[2].kind, Kind::Lotw);
    QVERIFY (all[2].reason.isEmpty ());

    QVERIFY (s.add ({{Kind::Qrz, rec ("N0AAA"), "di\nnuovo"}, {Kind::Lotw, rec ("N0DDD"), "date"}}));   // uno per QSO, motivo nuovo
    QCOMPARE (s.load ().size (), 4);
    QVERIFY (slurp (up).contains ("\tdi nuovo\n") && !slurp (up).contains ("REASON=bad"));
    QVERIFY (s.correct (qsofix::fixes ({qMakePair (rec ("N0DDD"), rec ("N0DDE"))})));
    QCOMPARE (slurp (lotw).count ("N0DDE"), 1);
    QVERIFY (slurp (lotw).endsWith ("\tdate\n"));
    QVERIFY (s.remove ({{Kind::Eqsl, rec ("N0AAA"), {}}}));       // di un altro servizio: resta
    QCOMPARE (s.load ().size (), 4);
    QVERIFY (s.remove (s.load ()));
    QVERIFY (s.load ().isEmpty ());
    QCOMPARE (slurp (up), QByteArray {"non si capisce\n"});       // mai buttato
    QVERIFY (!QFile::exists (lotw));
  }

  // pagina HTML come risposta: il motivo non si confonde col record, nemmeno nei file di prima
  void htmlReason ()
  {
    QTemporaryDir dir;
    spit (dir.filePath ("uploads-rifiutati.adi"), "CLUB\t" + rec ("N0AAA").toUtf8 () + "\t<html><b>Bad</b> request</html>\n");
    notsent::Store s {dir.path ()};
    QCOMPARE (s.load ().value (0).record, rec ("N0AAA"));
    QVERIFY (s.add ({{Kind::ClubLog, rec ("N0AAA"), "<html><b>Bad</b> request</html>"}}));
    QCOMPARE (s.load ().size (), 1);
    QCOMPARE (s.load ()[0].reason, QString {"Bad request"});
  }

  // elenco che non si scrive (qui al suo posto c'e' una cartella): il QSO rifiutato resta in coda, e dopo tre rifiuti ci si ferma
  void refusedButNowhereToWrite ()
  {
    NbmFakeHttp server;
    server.body = "RESULT=FAIL&REASON=bad";
    qputenv ("NBM_TEST_UPLOAD_URL", server.url ());
    QTemporaryDir dir;
    QVERIFY (QDir {dir.path ()}.mkdir ("uploads-rifiutati.adi"));
    QNetworkAccessManager nam;
    LogUpload up {&nam, dir.filePath ("coda.adi")};
    QSignalSpy stopped {&up, &LogUpload::stopped};
    up.setEnabled (kQrz, true);
    up.submit (rec ("N0AAA"));
    QTRY_COMPARE_WITH_TIMEOUT (stopped.size (), 1, 30000);
    QCOMPARE (up.queued (kQrz), 1);
    QVERIFY (slurp (dir.filePath ("coda.adi")).contains ("N0AAA"));
  }

  void manyAreQuick ()
  {
    QTemporaryDir dir;
    notsent::Store s {dir.path ()};
    QList<Entry> many;
    for (int i = 0; i < 5000; ++i) many << Entry {Kind::Lotw, rec (QString {"N%1AA"}.arg (i)), "date"};
    QElapsedTimer t;
    t.start ();
    QVERIFY (s.add (many));
    QVERIFY (s.add (many));
    QCOMPARE (s.load ().size (), 5000);
    qInfo () << "5000 QSO:" << t.elapsed () << "ms";
    QVERIFY (t.elapsed () < 15000);
  }

  void leavesWhenAccepted ()
  {
    NbmFakeHttp server;
    server.body = "RESULT=FAIL&REASON=bad";
    qputenv ("NBM_TEST_UPLOAD_URL", server.url ());
    QTemporaryDir dir;
    QNetworkAccessManager nam;
    LogUpload up {&nam, dir.filePath ("coda.adi")};
    notsent::Store s {dir.path ()};
    up.setEnabled (kQrz, true);
    up.submit (rec ("N0AAA"));
    QTRY_COMPARE_WITH_TIMEOUT (s.load ().size (), 1, 15000);
    QCOMPARE (up.queued (kQrz), 0);
    server.body = "RESULT=OK&COUNT=1";
    up.resend (kQrz, {s.load ().first ().record});
    QVERIFY (up.held (kQrz).contains (qsofix::key (rec ("N0AAA"))));
    QCOMPARE (s.load ().size (), 1);                              // finche' non e' accettato resta
    QTRY_COMPARE_WITH_TIMEOUT (up.queued (kQrz), 0, 15000);
    QVERIFY (s.load ().isEmpty ());
  }

  void window ()
  {
    NotSentWindow::Entries list {{Kind::Eqsl, rec ("N0AAA"), "Invalid band"}, {Kind::Lotw, rec ("N0BBB"), {}}}, sent, removed;
    NotSentWindow::Hooks h;
    h.load = [&] {return list;};
    h.queued = [&] {return sent.isEmpty () ? QSet<QString> {} : QSet<QString> {notsent::key (sent.first ())};};
    h.resend = [&] (NotSentWindow::Entries const& e) {sent = e; return QStringList {"LoTW"};};
    h.remove = [&] (NotSentWindow::Entries const& e) {removed = e; list.removeLast ();};
    auto * w = new NotSentWindow {h};
    w->setAttribute (Qt::WA_DeleteOnClose, false);
    auto * t = w->findChild<QTableWidget *> ();
    auto * send = w->findChild<QPushButton *> ("nbmNotSentSend");
    auto * remove = w->findChild<QPushButton *> ("nbmNotSentRemove");
    QCOMPARE (t->rowCount (), 2);
    QCOMPARE (t->item (0, 0)->text (), QString {"eQSL"});
    QCOMPARE (t->item (0, 6)->text (), QString {"Invalid band"});
    QCOMPARE (t->item (1, 1)->text (), QString {"2027-01-01"});
    QCOMPARE (t->item (1, 2)->text (), QString {"10:15"});
    QVERIFY (t->item (1, 6)->text ().contains ("TQSL"));
    QVERIFY (!send->isEnabled () && !remove->isEnabled ());       // niente parte senza scegliere
    t->selectRow (0);
    send->click ();
    QCOMPARE (sent.size (), 1);
    QCOMPARE (sent[0].kind, Kind::Eqsl);
    QVERIFY (t->item (0, 6)->text ().contains ("queue"));
    t->selectRow (1);
    w->refresh ();
    QCOMPARE (t->selectionModel ()->selectedRows ().size (), 1);  // la scelta resta
    QTimer::singleShot (50, w, [] {
        auto * m = qobject_cast<QMessageBox *> (QApplication::activeModalWidget ());
        QVERIFY (m);
        m->button (QMessageBox::Yes)->click ();
      });
    remove->click ();
    QCOMPARE (removed.size (), 1);
    QCOMPARE (removed[0].kind, Kind::Lotw);
    QCOMPARE (t->rowCount (), 1);
    delete w;
  }
};

QTEST_MAIN (TestNbmNotSent)
#include "test_nbm_not_sent.moc"
