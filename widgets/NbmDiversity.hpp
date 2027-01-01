// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 450, IV3DXW: «combinare più ricevitori»; IC8TEM: «Strada 1 subito», «Solo per
// KiwiSDR/remoti»): regole pure del doppio ascolto SDR + radio, senza Qt Widgets, provate da
// tests/unit/common/test_nbm_diversity.cpp.
//  - remoteSource / isLocalHost: il secondo canale viene da un ricevitore lontano (KiwiSDR, SpyServer, rtl_tcp, TCI o
//    SDRangel su un host che non e' questo PC ne' la rete di casa)?
//  - blockAuto: una riga «solo S» di un ricevitore lontano non fa partire risposte automatiche (W&P, risposta al CQ,
//    funzioni Wait); il clic dell'operatore resta sempre libero; le righe della radio (R, S+R) non si toccano.
//  - Ledger: contatori S+R, solo S e solo R per periodo, per banda e per blocchi di 15 minuti (00, 15, 30, 45), con la
//    differenza di dB S-R sulle righe sentite da tutti e due. Serve a IV3DXW per confrontare due antenne a blocchi.
#ifndef NBM_DIVERSITY_HPP
#define NBM_DIVERSITY_HPP

#include <QHash>
#include <QHostAddress>
#include <QMap>
#include <QRegularExpression>
#include <QSet>
#include <QStringList>
#include <QString>
#include <QVector>
#include <QtGlobal>
#include <algorithm>
#include <cstdlib>
#include <map>
#include "nbm_dual_listen.hpp"

namespace nbm
{
  namespace diversity
  {
    // --- sorgente lontana -----------------------------------------------------------------------------------------

    // «host:porta», «ws://host:porta/…», «[::1]:5555», «host» -> host (senza porta, senza parentesi, minuscolo)
    inline QString hostOf (QString text)
    {
      text = text.trimmed ();
      int const sp = text.indexOf (QLatin1Char (' '));
      if (sp >= 0) text = text.left (sp);
      int const scheme = text.indexOf (QStringLiteral ("://"));
      if (scheme >= 0) text = text.mid (scheme + 3);
      int const slash = text.indexOf (QLatin1Char ('/'));
      if (slash >= 0) text = text.left (slash);
      int const hash = text.indexOf (QLatin1Char ('#'));   // TCI «host:porta#2»
      if (hash >= 0) text = text.left (hash);
      int const at = text.lastIndexOf (QLatin1Char ('@'));
      if (at >= 0) text = text.mid (at + 1);
      if (text.startsWith (QLatin1Char ('[')))
        {
          int const close = text.indexOf (QLatin1Char (']'));
          return (close > 0 ? text.mid (1, close - 1) : text.mid (1)).toLower ();
        }
      if (text.count (QLatin1Char (':')) == 1) text = text.left (text.indexOf (QLatin1Char (':')));
      return text.toLower ();
    }

    // Locale = questo PC o la rete di casa. Nessuna ricerca DNS (bloccherebbe): un nome senza punti («raspberrypi»)
    // o che finisce in .local/.lan/.home/.internal/.localdomain e' di casa; un nome con dominio pubblico no.
    // Host vuoto = indirizzo predefinito della sorgente (127.0.0.1): locale.
    inline bool isLocalHost (QString const& hostText)
    {
      auto const host = hostOf (hostText);
      if (host.isEmpty () || host == QLatin1String ("localhost")) return true;
      QHostAddress a;
      if (a.setAddress (host))
        {
          if (a.isLoopback ()) return true;
          if (a.protocol () == QAbstractSocket::IPv4Protocol)
            {
              quint32 const v = a.toIPv4Address ();
              return (v >> 24) == 10                       // 10.0.0.0/8
                || (v >> 20) == ((172u << 4) | 1u)          // 172.16.0.0/12
                || (v >> 16) == ((192u << 8) | 168u)        // 192.168.0.0/16
                || (v >> 16) == ((169u << 8) | 254u);       // 169.254.0.0/16
            }
          auto const b = a.toIPv6Address ();
          if (a.isEqual (QHostAddress {QStringLiteral ("::1")})) return true;
          if (b[0] == 0xfe && (b[1] & 0xc0) == 0x80) return true;   // fe80::/10
          if ((b[0] & 0xfe) == 0xfc) return true;                    // fc00::/7
          return false;
        }
      if (!host.contains (QLatin1Char ('.'))) return true;
      for (auto const* suffix : {".local", ".lan", ".home", ".internal", ".localdomain", ".home.arpa"})
        if (host.endsWith (QLatin1String (suffix))) return true;
      return false;
    }

