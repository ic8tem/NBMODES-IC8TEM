// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM rc5: collaudo automatico completo, da far girare senza nessuno davanti (richiesta IC8TEM 30/11).
// Si avvia con  nbmodes.exe --rig-name=COLLAUDOAUTO --collaudo-auto  (collegamento «NBMODES collaudo automatico»
// nel menu Start) oppure da Aiuto › Collaudo automatico completo. Regole scelte da IC8TEM:
//  - senza radio: niente CAT, niente TCI, la trasmissione non parte mai;
//  - si possono usare i programmi su C:\ (JTDX64, MSHV, LIVETROPOVHF, MadModem) e la cartella C:\nbtests.
// Passi: ambiente; decoder NBMODES e decoder di JTDX sugli stessi WAV, con confronto riga per riga; dati di
// LIVETROPOVHF (quote, fattore k, vista libera nelle 8 direzioni); controllo degli aggiornamenti senza installarli;
// giro delle finestre e dei popup con le schermate; rapporto e zip da mandare a Claude.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include <boost/log/core.hpp>
#include "widgets/NbmAircraft.hpp"
#include "widgets/NbmLiveTropo.hpp"
#include "widgets/NbmUpdater.hpp"
#include "widgets/NbmVersionCompare.hpp"
#include "widgets/NbmReportLog.hpp"

#include <QApplication>
#include <QCoreApplication>
#include <QDateTime>
#include <QDesktopServices>
#include <QDialog>
#include <QInputDialog>
#include <QSysInfo>
#include <QUrl>
#include <QDir>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QMessageBox>
#include <QProcess>
#include <QRegularExpression>
#include <QScreen>
#include <QSettings>
#include <QMenu>
#include <QSet>
#include <QStandardPaths>
#include <QTextStream>
#include <QThread>
#include <QTimer>
#include <cmath>
#include <functional>

namespace
{
  struct Decode
  {
    QString time;
    int snr {0};
    int freq {0};
    QString msg;
  };

  // righe "hhmmss snr dt freq ~ messaggio" di jt9 / nbmodes-decoder (NBMODES e JTDX scrivono lo stesso formato)
  QList<Decode> parseDecoderOutput (QString const& out)
  {
    QList<Decode> list;
    static QRegularExpression const re {R"(^\s*(\d{4,6})\s+(-?\d+)\s+(-?[\d.]+)\s+(\d+)\s+[~+#:]\s+(.+?)\s*$)"};
    for (auto const& line : out.split ('\n'))
      {
        auto const m = re.match (line);
        if (!m.hasMatch ()) continue;
        Decode d;
        d.time = m.captured (1);
        d.snr = m.captured (2).toInt ();
        d.freq = m.captured (4).toInt ();
        // solo le prime tre parole: i segni di JTDX (^ * d) e di NBMODES (a1, a9...) in fondo non contano
        auto words = m.captured (5).split (' ', Qt::SkipEmptyParts);
        while (words.size () > 3) words.removeLast ();
        d.msg = words.join (' ').remove ('<').remove ('>');
        if (!d.msg.isEmpty ()) list << d;
      }
    return list;
  }

  QString nbtestsRoot ()
  {
#ifdef Q_OS_WIN
    return QStringLiteral ("C:/nbtests");
#else
    return QDir::homePath () + "/nbtests";
#endif
  }
}

struct MainWindow::NbmAutoTest
{
  QString out;                       // cartella dei risultati
  QStringList report;                // righe del rapporto
  QList<std::function<void (std::function<void ()>)>> steps;
  int ok {0}, warn {0}, fail {0};
  bool exitAtEnd {false};
  QElapsedTimer clock;
};

void MainWindow::nbmAutoTestLine (QString const& kind, QString const& text)
{
  if (!m_nbmAuto) return;
  if (kind == "OK") ++m_nbmAuto->ok;
  else if (kind == "AVVISO") ++m_nbmAuto->warn;
  else if (kind == "ERRORE") ++m_nbmAuto->fail;
  QString const line = QString {"%1 %2 %3"}.arg (QDateTime::currentDateTimeUtc ().toString ("hh:mm:ss"), kind.leftJustified (6), text);
  m_nbmAuto->report << line;
  if (kind == "ERRORE" || kind == "AVVISO") LOG_WARN ("COLLAUDO AUTO " << kind.toStdString () << ": " << text.toStdString ());
  else LOG_INFO ("COLLAUDO AUTO " << kind.toStdString () << ": " << text.toStdString ());
  QFile f {QDir {m_nbmAuto->out}.filePath ("rapporto.txt")};
  if (f.open (QIODevice::Append | QIODevice::Text)) f.write ((line + '\n').toUtf8 ());
}

