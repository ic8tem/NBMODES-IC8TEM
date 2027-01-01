#ifndef NBM_LATE_BATCH_HPP
#define NBM_LATE_BATCH_HPP

// IC8TEM-Claude (17/12, voce 484, IC8TEM: «in vista compatta si esaltano le decodifiche tardive false, sul mio pc,
// quindi puoi vedere il mio verboso»; poi «anche in vista jtdx»). Registro delle 17:41 UTC: la fase tardiva (beta8 e
// Decodium) mostrava come «(L)» righe che il decoder principale e MSHV non vedevano, per esempio
//   FASE TARDIVA 174130 (beta8): nuova 174130  -8  0.1  912 ~  SV2CWV JA2JBT -16   (L)
//   FASE TARDIVA 174130 (beta8): 4796 ms, 21 righe, 6 gia' viste, 5 nuove, 4 nascoste dai filtri, 6 scartate
// con 67 righe del decoder principale nello stesso periodo. Le stesse righe, alla stessa frequenza, erano nell'ALL.TXT
// di un'istanza di prova (--test-mode) che girava sullo stesso PC con l'audio di registrazioni del 10/12: tutte le
// istanze scrivevano il WAV della fase tardiva in %TEMP%\NBMODES-tardiva con lo stesso nome (aammgg_hhmmss.wav) e il
// decoder di un'istanza leggeva l'audio dell'altra. Rimedio vero: una cartella per istanza (mainwindow_late.cpp).
// Qui la protezione di riserva: un lotto in cui il decoder tardivo ritrova meno del 40% delle righe già note non è
// l'audio di questo periodo e si scarta tutto. Sui registri del 5-17/12 (65.223 lotti) prende 216 delle 221 righe
// fantasma mostrate e nessuna tardiva vera (test_nbm_late_batch).

#include <QElapsedTimer>
#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <QList>
#include <QPair>
#include <QTime>
#include <functional>