    // IC8TEM (16/12): «kiwisdr, kiwisdr-audio, spyserver, e rtl_tcp/TCI solo se l'host non è locale». SDRangel come
    // rtl_tcp (l'I/Q arriva dalla sua API di rete). Le altre sorgenti (file, ExtIO, SDRplay, IC-7610, I/Q da scheda
    // audio) sono collegate a questo PC.
    inline bool remoteSource (QString const& backend, QString const& host)
    {
      auto const b = backend.trimmed ().toLower ();
      if (b == QLatin1String ("kiwisdr") || b == QLatin1String ("kiwisdr-audio") || b == QLatin1String ("spyserver"))
        return true;
      if (b == QLatin1String ("rtl_tcp") || b == QLatin1String ("tci") || b == QLatin1String ("sdrangel"))
        return !isLocalHost (host);
      return false;
    }

    // --- freno delle risposte automatiche ------------------------------------------------------------------------

    enum class Kind {Radio, Both, SdrOnly};   // riga della radio (R), sentita da tutti e due (S+R), solo dell'SDR (S)

    // vero = la riga non deve far partire risposte automatiche. Solo righe «solo S» di un ricevitore lontano e solo
    // per l'automatico: il clic dell'operatore non si ferma mai, le righe della radio nemmeno.
    inline bool blockAuto (bool remoteSecond, Kind kind, bool automatic)
    {
      return remoteSecond && kind == Kind::SdrOnly && automatic;
    }

    // --- tempi ----------------------------------------------------------------------------------------------------

    qint64 constexpr kBlockMs = 15 * 60 * 1000;   // blocchi di 15 minuti: 00, 15, 30, 45

    // «hhmmss» della riga -> ms dall'epoca, nel giorno piu' vicino a nowMs (mezzanotte); -1 se non e' un orario
    inline qint64 lineMs (qint64 nowMs, QString const& hhmmss)
    {
      auto const t = hhmmss.trimmed ().left (6);
      bool ok = false;
      int const v = t.toInt (&ok);
      if (!ok || t.size () != 6) return -1;
      int const h = v / 10000, m = v / 100 % 100, s = v % 100;
      if (h > 23 || m > 59 || s > 59) return -1;
      qint64 const day = 86400000;
      qint64 ms = nowMs - nowMs % day + (h * 3600 + m * 60 + s) * qint64 (1000);
      if (ms - nowMs > day / 2) ms -= day;
      else if (nowMs - ms > day / 2) ms += day;
      return ms;
    }

    // indice del periodo di una riga. L'orario delle righe e' in secondi interi: in FT4 il periodo delle 12:00:07,5 si
    // scrive 120007, quindi si arrotonda in su di 999 ms (12:00:07 -> periodo 1, non 0). Un ping MSK144 a 12:00:14
    // resta nel periodo 0 (14999 < 15000).
    inline qint64 periodIndex (qint64 ms, qint64 periodMs)
    {
      if (ms < 0 || periodMs <= 0) return -1;
      return (ms + 999) / periodMs;
    }

    // IC8TEM-Claude (17/12, voce 457, verifica 451 punto 7: «un errore di calcolo falsa i contatori S+R / solo S / solo
    // R»): un periodo dell'SDR conta come «decodificato» solo se e' quasi intero, almeno l'80 %. I campioni sono a
    // 12 kHz e il periodo in ms: 12 campioni al ms, quindi samples >= periodMs * 12 * 0,8. Prima il confronto era
    // sbagliato di un fattore 1000 (bastavano 144 campioni in FT8) e ogni periodo passava, anche quello di un KiwiSDR
    // ricollegato a 12 s: le righe della radio diventavano «solo R».
    inline bool sdrPeriodComplete (qint64 samples12k, qint64 periodMs)
    {
      if (samples12k <= 0 || periodMs <= 0) return false;
      return samples12k * 10 >= periodMs * 12 * 8;
    }