void MainWindow::nbmAutoTestStart (bool exitAtEnd)
{
  if (m_nbmAuto) return;
  m_nbmAuto.reset (new NbmAutoTest);
  auto& t = *m_nbmAuto;
  t.exitAtEnd = exitAtEnd;
  t.clock.start ();
  t.out = QDir {nbtestsRoot ()}.filePath ("risultati_" + QDateTime::currentDateTime ().toString ("yyyyMMdd_hhmmss"));
  if (!QDir {}.mkpath (t.out + "/schermate"))
    {
      t.out = QDir {QStandardPaths::writableLocation (QStandardPaths::AppLocalDataLocation)}.filePath (
        "collaudo_" + QDateTime::currentDateTime ().toString ("yyyyMMdd_hhmmss"));
      QDir {}.mkpath (t.out + "/schermate");
    }
  // sicurezza: in collaudo la trasmissione non parte mai e niente riavvio per aggiornamento
  if (m_auto) ui->autoButton->click ();
  m_nbmAutoTestRunning = true;
  nbmAutoTestLine ("INIZIO", QString {"NBMODES-IC8TEM %1 · %2 · senza radio, TX bloccata · risultati in %3"}
                   .arg (NBM_VERSION_STR, QSysInfo::prettyProductName (), QDir::toNativeSeparators (t.out)));

  // --- passi (ognuno chiama next() quando ha finito) ---------------------------------------------------
  t.steps << [this] (std::function<void ()> next) {nbmRunSelfTest (false); nbmAutoTestLine ("OK", "ambiente: righe COLLAUDO nel log verboso"); next ();};
  t.steps << [this] (std::function<void ()> next) {nbmAutoTestDecoders (next);};
  t.steps << [this] (std::function<void ()> next) {nbmAutoTestLiveTropo (); next ();};
  t.steps << [this] (std::function<void ()> next) {nbmAutoTestUpdater (next);};
  t.steps << [this] (std::function<void ()> next) {nbmAutoTestScreens (next);};
  t.steps << [this] (std::function<void ()> next) {nbmAutoTestFinish (); next ();};

  QTimer::singleShot (3000, this, [this] {nbmAutoTestNext ();});
}

void MainWindow::nbmAutoTestNext ()
{
  if (!m_nbmAuto || m_nbmAuto->steps.isEmpty ()) return;
  auto step = m_nbmAuto->steps.takeFirst ();
  step ([this] {QTimer::singleShot (500, this, [this] {nbmAutoTestNext ();});});
}

