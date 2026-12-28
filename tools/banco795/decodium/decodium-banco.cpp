// SPDX-License-Identifier: GPL-3.0-or-later
// Voce 795: fa girare il decoder FT8 di Decodium 1.0.1065 sui WAV con gli stessi passaggi del programma dal vivo.
// Non si tocca niente dei loro sorgenti: si aggiunge un eseguibile con decodium-banco.cmake.
//
//   decodium-banco --elenco file.txt --uscita righe.jsonl [--strada finestra|integrata] [--deep 0|1]
//                  [--prime serie|spento|advanced|ambiente] [--fili 3] [--dial 14074000] [--da 200] [--a 4000]
//                  [--extra gal,neurale,turbo]
//
// --elenco  un WAV per riga (.../gruppo/aammgg_hhmmss.wav), in ordine di tempo. Un solo processo per tutto l'elenco, perche'
//           la memoria fra i periodi, Combine e le «leve di sensibilita'» (accese dopo 4 decodifiche comode) vivono li'.
// --strada  finestra  = DecodiumBridgeFeedDecoder/Ft8Queue/Ft8Early.cpp;  integrata = widgets/mainwindow.cpp (buildEmbedded...)
// --deep    1 = pulsante Deep Search acceso (profondita' 4). Senza, PrimeSync non puo' partire: e' spento di serie.
// --prime   serie = come appena installato;  spento = PrimeSync 0;  advanced = profilo Prime Advanced (spento di serie);
//           ambiente = decidono le variabili DECODIUM_* di chi lancia, per togliere una funzione alla volta
// --extra   interruttori spenti di serie: gal = pulsante GAL (terzo passaggio dopo quello profondo, solo strada finestra con Deep
//           Search e almeno 3 fili); neurale, turbo = Neural Sync e Turbo Feedback delle impostazioni
// Uscita: 0 bene; 1 argomenti; 2 file; 5 PrimeSync richiesto ma nessun recupero concluso (la misura non vale).
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>
#include <QCoreApplication>
#include <QCommandLineParser>
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>
#include <QTimeZone>
#include <QtEndian>
#include <boost/log/core.hpp>
#include "Detector/FT8DecodeWorker.hpp"
#include "Detector/Ft8LiveBudget.hpp"
#include "Detector/Ft8PrimeRetry.hpp"
#include "Detector/PrimeMonitor.hpp"
#include "Detector/PrimeProfile.hpp"

extern "C" int ftx_ft8_leve_adattive_attive_c ();
using namespace decodium::ft8;

namespace {
constexpr int kPeriodo {180000};

int errore (int rc, QString const& t) { std::fprintf (stderr, "%s\n", t.toLocal8Bit ().constData ()); return rc; }

bool leggiWav (QString const& nome, QVector<short>& x)
{
  QFile f {nome};
  if (!f.open (QIODevice::ReadOnly)) return false;
  QByteArray const b = f.readAll ();
  if (b.size () < 44 || !b.startsWith ("RIFF") || b.mid (8, 4) != "WAVE") return false;
  auto u16 = [&] (qsizetype i) { return qFromLittleEndian<quint16> (b.constData () + i); };
  auto u32 = [&] (qsizetype i) { return qFromLittleEndian<quint32> (b.constData () + i); };
  bool buono = false;
  for (qsizetype i = 12; i + 8 <= b.size ();)
    {
      qsizetype const n = u32 (i + 4);
      if (b.mid (i, 4) == "fmt " && i + 24 <= b.size ())
        buono = u16 (i + 8) == 1 && u16 (i + 10) == 1 && u32 (i + 12) == 12000 && u16 (i + 22) == 16;
      if (b.mid (i, 4) == "data")
        {
          if (!buono) return false;
          qsizetype const m = std::min<qsizetype> ({n / 2, (b.size () - i - 8) / 2, kPeriodo});
          x.fill (0, kPeriodo);   // un WAV corto si completa col silenzio, come fanno entrambe le strade
          for (qsizetype k = 0; k < m; ++k) x[k] = qFromLittleEndian<qint16> (b.constData () + i + 8 + 2 * k);
          return m > 0;
        }
      i += 8 + n + (n & 1);
    }
  return false;
}

struct Passo { int simboli, profondita, ap, ms; bool seguito; double pronto; bool gal {false}; };   // pronto = ms dall'inizio del periodo
}