    // IC8TEM-Claude (17/12, voce 457, verifica 451 R2-5): valori letti dalle impostazioni da rileggere (mai letti, scaduti,
    // o l'orologio del PC tornato indietro)
    inline bool cacheStale (qint64 nowMs, qint64 lastMs, qint64 ttlMs)
    {
      return lastMs <= 0 || nowMs < lastMs || nowMs - lastMs >= ttlMs;
    }

    // --- contatori ------------------------------------------------------------------------------------------------

    struct Tally
    {
      int both {0}, sdrOnly {0}, radioOnly {0};
      int dbN {0};          // righe S+R con il dB di tutti e due
      int dbSum {0};        // somma di (dB SDR - dB radio)
      int sdrBetter {0}, radioBetter {0};
      Tally& operator+= (Tally const& o)
      {
        both += o.both; sdrOnly += o.sdrOnly; radioOnly += o.radioOnly;
        dbN += o.dbN; dbSum += o.dbSum; sdrBetter += o.sdrBetter; radioBetter += o.radioBetter;
        return *this;
      }
      int total () const {return both + sdrOnly + radioOnly;}
      bool empty () const {return total () == 0;}
      double meanDiff () const {return dbN > 0 ? double (dbSum) / dbN : 0.0;}
    };

    struct RadioLine
    {
      QString hms, msg;     // come a video: per il segno «R» a scelta
      int db {0};
      bool matched {false};
    };

    struct ClosedPeriod
    {
      qint64 index {-1};
      qint64 startMs {0};
      QString band;
      Tally tally;
      bool sdrDecoded {false};       // il secondo canale ha decodificato il periodo
      QVector<RadioLine> radioOnly;  // righe solo R (per il segno a scelta)
    };

    struct BlockSummary
    {
      qint64 startMs {0};
      QMap<QString, Tally> byBand;
    };

    struct FlushResult
    {
      QVector<ClosedPeriod> periods;
      QVector<BlockSummary> blocks;  // blocchi di 15 minuti finiti
    };

    struct BothHit
    {
      bool found {false};
      int radioDb {0};
      QString hms, msg;              // riga della radio, per il segno S+R
    };

    // voce 771: riga gia' data come «solo S» che la radio ha trovato dopo: a video il suo [S] diventa [S+R]
    struct LateHit
    {
      bool found {false};
      int sdrDb {0};
      QString hms, msg;              // riga dell'SDR, come a video
    };

    class Ledger
    {
    public:
      // cambio di modo (FT8 15 s, FT4 7,5 s, MSK144 15/30 s): i periodi gia' finiti si chiudono col passo vecchio,
      // quello in corso (a meta') si scarta senza contarlo. Le righe del modo vecchio che arrivano dopo cadono prima
      // della chiusura e si scartano anche loro (revisione 16/12, punti 1 e 10)
      FlushResult setPeriodMs (qint64 periodMs, qint64 nowMs)
      {
        if (periodMs == periodMs_ || periodMs <= 0) return {};
        FlushResult r;
        qint64 const now = periodIndex (nowMs, periodMs_);
        while (!open_.empty () && open_.begin ()->first < now) close (open_.begin (), r);
        if (now >= 0) closedUntilMs_ = std::max (closedUntilMs_, (now + 1) * periodMs_);
        for (auto const& o : open_) closedUntilMs_ = std::max (closedUntilMs_, (o.first + 1) * periodMs_);
        open_.clear ();
        periodMs_ = periodMs;
        decoded_.clear ();
        return r;
      }
      qint64 periodMs () const {return periodMs_;}