// ------------------------------------------------------------------ decoder NBMODES e JTDX sugli stessi WAV
void MainWindow::nbmAutoTestDecoders (std::function<void ()> next)
{
  // WAV: C:\nbtests (anche sottocartelle) e la cartella Save di NBMODES, al massimo 80, dai piu' recenti
  QFileInfoList wavs;
  // 2/12: solo periodi registrati (aammgg_hhmmss.wav, 7,5 o 15 s a 12 kHz): nel collaudo del 1/12 sera
  // erano finiti nell'elenco i suoni degli avvisi (CQ.wav, Wanted.wav...) e il decoder risultava a 0
  QStringList roots {nbtestsRoot (), m_config.save_directory ().absolutePath ()};
  // anche la cartella Save del profilo normale, quando il collaudo gira nel profilo separato
  {
    QDir local {QStandardPaths::writableLocation (QStandardPaths::GenericDataLocation)};
    if (local.exists ("NBMODES-IC8TEM/save")) roots << local.absoluteFilePath ("NBMODES-IC8TEM/save");
  }
  QRegularExpression const period {R"(^\d{6}_\d{4,6}\.wav$)", QRegularExpression::CaseInsensitiveOption};
  for (auto const& root : roots)
    {
      QDirIterator it {root, {"*.wav", "*.WAV"}, QDir::Files, QDirIterator::Subdirectories};
      while (it.hasNext ())
        {
          it.next ();
          auto const fi = it.fileInfo ();
          if (it.filePath ().contains ("/risultati_")) continue;
          if (!period.match (fi.fileName ()).hasMatch ()) continue;
          if (fi.size () < 150000 || fi.size () > 400000) continue;
          wavs << fi;
        }
    }
  std::sort (wavs.begin (), wavs.end (), [] (QFileInfo const& a, QFileInfo const& b) {return a.fileName () > b.fileName ();});
  {
    QSet<QString> seen;
    QFileInfoList uniq;
    for (auto const& f : wavs) if (!seen.contains (f.fileName ())) {seen << f.fileName (); uniq << f;}
    wavs = uniq.mid (0, 80);
  }
  if (wavs.isEmpty ())
    {
      nbmAutoTestLine ("AVVISO", "decoder: nessun WAV in C:\\nbtests ne' nella cartella Save (copia alcuni periodi FT8 in C:\\nbtests\\wav)");
      next ();
      return;
    }
  // IC8TEM-Claude (11/12, voce 290, IC8TEM: «mi servono almeno due pacchetti per mac, pacchetti win 7, win 32-64,
  // pacchetti linux»): su macOS il decoder si chiama jt9 (CMakeLists.txt, NBM_DECODER_EXE)
  QString nbmDecName {NBM_DECODER_EXE};
#ifdef Q_OS_WIN
  nbmDecName += ".exe";
#endif
  QString const nbmDecoder = QDir {QCoreApplication::applicationDirPath ()}.filePath (nbmDecName);
  QString jtdx;
  QStringList jtdxCandidates;
  // 2/12: prima il jt9.exe accanto al JTDX scelto per l'ascolto in parallelo (es. C:/JTDX64/160-rc9/bin)
  auto const jtdxGui = m_settings->value ("NBM/JtdxPath").toString ();
  if (!jtdxGui.isEmpty ()) jtdxCandidates << QFileInfo {jtdxGui}.absoluteDir ().filePath ("jt9.exe");
  jtdxCandidates << "C:/JTDX64/bin/jt9.exe" << "C:/JTDX64/jt9.exe" << "C:/JTDX_contest/bin/jt9.exe" << "C:/JTDX/bin/jt9.exe";
  for (auto const& c : jtdxCandidates)
    if (QFileInfo::exists (c)) {jtdx = c; break;}
  nbmAutoTestLine ("INFO", QString {"decoder: %1 WAV; NBMODES %2; JTDX %3"}.arg (wavs.size ())
                   .arg (QDir::toNativeSeparators (nbmDecoder), jtdx.isEmpty () ? QStringLiteral ("non trovato") : QDir::toNativeSeparators (jtdx)));
  int const threads = qBound (1, QThread::idealThreadCount () - 1, 8);
  QString const tmp = QDir {m_nbmAuto->out}.filePath ("tmp");
  QDir {}.mkpath (tmp);

  auto const share = m_decoderDataDir.absolutePath ();
  auto run = [tmp, share] (QString const& exe, QStringList args, QString const& wav, qint64 * ms) {
      QProcess p;
      p.setWorkingDirectory (QFileInfo {exe}.absolutePath ());
      // nbmodes-decoder: cartella dei dati in sola lettura (ALLCALL7.TXT per i controlli dei nominativi)
      if (QFileInfo {exe}.baseName ().startsWith (QStringLiteral ("nbmodes"))) args << "-r" << share;
      args << "-a" << tmp << "-t" << tmp << wav;
      QElapsedTimer t;
      t.start ();
      p.start (exe, args);
      if (!p.waitForFinished (60000)) {p.kill (); p.waitForFinished (2000);}
      *ms = t.elapsed ();
      return QString::fromLocal8Bit (p.readAllStandardOutput ());
    };

  QFile csv {QDir {m_nbmAuto->out}.filePath ("decoder.csv")};
  csv.open (QIODevice::WriteOnly | QIODevice::Text);
  QTextStream cs {&csv};
  cs << "file;modo;NBMODES_MT;ms_MT;NBMODES_1thread;ms_1thread;JTDX;ms_JTDX;in_comune;solo_NBMODES;solo_JTDX\n";
  QFile diff {QDir {m_nbmAuto->out}.filePath ("decoder-differenze.txt")};
  diff.open (QIODevice::WriteOnly | QIODevice::Text);
  QTextStream ds {&diff};
  int totMt = 0, totOne = 0, totJ = 0, totCommon = 0, n = 0;
  qint64 msMt = 0, msOne = 0, msJ = 0;
  for (auto const& w : wavs)
    {
      QCoreApplication::processEvents ();
      // FT8 (15 s) o FT4 (7,5 s) dalla durata: 12000 campioni/s a 16 bit, mono
      double const seconds = (w.size () - 44) / 24000.0;
      bool const ft4 = seconds < 10.0;
      QStringList const mode = ft4 ? QStringList {"-5", "-p", "7"} : QStringList {"-8", "-p", "15"};
      qint64 a = 0, b = 0, c = 0;
      auto const mt = parseDecoderOutput (run (nbmDecoder, mode + QStringList {"-d", "3", "-M", "-C", "3", "-N", QString::number (threads), "-E", "3",
                                                                              "-c", m_config.my_callsign (), "-G", m_config.my_grid ().left (4)}, w.absoluteFilePath (), &a));
      auto const one = parseDecoderOutput (run (nbmDecoder, mode + QStringList {"-d", "3", "-c", m_config.my_callsign (), "-G", m_config.my_grid ().left (4)},
                                                w.absoluteFilePath (), &b));
      QList<Decode> jt;
      if (!jtdx.isEmpty ()) jt = parseDecoderOutput (run (jtdx, mode + QStringList {"-d", "3"}, w.absoluteFilePath (), &c));
      QSet<QString> sm, sj;
      for (auto const& d : mt) sm << d.msg;
      for (auto const& d : jt) sj << d.msg;
      auto const common = QSet<QString> {sm}.intersect (sj).size ();
      cs << w.fileName () << ';' << (ft4 ? "FT4" : "FT8") << ';' << mt.size () << ';' << a << ';' << one.size () << ';' << b << ';'
         << (jtdx.isEmpty () ? QString {"-"} : QString::number (jt.size ())) << ';' << c << ';';
      if (jtdx.isEmpty ()) cs << "-;-;-\n";
      else cs << common << ';' << (sm - sj).size () << ';' << (sj - sm).size () << '\n';
      if (!jtdx.isEmpty ())
        {
          ds << "== " << w.fileName () << '\n';
          for (auto const& d : jt) if (!sm.contains (d.msg)) ds << "  solo JTDX     " << QString::number (d.snr).rightJustified (4) << ' ' << QString::number (d.freq).rightJustified (5) << "  " << d.msg << '\n';
          for (auto const& d : mt) if (!sj.contains (d.msg)) ds << "  solo NBMODES  " << QString::number (d.snr).rightJustified (4) << ' ' << QString::number (d.freq).rightJustified (5) << "  " << d.msg << '\n';
        }
      totMt += mt.size (); totOne += one.size (); totJ += jt.size (); totCommon += common;
      msMt += a; msOne += b; msJ += c;
      ++n;
      if (mt.isEmpty () && one.isEmpty ()) nbmAutoTestLine ("AVVISO", "decoder: nessuna decodifica da " + w.fileName ());
    }
  csv.close ();
  diff.close ();
  nbmAutoTestLine (totMt > 0 ? "OK" : "ERRORE",
                   QString {"decoder NBMODES multithread: %1 decodifiche in %2 WAV (%3 per periodo), %4 ms per periodo"}
                   .arg (totMt).arg (n).arg (double (totMt) / n, 0, 'f', 1).arg (msMt / n));
  nbmAutoTestLine ("INFO", QString {"decoder NBMODES a un thread: %1 (%2 per periodo), %3 ms per periodo"}
                   .arg (totOne).arg (double (totOne) / n, 0, 'f', 1).arg (msOne / n));
  if (!jtdx.isEmpty ())
    nbmAutoTestLine (totMt >= totJ ? "OK" : "AVVISO",
                     QString {"JTDX sugli stessi WAV: %1 (%2 per periodo), %3 ms per periodo; in comune %4, solo NBMODES %5, solo JTDX %6 (dettagli in decoder-differenze.txt)"}
                     .arg (totJ).arg (double (totJ) / n, 0, 'f', 1).arg (msJ / n).arg (totCommon).arg (totMt - totCommon).arg (totJ - totCommon));
  QDir {tmp}.removeRecursively ();
  next ();
}

