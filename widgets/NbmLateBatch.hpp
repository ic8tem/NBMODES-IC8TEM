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
#include <functional>

#include "NbmStatoSpie.hpp"   // voce 516: countIsStale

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

// IC8TEM-Claude (23/12, voce 753, trovata col benchmark 750): nel periodo delle 00:00:00 UTC il Decodium interno stampa le
// righe senza l'ora («  -1  0.4 2403 ~  CQ 4I1FCI PK04»: per lui utc 0 vuol dire «non so») e qui, senza le sei cifre, si
// scartavano tutte. Solo per quel periodo l'ora si rimette davanti; negli altri una riga senza ora resta scartata.
inline QStringList withMidnightUtc (QStringList lines, QString const& utc)
{
  if (utc != QLatin1String ("000000")) return lines;
  static QRegularExpression const noTime {R"(^\s*-?\d{1,3}\s+-?\d*\.\d+\s+\d+\s+[~+]\s)"};
  for (auto & l : lines)
    if (noTime.match (l).hasMatch ()) l.prepend (l.startsWith (QLatin1Char (' ')) ? utc : utc + QLatin1Char (' '));
  return lines;
}

// IC8TEM-Claude (23/12, voce 754, benchmark 750: 29 volte su circa 2000 file): il Decodium interno a volte va in errore
// mentre si chiude (0xC0000374, 0xC0000005), dopo aver scritto tutto. «<DecodeFinished>» e' la sua ultima riga: se c'e',
// la decodifica e' completa e l'errore non conta fra i tre di fila che lo spengono.
inline bool decodeCompleted (QStringList const& lines)
{
  for (auto const& l : lines) if (l.startsWith (QLatin1String ("<DecodeFinished>"))) return true;
  return false;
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
      auto const m = re.match (raw.trimmed ());
      if (!m.hasMatch () || m.captured (1) != utc) continue;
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

// IC8TEM-Claude (22/12, voce 516, dal registro di IW2DNI; IC8TEM: «Sì, segnale»): Decodium e' il motore piu' caro della
// fase tardiva e a banda tranquilla trova quasi niente. Parte se il decoder principale ha almeno 10 righe, altrimenti un
// periodo su 4. Con un QSO in corso, la TX abilitata o un DX impostato parte sempre: a banda quasi vuota (6 metri, QO-100)
// la riga tardiva che conta e' proprio la risposta del DX.
// Il periodo su 4 cambia posto a ogni gruppo di quattro: sempre lo stesso resto sarebbe sempre un periodo pari, e chi
// trasmette nei periodi dispari non passerebbe mai da Decodium.
// Registri veri del 7-20/12, senza contare QSO e DX: IW2DNI 532 periodi saltati su 926, 2 righe perse su 19, meta' del
// tempo di Decodium; IC8TEM (banda affollata) 1914 su 16366, 21 righe perse su 1090.
constexpr int kDecodiumMinLines = 10;
constexpr int kDecodiumQuietEvery = 4;
constexpr int kLinesUnknown = -1;

// righe del decoder principale nel periodo appena decodificato: 0 se l'ultima riga contata (statKey, hhmmss) e' di un altro
// periodo; kLinesUnknown se la passata finita non e' quella finale (PC lento: la finale e' in coda, il conto e' a meta')
inline int mainLines (QString const& statKey, QString const& periodKey, int statN, bool finalPass)
{
  if (!finalPass) return kLinesUnknown;
  return nbm::spie::countIsStale (statKey, periodKey) ? 0 : statN;
}

inline bool decodiumDue (int righePrincipale, qint64 indicePeriodo, bool inQso = false)
{
  if (inQso || righePrincipale == kLinesUnknown || righePrincipale >= kDecodiumMinLines) return true;
  return (indicePeriodo + indicePeriodo / kDecodiumQuietEvery) % kDecodiumQuietEvery == 0;
}

// IC8TEM-Claude (22/12, voce 601, IC8TEM: «se dopo 10 passaggi in ft8 vedi che si trovi sotto il 3% di decodifiche medie in
// ft8/ft4, lo abbandoni per la sessione in corso»). Scelta in Decodifica › Motore Decodium (SuperLDPC). NBM/Late/Decodium
// spento, gia' salvato o dalla casella delle Impostazioni, vale «Mai»; NBM/Late/DecodiumAlways vale «Sempre».
enum class DecodiumChoice {Automatic, Always, Never};

inline DecodiumChoice decodiumChoice (bool enabled, bool always)
{
  if (!enabled) return DecodiumChoice::Never;
  return always ? DecodiumChoice::Always : DecodiumChoice::Automatic;
}

constexpr int kTrialPasses = 10;     // passaggi prima di giudicare
constexpr int kTrialMinPct = 3;      // sotto questa quota di righe solo sue si spegne fino alla chiusura

// Rendimento di Decodium nella sessione, FT8 e FT4 insieme: righe trovate solo da lui su tutte le righe degli stessi periodi
// (decoder principale piu' fase tardiva). Un periodo senza nessuna riga non e' un passaggio: non dice niente su di lui.
// Registri veri del 7-20/12: si spegne in tutte le 39 sessioni con almeno 10 passaggi, quasi sempre al decimo.
struct DecodiumTrial
{
  int passes {0};
  int own {0};       // righe solo sue
  int lines {0};     // tutte le righe dei periodi contati
  bool off {false};

  // parte la fase tardiva di un periodo (utc = hhmmss) con le righe del decoder principale (anche kLinesUnknown)
  void begin (QString const& utc, int mainLines)
  {
    utc_ = utc;
    main_ = mainLines;
    others_ = 0;
  }

  // righe nuove di un'altra fonte tardiva nello stesso periodo
  void other (QString const& utc, int n) {if (utc == utc_ && n > 0) others_ += n;}

  // il conto del principale passa a un altro periodo: n e' quello intero del periodo utc. Serve quando la fase tardiva e'
  // partita dopo una passata anticipata (PC lento) e Decodium finisce a periodo nuovo gia' cominciato
  void mainDone (QString const& utc, int n) {if (utc == utc_ && main_ == kLinesUnknown) main_ = n;}

  // Decodium ha finito bene il periodo con ownLines righe solo sue; mainNow = righe del principale adesso, per il conto che
  // alla partenza non era completo. Vero se si spegne con questo passaggio
  bool pass (QString const& utc, int ownLines, int mainNow = kLinesUnknown)
  {
    if (off || utc != utc_ || ownLines < 0) return false;
    int const main = main_ != kLinesUnknown ? main_ : mainNow;
    utc_.clear ();                             // un passaggio per periodo
    if (main == kLinesUnknown) return false;   // quante righe c'erano non si sa: non si giudica
    int const all = main + others_ + ownLines;
    if (all <= 0) return false;
    ++passes;
    own += ownLines;
    lines += all;
    off = passes >= kTrialPasses && own * 100 < kTrialMinPct * lines;
    return off;
  }

  double percent () const {return lines ? 100. * own / lines : 0.;}

private:
  QString utc_;
  int main_ {kLinesUnknown};
  int others_ {0};
};

// IC8TEM-Claude (22/12, voce 602, IC8TEM: «puoi disabilitarlo per 4 periodi e poi farlo partire dopo»): sui PC lenti (2 core
// o 4 GB, oppure finestra apparsa dopo piu' di 15 s) Decodium salta i primi 4 periodi. Non lo si carica insieme al programma,
// ma il suo primo avvio legge dal disco 150 MB di DLL: nei registri veri dura in mediana 0,9 s piu' dei seguenti, oltre 1 s
// in 14 sessioni su 34 e fino a 24 s, mentre il log dell'operatore si sta ancora leggendo.
constexpr int kStartPausePeriods = 4;
constexpr qint64 kSlowStartMs = 15000;

inline int decodiumStartPause (bool weakPc, qint64 startupMs)
{
  return weakPc || startupMs > kSlowStartMs ? kStartPausePeriods : 0;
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

// voce 516: una riga di registro all'ora, con i periodi in cui Decodium e' stato saltato e quanto ci mettono a partire i
// due processi tardivi (da start () a started ())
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
  int decodiumRun {0};
  int decodiumSkipped {0};
  StartStat beta8;
  StartStat decodium;
  QElapsedTimer beta8Clock;
  QElapsedTimer decodiumClock;

  // riga da scrivere, vuota se non e' ancora passata un'ora (tempo monotono, in ms) o se non c'e' niente da dire; quando
  // la rende il conto riparte. closing = alla chiusura si scrive anche l'ora incompleta
  QString take (qint64 monoMs, bool closing = false)
  {
    if (since < 0) since = monoMs;
    if (!closing && monoMs - since < 3600 * 1000) return {};
    qint64 const minutes = (monoMs - since) / 60000;
    since = monoMs;
    if (!beta8.n && !decodium.n && !decodiumRun && !decodiumSkipped) return {};
    auto const line = QStringLiteral ("ultimi %1 minuti: Decodium avviato in %2 periodi, saltato in %3 (meno di %4 righe, "
                                      "nessun QSO); avvio dei processi: beta8 %5; Decodium %6")
      .arg (minutes).arg (decodiumRun).arg (decodiumSkipped).arg (kDecodiumMinLines).arg (beta8.text (), decodium.text ());
    decodiumRun = decodiumSkipped = 0;
    beta8 = {};
    decodium = {};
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

  // esito non ancora scritto: «; prima, 080515: niente di nuovo da MSHV (3721 ms, 9 righe); senza esito Decodium». Una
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
