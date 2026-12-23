// NBMODES-IC8TEM, D9 (richiesta di IC8TEM del 1/12 20:20, priorita'): FT8 in tre tempi.
//   1) decodifiche anticipate (~11,8 e ~13,5 s) e 2) decodifica finale (~14,4 s): come prima, entro i 4 s utili;
//   3) fase tardiva, facoltativa: a decodifica finale conclusa lo stesso audio del periodo passa, in un
//      processo separato (nbmodes-decoder), al decoder della beta8 a una passata, profondita' Deep, mentre
//      si registra gia' il periodo successivo. Sui 350 periodi del 1/12 il decoder a una passata trova il
//      4-5% di righe che il multithread non trova (e viceversa): le nuove arrivano marcate "L" (tardive),
//      solo dopo il filtro anti-falsi (formato + database ALLCALL7/CALL3 + nominativi sentiti nell'ultima ora),
//      e non comandano l'auto-sequenza ne' PSK Reporter. Un regolatore la salta se il PC non ha margine.
//      Ogni passo nel registro dettagliato (righe "FASE TARDIVA").
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "Radio.hpp"
#include "widgets/NbmMshvEngine.hpp"
#include "widgets/NbmApBenchmark.hpp"   // IC8TEM-Claude (5/12, filtro a priori, revisione)
#include "widgets/NbmPskValidate.hpp"
#include "widgets/NbmAddressedToMe.hpp"   // voce 643: dualLineForMe
#include "widgets/NbmLateBatch.hpp"   // voce 484
#include "widgets/NbmChildProcess.hpp"   // voce 559
#include "widgets/NbmCpuLoad.hpp"       // voce 602: weakPc
#include "widgets/NbmHostDialogs.hpp"   // voce 602: totalRamMB
#include "widgets/NbmG7.hpp"          // voce 486: CALL3 dall'indice dei locatori
#include "widgets/NbmPskConfirm.hpp"
#include "widgets/NbmApPskQuery.hpp"
#include "Decoder/DecoderAnnotations.hpp"
#include "widegraph.h"
#include <QActionGroup>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMenu>
#include <QOperatingSystemVersion>
#include <QRegularExpression>
#include <QSettings>
#include <QtConcurrent/QtConcurrentRun>   // IC8TEM-Claude (17/12, voce 487): database della fase tardiva in sottofondo
#include <QStandardPaths>
#include <QTextStream>
#include <QThread>
#include "commons.h"
#include "NbmResources.hpp"
#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

extern dec_data_t& dec_data;
extern bool filtered;   // stato per riga del display (mainwindow.cpp)
extern bool ignored;
extern bool m_muted;
extern bool pounce;

namespace
{
  constexpr int kLateSamples = 15 * 12000;
  constexpr int kHsymSamples = 3456;            // un mezzo simbolo FT8 = 0,288 s a 12 kHz

  // IC8TEM-Claude (17/12, voce 484): spostata in widgets/NbmLateBatch.hpp, uguale, per provarla da sola
  using nbm::late::lateNorm;

  // il jt9 di Decodium accanto al programma; vuoto se questo pacchetto non lo contiene
  QString decodiumExe ()
  {
    QDir app {QCoreApplication::applicationDirPath ()};
    for (auto const& cand : {app.filePath ("../decodium/nbmodes-decodium.exe"), app.filePath ("decodium/nbmodes-decodium.exe"),
                             app.filePath ("../decodium/nbmodes-decodium"), app.filePath ("decodium/nbmodes-decodium")})
      if (QFileInfo::exists (cand)) return QFileInfo {cand}.absoluteFilePath ();
    return {};
  }

  // Decodium e' fatto con Qt6: su Windows serve il 10 o successivo
  bool decodiumSystemOk ()
  {
#ifdef Q_OS_WIN
    return QOperatingSystemVersion::current () >= QOperatingSystemVersion::Windows10;
#else
    return true;
#endif
  }

  bool writeWav (QString const& path, QVector<short> const& x, int kLateSamples)
  {
    QFile f {path};
    if (!f.open (QIODevice::WriteOnly)) return false;
    QByteArray h;
    auto le32 = [&h] (quint32 v) {for (int i = 0; i < 4; ++i) h.append (char ((v >> (8 * i)) & 0xff));};
    auto le16 = [&h] (quint16 v) {h.append (char (v & 0xff)); h.append (char (v >> 8));};
    quint32 const n = kLateSamples;
    h.append ("RIFF"); le32 (36 + 2 * n); h.append ("WAVEfmt "); le32 (16); le16 (1); le16 (1);
    le32 (12000); le32 (24000); le16 (2); le16 (16); h.append ("data"); le32 (2 * n);
    f.write (h);
    QVector<short> y {x};
    y.resize (kLateSamples);
    f.write (reinterpret_cast<char const *> (y.constData ()), 2 * kLateSamples);
    return true;
  }

  // IC8TEM-Claude (4/12, log IK0NHT): codice di uscita di Decodium in esadecimale con la causa in chiaro
  QString decodiumExitWhy (int code)
  {
    auto const c = quint32 (code);
    QString why;
    switch (c)
      {
      case 0xC00000FDu: why = "stack overflow"; break;
      case 0xC0000135u: why = "DLL mancante"; break;
      case 0xC0000139u: why = "punto di ingresso mancante"; break;
      case 0xC0000142u: why = "inizializzazione di una DLL fallita"; break;
      case 0xC0000005u: why = "accesso alla memoria non valido"; break;
      case 0xC0000374u: why = "heap corrotto"; break;
      case 0xC0000409u: why = "buffer sovrascritto (fail-fast)"; break;
      default: break;
      }
    return QString::asprintf ("0x%08X", c) + (why.isEmpty () ? QString {} : ", " + why);
  }
}

// chiamata da dataSink quando parte la decodifica finale FT8: copia l'audio prima che il periodo
// successivo lo sovrascriva
void MainWindow::nbmLateSnapshot (int samples)
{
  // 1.0.4: anche FT4 (periodo 7,5 s); per FT8 e FT4 la stessa catena: 3 tempi di WSJT-X, poi beta8 a una
  // passata, MSHV e Decodium sullo stesso audio
  if (!m_nbmLateAct || !m_nbmLateAct->isChecked () || !(m_mode == "FT8" || m_mode == "FT4") || m_diskData) return;
  // IC8TEM-Claude (17/12, voce 487, revisione): il database parte gia' qui, anche col primo periodo a meta' (scartato
  // sotto): cosi' e' pronto prima delle righe tardive del primo periodo intero
  nbmLateDbPrefetch ();
  int const full = m_mode == "FT4" ? 90000 : kLateSamples;
  int const n = qBound (0, samples > 0 ? samples : m_ihsym * kHsymSamples, full);
  if (n < (m_mode == "FT4" ? 6 * 12000 : 12 * 12000)) return;
  m_nbmLateBuf = QVector<short> (dec_data.d2, dec_data.d2 + n);
  // IC8TEM-Claude (22/12, voce 590, controllo incrociato della 1.13): l'ora del periodo con l'orologio corretto, lo stesso
  // del decoder principale. Con quello di Windows, e il PC avanti oltre 0,6 s, le righe (L) portavano l'ora del periodo
  // dopo: la risposta del DX trovata qui fermava la mia TX e la spostava sopra di lui, e la Multi Answer la perdeva
  m_nbmLateUtc = nbm::clockfix::periodUtc (nbmDecodeClockMs (), m_TRperiod);
  m_nbmLateSnapMs = QDateTime::currentMSecsSinceEpoch ();   // solo per misurare quanto dura la decodifica finale
  m_nbmLateMode = m_mode;
  // 6/12 (revisione): la frequenza del periodo si fissa qui. Le fonti tardive arrivano nel periodo dopo, magari dopo
  // un cambio di banda: il filtro a priori (spento di serie dai 50 MHz) e la banda per PSKReporter sono di questo periodo
  // (in ordine di arrivo, non per utc: a mezzanotte l'ordine di «hhmmss» si rovescia)
  m_nbmLateFreq.append (qMakePair (m_nbmLateUtc, qint64 (currentDecodeOperatingContext ().periodFrequency)));
  while (m_nbmLateFreq.size () > 8) m_nbmLateFreq.removeFirst ();
  m_nbmLatePending = true;
}