// ------------------------------------------------------------------ dati di LIVETROPOVHF per l'aircraft scatter
void MainWindow::nbmAutoTestLiveTropo ()
{
  auto dir = m_settings->value ("NBM/AS/LtDir").toString ();
  if (dir.isEmpty ()) dir = nbm::LiveTropoData::findDir ();
  if (dir.isEmpty ())
    {
      nbmAutoTestLine ("AVVISO", "LIVETROPOVHF: cartella Dati non trovata");
      return;
    }
  auto const s = nbm::LiveTropoData::describe (dir);
  nbmAutoTestLine (s.valid () ? "OK" : "AVVISO", QString {"LIVETROPOVHF: %1, %2 riquadri COP30, GFS %3 (%4 punti)"}
                   .arg (QDir::toNativeSeparators (dir)).arg (s.tiles)
                   .arg (s.gfsRun.isValid () ? s.gfsRun.toString ("dd/MM HH'Z'") : QStringLiteral ("assente")).arg (s.gfsPoints));
  auto const me = nbm::GeoPoint::fromLocator (m_config.my_grid ());
  if (!me.valid) {nbmAutoTestLine ("AVVISO", "LIVETROPOVHF: locatore della stazione mancante"); return;}
  nbm::LiveTropoData lt (dir);
  auto const prof = lt.profile (me.lat, me.lon, QDateTime::currentDateTimeUtc ());
  nbmAutoTestLine ("INFO", QString {"quota del terreno al QTH %1: %2 m"}.arg (m_config.my_grid ()).arg (lt.elevationM (me.lat, me.lon), 0, 'f', 0));
  nbm::AsEnvironment env;
  env.kFor = [prof] (nbm::GeoPoint const&, double stM, double acM) {return prof.kFor (stM, acM);};
  env.elevM = [&lt] (double la, double lo) {return lt.elevationM (la, lo);};
  env.antennaM = m_settings->value ("NBM/AS/AntennaM", 10.0).toDouble ();
  double const k = prof.kFor (nbm::aircraft::antennaAslM (me, env), 10000.0);
  nbmAutoTestLine (std::isnan (k) ? "AVVISO" : "OK", std::isnan (k) ? QStringLiteral ("fattore k: GFS assente, scaduto o non vicino")
                   : QString {"fattore k: %1 verso un aereo a 10 km, %2"}.arg (k, 0, 'f', 2).arg (prof.detail));
  QStringList dirs;
  for (int az = 0; az < 360; az += 45)
    {
      QStringList r;
      for (double km : {100.0, 200.0, 300.0})
        {
          auto const p = nbm::aircraft::destination (me, az, km);
          r << QString {"%1 km %2"}.arg (km, 0, 'f', 0).arg (nbm::aircraft::lineOfSight (me, p, 10000.0, env) ? "libero" : "coperto");
        }
      dirs << QString {"%1°: %2"}.arg (az).arg (r.join (", "));
    }
  nbmAutoTestLine ("INFO", "vista libera verso un aereo a 10 km di quota: " + dirs.join (" · "));
}