namespace nbm { namespace late {

// messaggio di una riga, senza sigle a priori, segni di qualità e marca tardiva: le prime tre parole, senza < >
inline QString lateNorm (QString const& msg)
{
  QStringList w;
  for (auto const& x : msg.simplified ().split (' ', Qt::SkipEmptyParts))
    {
      static QRegularExpression const tag {R"(^(a\d+|[?^*.]|\d+%|L|\(L\)|S|d)$)"};
      if (!tag.match (x).hasMatch ()) w << x;
    }
  return w.mid (0, 3).join (' ').remove ('<').remove ('>');
}

// IC8TEM-Claude (22/12, voci 642 e 643, registri di IK0NHT e di IC8TEM): vero se la parola i di una riga tardiva (w: le tre
// parole di lateNorm) al suo posto non è un nominativo. Il filtro anti-falsi cerca negli elenchi ogni nominativo della riga;
// guardava però la terza parola invece della seconda e buttava come «formato» i CQ direzionali («CQ DX MI7XHT IO64»), le
// righe doppie delle DXpedition («SP2LQR RR73; SP9IML <...> -06») e gli scambi dei contest («K1ABC W9XYZ 3A EMA»).
// Dopo «CQ DX», «RR73;» e «TU;» la terza parola deve essere un nominativo.
// «CQ 253 ...» si scarta ancora: su 770.000 righe del decoder principale ce n'è una sola («CQ 250 W1AW/1»), e le due tardive
// dei registri erano false («CQ 253 TI8AGV JK77», «CQ 018 RA9UFJ NI33»: RA9UFJ era lì davvero, ma chiamava «CQ RA9UFJ NO33»).
inline bool notACallsign (QStringList const& w, int i)
{
  static QRegularExpression const direction {R"(^[A-Z]{1,4}$)"};
  static QRegularExpression const third {
    R"(^([A-R]{2}\d\d|R?[+-]\d\d|RR73|RRR|73|[A-Z]{1,4}|\d{1,2}[A-F]|5[2-9]9|5[2-9]\d{4})$)"};   // le ultime tre: Field Day, RTTY, VHF europei
  auto const x = w.value (i);
  if (!i) return x == QLatin1String ("CQ") || x == QLatin1String ("QRZ") || x == QLatin1String ("DE") || x == QLatin1String ("TU;");
  bool const callIsThird = w.size () > 2 && (w[1] == QLatin1String ("RR73;")
                                             || (w[0] == QLatin1String ("CQ") && direction.match (w[1]).hasMatch ()));
  if (i == 1) return callIsThird;
  return !callIsThird && w[0] != QLatin1String ("TU;") && third.match (x).hasMatch ();
}

// IC8TEM-Claude (31/12, voci 910 e 916, IC8TEM: «messaggi al limite … riga grigia con «?», mai nelle risposte automatiche ne' a
// PSK Reporter»; «righe false in piu' accettate: nessuna»): riga al limite del passaggio a fase seguita (voce 888): «?» nella
// colonna 37 del messaggio e nessuna sigla a priori (quelle «a1 ?» ci sono da sempre e restano come sono), oppure «? a7» del
// confronto coi CQ recenti (voce 915): nella fase tardiva la a7 della beta8 non c'e', e MSHV non scrive «?»
inline bool atLimit (QString const& line)
{
  static QRegularExpression const re {R"(^\d{6}\s+-?\d+\s+-?[\d.]+\s+\d+\s+[~+]\s+(\S.*\S)\s+\?\s*(?:a[07]\s*)?(\(L\))?\s*$)"};   // a0: voce 914; a7: voce 915
  return re.match (line.trimmed ()).hasMatch ();
}

// IC8TEM-Claude (31/12, voce 914): riga «a0» = il segnale sulla frequenza RX confrontato con le risposte possibili del DX
// (lib/ft8/nbm_ft8_dxlist.f90). Il messaggio viene da un elenco chiuso, coi nominativi miei e del DX: la forma non serve
inline bool dxCompared (QString const& line)
{
  static QRegularExpression const re {R"(\sa0\s*(\(L\))?\s*$)"};
  return re.match (line).hasMatch ();
}

// voce 763: riga con la sigla «d», trovata togliendo la deriva di frequenza
inline bool driftRecovered (QString const& line)
{
  static QRegularExpression const re {R"(\sd\s*(\(L\))?\s*$)"};
  return re.match (line).hasMatch ();
}

// il messaggio al limite si mostra solo se ha la forma di tutti i giorni: due nominativi senza barra (o CQ e uno) e locatore,
// rapporto, RR73, RRR o 73. Le parole che il rumore sceglie hanno spesso «R JL97», «/P» o il CQ direzionale. Nominativi
// conosciuti e locatore nel paese giusto li guarda nbmLateIngest
inline bool atLimitShape (QString const& message)
{
  static QRegularExpression const re {
    R"(^(?:CQ|[A-Z0-9]*\d[A-Z0-9]*) [A-Z0-9]*\d[A-Z0-9]*[A-Z] (?:[A-R]{2}\d\d|R?[+-]\d\d|RR73|RRR|73)$)"};
  return re.match (message.simplified ()).hasMatch ();
}

// IC8TEM-Claude (31/12, voce 891, IC8TEM: «nominativo mai sentito trovato dalla fase tardiva: riga con «?», se il formato e il
// paese sono veri»): la stessa riga col segno «?» nella colonna 37 del messaggio, come quelle al limite; vuota se la riga ha
// gia' una sigla (a1, d, ?) o non ha la forma di tutti i giorni
inline QString asDoubtful (QString const& line)
{
  static QRegularExpression const re {R"(^\d{6}\s+-?\d+\s+-?[\d.]+\s+\d+\s+[~+]\s+(\S.*)$)"};
  auto l = line.trimmed ();
  auto const m = re.match (l);
  int const col = 24 + 36;                 // DecodedText::isLowConfidence, ora con i secondi
  if (!m.hasMatch () || l.size () > col || !atLimitShape (m.captured (1))) return {};
  return l.leftJustified (col) + QLatin1Char ('?');
}

struct BatchCount
{
  int lines {0};   // righe del periodo uscite dalla fonte tardiva
  int known {0};   // di queste, già decodificate (decoder principale, decodifiche anticipate, altre fonti)
};

// conta le righe di una fonte tardiva nel formato del decoder («hhmmss snr dt freq ~ messaggio»), solo del periodo utc
// e, se nfb > nfa, solo quelle fra nfa e nfb Hz: la banda che il decoder principale ha decodificato (revisione: in Hound
// il principale va solo fino a 1000 Hz, con la cascata stretta fino al suo Fmax; il tardivo sempre fino a 4000 Hz, e le
// righe fuori banda sarebbero «non note» anche in un lotto vero)
inline BatchCount countBatch (QStringList const& rawLines, QString const& utc,
                              std::function<bool (QString const&)> const& isKnown, int nfa = 0, int nfb = 0)
{
  static QRegularExpression const re {R"(^(\d{6})\s+(-?\d+)\s+(-?[\d.]+)\s+(\d+)\s+[~+]\s+(.*)$)"};
  BatchCount c;
  for (auto const& raw : rawLines)
    {
      // voce 889: dopo questo segno ci sono solo righe nuove (audio ripulito): contarle farebbe scartare un lotto buono
      if (raw.trimmed () == QLatin1String ("<AudioRipulito>")) break;
      auto const m = re.match (raw.trimmed ());
      if (!m.hasMatch () || m.captured (1) != utc || atLimit (raw)) continue;   // voce 910: quelle al limite non contano
      if (driftRecovered (raw)) continue;   // voce 763: sempre nuove; se scivola il ricevitore sono tante, e il lotto e' buono
      if (nfb > nfa)
        {
          int const f = m.captured (4).toInt ();
          if (f < nfa || f > nfb) continue;
        }
      ++c.lines;
      if (isKnown (lateNorm (m.captured (5)))) ++c.known;
    }
  return c;
}

constexpr int kForeignMinLines = 8;     // sotto le 8 righe il conto non dice niente (banda quasi vuota)
constexpr int kForeignKnownPct = 40;    // 5-17/12: lotti veri almeno 50% (99% sopra il 78%), fantasma 0-29%

// vero se il lotto non viene dall'audio di questo periodo: tante righe e poche già note
inline bool foreignBatch (BatchCount const& c)
{
  return c.lines >= kForeignMinLines && c.known * 100 < kForeignKnownPct * c.lines;
}

// voce 516: vero se la riga tardiva con un nominativo non risolto («<...> DL1ABC -12», gia' passata da lateNorm) e' la
// stessa di una riga mostrata («9A670KC DL1ABC -12»). Un solo «...», al posto di un nominativo (mai di CQ, QRZ, DE)
inline bool sameUnresolved (QString const& late, QString const& shown)
{
  static QString const dots {QStringLiteral ("...")};
  int const at = late.indexOf (dots);
  if (at < 0 || late.indexOf (dots, at + 3) >= 0) return false;
  int const tail = late.size () - at - 3;            // caratteri dopo i puntini
  int const hidden = shown.size () - at - tail;      // caratteri del nominativo nella riga mostrata
  if (late.size () <= 4 || hidden < 3) return false;
  if (shown.leftRef (at) != late.leftRef (at) || shown.rightRef (tail) != late.rightRef (tail)) return false;
  bool digit = false;
  for (int i = at; i < at + hidden; ++i)
    {
      if (shown[i] == QLatin1Char (' ')) return false;
      if (shown[i] >= QLatin1Char ('0') && shown[i] <= QLatin1Char ('9')) digit = true;
    }
  return digit;
}

// voce 516: una riga di registro all'ora con quanto ci mette a partire il processo tardivo (da start () a started ())
struct StartStat
{
  int n {0};
  qint64 sum {0};
  qint64 max {0};
  void add (qint64 ms)
  {
    ++n;
    sum += ms;
    if (ms > max) max = ms;
  }
  QString text () const
  {
    return n ? QStringLiteral ("%1 avvii, media %2 ms, massimo %3 ms").arg (n).arg (sum / n).arg (max)
             : QStringLiteral ("nessun avvio");
  }
};

struct LateHour
{
  StartStat beta8;
  QElapsedTimer beta8Clock;