      // riga della radio (anche della fase tardiva); chiave = nbm::dual::key del messaggio. Se l'SDR aveva gia' dato
      // la stessa riga come «solo S» (la radio l'ha trovata dopo, nella fase tardiva), diventa S+R (revisione, punto 4)
      LateHit noteRadio (qint64 lineMsUtc, QString const& band, QString const& key, QString const& hms,
                         QString const& msg, int db)
      {
        LateHit late;
        auto * p = rec (lineMsUtc, band);
        if (!p) return late;
        if (p->radio.size () >= kMaxRadio || p->radio.contains (key)) return late;
        RadioLine line {hms, msg, db, false};
        qint64 const idx = periodIndex (lineMsUtc, periodMs_);
        for (qint64 i : {idx, idx - 1, idx + 1})
          {
            auto it = open_.find (i);
            if (it == open_.end ()) continue;
            auto s = it->second.sdrOnly.find (key);
            if (s == it->second.sdrOnly.end ()) continue;
            auto& t = it->second.tally;
            --t.sdrOnly;
            addBoth (t, s->db, db);
            late = {true, s->db, s->hms, s->msg};
            it->second.sdrOnly.erase (s);
            line.matched = true;
            break;
          }
        p->radio.insert (key, line);
        return late;
      }

      // riga dell'SDR gia' riconosciuta S+R (regole del doppio ascolto): si cerca la riga della radio nello stesso
      // periodo o in quello accanto, per il dB e per il segno. Una riga ripetuta nello stesso periodo (piu' ping
      // MSK144 dello stesso messaggio) si conta una volta sola, come fa la radio (revisione, punto 3)
      BothHit noteBoth (qint64 lineMsUtc, QString const& band, QString const& key, int sdrDb)
      {
        BothHit hit;
        auto * p = rec (lineMsUtc, band);
        if (!p || !firstSdr (*p, key)) return hit;
        qint64 const idx = periodIndex (lineMsUtc, periodMs_);
        for (qint64 i : {idx, idx - 1, idx + 1})
          {
            auto it = open_.find (i);
            if (it == open_.end ()) continue;
            auto r = it->second.radio.find (key);
            if (r == it->second.radio.end () || r->matched) continue;
            r->matched = true;
            hit = {true, r->db, r->hms, r->msg};
            addBoth (it->second.tally, sdrDb, r->db);
            return hit;
          }
        // riga della radio non trovata (annotata in un periodo gia' chiuso): si conta senza dB
        ++p->tally.both;
        return hit;
      }

      // hms e msg: la riga come sta a video, per cambiarle il segno se la radio la trova dopo (voce 771)
      void noteSdrOnly (qint64 lineMsUtc, QString const& band, QString const& key, int sdrDb,
                        QString const& hms = {}, QString const& msg = {})
      {
        auto * p = rec (lineMsUtc, band);
        if (!p || !firstSdr (*p, key)) return;
        ++p->tally.sdrOnly;
        if (p->sdrOnly.size () < kMaxRadio) p->sdrOnly.insert (key, {hms, msg, sdrDb, false});
      }

      // il secondo canale ha mandato il periodo intero al decoder (non saltato per la TX, almeno l'80% dell'audio):
      // solo allora le righe della radio senza la gemella dell'SDR di quel periodo contano come «solo R». Se l'SDR
      // non arriva o arriva a pezzi, nessun «solo R» gonfiato (revisione, punto 2: solo il periodo esatto)
      void noteSdrDecoded (qint64 periodStartMs, QString const& band)
      {
        qint64 const idx = periodIndex (periodStartMs, periodMs_);
        if (idx < 0) return;
        if (!rec (periodStartMs, band)) return;   // il periodo esiste anche senza righe: il blocco di 15 minuti lo conta
        if (!decoded_.contains (idx)) decoded_.append (idx);
        while (decoded_.size () > 16) decoded_.removeFirst ();
      }

      // chiude i periodi finiti da almeno 2 periodi (le righe tardive e quelle dell'SDR in attesa arrivano entro
      // 12-20 s); conta i «solo R» e i blocchi di 15 minuti finiti
      FlushResult flush (qint64 nowMs)
      {
        FlushResult r;
        qint64 const now = periodIndex (nowMs, periodMs_);
        while (!open_.empty () && open_.begin ()->first < now - 2)
          close (open_.begin (), r);
        return r;
      }

      FlushResult closeAll ()
      {
        FlushResult r;
        while (!open_.empty ()) close (open_.begin (), r);
        return r;
      }

      // blocco di 15 minuti in corso (periodi gia' chiusi), per banda
      QMap<QString, Tally> const& currentBlock () const {return block_;}
      qint64 currentBlockStartMs () const {return blockIdx_ >= 0 ? blockIdx_ * kBlockMs : -1;}
      BlockSummary const& lastBlock () const {return last_;}
      QMap<QString, Tally> const& totals () const {return totals_;}