// ------------------------------------------------------------------ aggiornamenti: solo controllo
void MainWindow::nbmAutoTestUpdater (std::function<void ()> next)
{
  if (!m_nbmUpdater) {nbmAutoTestLine ("AVVISO", "aggiornamenti: modulo non attivo"); next (); return;}
  QString dir;
  bool const writable = nbm::Updater::installDirWritable (&dir);
  nbmAutoTestLine (writable ? "OK" : "AVVISO",
                   QString {"aggiornamenti: cartella %1 %2"}.arg (QDir::toNativeSeparators (dir))
                   .arg (writable ? "scrivibile (aggiornamenti senza amministratore)" : "NON scrivibile: serve l'installatore della rc4r o successiva"));
  // IC8TEM-Claude (16/12, voce 454): il token GitHub non serve piu' (solo release pubbliche): niente avviso
  nbmAutoTestLine ("OK", QString {"aggiornamenti: release pubbliche senza token, canale %1, pacchetto windows-%2"}
                   .arg (m_nbmUpdater->channel (), nbm::version::buildArch ()));
  m_nbmUpdater->checkNow (true);
  // si aspetta fino a 90 s l'esito (anche lo scaricamento); il riavvio resta bloccato durante il collaudo
  auto waited = std::make_shared<int> (0);
  auto * timer = new QTimer {this};
  connect (timer, &QTimer::timeout, this, [this, timer, waited, next] {
      *waited += 3;
      auto const s = m_nbmUpdater->statusText ();
      bool const done = !s.contains (QChar {0x2026}) || *waited >= 90;   // «…» = ancora in corso
      if (!done) return;
      timer->deleteLater ();
      nbmAutoTestLine (s.contains ("non") || s.contains ("not") ? "AVVISO" : "OK", "aggiornamenti: " + s);
      next ();
    });
  timer->start (3000);
}

// ------------------------------------------------------------------ giro delle finestre con le schermate
void MainWindow::nbmAutoTestShot (QWidget * w, QString const& name)
{
  if (!w || !m_nbmAuto) return;
  auto const file = QDir {m_nbmAuto->out + "/schermate"}.filePath (name + ".png");
  if (w->grab ().save (file)) nbmAutoTestLine ("OK", "schermata " + name + ".png");
  else nbmAutoTestLine ("AVVISO", "schermata non salvata: " + name);
}