int main (int argc, char** argv)
{
  // Il processo ausiliario di PrimeSync e' questo stesso programma: e' la riga che manca a decodium-rx.
  if (argc == 3 && !std::strcmp (argv[1], "--ft8-prime-retry")) return decodium::prime8::isolatedMain (argc, argv);
  QCoreApplication app {argc, argv};
  app.setApplicationName (QStringLiteral ("banco795"));
  QStandardPaths::setTestModeEnabled (true);   // i loro registri finiscono in una cartella di prova, non fra quelli dell'operatore
  qputenv ("DECODIUM_DISABLE_FT8_HASH_LOG_REFRESH", "1");   // non leggere gli ALL.TXT del PC
  boost::log::core::get ()->set_logging_enabled (false);

  QCommandLineParser p;
  p.addOptions ({{"elenco", "", "file"}, {"uscita", "", "file"}, {"strada", "", "s", "finestra"}, {"deep", "", "n", "1"},
                 {"prime", "", "s", "serie"}, {"fili", "", "n", "3"}, {"dial", "", "hz", "14074000"},
                 {"da", "", "hz", "200"}, {"a", "", "hz", "4000"}, {"extra", "", "elenco", ""}});
  p.process (app);
  bool const integrata = p.value ("strada") == "integrata", deep = p.value ("deep") == "1";
  QString const prime = p.value ("prime");
  int const fili = p.value ("fili").toInt (), da = p.value ("da").toInt (), a = p.value ("a").toInt ();
  qint64 const dial = p.value ("dial").toLongLong ();
  QStringList const extra = p.value ("extra").split (',', Qt::SkipEmptyParts);
  bool const gal = extra.contains ("gal");
  for (QString const& e : extra)
    if (!QStringList {"gal", "neurale", "turbo"}.contains (e)) return errore (1, "interruttore sconosciuto: " + e);
  if (gal && (integrata || !deep || fili < 3)) return errore (1, "gal vuole la strada finestra, Deep Search e almeno 3 fili");
  if (p.value ("elenco").isEmpty () || p.value ("uscita").isEmpty () || (!integrata && p.value ("strada") != "finestra")
      || !QStringList {"serie", "spento", "advanced", "ambiente"}.contains (prime) || fili < 1 || dial <= 0 || a < da + 50)
    return errore (1, "argomenti sbagliati: vedi in testa a decodium-banco.cpp");

  // Una variabile rimasta accesa per sbaglio cambierebbe il concorrente senza lasciare traccia
  if (prime != "ambiente")
    for (QString const& k : QProcessEnvironment::systemEnvironment ().keys ())
      if ((k.startsWith ("DECODIUM_") && k != "DECODIUM_DISABLE_FT8_HASH_LOG_REFRESH") || k == "PRIME_COOLING" || k == "COOL_EARLY" || k == "V7_FULL")
        return errore (1, "variabile di Decodium gia' impostata: " + k);
  if (prime == "spento") qputenv ("DECODIUM_FT8_PRIMESYNC_V19", "0");
  if (prime == "advanced")
    {
      qputenv ("DECODIUM_FT8_PRIMESYNC_V19", "1");
      prime_profile::mode.store (prime_profile::Advanced);   // come main_qml.cpp; senza i nomi dei CSV non scrive registri
    }
  bool const primeAtteso = deep && qgetenv ("DECODIUM_FT8_PRIMESYNC_V19") != "0";

  QFile el {p.value ("elenco")}, su {p.value ("uscita")};
  if (!el.open (QIODevice::ReadOnly)) return errore (2, "elenco illeggibile");
  if (su.exists () || !su.open (QIODevice::WriteOnly)) return errore (2, "l'uscita esiste gia' o non si puo' scrivere");
  QStringList file;
  for (QByteArray const& r : el.readAll ().split ('\n')) if (!r.trimmed ().isEmpty ()) file << QString::fromUtf8 (r.trimmed ());
  if (file.isEmpty ()) return errore (2, "elenco vuoto");

  FT8DecodeWorker w;
  QHash<QString, QJsonObject> trovate;
  QStringList ordine;
  QJsonObject esiti;       // conteggio totale di come finisce PrimeSync
  QJsonObject primeFile;
  bool attesa = false;     // recupero ancora in corso
  int conclusi = 0;
  Passo passo {};
  QElapsedTimer catena;    // parte col primo passaggio finale: i passaggi dopo ereditano il ritardo
  QElapsedTimer anticipo;
  auto adesso = [&] { return passo.pronto + (passo.simboli >= 50 ? catena.elapsed () : anticipo.elapsed ()); };
  auto aggiungi = [&] (QString const& msg, int hz, double dt, int snr, char const* da_, bool combinata) {
    QString const m = msg.simplified ();
    if (m.isEmpty () || trovate.contains (m)) return;   // vale la prima volta che compare
    trovate.insert (m, {{"msg", m}, {"hz", hz}, {"dt", dt}, {"snr", snr}, {"ms", qRound (adesso ())}, {"da", da_}, {"comb", combinata}});
    ordine << m;
  };
  quint64 seriale = 0;
  QObject::connect (&w, &FT8DecodeWorker::decodedEntriesReady, &app, [&] (quint64 s, QVector<DecodedEntry> const& v) {
    if (s == seriale) for (auto const& e : v) aggiungi (e.message, e.audioFrequency, e.dt, e.snr, passo.gal ? "gal" : passo.seguito ? "seguito" : passo.simboli >= 50 ? "finale" : "anticipo", false);
  });
  QObject::connect (&w, &FT8DecodeWorker::primeLateRecovery, &app, [&] (QString, QString m, int snr, double dt, int hz, double, qint64) { aggiungi (m, hz, dt, snr, "prime", false); });
  // Arriva prima delle altre: segna quali righe sono di Combine, che il programma mostra senza usarle per il QSO
  QSet<QString> combinate;
  QObject::connect (&w, &FT8DecodeWorker::primeRecovery, &app, [&] (QString, QString m, int, double, int, double, bool c) { if (c) combinate << m.simplified (); });
  QObject::connect (&w, &FT8DecodeWorker::primePass, &app, [&] (QString, int tentativi, int ms, QString esito) {
    attesa = esito == "pending";
    if (esito == "completed") ++conclusi;
    esiti[esito] = esiti[esito].toInt () + 1;
    primeFile = {{"tentativi", tentativi}, {"ms", ms}, {"esito", esito}};
  });

  QRegularExpression const nome {"(\\d{6}_\\d{6})\\.wav$", QRegularExpression::CaseInsensitiveOption};
  qint64 prima = -1;
  for (QString const& f : file)
    {
      QVector<short> x;
      auto const m = nome.match (f);
      QDateTime const t {QDate::fromString ("20" + m.captured (1).left (6), "yyyyMMdd"), QTime::fromString (m.captured (1).mid (7), "HHmmss"), QTimeZone::UTC};
      if (!m.hasMatch () || !t.isValid () || t.toSecsSinceEpoch () % 15) return errore (2, "nome senza inizio di periodo: " + f);
      qint64 const slot = t.toSecsSinceEpoch () / 15;
      if (slot <= prima) return errore (2, "elenco non in ordine di tempo: " + f);
      prima = slot;
      if (!leggiWav (f, x)) return errore (2, "WAV non valido: " + f);
      trovate.clear (); ordine.clear (); combinate.clear (); primeFile = {}; attesa = false;
      int const leve = ftx_ft8_leve_adattive_attive_c ();

      // Con meno di 3 fili la finestra fa un passaggio pieno solo; con 3 o piu' uno veloce e uno profondo (ms = -1: quel che resta)
      constexpr int kFinestra = 6800 - LiveBudget::dispatchMarginMs, kIntegrata = 6000 - LiveBudget::dispatchMarginMs;
      std::vector<Passo> passi;
      if (integrata)
        {
          int const primaMs = LiveBudget::fastLimitMs (kIntegrata, LiveBudget::embeddedDeepMinimumMs);
          passi = {{41, 2, 0, deep ? 2400 : 1800, false, 41 * 288.}, {47, 2, 0, deep ? 2400 : 1800, false, 47 * 288.},
                   {50, 3, 1, primaMs, false, 15000.}, {50, deep ? 4 : 3, 0, -1, true, 15000.}};
        }
      else if (!deep) passi = {{41, 2, 0, 2200, false, 10900.}, {50, 2, 0, 4500, false, 15000.}};
      else if (fili < 3) passi = {{41, 3, 0, 2200, false, 10900.}, {50, 4, 1, 6500, false, 15000.}};
      else passi = {{41, 3, 0, 2200, false, 10900.}, {50, 2, 0, LiveBudget::fastLimitMs (6500, LiveBudget::deepMinimumMs ()), false, 15000.}, {50, 4, 1, -1, true, 15000.}};
      if (gal) passi.push_back ({50, 4, 1, -1, true, 15000., true});

      QJsonArray tempi;
      catena.invalidate ();
      for (Passo const& q : passi)
        {
          passo = q;
          if (q.simboli >= 50 && !catena.isValid ()) catena.start ();
          if (q.simboli < 50) anticipo.start ();
          if (q.gal)
            {
              // DecodiumBridgeFt8Ready.cpp, «subpass harvest»: parte solo se il passaggio profondo e' partito, quando ha finito
              int const spazio = std::max (0, 15000 - int (catena.elapsed ()) - 1500);
              passo.ms = std::min (spazio, 6500);
              if (tempi.last ().toInt () < 0 || passo.ms < 4000) { tempi.append (-1); continue; }
            }
          else if (passo.ms < 0)
            {
              int const resta = (integrata ? kIntegrata : kFinestra) - int (catena.elapsed ());
              passo.ms = std::min (integrata ? 5200 : 10500, resta);
              if (passo.ms < (integrata ? int (LiveBudget::embeddedDeepMinimumMs) : LiveBudget::deepMinimumMs ())) { tempi.append (-1); continue; }
            }
          DecodeRequest r;
          r.serial = ++seriale;
          int const campioni = std::min (kPeriodo, int (q.pronto * 12));
          r.audio = x;
          if (campioni < kPeriodo) { if (integrata) std::fill (r.audio.begin () + campioni, r.audio.end (), short (0)); else r.audio.resize (campioni); }
          r.availableSamples = campioni;
          r.nutc = t.time ().hour () * 10000 + t.time ().minute () * 100 + t.time ().second ();
          r.nfa = da; r.nfb = a; r.nfqso = r.nftx = std::clamp (1500, da, a);
          r.nzhsym = q.simboli; r.ndepth = q.profondita; r.threadCount = fili; r.maxDecodeMs = passo.ms;
          r.lft8apon = q.ap; r.apMyCallEnabled = false;   // solo ascolto: nessuna trasmissione recente
          r.lmultift8 = 1;
          r.napwid = dial < 30000000 ? 5 : dial < 100000000 ? 15 : 50;
          r.supplemental = integrata ? q.seguito && q.profondita >= 4 : q.profondita >= 4;
          r.osdFollowup = integrata && q.seguito;
          r.subpass = q.gal;
          r.neuralSyncEnabled = extra.contains ("neurale"); r.turboFeedbackEnabled = extra.contains ("turbo");
          r.mycall = r.hiscall = QByteArray (12, ' '); r.hisgrid = QByteArray (6, ' ');
          r.primeDialHz = dial; r.primeSlot = slot;
          w.markLatestDecodeSerial (seriale);
          QElapsedTimer o; o.start ();
          w.decode (r);
          tempi.append (int (o.elapsed ()));
        }
      // Il recupero puo' finire dopo: il programma vero lo mostra lo stesso, col suo ritardo
      QElapsedTimer limite; limite.start ();
      do QCoreApplication::processEvents (QEventLoop::AllEvents, 20); while (attesa && limite.elapsed () < 15000);
      QCoreApplication::sendPostedEvents ();
      QCoreApplication::processEvents ();
      if (attesa) esiti["mai finito"] = esiti["mai finito"].toInt () + 1;

      QJsonArray righe;
      for (QString const& k : ordine) { auto g = trovate[k]; g["comb"] = combinate.contains (k); righe.append (g); }
      QFileInfo const i {f};
      su.write (QJsonDocument (QJsonObject {{"f", i.dir ().dirName () + "/" + i.fileName ()}, {"rc", 0}, {"righe", righe}, {"passi", tempi}, {"leve", leve}, {"prime", primeFile}}).toJson (QJsonDocument::Compact) + '\n');
      su.flush ();
    }

  // Il riepilogo dice che cosa ha lavorato davvero. Va accanto, non fra le righe: chi conta non deve vederlo.
  QJsonObject cont;
  char const* nomi[] {"Sync", "SIC", "Lens", "Cooler", "SNR"};
  for (int i = 0; i < prime_monitor::Count; ++i)
    {
      auto const& c = prime_monitor::meters[i];
      cont[nomi[i]] = QJsonObject {{"tentativi", double (c.tries.load ())}, {"azioni", double (c.actions.load ())}, {"aggiunte", double (c.added.load ())}, {"cpu_us", double (c.cpu.load ())}};
    }
  QFile rie {p.value ("uscita") + ".riepilogo.json"};
  if (!rie.open (QIODevice::WriteOnly)) return errore (2, "riepilogo non scritto");
  rie.write (QJsonDocument (QJsonObject {{"file", int (file.size ())}, {"strada", p.value ("strada")}, {"deep", deep}, {"prime", prime}, {"extra", extra.join (',')}, {"fili", fili}, {"dial", double (dial)}, {"primesync", esiti}, {"contatori", cont}, {"leve_alla_fine", ftx_ft8_leve_adattive_attive_c ()}}).toJson ());
  rie.close ();
  shutdownHashSeedWorker ();
  if (primeAtteso && !conclusi) return errore (5, "PrimeSync richiesto ma nessun recupero concluso: la misura non vale");
  return 0;
}