// chiamata a decodifica conclusa: la fase tardiva parte solo dopo la finale, cosi' non le ruba CPU
void MainWindow::nbmLateMaybeStart ()
{
  if (!m_nbmLatePending) return;
  m_nbmLatePending = false;
  if (m_closing) return;   // voce 559: la finestra si chiude, niente decoder nuovi
  qint64 const now = QDateTime::currentMSecsSinceEpoch ();
  qint64 const finalMs = now - m_nbmLateSnapMs;
  nbmLateHourLog (false);   // voce 516
  auto skip = [this] (QString const& why) {
      LOG_INFO ("FASE TARDIVA " << m_nbmLateUtc.toStdString () << ": saltata (" << why.toStdString () << ")"
                << m_nbmLatePeriodLine.outcome ().toStdString ());   // voce 522
      m_nbmLateBuf.clear ();
    };
  if (m_nbmLateSkip > 0) {--m_nbmLateSkip; skip ("regolatore: PC al limite, pausa ancora " + QString::number (m_nbmLateSkip) + " periodi"); return;}
  if (m_nbmLateProc && m_nbmLateProc->state () != QProcess::NotRunning)
    {
      m_nbmLateSkip = 2;
      skip ("la fase tardiva precedente non ha ancora finito");
      return;
    }
  if (finalMs > 3500) {skip (QString {"la decodifica finale ha impiegato %1 ms su 4000 utili"}.arg (finalMs)); return;}
  if (QThread::idealThreadCount () < 2) {skip ("processore a un solo thread"); return;}

  // IC8TEM-Claude (17/12, voce 484, IC8TEM: «in vista compatta si esaltano le decodifiche tardive false, sul mio pc,
  // quindi puoi vedere il mio verboso»): la cartella era %TEMP%\NBMODES-tardiva per tutte le istanze e il WAV si chiama
  // con l'ora del periodo: un'altra istanza aperta nello stesso momento (una seconda radio, o un'istanza di prova con
  // l'audio di registrazioni) scriveva lo stesso file e cancellava gli altri *.wav. Alle 174130 il beta8 e il Decodium di
  // IC8TEM hanno decodificato l'audio dell'altra istanza: «SV2CWV JA2JBT -16» a 912 Hz, «JA2LWA BA6IM OM65» a 1600 Hz
  // (L), 21 righe di cui solo 6 note su 67 del decoder principale. Ora la cartella sta dentro quella temporanea
  // dell'istanza (una sola per istanza, protetta dal suo file .lock), in una sottocartella per non mescolare i file del
  // decoder tardivo (decoded.txt, timer.out) con quelli del decoder principale.
  QDir tmp {m_config.temp_dir ()};
  tmp.mkpath ("tardiva");
  tmp.cd ("tardiva");
  // il decoder prende l'ora del periodo dal nome del file (aammgg_hhmmss.wav)
  for (auto const& old : tmp.entryList ({"*.wav"}, QDir::Files)) tmp.remove (old);
  auto const wav = tmp.filePath (nbm::clockfix::periodDate (nbmDecodeClockMs (), m_nbmLateUtc) + "_" + m_nbmLateUtc + ".wav");   // voce 590
  bool const ft4 = m_nbmLateMode == "FT4";
  if (!writeWav (wav, m_nbmLateBuf, ft4 ? 90000 : kLateSamples)) {skip ("non riesco a scrivere " + wav); return;}
  QStringList sources;   // voce 522: fonti partite, per la riga del periodo
  // 1.0.3: seconda fonte, il decoder FT8 di MSHV (LZ2HV, GPLv3) gia' dentro NBMODES: sui 350 periodi del 1/12
  // aggiunge altre righe (+2,1%) rispetto a multithread + beta8 a una passata
  if (m_settings->value ("NBM/Late/Mshv", true).toBool ())
    {
      if (!m_nbmLateMshv)
        {
          m_nbmLateMshv = new nbm::MshvEngine {this};
          // IC8TEM-Claude (5/12, filtro a priori, revisione): la marca a priori di MSHV ("AP7" -> "a7") resta sulla
          // riga come per jt9, cosi' il filtro a priori la trattiene; qui il filtro e' nbmLateIngest, non il motore
          m_nbmLateMshv->setApGated (false);
          connect (m_nbmLateMshv.data (), &nbm::MshvEngine::decoded, this,
                   [this] (QString const& u, double t, int, int db, int df, QString const& msg, bool, QString const& ap) {
              if (msg.trimmed ().isEmpty ()) return;
              m_nbmLateMshvLines << QString::asprintf (m_nbmLateMode == "FT4" ? "%06d%4d%5.1f%5d +  " : "%06d%4d%5.1f%5d ~  ", u.left (6).toInt (), qBound (-99, db, 99), t, df)
                + (ap.isEmpty () ? msg.trimmed () : msg.trimmed ().leftJustified (37) + ' ' + ap);
            });
          connect (m_nbmLateMshv.data (), &nbm::MshvEngine::finished, this, [this] {
              if (m_mode == m_nbmLateMode)
                nbmLateIngest (m_nbmLateMshvUtc, m_nbmLateMshvLines, QStringLiteral ("MSHV"),
                               QDateTime::currentMSecsSinceEpoch () - m_nbmLateMshvStartMs);
              m_nbmLateMshvLines.clear ();
            });
        }
      if (m_nbmLateMshv->busy ())
        LOG_INFO ("FASE TARDIVA " << m_nbmLateUtc.toStdString () << " (MSHV): saltata, il periodo precedente non ha ancora finito");
      else
        {
          if (m_nbmLateMshv->mode () != m_nbmLateMode) m_nbmLateMshv->setMode (m_nbmLateMode);
          m_nbmLateMshvLines.clear ();
          m_nbmLateMshvUtc = m_nbmLateUtc;
          m_nbmLateMshvStartMs = now;
          m_nbmLateMshv->setDecodeHighHz (m_nbmDecodeNfb);   // voce 483 seguito: come il decoder principale
          m_nbmLateMshv->decodePeriod (m_nbmLateBuf.constData (), m_nbmLateBuf.size (), m_nbmLateUtc);
          sources << QStringLiteral ("MSHV");
        }
    }
  // 1.0.4 (D10): terza fonte, il jt9 di Decodium 4.0 Core Shannon (IU8LMC, GPLv3) compilato con Qt6 e installato
  // in una cartella a parte (decodium/ accanto a bin/) per non mescolare le DLL Qt6 con le Qt5 di NBMODES
#ifdef Q_OS_WIN
  // IC8TEM-Claude (4/12, log IK0NHT): Decodium e' compilato con Qt6, che non gira prima di Windows 10;
  // li' non lo si lancia proprio (su Windows 7 il caricatore fallisce a ogni periodo), detto una volta sola
  if (!m_nbmLateDecOff && m_settings->value ("NBM/Late/Decodium", true).toBool ()
      && QOperatingSystemVersion::current () < QOperatingSystemVersion::Windows10)
    {
      m_nbmLateDecOff = true;
      auto const os = QOperatingSystemVersion::current ();
      LOG_INFO ("FASE TARDIVA: Decodium escluso per questa sessione: serve Windows 10 o successivo (Qt6), qui Windows "
                << os.majorVersion () << "." << os.minorVersion () << "; si usano solo beta8 e MSHV");
    }
#endif
  // IC8TEM-Claude (4/12, log IK0NHT): niente Decodium se spento per questa sessione (errori di fila o Windows < 10; voce
  // 601: anche perche' trova troppo poco)
  if (!nbmLateDecodiumOff () && m_settings->value ("NBM/Late/Decodium", true).toBool ())
    {
      QString const dexe = decodiumExe ();
      // voce 602: PC lento, il primo avvio si rimanda di 4 periodi (una volta sola, alla prima fase tardiva)
      if (!m_nbmLateDecStartSeen && !dexe.isEmpty ())
        {
          m_nbmLateDecStartSeen = true;
          bool const weak = nbm::cpuload::weakPc (nbm::cpuCount (), double (nbm::totalRamMB ()));
          m_nbmLateDecSkip = nbm::late::decodiumStartPause (weak, m_nbmStartupMs);
          if (m_nbmLateDecSkip > 0)
            LOG_INFO ("FASE TARDIVA: PC piccolo o avvio lungo (" << nbm::cpuCount () << " core, " << nbm::totalRamMB () << " MB, finestra apparsa in "
                      << m_nbmStartupMs << " ms): Decodium parte fra " << m_nbmLateDecSkip << " periodi");
        }
      if (dexe.isEmpty ())
        {
          static bool told = false;
          if (!told) {told = true; LOG_INFO ("FASE TARDIVA: Decodium non installato (cartella decodium), si usano solo beta8 e MSHV");}
        }
      else if (m_nbmLateDecSkip > 0)
        --m_nbmLateDecSkip;
      else if (!nbmLateDecodiumDue ())
        ++m_nbmLateHour.decodiumSkipped;   // voce 516: nel registro una volta all'ora, non a ogni periodo
      else if (m_nbmLateDecProc && m_nbmLateDecProc->state () != QProcess::NotRunning)
        LOG_INFO ("FASE TARDIVA " << m_nbmLateUtc.toStdString () << ": Decodium ancora occupato col periodo prima, saltato");
      else
        {
          if (!m_nbmLateDecProc)
            {
              m_nbmLateDecProc = new QProcess {this};
              m_nbmLateDecProc->setProcessChannelMode (QProcess::SeparateChannels);
              // IC8TEM-Claude (4/12, risorse): nel Job Object dei decoder, per misurarne la CPU anche da finito
              nbm::trackChildProcess (m_nbmLateDecProc.data ());
              connect (m_nbmLateDecProc.data (), &QProcess::started, this,   // voce 516
                       [this] {m_nbmLateHour.decodium.add (m_nbmLateHour.decodiumClock.elapsed ());});
              // IC8TEM-Claude (4/12, log IK0NHT): nel registro di IK0NHT Decodium usciva a ogni periodo con
              // 0xC00000FD (stack overflow), 271 volte su 271, e non veniva mai fermato. Ora si contano gli errori
              // di fila (codice diverso da 0, crash, mancato avvio): al primo si scrive l'inizio dello stderr
              // (prima letto e buttato), dopo 3 di fila Decodium si spegne per il resto della sessione; una
              // decodifica riuscita azzera il conto. Il valore di NBM/Late/Decodium non cambia.
              auto const decFail = [this] (QString const& utc, QString const& what, QByteArray const& err) {
                  ++m_nbmLateDecFails;
                  if (!m_nbmLateDecErrTold)
                    {
                      m_nbmLateDecErrTold = true;
                      auto const e = QString::fromLocal8Bit (err.left (400)).simplified ();
                      LOG_INFO ("FASE TARDIVA " << utc.toStdString () << " (Decodium): primo errore (" << what.toStdString ()
                                << "), stderr: " << (e.isEmpty () ? std::string {"(vuoto)"} : e.toStdString ()));
                    }
                  if (m_nbmLateDecFails >= 3 && !m_nbmLateDecOff)
                    {
                      m_nbmLateDecOff = true;
                      LOG_INFO ("FASE TARDIVA: Decodium spento per questa sessione dopo " << m_nbmLateDecFails
                                << " errori di fila (ultimo: " << what.toStdString () << "); si usano solo beta8 e MSHV");
                    }
                };
              connect (m_nbmLateDecProc.data (), QOverload<int, QProcess::ExitStatus>::of (&QProcess::finished), this,
                       [this, decFail] (int code, QProcess::ExitStatus st) {
                         if (!m_nbmLateDecProc) return;
                         qint64 const ms = QDateTime::currentMSecsSinceEpoch () - m_nbmLateDecStartMs;
                         auto const utc = m_nbmLateDecProc->property ("utc").toString ();
                         auto const out = QString::fromLocal8Bit (m_nbmLateDecProc->readAllStandardOutput ());
                         auto const err = m_nbmLateDecProc->readAllStandardError ();
                         if (ms > (m_nbmLateMode == "FT4" ? 6000 : 12000))
                           {
                             m_nbmLateDecSkip = 4;
                             LOG_INFO ("FASE TARDIVA " << utc.toStdString () << " (Decodium): " << ms << " ms, troppo lento: pausa di 4 periodi");
                           }
                         auto const lines = out.split ('\n');
                         bool const cleanExit = st == QProcess::NormalExit && code == 0;
                         bool const good = cleanExit || nbm::late::decodeCompleted (lines);   // voce 754
                         if (good && !cleanExit)
                           LOG_INFO ("FASE TARDIVA " << utc.toStdString () << " (Decodium): decodifica completa, errore solo in chiusura (codice "
                                     << code << ", " << decodiumExitWhy (code).toStdString () << "): non conta");
                         if (!good)
                           {
                             auto const why = "codice " + QString::number (code) + " (" + decodiumExitWhy (code) + ")";
                             LOG_INFO ("FASE TARDIVA " << utc.toStdString () << " (Decodium): uscito con " << why.toStdString ());
                             decFail (utc, why, err);
                           }
                         else
                           m_nbmLateDecFails = 0;
                         if (m_mode != m_nbmLateMode) return;
                         int const own = nbmLateIngest (utc, lines, QStringLiteral ("Decodium"), ms);
                         if (good) nbmLateDecodiumPass (utc, own);   // voce 601
                       });
              // IC8TEM-Claude (4/12, log IK0NHT): conta solo il mancato avvio; un crash arriva anche da finished
              // (CrashExit) e non va contato due volte
              connect (m_nbmLateDecProc.data (), &QProcess::errorOccurred, this, [this, decFail] (QProcess::ProcessError e) {
                  if (e != QProcess::FailedToStart || !m_nbmLateDecProc) return;
                  LOG_INFO ("FASE TARDIVA: Decodium non parte: " << m_nbmLateDecProc->errorString ().toStdString ());
                  decFail (m_nbmLateDecProc->property ("utc").toString (), "non parte: " + m_nbmLateDecProc->errorString (), QByteArray {});
                });
            }
          QDir dtmp {tmp};
          dtmp.mkpath ("decodium");
          dtmp.cd ("decodium");
          m_nbmLateDecProc->setProperty ("utc", m_nbmLateUtc);
          m_nbmLateDecProc->setWorkingDirectory (dtmp.absolutePath ());
          m_nbmLateDecStartMs = now;
#ifdef Q_OS_WIN
          // IC8TEM-Claude (4/12, IC8TEM: finestra «Errore di applicazione» di nbmodes-decodium.exe): il jt9 di
          // Decodium a volte va in crash mentre si chiude (heap corrotto 0xC0000374 o 0xC0000005, 51 volte in
          // 2 ore con la radio spenta e 0 righe a periodo), dopo aver già scritto le sue righe. Windows mostrava
          // a ogni crash una finestra da chiudere a mano. Il figlio eredita la modalità d'errore del processo
          // al momento della creazione: per questo solo avvio niente finestra; il crash arriva comunque a
          // finished (codice nel registro, conto degli errori di fila) e le righe già scritte si usano.
          UINT const oldErrMode = SetErrorMode (0);
          SetErrorMode (oldErrMode | SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
#endif
          ++m_nbmLateHour.decodiumRun;
          // voce 601: righe del principale di questo periodo. Solo quando Decodium parte davvero: se ci mette piu' di un
          // periodo (PC lento) il conto deve restare quello del suo
          m_nbmLateTrial.begin (m_nbmLateUtc, nbmLateMainLines ());
          m_nbmLateHour.decodiumClock.start ();
          m_nbmLateDecProc->start (dexe, {ft4 ? "-5" : "-8", "-p", ft4 ? "7.5" : "15", "-d", "3", wav});
          nbmPriorityLateChild (m_nbmLateDecProc.data ());   // voce 232: sotto il normale (solo con l'opzione)
#ifdef Q_OS_WIN
          SetErrorMode (oldErrMode);
#endif
          if (m_nbmLateDecProc->state () != QProcess::NotRunning) sources << QStringLiteral ("Decodium");
        }
    }
  m_nbmLateBuf.clear ();
  // IC8TEM-Claude (11/12, voce 290, IC8TEM: «mi servono almeno due pacchetti per mac, pacchetti win 7, win 32-64,
  // pacchetti linux»): su macOS il decoder nel bundle si chiama jt9 (CMakeLists.txt, NBM_DECODER_EXE), non
  // nbmodes-decoder: col nome scritto a mano la fase tardiva sul Mac non partiva mai.
  QString lateDecName {NBM_DECODER_EXE};
#ifdef Q_OS_WIN
  lateDecName += ".exe";
#endif
  auto const exe = QDir {QCoreApplication::applicationDirPath ()}.filePath (lateDecName);
  // voce 541: con «-f» la a8 tardiva cerca alla frequenza RX, non a 1500 Hz
  auto const args = nbm::late::beta8Args (ft4, m_config.my_callsign (), m_config.my_grid (), ui->dxCallEntry->text (),
                                          ui->dxGridEntry->text (), ui->RxFreqSpinBox->value (),
                                          m_decoderDataDir.absolutePath (), tmp.absolutePath (), wav);
  if (!m_nbmLateProc)
    {
      m_nbmLateProc = new QProcess {this};
      nbm::trackChildProcess (m_nbmLateProc.data ());   // IC8TEM-Claude (4/12, risorse): CPU anche da finito
      connect (m_nbmLateProc.data (), &QProcess::started, this,   // voce 516
               [this] {m_nbmLateHour.beta8.add (m_nbmLateHour.beta8Clock.elapsed ());});
      connect (m_nbmLateProc.data (), QOverload<int, QProcess::ExitStatus>::of (&QProcess::finished), this,
               [this, proc = m_nbmLateProc.data ()] (int code, QProcess::ExitStatus st) {
                 // IC8TEM-Claude (18/12, voce 496, IC8TEM: «Riavvio da solo»): il decoder tardivo e' gia' un processo
                 // nuovo a ogni periodo, quindi «riparte da solo» al periodo dopo; qui solo la riga nel registro (proc e'
                 // il processo che manda il segnale, vivo anche se la finestra si sta smontando)
                 if (st != QProcess::NormalExit || code != 0)
                   LOG_WARN ("FASE TARDIVA " << proc->property ("utc").toString ().toStdString ()
                             << ": decoder tardivo uscito da solo (codice " << code
                             << (st != QProcess::NormalExit ? ", crash" : "") << "), riparte al periodo dopo");
                 nbmLateFinished ();
               });
    }
  m_nbmLateProc->setProperty ("utc", m_nbmLateUtc);
  m_nbmLateProc->setWorkingDirectory (tmp.absolutePath ());
  // IC8TEM-Claude (12/12, IC8TEM: «ok, poi fai anche la tabella hash su disco»): il decoder tardivo è un processo
  // nuovo a ogni periodo e partiva con la tabella degli hash vuota (solo mio nominativo e DX): i rapporti dei call
  // composti uscivano «<...>» e nbmLatePlausible li scartava. Gli passiamo la tabella che il decoder principale
  // salva in nbm_hashcalls.txt (lib/decoder_engine.f90, nbm_hash_end): la legge e basta, non la riscrive.
  {
    auto env = m_nbmLateProc->processEnvironment ();
    if (env.isEmpty ()) env = QProcessEnvironment::systemEnvironment ();
    env.insert ("NBM_HASHCALLS",
                QDir::toNativeSeparators (m_config.writeable_data_dir ().absoluteFilePath ("nbm_hashcalls.txt")));
    m_nbmLateProc->setProcessEnvironment (env);
  }
  // voce 484 (revisione): banda della decodifica finale appena conclusa, per la protezione dei lotti in nbmLateIngest
  // voce 483 seguito (revisione): la banda salvata in decode (), non dec_data, che dataSink riscrive a ogni blocco
  m_nbmLateBand.append (qMakePair (m_nbmLateUtc, qMakePair (m_nbmDecodeNfa, m_nbmDecodeNfb)));
  while (m_nbmLateBand.size () > 8) m_nbmLateBand.removeFirst ();
  m_nbmLateStartMs = now;
  nbmLateDbPrefetch ();   // IC8TEM-Claude (17/12, voce 487): il database pronto prima delle prime righe tardive
#ifdef Q_OS_WIN
  // IC8TEM-Claude (18/12, voce 496): niente finestra «ha smesso di funzionare» se il decoder tardivo va in crash (come
  // Decodium sopra): resterebbe vivo e la fase tardiva salterebbe ogni periodo dopo («non ha ancora finito»)
  UINT const oldLateErrMode = SetErrorMode (0);
  SetErrorMode (oldLateErrMode | SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
#endif
  m_nbmLateHour.beta8Clock.start ();
  m_nbmLateProc->start (exe, args);
#ifdef Q_OS_WIN
  SetErrorMode (oldLateErrMode);
#endif
  nbmPriorityLateChild (m_nbmLateProc.data ());   // voce 232: sotto il normale (solo con l'opzione)
  // IC8TEM-Claude (22/12, voce 522): l'unica riga di un periodo senza novita', con l'esito di quello prima
  sources << QStringLiteral ("beta8");
  LOG_INFO (m_nbmLatePeriodLine.begin (m_nbmLateUtc, QStringLiteral ("finale in %1 ms, %2 righe note")
                                       .arg (finalMs).arg (m_nbmLateSeen.size ()), sources).toStdString ());
}

// IC8TEM-Claude (22/12, voce 516, IC8TEM: «Sì, segnale»): Decodium solo quando serve (nbm::late::decodiumDue). Le righe
// sono quelle del decoder principale, anche nascoste dai filtri. Il periodo e' quello della decodifica appena finita
// (m_nbmStatDecodedPeriod qui e' ancora quello prima). In Fox le righe non passano dal conto: Decodium parte sempre
bool MainWindow::nbmLateDecodiumDue () const
{
  auto const& start = m_activeJt9Decode.context.sequenceStart;
  int const lines = nbmLateMainLines ();
  bool const always = m_auto || m_transmitting || m_QSOProgress != CALLING || SpecOp::FOX == m_specOp
    || !ui->dxCallEntry->text ().trimmed ().isEmpty ();
  qint64 const ms = start.isValid () ? start.toMSecsSinceEpoch () : m_nbmLateSnapMs;
  // mezzo secondo in piu': in FT4 l'inizio del periodo puo' essere arrotondato al secondo
  return nbm::late::decodiumDue (lines, (ms + 500) / (m_nbmLateMode == "FT4" ? 7500 : 15000), always);
}

// righe del decoder principale nella decodifica appena finita. In Fox non passano dal conto: non si sa quante sono
int MainWindow::nbmLateMainLines () const
{
  if (SpecOp::FOX == m_specOp) return nbm::late::kLinesUnknown;
  return nbm::late::mainLines (m_nbmStatKey, nbm::spie::periodKey (m_activeJt9Decode.context.sequenceStart), m_nbmStatN,
                               m_nbmDecodeFinalPass);
}

// Decodium fermo fino alla chiusura: errori, Windows vecchio oppure (voce 601, solo in Automatico) troppo poche righe
bool MainWindow::nbmLateDecodiumOff () const
{
  return m_nbmLateDecOff || (m_nbmLateTrial.off && !m_settings->value ("NBM/Late/DecodiumAlways", false).toBool ());
}

// voce 601: un passaggio di Decodium finito bene. Il conto va avanti anche con «Sempre», cosi' tornando ad Automatico vale
// quello che si e' gia' visto
void MainWindow::nbmLateDecodiumPass (QString const& utc, int own)
{
  // la passata finale puo' essere finita dopo la partenza della fase tardiva: se le righe sono ancora di quel periodo
  // il conto e' quello buono
  int const now = SpecOp::FOX != m_specOp && m_nbmStatKey == utc ? m_nbmStatN : nbm::late::kLinesUnknown;
  if (!m_nbmLateTrial.pass (utc, own, now)) return;
  bool const always = m_settings->value ("NBM/Late/DecodiumAlways", false).toBool ();
  LOG_INFO ("FASE TARDIVA: Decodium trova da solo " << m_nbmLateTrial.own << " righe su " << m_nbmLateTrial.lines << " ("
            << QString::number (m_nbmLateTrial.percent (), 'f', 1).toStdString () << "%) in " << m_nbmLateTrial.passes
            << " passaggi, meno del " << nbm::late::kTrialMinPct << "%: "
            << (always ? "resta acceso (Motore Decodium: Sempre)" : "spento fino alla chiusura del programma, restano beta8 e MSHV"));
}

// IC8TEM-Claude (22/12, voce 601, IC8TEM: «rendi superldpc di decodium opzionale»): Decodifica › Motore Decodium
void MainWindow::nbmLateDecodiumMenu ()
{
  using nbm::late::DecodiumChoice;
  auto * sub = new QMenu {tr ("Decodium engine (SuperLDPC)"), this};
  sub->setObjectName (QStringLiteral ("nbmMenuLateDecodium"));
  auto * grp = new QActionGroup {sub};
  auto add = [this, sub, grp] (QString const& text, DecodiumChoice c) {
      auto * a = sub->addAction (text);
      a->setCheckable (true);
      grp->addAction (a);
      connect (a, &QAction::triggered, this, [this, c] {
          m_settings->setValue ("NBM/Late/Decodium", c != DecodiumChoice::Never);
          m_settings->setValue ("NBM/Late/DecodiumAlways", c == DecodiumChoice::Always);
          // revisione: «Sempre» fa riprovare anche dopo i tre errori di fila (altri tre e si spegne di nuovo)
          if (c == DecodiumChoice::Always && decodiumSystemOk ())
            {
              m_nbmLateDecOff = false;
              m_nbmLateDecFails = 0;
            }
          LOG_INFO ("FASE TARDIVA: Motore Decodium " << (c == DecodiumChoice::Never ? "Mai" : c == DecodiumChoice::Always ? "Sempre" : "Automatico")
                    << " dal menu Decodifica");
        });
      return a;
    };
  auto * automatic = add (QString {}, DecodiumChoice::Automatic);   // il testo lo mette refresh
  auto * always = add (tr ("Always"), DecodiumChoice::Always);
  auto * never = add (tr ("Never"), DecodiumChoice::Never);
  // chiavi e stato cambiano anche altrove (Impostazioni, CPU LOAD, regola del 3%): si rileggono quando il menu si apre
  auto refresh = [this, automatic, always, never] {
      auto const c = nbm::late::decodiumChoice (m_settings->value ("NBM/Late/Decodium", true).toBool (),
                                                m_settings->value ("NBM/Late/DecodiumAlways", false).toBool ());
      (c == DecodiumChoice::Never ? never : c == DecodiumChoice::Always ? always : automatic)->setChecked (true);
      always->setText (m_nbmLateDecOff ? tr ("Always (off in this session: errors)") : tr ("Always"));
      automatic->setText (m_nbmLateDecOff ? tr ("Automatic (off in this session: errors)") : m_nbmLateTrial.off
                          ? tr ("Automatic (off in this session: %1% more lines)").arg (QLocale {}.toString (m_nbmLateTrial.percent (), 'f', 1))
                          : tr ("Automatic (turns off below %1% more lines)").arg (nbm::late::kTrialMinPct));
    };
  refresh ();
  connect (sub, &QMenu::aboutToShow, this, refresh);
  QString const why = !decodiumSystemOk () ? tr ("Decodium needs Windows 10 or later.")
    : decodiumExe ().isEmpty () ? tr ("This package does not contain Decodium.") : QString {};
  if (!why.isEmpty ())
    {
      sub->menuAction ()->setProperty ("nbmWhyDisabled", why);
      sub->menuAction ()->setEnabled (false);
    }
  ui->menuDecode->addMenu (sub);
}

void MainWindow::nbmLateHourLog (bool closing)
{
  static QElapsedTimer const clock = [] {QElapsedTimer t; t.start (); return t;} ();
  auto const line = m_nbmLateHour.take (clock.elapsed (), closing);
  if (!line.isEmpty ()) LOG_INFO ("FASE TARDIVA, " << line.toStdString ());
}

// voce 516: riga gia' mostrata, uguale oppure con un nominativo che la fonte tardiva non sa risolvere («<...>»). Queste
// si cercano solo fra le righe degli ultimi 30 s (periodo tardivo e passate anticipate): la tabella ne tiene fino a 4000
bool MainWindow::nbmLateAlreadySeen (QString const& msg) const
{
  if (m_nbmLateSeen.contains (msg)) return true;
  if (!msg.contains (QLatin1String ("..."))) return false;
  qint64 const from = QDateTime::currentMSecsSinceEpoch () - 30000;
  for (auto it = m_nbmLateSeen.cbegin (); it != m_nbmLateSeen.cend (); ++it)
    if (it.value () >= from && nbm::late::sameUnresolved (msg, it.key ())) return true;
  return false;
}

// IC8TEM-Claude (22/12, voce 559, IU1DOF): alla chiusura i due decoder tardivi si fermano a finestra intera. Prima li
// cancellava ~QWidget, a membri gia' distrutti: finished() arrivava lo stesso e NBMODES andava in crash (vedi
// NbmChildProcess.hpp). Da closeEvent e, per le uscite che non ci passano, dal distruttore
void MainWindow::nbmLateShutdown ()
{
  m_nbmLatePending = false;
  nbmLateHourLog (true);   // voce 516: anche l'ora incompleta
  auto const rest = m_nbmLatePeriodLine.outcome ();   // voce 522
  if (!rest.isEmpty ()) LOG_INFO ("FASE TARDIVA: chiusura" << rest.toStdString ());
  using namespace nbm::childproc;
  auto const beta8 = stopSilently (m_nbmLateProc.data ());
  auto const decodium = stopSilently (m_nbmLateDecProc.data ());
  if (beta8 != Stop::NotRunning)
    LOG_INFO ("FASE TARDIVA " << m_nbmLateUtc.toStdString () << ": chiusura, decoder beta8 " << stopText (beta8));
  if (decodium != Stop::NotRunning)
    LOG_INFO ("FASE TARDIVA " << m_nbmLateUtc.toStdString () << ": chiusura, decoder Decodium " << stopText (decodium));
  // revisione: il decoder di MSHV e' un thread di questo processo e non si puo' fermare; se legge ancora i suoi dati
  // statici mentre il processo esce puo' andare in crash. Di solito finisce in 1-3 s: si aspetta, al massimo 3 s
  if (m_nbmLateMshv && m_nbmLateMshv->threadBusy ())
    {
      QElapsedTimer t;
      t.start ();
      while (m_nbmLateMshv->threadBusy () && t.elapsed () < 3000) QThread::msleep (20);
      LOG_INFO ("FASE TARDIVA " << m_nbmLateUtc.toStdString () << ": chiusura, decoder MSHV "
                << (m_nbmLateMshv->threadBusy () ? "ancora occupato dopo " : "finito in ") << t.elapsed () << " ms");
    }
}

void MainWindow::nbmLateFinished ()
{
  if (!m_nbmLateProc) return;
  qint64 const ms = QDateTime::currentMSecsSinceEpoch () - m_nbmLateStartMs;
  auto const utc = m_nbmLateProc->property ("utc").toString ();
  auto const out = QString::fromLocal8Bit (m_nbmLateProc->readAllStandardOutput ());
  if (ms > 10000)
    {
      m_nbmLateSkip = 4;
      LOG_INFO ("FASE TARDIVA " << utc.toStdString () << ": " << ms << " ms, troppo lenta: pausa di 4 periodi");
    }
  if (m_mode != m_nbmLateMode) return;
  ++m_nbmLatePeriods;
  nbmLateIngest (utc, out.split ('\n'), QStringLiteral ("beta8"), ms);
}

// righe di una fonte della fase tardiva (decoder della beta8 a una passata o FT8 di MSHV), nel formato del decoder
// rende le righe trovate solo da questa fonte (mostrate o nascoste dai filtri), -1 se il lotto e' scartato
int MainWindow::nbmLateIngest (QString const& utc, QStringList const& sourceLines, QString const& src, qint64 ms)
{
  auto const rawLines = nbm::late::withMidnightUtc (sourceLines, utc);   // voce 753
  auto const sourceDone = [&] (QString const& quiet) {   // voce 522: esito nella riga del periodo dopo
      auto const line = m_nbmLatePeriodLine.done (utc, src, quiet);
      if (!line.isEmpty ()) LOG_INFO (line.toStdString ());
    };
  QRegularExpression const re {R"(^(\d{6})\s+(-?\d+)\s+(-?[\d.]+)\s+(\d+)\s+[~+]\s+(.*)$)"};
  // IC8TEM-Claude (17/12, voce 484, IC8TEM: «in vista compatta si esaltano le decodifiche tardive false»; «anche in
  // vista jtdx»): protezione di riserva oltre alla cartella per istanza. Se la fonte tardiva ritrova meno del 40% delle
  // righe già note, l'audio non è quello del periodo (log 174130: 21 righe, 6 note, tutte JA/BY/HL di un'altra
  // istanza) e il lotto si scarta intero: con i Filtri che mostrano solo l'Asia erano le uniche righe in vista.
  // Revisione: si conta solo dentro la banda decodificata dal principale in quel periodo; senza la banda (prova
  // NBM_LATE_SELFTEST, che non passa dal decoder principale) la protezione non si applica.
  int bandIdx = -1;
  for (int k = m_nbmLateBand.size () - 1; k >= 0; --k)
    if (m_nbmLateBand[k].first == utc) {bandIdx = k; break;}
  if (bandIdx >= 0)
  {
    auto const band = m_nbmLateBand[bandIdx].second;
    auto const c = nbm::late::countBatch (rawLines, utc, [this] (QString const& m) {return nbmLateAlreadySeen (m);},
                                          band.first, band.second);
    if (nbm::late::foreignBatch (c))
      {
        m_nbmLateRejected += c.lines - c.known;
        LOG_INFO ("FASE TARDIVA " << utc.toStdString () << " (" << src.toStdString () << "): " << ms << " ms, lotto scartato: "
                  << c.lines << " righe ma solo " << c.known << " gia' viste, non e' l'audio di questo periodo");
        sourceDone (QString {});
        return -1;
      }
  }
  int lines = 0, added = 0, known = 0, rejected = 0, hidden = 0;
  for (auto const& raw : rawLines)
    {
      auto const l = raw.trimmed ();
      auto const m = re.match (l);
      if (!m.hasMatch () || m.captured (1) != utc) continue;
      ++lines;
      auto const msg = lateNorm (m.captured (5));
      if (nbmLateAlreadySeen (msg)) {++known; continue;}
      QString why;
      // voce 643, revisione: la riga doppia con una meta' per me passa sempre. L'altra stazione la sente il DX e non io, e puo'
      // mancare dagli elenchi: «IC8TEM RR73; OH4JFN <A33AA> -18» si scartava per OH4JFN. Falsa non puo' essere: qui nessun
      // decoder parte dal mio nominativo per una riga doppia (a priori c'e' solo in Hound, nella decodifica normale)
      if (nbm::dualLineForMe (m.captured (5), m_config.my_callsign ()).isEmpty () && !nbmLatePlausible (msg, &why))
        {
          ++rejected;
          ++m_nbmLateRejected;
          LOG_INFO ("FASE TARDIVA " << utc.toStdString () << " (" << src.toStdString () << "): scartata dal filtro anti-falsi (" << why.toStdString () << "): " << l.toStdString ());
          continue;
        }
      m_nbmLateSeen[msg] = QDateTime::currentMSecsSinceEpoch ();
      // gli stessi filtri delle righe normali (LoTW, gia' lavorati, continenti, Filtri, parole chiave)
      // IC8TEM-Claude (4/12, PE1GIX: «non mi ha mostrato pe1gix dove fosse, e comunque lo ha chiamato»):
      // una riga per me nascosta dai filtri non si butta (come nel percorso normale va nella finestra
      // a destra, alla MA e all'auto-sequenza); resta nascosta solo in Attivita' di banda
      // voce 659: la mia eco dal satellite non passa dai filtri (nbmFastDecodeLine la mostra segnata e si ferma li')
      bool const echo = nbmOwnEcho (DecodedText {l});
      bool hideLeft = false;
      if (!echo)
      {
        // revisione: le scelte «Nascondi» (continenti, gia' lavorati, LoTW...) lasciano passare la riga per me. Dal 22/12 (voce
        // 616) anche le parole chiave, che prima la scartavano; la finestra Filtri non tocca mai le righe per me.
        // IC8TEM-Claude (22/12, voce 576): vale anche «solo per W&P e CQ: il primo (si vede tutto)», e la riga del DX in
        // corso, se e' sulla frequenza RX, va a destra come quella per me (nbm::lineView, la stessa delle a priori confermate)
        auto const view = nbmLineView (DecodedText {l});
        if (view == nbm::LineView::Nowhere)
          {
            ++hidden;
            LOG_INFO ("FASE TARDIVA " << utc.toStdString () << " (" << src.toStdString () << "): nuova ma nascosta dai filtri: " << l.toStdString ());
            // IC8TEM-Claude (23/12, voce 723): i filtri tolgono solo la vista, in ALL.TXT la riga ci va, con «(L)», come quelle del
            // decoder normale. Una volta sola: e' gia' in m_nbmLateSeen, e le altre fonti la saltano
            write_all ("Rx", DecoderAnnotations::late_marked (l));
            continue;
          }
        if (view == nbm::LineView::RxFrequencyOnly)
          {
            hideLeft = true;
            LOG_INFO ("FASE TARDIVA " << utc.toStdString () << " (" << src.toStdString () << "): per me o del DX, nascosta dai filtri "
                      << (nbmLateShowRight (DecodedText {l}) ? "solo in Attivita' di banda: " : "(Frequenza RX non la scrive): ") << l.toStdString ());
          }
      }
      // IC8TEM-Claude (5/12, filtro a priori): riga tardiva a priori non ancora confermata: solo ALL.TXT.
      // Revisione: non resta "gia' vista", cosi' una copia dopo (altra fonte tardiva, periodo N+2) puo' confermarla;
      // un doppione dello stesso periodo non si riscrive in ALL.TXT
      auto apCtx = currentDecodeOperatingContext ();
      for (int k = m_nbmLateFreq.size () - 1; k >= 0; --k)
        if (m_nbmLateFreq[k].first == utc)
          {
            if (m_nbmLateFreq[k].second > 0) apCtx.periodFrequency = Radio::Frequency (m_nbmLateFreq[k].second);
            break;
          }
      if (!echo && nbmApFilterHold (DecoderAnnotations::late_marked (l), DecodedText {l}, apCtx, true))
        {
          m_nbmLateSeen.remove (msg);
          if (!m_nbmApf->lastHoldDuplicate ()) write_all ("Rx", DecoderAnnotations::late_marked (l));
          continue;
        }
      ++added;
      ++m_nbmLateAdded;
      // #9: validazione su richiesta (solo conferma, mai auto-sequenza): accoda il mittente della riga tardiva.
      // IC8TEM-Claude (3/12, richiesta IC8TEM): la validazione PSKReporter si fa SOLO per segnali deboli,
      // con intensita' (SNR) <= -20 dB, dove la conferma serve davvero; i segnali piu' forti sono gia'
      // affidabili e non vanno interrogati (meno richieste di rete, meno carico su PSKReporter).
      if (m_nbmPskVal && !echo)
        {
          DecodedText const snrDt {l};
          auto const f = parseDecodedMessage (snrDt.message ());   // voce 643: la riga intera, in quella doppia chi trasmette e' la quarta parola
          if (!f.cq && !f.sender.isEmpty () && f.sender != QLatin1String ("...") && f.sender != m_config.my_callsign ()
              && snrDt.snr () <= -20)
            {
              // IC8TEM-Claude (9/12, voce 12): mittente gia' nell'elenco PSKReporter fresco della banda (risposta
              // del filtro a priori): confermata subito, nessuna richiesta in piu' per nominativo
              auto const band = nbm::ApPskQuery::bandKey (apCtx.periodFrequency, apCtx.mode);
              if (nbm::pskConfirmCache ().confirmed (f.sender, band, QDateTime::currentMSecsSinceEpoch ()))
                {
                  nbm::pskValidated ().insert (f.sender.toUpper ());
                  LOG_INFO ("FASE TARDIVA " << utc.toStdString () << ": " << f.sender.toStdString ()
                            << " confermato dall'elenco PSKReporter della banda, nessuna richiesta");
                }
              else
                m_nbmPskVal->request (f.sender);
            }
        }
      // stessa riga del decoder con la marca "(L)" (tardiva) nella colonna delle sigle a priori (6/12, IC8TEM):
      // Attivita' di banda e ALL.TXT; il doppio clic la riconosce come le altre righe
      auto const line = DecoderAnnotations::late_marked (l);
      LOG_INFO ("FASE TARDIVA " << utc.toStdString () << " (" << src.toStdString () << "): nuova " << line.toStdString ());
      m_nbmSecondChannelLine = true;
      m_nbmLateLine = true;
      m_nbmLateHideLeft = hideLeft;
      // 4/12: «filtered», «ignored» e «m_muted» sono globali e li azzera solo il decoder normale riga per
      // riga: la riga tardiva ereditava quelli dell'ultima decodifica del periodo (spesso nascosta) e spariva
      filtered = ignored = false;
      m_muted = false;
      nbmFastDecodeLine (line);
      m_nbmLateHideLeft = false;
      m_nbmLateLine = false;
      m_nbmSecondChannelLine = false;
    }
  // IC8TEM-Claude (22/12, voce 522, log di IW2DNI del 19/12): la riga della fonte solo se le sue righe non erano tutte
  // gia' viste (nuove, nascoste, scartate o trattenute dal filtro a priori)
  if (known != lines)
    LOG_INFO ("FASE TARDIVA " << utc.toStdString () << " (" << src.toStdString () << "): " << ms << " ms, " << lines << " righe, " << known << " gia' viste, "
              << added << " nuove, " << hidden << " nascoste dai filtri, " << rejected << " scartate; in sessione " << m_nbmLateAdded << " nuove in "
              << m_nbmLatePeriods << " periodi, " << m_nbmLateRejected << " scartate");
  sourceDone (known == lines ? QStringLiteral ("%1 ms, %2 righe").arg (ms).arg (lines) : QString {});
  if (src != QLatin1String ("Decodium")) m_nbmLateTrial.other (utc, added + hidden);   // voce 601
  return added + hidden;
}

// ogni decodifica mostrata (finale e anticipate): serve per non ripeterla e come storico dei nominativi
void MainWindow::nbmLateNoteDecode (QString const& message)
{
  qint64 const now = QDateTime::currentMSecsSinceEpoch ();
  auto const msg = lateNorm (message);
  if (msg.isEmpty ()) return;
  m_nbmLateSeen[msg] = now;
  // IC8TEM-Claude (12/12, voce 397 C5, IC8TEM: «Decodifica più leggera»): prima 2 regex nuove per ogni parola
  // (fino a 12 per riga, e la funzione gira 2 volte per riga); stesso test con un giro sui caratteri: una cifra
  // 0-9 (come \d di Qt 5 senza UseUnicodePropertiesOption) e una lettera A-Z
  for (auto const& w : msg.split (' '))
    {
      if (w.size () < 3) continue;
      bool digit = false, letter = false;
      for (auto const c : w)
        {
          if (c >= QLatin1Char ('0') && c <= QLatin1Char ('9')) digit = true;
          else if (c >= QLatin1Char ('A') && c <= QLatin1Char ('Z')) letter = true;
        }
      if (digit && letter) m_nbmLateCalls[w] = now;
    }
  if (m_nbmLateSeen.size () > 4000 || m_nbmLateCalls.size () > 8000)
    {
      for (auto it = m_nbmLateSeen.begin (); it != m_nbmLateSeen.end ();)
        if (now - it.value () > 2 * 60000) it = m_nbmLateSeen.erase (it); else ++it;
      for (auto it = m_nbmLateCalls.begin (); it != m_nbmLateCalls.end ();)
        if (now - it.value () > 60 * 60000) it = m_nbmLateCalls.erase (it); else ++it;
    }
}

// filtro anti-falsi delle sole righe tardive: formato standard, ogni nominativo noto
// (ALLCALL7, CALL3 o sentito nell'ultima ora)
// IC8TEM-Claude (17/12, voce 487, IC8TEM: «cerca prima eventuali fonti di blocco del programma»): il caricamento del
// database (2 x ALLCALL7 + CALL3.TXT, 1,28 milioni di nominativi) si faceva nel thread della finestra alla prima riga
// tardiva: nel registro di IC8TEM la finestra resta ferma circa 3 s a ogni avvio sull'i7 (16/12 19:26:31.76 ->
// 19:26:34.62; 17/12 05:07:48.15 -> 05:07:51.47 e 06:49:01.10 -> 06:49:04.50), su un PC vecchio molto di piu', proprio
// durante le prime decodifiche. Ora parte in sottofondo all'avvio della prima fase tardiva; finche' non e' pronto
// valgono solo i nominativi sentiti nell'ultima ora (le righe con nominativi mai sentiti si scartano come prima).
// Stessa RAM di prima: il vettore si costruisce nel thread e poi si sposta qui.
void MainWindow::nbmLateDbPrefetch ()
{
  if (m_nbmLateDbLoaded || m_nbmLateDbLoading) return;
  m_nbmLateDbLoading = true;
  // IC8TEM-Claude (18/12, voce 486, IC8TEM: «Sì, nella 1.11.0» per un solo indice per CALL3 e fase tardiva): qui solo i due
  // ALLCALL7 (100 mila righe). CALL3.TXT (1,32 milioni di righe, circa 10 MB in un secondo indice) non si legge piu': per
  // CALL3 si chiede all'indice dei locatori (G7Locator::call3Known), costruito in sottofondo all'avvio e poi usato solo
  // nel thread della finestra, come questa funzione
  QStringList const paths {m_decoderDataDir.absoluteFilePath ("ALLCALL7.TXT"),
                           m_config.writeable_data_dir ().absoluteFilePath ("ALLCALL7.TXT")};
  m_nbmLateDbFuture = QtConcurrent::run ([paths] {
      auto db = std::make_shared<nbm::late::CallDb> ();
      for (auto const& path : paths)
        {
          QFile f {path};
          if (!f.open (QIODevice::ReadOnly | QIODevice::Text)) continue;
          // IC8TEM-Claude (12/12, voce 390 A1): circa 17 byte a riga nel CALL3 di serie (7 in ALLCALL7); la stima evita
          // le copie del vettore mentre cresce (finish poi restituisce quello che avanza)
          db->reserve (db->size () + std::size_t (f.size () / 16));
          while (!f.atEnd ())
            db->add (nbm::late::callOfLine (f.readLine ()));
        }
      db->finish ();
      return db;
    });
}

// IC8TEM-Claude (18/12, voce 486, sessione generale: «se quell'indice non è pronto o la sua lettura non è riuscita CALL3
// si legge come prima, ma sempre in sottofondo e mai nel thread della finestra»). Indice dei locatori ancora in lettura
// (avvio, 0,4-3 s): si aspetta lui, invece di leggere due volte lo stesso file a 20 MB sui PC vecchi; intanto, come per
// gli ALLCALL7 della 487, i nominativi che sono solo in CALL3 non valgono.
void MainWindow::nbmLateCall3Fallback ()
{
  // revisione: prima il tentativo dell'indice (al piu' ogni 60 s); se parte, call3Failed diventa falso e qui si aspetta
  if (m_nbmG7) m_nbmG7->call3RetryIfFailed ();
  if (m_nbmG7 && m_nbmG7->call3Ready ())
    {
      // revisione: riserva ancora in lettura quando l'indice torna buono: il risultato non serve, il QFuture non deve
      // tenerlo (10 MB) per tutta la sessione
      if (m_nbmLateCall3Loading && m_nbmLateCall3Future.isFinished ())
        {
          m_nbmLateCall3Loading = false;
          m_nbmLateCall3Future = {};
        }
      if (m_nbmLateCall3Db)
        {
          m_nbmLateCall3Db.reset ();
          LOG_INFO ("FASE TARDIVA: indice di CALL3 di nuovo buono, riserva liberata");
        }
      return;
    }
  if (m_nbmLateCall3Loading)
    {
      if (!m_nbmLateCall3Future.isFinished ()) return;
      m_nbmLateCall3Loading = false;
      std::shared_ptr<nbm::late::CallDb> db;
      try {db = m_nbmLateCall3Future.result ();} catch (...) {}
      m_nbmLateCall3Future = {};
      if (db)
        {
          m_nbmLateCall3Db = std::move (db);
          LOG_INFO ("FASE TARDIVA: indice di CALL3 non riuscito, CALL3.TXT letto a parte: " << m_nbmLateCall3Db->size ()
                    << " nominativi, " << m_nbmLateCall3Db->bytes () / 1024 << " KB");
        }
      else
        LOG_WARN ("FASE TARDIVA: CALL3.TXT non leggibile neanche a parte, si riprova fra 60 s");
      m_nbmLateCall3Retry.start ();
      return;
    }
  if (m_nbmLateCall3Db || (m_nbmG7 && !m_nbmG7->call3Failed ())) return;   // riserva gia' pronta, o indice in lettura
  if (m_nbmLateCall3Retry.isValid () && m_nbmLateCall3Retry.elapsed () < 60000) return;
  auto const path = m_config.writeable_data_dir ().absoluteFilePath ("CALL3.TXT");
  m_nbmLateCall3Loading = true;
  m_nbmLateCall3Future = QtConcurrent::run ([path] () -> std::shared_ptr<nbm::late::CallDb> {
      QFile f {path};
      if (!f.open (QIODevice::ReadOnly | QIODevice::Text)) return nullptr;
      auto db = std::make_shared<nbm::late::CallDb> ();
      db->reserve (std::size_t (f.size () / 16));
      while (!f.atEnd ()) db->add (nbm::late::callOfLine (f.readLine ()));
      db->finish ();
      return db;
    });
}

bool MainWindow::nbmLatePlausible (QString const& message, QString * why)
{
  nbmLateCall3Fallback ();   // voce 486
  if (!m_nbmLateDbLoaded)
    {
      nbmLateDbPrefetch ();
      if (m_nbmLateDbFuture.isFinished ())
        {
          m_nbmLateDbLoaded = true;
          m_nbmLateDbLoading = false;
          try   // revisione: un'eccezione del thread (poca memoria sui PC a 32 bit) si rilancerebbe a ogni riga
            {
              if (auto const db = m_nbmLateDbFuture.result ()) m_nbmLateDb = std::move (*db);
            }
          catch (...)
            {
              LOG_WARN ("FASE TARDIVA: database dei nominativi non caricato (errore nel thread)");
            }
          m_nbmLateDbFuture = {};
          LOG_INFO ("FASE TARDIVA: database dei nominativi caricato, " << m_nbmLateDb.size () << " nominativi, "
                    << m_nbmLateDb.bytes () / 1024 << " KB");
        }
    }
  auto const w = message.split (' ', Qt::SkipEmptyParts);
  if (w.size () < 2) {*why = "messaggio corto"; return false;}
  if (message.contains ("...")) {*why = "nominativo non risolto"; return false;}
  static QRegularExpression const callRe {R"(^[A-Z0-9]{1,3}/?[A-Z0-9]*\d[A-Z0-9/]*$)"};
  // IC8TEM-Claude (12/12, IC8TEM: «per call composti parlo di 6W/IK2HKT oppure 7O73T oppure DL50SANTA»): un DX non
  // standard che non è in ALLCALL7/CALL3 e che non ho ancora decodificato (preso dal cluster o scritto a mano) faceva
  // scartare come «nominativo sconosciuto» proprio le righe tardive del mio QSO. Il nominativo nella casella DX lo
  // ha scelto l'operatore: vale come noto, anche nella forma base (Radio::base_callsign da tutte e due le parti:
  // DX 6W/IK2HKT, KH6/IK2HKT o IK2HKT/P e riga con IK2HKT, o il contrario).
  auto const dxCall = ui->dxCallEntry->text ().trimmed ().toUpper ();
  auto const dxBase = Radio::base_callsign (dxCall);
  int calls = 0;
  for (int i = 0; i < w.size (); ++i)
    {
      auto const& x = w[i];
      if (nbm::late::notACallsign (w, i)) continue;   // voci 642 e 643: CQ, direzione, «RR73;», locatore, rapporto, scambio
      if (!callRe.match (x).hasMatch () || x.size () > 11) {*why = "formato: " + x; return false;}
      ++calls;
      auto const base = Radio::base_callsign (x);   // voce 702: di DU3/W6QT e VP2V/WE9G si cercava il prefisso
      // voce 486: CALL3 dall'indice dei locatori (anche i nominativi senza locatore)
      auto const inCall3 = [this] (QString const& c) {
          return (m_nbmG7 && m_nbmG7->call3Known (c)) || (m_nbmLateCall3Db && m_nbmLateCall3Db->contains (c));
        };
      if (!m_nbmLateDb.contains (x) && !m_nbmLateDb.contains (base) && !m_nbmLateCalls.contains (x) && !m_nbmLateCalls.contains (base)
          && !inCall3 (x) && !inCall3 (base)
          && x != m_config.my_callsign ()
          && (dxCall.size () < 3 || (x != dxCall && Radio::base_callsign (x) != dxBase)))
        {*why = "nominativo sconosciuto: " + x; return false;}
    }
  if (!calls) {*why = "nessun nominativo"; return false;}
  return true;
}

// instradamento della riga tardiva verso la finestra a destra: la stessa regola del percorso normale
// (DecodeOutputPlan::decideRouting: per me, sulla frequenza RX, Fox/Hound)
DecodeOutputPlan::RoutingDecision MainWindow::nbmLateRouting (DecodedText const& dt) const
{
  DecodeOutputPlan::RoutingContext c;
  c.mode = m_mode;
  c.specOp = m_specOp;
  c.myCall = m_config.my_callsign ();
  c.baseCall = Radio::base_callsign (c.myCall);
  c.hisCall = m_hisCall;
  c.rxFrequency = ui->RxFreqSpinBox->value ();
  c.wideGraphRxFrequency = m_wideGraph->rxFreq ();
  c.q65Tolerance = ui->sbFtol->value ();
  c.enableVhfFeatures = m_config.enable_VHF_features ();
  return DecodeOutputPlan::decideRouting (dt, dt, false, c);
}

// come nel percorso normale: niente finestra a destra durante il pounce o con Best S+P armato in FT4
bool MainWindow::nbmRightClosed () const
{
  return pounce || (m_bestSP.armed () && m_mode == "FT4");
}

bool MainWindow::nbmLateShowRight (DecodedText const& dt) const
{
  return nbmLateRouting (dt).displayRight && !nbmRightClosed ();
}

// IC8TEM-Claude (22/12, voce 576, revisione): riga per me che Frequenza RX non scrivera' (nbm::mineOnlyLeft). Con le due
// liste QO-100 quella finestra e' nascosta: scrive, ma non si vede. 'rightNotUsed': da dove si chiama non ci passa mai
bool MainWindow::nbmMineOnlyLeft (DecodedText const& dt, bool rightNotUsed) const
{
  auto const routing = nbmLateRouting (dt);
  auto const baseOf = [] (QString const& c) {return Radio::base_callsign (c);};
  return nbm::mineOnlyLeft (routing.forUs || nbm::addressedToMe (dt.message (), m_config.my_callsign (), +baseOf),
                            routing.displayRight, rightNotUsed || nbmRightClosed () || !ui->rh_decodes_widget->isVisibleTo (this),
                            SpecOp::FOX == m_specOp);
}