void MainWindow::nbmAutoTestScreens (std::function<void ()> next)
{
  // ogni voce: un'azione che apre una finestra; dopo 2 s si fotografa la finestra attiva (o quella modale) e si chiude
  struct Shot {QString name; std::function<void ()> open; bool main;};
  auto shots = std::make_shared<QList<Shot>> ();
  QString const startMode = m_mode;
  for (auto const& pair : QList<QPair<QString, QAction *>> {{"FT8", ui->actionFT8}, {"FT4", ui->actionFT4}, {"Q65", ui->actionQ65},
                                                            {"MSK144", ui->actionMSK144}, {"WSPR", ui->actionWSPR}})
    if (pair.second) shots->append ({"principale_" + pair.first, [this, a = pair.second] {
        // IC8TEM-Claude (11/12, voce 270, revisione): Q65 bloccato di serie; il bypass vale solo per questo trigger
        ++m_nbmExpBypass;
        a->trigger ();
        --m_nbmExpBypass;
      }, true});
  shots->append ({"principale_FT8_ritorno", [this] {ui->actionFT8->trigger ();}, true});
  shots->append ({"impostazioni", [this] {QTimer::singleShot (0, this, SLOT (on_actionSettings_triggered ()));}, false});
  shots->append ({"risorse", [this] {nbmResourcesWindow ();}, false});
  shots->append ({"dx_cluster", [this] {nbmClusterWindow ();}, false});
  shots->append ({"aggiornamenti", [this] {QTimer::singleShot (0, this, [this] {nbmUpdaterDialog ();});}, false});
  shots->append ({"popup9_sdrangel", [this] {
      nbmSdrAngelFailed ({QString {"✓ "} + tr ("SDRangel running (API %1%2)").arg (8091).arg (""),
                          QString {"✗ "} + tr ("UDP: no packets for 5 s")}, QStringLiteral ("sdrangel_esempio.log"));
    }, false});

  auto index = std::make_shared<int> (0);
  auto step = std::make_shared<std::function<void ()>> ();
  *step = [this, shots, index, step, next, startMode] {
      if (*index >= shots->size ())
        {
          nbmAutoTestLine ("INFO", QString {"modo di partenza %1 ripristinato"}.arg (startMode));
          next ();
          return;
        }
      auto const s = shots->at ((*index)++);
      // finestre gia' visibili prima di aprire: la schermata va a quella nuova
      QSet<QWidget *> before;
      for (auto * top : QApplication::topLevelWidgets ()) if (top->isVisible ()) before << top;
      s.open ();
      QTimer::singleShot (2500, this, [this, s, before, step] {
          QWidget * w = s.main ? static_cast<QWidget *> (this) : QApplication::activeModalWidget ();
          if (!s.main && (!w || before.contains (w)))
            {
              w = nullptr;
              for (auto * top : QApplication::topLevelWidgets ())
                if (top->isVisible () && top->isWindow () && !before.contains (top) && !qobject_cast<QMenu *> (top)) w = top;
            }
          nbmAutoTestShot (w, s.name);
          if (!s.main && w && w != this)
            {
              if (auto * d = qobject_cast<QDialog *> (w)) d->reject ();
              else w->close ();
            }
          QTimer::singleShot (800, this, [step] {(*step) ();});
        });
    };
  (*step) ();
}

// ------------------------------------------------------------------ rapporto e zip
void MainWindow::nbmAutoTestFinish ()
{
  auto& t = *m_nbmAuto;
  // copia del log verboso fin qui
  boost::log::core::get ()->flush ();   // voce 885: il registro si scrive a gruppi
  auto const verbose = QDir {QStandardPaths::writableLocation (QStandardPaths::AppLocalDataLocation)}.filePath ("NBMODES-verbose.log");
  if (QFileInfo::exists (verbose)) QFile::copy (verbose, QDir {t.out}.filePath ("NBMODES-verbose.log"));
  nbmAutoTestLine ("FINE", QString {"%1 OK, %2 avvisi, %3 errori in %4 s"}.arg (t.ok).arg (t.warn).arg (t.fail).arg (t.clock.elapsed () / 1000));
  QString zip = t.out + ".zip";
#ifdef Q_OS_WIN
  QProcess::execute ("powershell", {"-NoProfile", "-Command",
                                    QString {"Compress-Archive -Path '%1\\*' -DestinationPath '%2' -Force"}
                                    .arg (QDir::toNativeSeparators (t.out), QDir::toNativeSeparators (zip))});
#else
  QProcess::execute ("zip", {"-qr", zip, "."});
#endif
  bool const zipped = QFileInfo::exists (zip);
  LOG_INFO ("COLLAUDO AUTO: rapporto in " << QDir::toNativeSeparators (t.out).toStdString ()
            << (zipped ? ", zip " + QDir::toNativeSeparators (zip).toStdString () : std::string {", zip non creato"}));
  m_nbmAutoTestRunning = false;
  bool const exitAtEnd = t.exitAtEnd;
  QString const msg = tr ("Automatic test finished: %1 OK, %2 warnings, %3 errors.\nSend Claude the file:\n%4")
    .arg (t.ok).arg (t.warn).arg (t.fail).arg (QDir::toNativeSeparators (zipped ? zip : t.out));
  m_nbmAuto.reset ();
  if (exitAtEnd)
    {
      m_nbmExitConfirmed = true;
      QTimer::singleShot (1000, this, [this] {close ();});
    }
  else
    {
      QMessageBox::information (this, tr ("Automatic test"), msg);
    }
}