  // riga da scrivere, vuota se non e' ancora passata un'ora (tempo monotono, in ms) o se non c'e' niente da dire; quando
  // la rende il conto riparte. closing = alla chiusura si scrive anche l'ora incompleta
  QString take (qint64 monoMs, bool closing = false)
  {
    if (since < 0) since = monoMs;
    if (!closing && monoMs - since < 3600 * 1000) return {};
    qint64 const minutes = (monoMs - since) / 60000;
    since = monoMs;
    if (!beta8.n) return {};
    auto const line = QStringLiteral ("ultimi %1 minuti: avvio del processo beta8 %2").arg (minutes).arg (beta8.text ());
    beta8 = {};
    return line;
  }

private:
  qint64 since {-1};
};

// IC8TEM-Claude (19/12, voce 541): argomenti del decoder beta8 della fase tardiva. Senza «-f» jt9 usa
// nrxfreq=1500 (lib/jt9.f90) e la a8 (e in FT4 le a3/a6 entro 50 Hz) cercava il QSO a 1500 Hz invece che alla
// frequenza RX: una «a8 (L)» poteva uscire sulla frequenza sbagliata. Fuori da 200..5000 Hz si lascia 1500.
inline QStringList beta8Args (bool ft4, QString const& myCall, QString const& myGrid, QString const& dxCall,
                              QString const& dxGrid, int rxFreq, QString const& dataDir, QString const& tmpDir,
                              QString const& wav)
{
  QStringList args {ft4 ? "-5" : "-8", "-p", ft4 ? "7.5" : "15", "-d", "3", "-c", myCall, "-G", myGrid.left (4)};
  auto const dx = dxCall.trimmed ();
  auto const dxg = dxGrid.trimmed ();
  if (dx.size () >= 3) args << "-x" << dx;
  if (dxg.size () >= 4) args << "-g" << dxg.left (4);
  if (rxFreq >= 200 && rxFreq <= 5000) args << "-f" << QString::number (rxFreq);
  args << "-r" << dataDir << "-a" << tmpDir << "-t" << tmpDir << wav;
  return args;
}

// IC8TEM-Claude (30/12, voci 888, 909 e 911, IC8TEM: «fino al 25% di CPU in piu' sui PC veloci, niente in piu' sui PC vecchi»):
// secondi al massimo per il passaggio a fase seguita in coda alla beta8 tardiva, 0 = non si fa. Solo FT8, con almeno 4
// thread, decodifica finale svelta e l'ultima beta8 finita in meno di 6 s (lastBeta8Ms: 0 = ancora nessuna, si aspetta).
// La beta8 tardiva costa circa 4 s di CPU a periodo in banda affollata: 1 s al massimo e' il 25%
inline double phaseSeconds (bool ft4, int threads, qint64 finalMs, qint64 lastBeta8Ms)
{
  if (ft4 || threads < 4 || finalMs > 2500 || lastBeta8Ms <= 0 || lastBeta8Ms > 6000) return 0.;
  return 1.;
}

// IC8TEM-Claude (31/12, voce 763, IC8TEM: «QO-100, prima si stima e si toglie la deriva di frequenza»): vero se in coda al passaggio
// della 888, e nel suo stesso secondo, si cercano su tutta la banda i segnali che scivolano. Come il recupero vicino alla
// frequenza RX: casella «Recupero drift» accesa (spenta di serie) e solo da 144 MHz; in HF non costa niente
inline bool wideDrift (double phase, bool driftRecovery, qint64 periodHz)
{
  return phase > 0. && driftRecovery && periodHz >= 144000000;
}

// IC8TEM-Claude (31/12, voce 889, IC8TEM: «Sì, mettila»): vero se il decoder principale deve lasciare l'audio ripulito alla
// fase tardiva: solo dal vivo, in FT8 multithread (gli altri decoder non ce l'hanno) e coi PC da almeno 4 thread
inline bool wantsCleanAudio (bool lateOn, bool ft8, bool multithread, bool fromDisk, int threads)
{
  return lateOn && ft8 && multithread && !fromDisk && threads >= 4;
}

// voce 889: vero se 30 s prima di utc (hhmmss, l'ultima voce di freqs) la radio era sulla stessa frequenza. Se quel periodo
// manca (blocchi audio persi) non si sa, quindi no: le stazioni di un'altra banda non vanno cercate qui
inline bool sameFrequency30sAgo (QList<QPair<QString, qint64>> const& freqs)
{
  if (freqs.isEmpty () || freqs.last ().second <= 0) return false;
  auto const t = QTime::fromString (freqs.last ().first, "hhmmss");
  if (!t.isValid ()) return false;
  auto const before = t.addSecs (-30).toString ("hhmmss");   // a mezzanotte gira da solo
  for (int k = freqs.size () - 2; k >= 0; --k)
    if (freqs[k].first == before) return freqs[k].second == freqs.last ().second;
  return false;
}

// IC8TEM-Claude (22/12, voce 522, dal registro di IW2DNI del 19/12): fino a quattro righe a periodo («avviata» e una per
// fonte) anche quando non c'era niente di nuovo. Ora una sola, quella di «avviata», scritta alla partenza: se NBMODES si
// chiude di colpo si vede che la fase tardiva era partita (cosi' si e' trovato il crash di IU1DOF, voce 559). Se era in
// corso o gia' finita senza novita' si capisce dall'ora, coi tempi del periodo prima che la riga porta in coda: tempi e
// righe delle fonti senza novita', e quelle senza esito. La fonte che ha novita' scrive subito la sua riga, come prima.
class PeriodLine
{
public:
  // parte un periodo con queste fonti: la riga da scrivere
  QString begin (QString const& utc, QString const& intro, QStringList const& sources)
  {
    auto const before = outcome ();
    utc_ = utc;
    waiting_ = sources;
    return QStringLiteral ("FASE TARDIVA %1: avviata (%2; %3)%4").arg (utc, intro, sources.join (QStringLiteral (", ")), before);
  }