    private:
      struct Rec
      {
        qint64 startMs {0};
        QString band;
        Tally tally;
        QHash<QString, RadioLine> radio;
        QHash<QString, RadioLine> sdrOnly;   // righe «solo S» col loro dB (diventano S+R se la radio le trova dopo)
        QSet<QString> sdrKeys;           // righe dell'SDR gia' contate in questo periodo
      };
      static int constexpr kMaxRadio = 500;
      static int constexpr kMaxOpen = 64;

      static void addBoth (Tally& t, int sdrDb, int radioDb)
      {
        ++t.both;
        ++t.dbN;
        t.dbSum += sdrDb - radioDb;
        if (sdrDb > radioDb) ++t.sdrBetter;
        else if (sdrDb < radioDb) ++t.radioBetter;
      }

      static bool firstSdr (Rec& p, QString const& key)
      {
        if (p.sdrKeys.contains (key)) return false;
        if (p.sdrKeys.size () < kMaxRadio) p.sdrKeys.insert (key);
        return true;
      }

      // periodo aperto (creato se serve). Un periodo gia' chiuso non rinasce: una riga che arriva dopo la chiusura
      // si scarta, altrimenti sarebbe contata due volte e il blocco di 15 minuti tornerebbe indietro (revisione, punto 1)
      Rec * rec (qint64 ms, QString const& band)
      {
        qint64 const idx = periodIndex (ms, periodMs_);
        if (idx < 0 || idx * periodMs_ < closedUntilMs_) return nullptr;
        auto it = open_.find (idx);
        if (it == open_.end ())
          {
            if (int (open_.size ()) >= kMaxOpen) return nullptr;   // orologio impazzito: niente crescita
            it = open_.emplace (idx, Rec {idx * periodMs_, band, {}, {}, {}, {}}).first;
          }
        if (it->second.band.isEmpty ()) it->second.band = band;
        return &it->second;
      }

      void close (std::map<qint64, Rec>::iterator it, FlushResult& r)
      {
        ClosedPeriod c;
        c.index = it->first;
        c.startMs = it->second.startMs;
        c.band = it->second.band;
        c.tally = it->second.tally;
        c.sdrDecoded = decoded_.contains (c.index);
        if (c.sdrDecoded)
          for (auto const& l : it->second.radio)
            if (!l.matched)
              {
                ++c.tally.radioOnly;
                c.radioOnly.append (l);
              }
        closedUntilMs_ = std::max (closedUntilMs_, (c.index + 1) * periodMs_);
        open_.erase (it);
        // periodi senza SDR (canale fermo, modo non gestito) e senza righe dell'SDR: non entrano nei contatori
        if (!c.sdrDecoded && c.tally.both == 0 && c.tally.sdrOnly == 0) return;
        qint64 const b = std::max (c.startMs / kBlockMs, blockIdx_);   // il blocco non torna mai indietro
        if (blockIdx_ >= 0 && b != blockIdx_)
          {
            last_ = {blockIdx_ * kBlockMs, block_};
            r.blocks.append (last_);
            block_.clear ();
          }
        blockIdx_ = b;
        block_[c.band] += c.tally;
        totals_[c.band] += c.tally;
        r.periods.append (c);
      }

      qint64 periodMs_ {15000};
      qint64 closedUntilMs_ {-1};   // fine dell'ultimo periodo chiuso
      std::map<qint64, Rec> open_;
      QVector<qint64> decoded_;
      qint64 blockIdx_ {-1};
      QMap<QString, Tally> block_, totals_;
      BlockSummary last_;
    };

    // percentuale di una parte sul totale (S+R + solo S + solo R), intera
    inline int percent (int part, Tally const& t)
    {
      return t.total () > 0 ? int (100.0 * part / t.total () + 0.5) : 0;
    }

    // segno a scelta sulla riga della radio: «S+R», «S+R, S +3 dB» se l'SDR l'ha sentita 3 dB meglio, «R» se solo la radio
    inline QString bothMark (int radioDb, int sdrDb)
    {
      int const d = sdrDb - radioDb;
      if (d > 0) return QStringLiteral ("S+R, S +%1 dB").arg (d);
      return QStringLiteral ("S+R");
    }