// ------------------------------------------------------------------ Segnala problema (approvato 1/12 20:09)
// Un clic: zip con il registro dettagliato degli ultimi 15 minuti, ALL.TXT recente, una schermata di
// ogni finestra aperta e una scheda con versione, modo, frequenza e radio. Niente viene inviato da solo.
void MainWindow::nbmReportProblem ()
{
  bool ok {false};
  auto const note = QInputDialog::getMultiLineText (this, tr ("Report a problem"),
      tr ("What happened? (optional; the zip will contain the detailed log of the last 15 minutes, "
          "the recent ALL.TXT and a screenshot of every open window)"), QString {}, &ok);
  if (!ok) return;
  auto const now = QDateTime::currentDateTime ();
  QDir base {QStandardPaths::writableLocation (QStandardPaths::DocumentsLocation)};
  base.mkpath ("NBMODES-segnalazioni");
  base.cd ("NBMODES-segnalazioni");
  auto const name = QStringLiteral ("segnalazione_") + now.toString ("yyyyMMdd_HHmmss");
  base.mkpath (name);
  QDir out {base.filePath (name)};
  QApplication::setOverrideCursor (Qt::WaitCursor);
  // 1) schermate (prima di tutto, cosi' si vede lo stato di adesso)
  int shot = 0;
  for (auto * w : QApplication::topLevelWidgets ())
    {
      if (!w->isVisible () || w->windowType () == Qt::ToolTip || w->width () < 50 || w->height () < 50) continue;
      auto const t = w->windowTitle ().isEmpty () ? QString {w->metaObject ()->className ()} : w->windowTitle ();
      auto fn = QStringLiteral ("schermata_%1_%2.png").arg (++shot, 2, 10, QChar ('0'))
        .arg (QString {t}.replace (QRegularExpression {"[^A-Za-z0-9._-]+"}, "_").left (40));
      w->grab ().save (out.filePath (fn));
    }
  // 2) registro dettagliato: righe degli ultimi 15 minuti, dal file attuale e dalle copie recenti.
  // IC8TEM-Claude (19/12, voce 543, IK0LYL su macOS: «Righe del registro dettagliato: 0»): il registro scrive l'ora in UTC,
  // il filtro la confrontava con l'ora locale (in Italia tutto «vecchio» di un'ora: 0 righe su ogni sistema); le copie dei
  // giorni passati stanno in verbose-archive; dopo una chiusura improvvisa si aggiunge la fine della sessione precedente
  // e i rapporti di crash (i nostri e, su macOS, quelli di DiagnosticReports). Vedi widgets/NbmReportLog.hpp
  auto const data = QDir {QStandardPaths::writableLocation (QStandardPaths::AppLocalDataLocation)};
  auto const cutoff = now.addSecs (-15 * 60);
  boost::log::core::get ()->flush ();   // voce 885: il registro si scrive a gruppi
  auto const extract = nbm::reportlog::extract (nbm::reportlog::verboseSources (data, cutoff), cutoff.toUTC ());
  qint64 const lines = extract.recentLines;
  {
    QFile dst {out.filePath ("NBMODES-verbose-ultimi-15-minuti.log")};
    if (dst.open (QIODevice::WriteOnly)) dst.write (extract.recent);
  }
  bool const previousAdded = extract.previousTailLines > 0 && !extract.previousInRecent;
  if (previousAdded)
    {
      QFile dst {out.filePath (extract.previousEndedClean ? QStringLiteral ("NBMODES-verbose-fine-sessione-precedente.log")
                                                         : QStringLiteral ("NBMODES-verbose-fine-sessione-precedente-INTERROTTA.log"))};
      if (dst.open (QIODevice::WriteOnly)) dst.write (extract.previousTail);
    }
  QStringList crashNames;
  {
    QDir diagnostic;
#ifdef Q_OS_MAC
    diagnostic = QDir {QDir::home ().filePath (QStringLiteral ("Library/Logs/DiagnosticReports"))};
#else
    diagnostic = QDir {data.filePath (QStringLiteral ("CrashReports/nessuna"))};   // solo i nostri
#endif
    for (auto const& fi : nbm::reportlog::crashReports (QDir {data.filePath (QStringLiteral ("CrashReports"))}, diagnostic,
                                                       now.addDays (-3)))
      {
        if (fi.size () > 4 * 1024 * 1024) continue;
        if (QFile::copy (fi.absoluteFilePath (), out.filePath (QStringLiteral ("crash_") + fi.fileName ())))
          crashNames << fi.fileName ();
      }
  }
  // 3) ALL.TXT piu' recente: ultime 400 righe
  {
    auto const dd = m_config.writeable_data_dir ();
    auto const all = dd.entryInfoList ({"ALL*.TXT"}, QDir::Files, QDir::Time);
    if (!all.isEmpty ())
      {
        QFile f {all.first ().absoluteFilePath ()};
        if (f.open (QIODevice::ReadOnly | QIODevice::Text))
          {
            if (f.size () > 400 * 120) f.seek (f.size () - 400 * 120);
            auto tail = f.readAll ();
            auto const nl = tail.indexOf ('\n');
            if (f.pos () > 0 && nl >= 0 && f.size () > 400 * 120) tail = tail.mid (nl + 1);
            QFile d {out.filePath ("ALL-ultime-righe.txt")};
            if (d.open (QIODevice::WriteOnly)) d.write (tail);
          }
      }
  }
  // 4) scheda della stazione e del problema
  {
    QFile f {out.filePath ("segnalazione.txt")};
    if (f.open (QIODevice::WriteOnly | QIODevice::Text))
      {
        QTextStream s {&f};
        s << "NBMODES-IC8TEM " NBM_VERSION_STR "\n"
          << "Data: " << now.toString (Qt::ISODate) << " (UTC " << now.toUTC ().toString ("hh:mm:ss") << ")\n"
          << "Sistema: " << QSysInfo::prettyProductName () << " · Qt " << qVersion () << "\n"
          << "Nominativo: " << m_config.my_callsign () << "\n"
          << "Radio: " << m_config.rig_name () << "\n"
          << "Modo: " << m_mode << " · frequenza: " << ui->labDialFreq->text ().simplified () << "\n"
          << "Abilita TX: " << (ui->autoButton->isChecked () ? "si" : "no")
          << " · Caccia W&P+: " << (m_nbmHuntOn ? "si" : "no")
          << " · Multi Answer: " << (m_nbmMaOn ? "si" : "no") << "\n"
          << "Righe del registro dettagliato: " << lines << " (dalle " << cutoff.toString ("hh:mm:ss") << " ora locale, "
          << cutoff.toUTC ().toString ("hh:mm:ss") << " UTC)\n"
          << "Fine della sessione precedente: "
          << (extract.previousTailLines == 0 ? QStringLiteral ("nessuna")
              : previousAdded ? QStringLiteral ("%1 righe, %2").arg (extract.previousTailLines)
                                  .arg (extract.previousEndedClean ? QStringLiteral ("chiusa normalmente")
                                                                   : QStringLiteral ("INTERROTTA (chiusura improvvisa)"))
              : QStringLiteral ("gia' nelle righe recenti")) << "\n"
          << "Rapporti di crash: " << (crashNames.isEmpty () ? QStringLiteral ("nessuno negli ultimi 3 giorni") : crashNames.join (", ")) << "\n"
          << "Schermate: " << shot << "\n\n"
          << "Cosa e' successo:\n" << (note.trimmed ().isEmpty () ? QStringLiteral ("(non scritto)") : note.trimmed ()) << "\n";
      }
  }
  // 5) zip
  QString const zip = out.absolutePath () + ".zip";
#ifdef Q_OS_WIN
  QProcess::execute ("powershell", {"-NoProfile", "-Command",
                                    QString {"Compress-Archive -Path '%1\\*' -DestinationPath '%2' -Force"}
                                    .arg (QDir::toNativeSeparators (out.absolutePath ()), QDir::toNativeSeparators (zip))});
#else
  {
    QProcess p;
    p.setWorkingDirectory (out.absolutePath ());
    p.start ("zip", {"-qr", zip, "."});
    p.waitForFinished (60000);
  }
#endif
  QApplication::restoreOverrideCursor ();
  bool const zipped = QFileInfo::exists (zip);
  auto const shown = QDir::toNativeSeparators (zipped ? zip : out.absolutePath ());
  LOG_INFO ("SEGNALA PROBLEMA: " << shown.toStdString () << " · righe del registro " << lines << " · schermate " << shot);
  QMessageBox box {QMessageBox::Information, tr ("Report a problem"),
                   tr ("Ready. Send this file (nothing has been sent automatically):\n%1").arg (shown), QMessageBox::NoButton, this};
  auto * open = box.addButton (tr ("Open folder"), QMessageBox::ActionRole);
  box.addButton (QMessageBox::Close);
  box.exec ();
  if (box.clickedButton () == open) QDesktopServices::openUrl (QUrl::fromLocalFile (base.absolutePath ()));
}
