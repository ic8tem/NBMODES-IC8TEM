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

#include <QRegularExpression>
#include <QString>
#include <QStringList>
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