    // --- risposte di altri programmi via UDP ------------------------------------------------------------------------
    // IC8TEM-Claude (16/12, voce 450, IC8TEM: «Segnale remoto nell'UDP»): le righe «solo S» di un ricevitore lontano
    // continuano ad andare agli altri programmi (spot e mappe). Il protocollo UDP di WSJT-X non ha un campo compatibile
    // per dire «riga di un ricevitore lontano» (off_air vuol dire WAV riascoltato: GridTracker e JTAlert scarterebbero
    // gli spot), quindi il formato non cambia: si ferma la risposta quando arriva. Reply su una di quelle righe (stessa
    // ora e stesso messaggio, che la radio non ha sentito); Free Text o Configure (DX call) verso una stazione che negli
    // ultimi 3 minuti ha trasmesso solo in quelle righe e che la radio non ha sentito negli ultimi 15.

    // nominativi di una riga: parole con lettere e cifre che non sono un locatore, un rapporto o «RR73»
    inline QStringList callsOf (QString const& msg)
    {
      static QRegularExpression const grid {QStringLiteral ("^[A-R]{2}[0-9]{2}([A-X]{2})?$")};
      static QRegularExpression const call {QStringLiteral ("^[A-Z0-9]*[0-9][A-Z0-9]*$")};
      static QRegularExpression const report {QStringLiteral ("^R?[+-][0-9]+$")};
      QStringList out;
      for (auto const& word : msg.simplified ().toUpper ().split (QLatin1Char (' '), Qt::SkipEmptyParts))
        {
          auto const b = nbm::dual::baseCall (word);
          if (b.size () < 3 || b.size () > 11 || !call.match (b).hasMatch () || grid.match (b).hasMatch ()
              || report.match (word).hasMatch () || b == QLatin1String ("RR73")) continue;
          bool letter = false;
          for (auto const c : b) letter = letter || c.isLetter ();
          if (letter && !out.contains (b)) out << b;
        }
      return out;
    }

    // chi trasmette la riga (nominativo base), vuoto se non si capisce. «A B …»: B. «CQ [DX|NA|POTA…] B [locatore]»,
    // «QRZ B», «DE B»: l'ultima parola che non e' un locatore (come nbm::dual::fromMe). Serve a non confondere il DX
    // sentito solo dall'SDR con chi lo chiama e si sente dalla radio (revisione 16/12, punto 2)
    inline QString senderOf (QString const& msg)
    {
      static QRegularExpression const grid {QStringLiteral ("^[A-R]{2}[0-9]{2}([A-X]{2})?$")};
      auto const w = msg.simplified ().toUpper ().split (QLatin1Char (' '), Qt::SkipEmptyParts);
      if (w.size () < 2) return {};
      QString word = w[1];
      if (w[0] == QLatin1String ("CQ") || w[0] == QLatin1String ("QRZ") || w[0] == QLatin1String ("DE"))
        {
          word.clear ();
          for (int i = w.size () - 1; i >= 1 && word.isEmpty (); --i)
            if (!grid.match (w[i]).hasMatch ()) word = w[i];
        }
      auto const c = callsOf (word);
      return c.isEmpty () ? QString {} : c.first ();
    }

    class RemoteGuard
    {
    public:
      static qint64 constexpr kKeepMs = 3 * 60 * 1000;    // stazioni «solo S» recenti: ultimi 3 minuti
      static qint64 constexpr kReplyMs = 15 * 60 * 1000;  // righe ricordate 15 minuti (anche quelle ripetute col Replay)
      static int constexpr kMaxLines = 2000;
      static int constexpr kMaxRadio = 20000;

      void noteSdrOnly (qint64 ms, QString const& msg)
      {
        if (ms < 0) return;
        if (sOnly_.size () >= kMaxLines) sOnly_.remove (0, kMaxLines / 4);
        sOnly_.append ({ms, nbm::dual::key (msg), senderOf (msg)});
        autoPrune (ms);
      }