  // una fonte ha finito: quiet = «5590 ms, 11 righe» se non ha trovato niente di nuovo, vuoto se ha gia' scritto la sua
  // riga. Rende una riga da scrivere solo se il suo periodo e' gia' chiuso
  QString done (QString const& utc, QString const& source, QString const& quiet)
  {
    if (utc != utc_ || !waiting_.removeOne (source))
      return quiet.isEmpty () ? QString {}
                              : QStringLiteral ("FASE TARDIVA %1 (%2): %3, niente di nuovo").arg (utc, source, quiet);
    if (!quiet.isEmpty ()) quiet_ << QStringLiteral ("%1 (%2)").arg (source, quiet);
    return {};
  }

  // esito non ancora scritto: «; prima, 080515: niente di nuovo da MSHV (3721 ms, 9 righe); senza esito beta8». Una
  // volta sola; vuoto se tutte le fonti hanno gia' scritto la loro riga
  QString outcome ()
  {
    QString text;
    if (!quiet_.isEmpty ()) text += QStringLiteral (": niente di nuovo da ") + quiet_.join (QStringLiteral (", "));
    if (!waiting_.isEmpty ()) text += (text.isEmpty () ? QStringLiteral (": ") : QStringLiteral ("; "))
                                + QStringLiteral ("senza esito ") + waiting_.join (QStringLiteral (", "));
    quiet_.clear ();
    waiting_.clear ();
    return text.isEmpty () ? text : QStringLiteral ("; prima, ") + utc_ + text;
  }

private:
  QString utc_;
  QStringList waiting_;
  QStringList quiet_;
};

}}

#endif