      // riga della radio: la chiave (per il Reply) e chi la trasmette (per Free Text e Configure)
      void noteRadio (qint64 ms, QString const& msg)
      {
        if (ms < 0) return;
        if (radioKeys_.size () >= kMaxRadio || radioCalls_.size () >= kMaxRadio) prune (ms, kKeepMs);
        auto& k = radioKeys_[nbm::dual::key (msg)];
        k = std::max (k, ms);
        auto const s = senderOf (msg);
        if (!s.isEmpty ())
          {
            auto& c = radioCalls_[s];
            c = std::max (c, ms);
          }
        autoPrune (ms);
      }

      bool active () const {return !sOnly_.isEmpty ();}

      // Reply: hms = ora della riga come la manda l'altro programma (hhmmss, hhmm nei modi da un minuto o piu')
      bool blockReply (qint64 nowMs, QString const& hms, QString const& msg) const
      {
        if (sOnly_.isEmpty ()) return false;
        auto const h = hms.trimmed ();
        bool const minute = h.size () == 4;
        qint64 const t = lineMs (nowMs, minute ? h + QStringLiteral ("00") : h);
        if (t < 0) return false;
        qint64 const span = minute ? 60000 : 1000;   // ore in secondi interi o in minuti
        auto const k = nbm::dual::key (msg);
        Line const* hit = nullptr;
        for (auto const& l : sOnly_)
          if (l.ms >= t && l.ms < t + span && l.key == k) hit = &l;
        if (!hit) return false;
        // la radio ha la stessa riga (fase tardiva, orologi un po' diversi): la risposta e' alla riga della radio
        auto const r = radioKeys_.constFind (k);
        if (r != radioKeys_.constEnd () && std::llabs (r.value () - t) <= 30000) return false;
        // la radio sente quella stazione adesso (ultimi 3 minuti), anche con un'altra riga: risposta libera
        return !heardByRadio (nowMs, hit->sender, kKeepMs);
      }

      // la stazione (nominativo base) ha trasmesso negli ultimi 3 minuti solo in righe «solo S» lontane e la radio non
      // l'ha sentita negli ultimi 15
      bool remoteOnlyCall (qint64 nowMs, QString const& call) const
      {
        if (sOnly_.isEmpty ()) return false;
        auto const c = callsOf (call);
        if (c.isEmpty ()) return false;
        if (heardByRadio (nowMs, c.first (), kReplyMs)) return false;
        for (auto const& l : sOnly_)
          if (nowMs - l.ms <= kKeepMs && l.sender == c.first ()) return true;
        return false;
      }

      // Free Text da trasmettere: il destinatario e' la prima parola. CQ, QRZ, DE o un testo senza nominativo: liberi
      bool blockFreeText (qint64 nowMs, QString const& text) const
      {
        auto const w = text.simplified ().split (QLatin1Char (' '), Qt::SkipEmptyParts);
        return !w.isEmpty () && remoteOnlyCall (nowMs, w.first ());
      }

      void prune (qint64 nowMs, qint64 keepMs = kReplyMs)
      {
        sOnly_.erase (std::remove_if (sOnly_.begin (), sOnly_.end (),
                                      [&] (Line const& l) {return nowMs - l.ms > keepMs;}), sOnly_.end ());
        for (auto* h : {&radioKeys_, &radioCalls_})
          for (auto it = h->begin (); it != h->end ();)
            if (nowMs - it.value () > keepMs) it = h->erase (it);
            else ++it;
        lastPrune_ = nowMs;
      }

    private:
      struct Line
      {
        qint64 ms;
        QString key;
        QString sender;
      };
      bool heardByRadio (qint64 nowMs, QString const& call, qint64 withinMs) const
      {
        if (call.isEmpty ()) return false;
        auto const r = radioCalls_.constFind (call);
        return r != radioCalls_.constEnd () && nowMs - r.value () <= withinMs;
      }
      // pulizia da sola ogni minuto di righe, anche se nessuno chiama prune (revisione 16/12, punto 5)
      void autoPrune (qint64 ms)
      {
        if (ms - lastPrune_ > 60000) prune (ms);
      }
      QVector<Line> sOnly_;
      QHash<QString, qint64> radioKeys_, radioCalls_;
      qint64 lastPrune_ {0};
    };
  }
}

#endif
