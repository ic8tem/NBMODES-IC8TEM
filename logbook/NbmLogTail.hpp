// NBMODES-IC8TEM - QSO recenti dalla coda del log ADIF, per la guardia contro il doppio log (GPLv3)
// IC8TEM-Claude (22/12, voce 512, IC8TEM: «QSO doppio dopo un riavvio»): la guardia di widgets/NbmLogGuard.hpp
// (stesso nominativo, banda e modo entro 10 minuti una volta sola) si svuotava a ogni riavvio, cosi' un QSO
// registrato poco prima di chiudere NBMODES tornava nel log se l'altro ripeteva l'RR73 o il 73 dopo la
// riapertura. All'avvio si legge SOLO la coda del log ADIF (kTailBytes, mai il file intero: ci sono log di
// centinaia di MB e PC con 4 GB di RAM) e i QSO degli ultimi 10 minuti si rimettono nella guardia.
// Funzioni pure, senza finestra, orologio ne' registro (readTail apre solo il file), provate da
// tests/unit/common/test_nbm_log_guard.cpp.
#ifndef NBM_LOG_TAIL_HPP
#define NBM_LOG_TAIL_HPP

#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QFile>
#include <QIODevice>
#include <QString>
#include <QTime>
#include <QVector>
#include <QHash>

#include <functional>

#include "Radio.hpp"
#include "widgets/NbmLogGuard.hpp"

namespace nbm
{
  namespace logtail
  {
    // IC8TEM-Claude (22/12, voce 512): 256 KiB sono circa 600 QSO di NBMODES, bastano per 10 minuti anche con la
    // Multi Answer a slot; su un PC vecchio la lettura costa pochi millisecondi
    constexpr qint64 kTailBytes = 256 * 1024;

    // orologio del PC un po' avanti rispetto all'ora scritta nel log: tollerati 2 minuti
    constexpr qint64 kFutureSlackMs = 120000;

    struct RecentQso
    {
      QString call;
      QString band;
      double freqMHz {0};
      QString mode;
      qint64 atMs {0};   // ora del QSO (fine, se c'e'), ms dall'epoca, UTC
      QString station;   // STATION_CALLSIGN (vuoto se manca): le guardie sono per nominativo (sottoprofili)
    };

    namespace detail
    {
      // il tag di nome «name» (minuscolo, senza dati: eor, eoh) comincia in pos? Maiuscole e minuscole uguali
      inline bool tagAt (QByteArray const& buf, int pos, char const * name)
      {
        int const n = int (qstrlen (name));
        if (pos + n + 2 > buf.size () || buf.at (pos) != '<' || buf.at (pos + n + 1) != '>') return false;
        return qstrnicmp (buf.constData () + pos + 1, name, uint (n)) == 0;
      }

      // primo tag «name» da from in poi; -1 se non c'e'. Ricerca grezza (senza saltare i dati dei campi): serve solo
      // per trovare l'inizio, dove il buffer puo' cominciare a meta' di un campo
      inline int findTag (QByteArray const& buf, int from, char const * name)
      {
        for (int p = buf.indexOf ('<', from); p >= 0; p = buf.indexOf ('<', p + 1))
          if (tagAt (buf, p, name)) return p;
        return -1;
      }

      inline bool allDigits (QByteArray const& s)
      {
        for (char c : s) if (c < '0' || c > '9') return false;
        return !s.isEmpty ();
      }

      // data AAAAMMGG e ora HHMM o HHMMSS in UTC; -1 se non valide
      inline qint64 utcMs (QByteArray const& date, QByteArray const& time)
      {
        if (date.size () != 8 || !allDigits (date) || (time.size () != 4 && time.size () != 6) || !allDigits (time))
          return -1;
        QDate const d {date.left (4).toInt (), date.mid (4, 2).toInt (), date.mid (6, 2).toInt ()};
        QTime const t {time.left (2).toInt (), time.mid (2, 2).toInt (), time.size () == 6 ? time.mid (4, 2).toInt () : 0};
        if (!d.isValid () || !t.isValid ()) return -1;
        return QDateTime {d, t, Qt::UTC}.toMSecsSinceEpoch ();
      }

      struct Fields
      {
        QByteArray call, band, freq, mode, submode, date, timeOn, dateOff, timeOff, station;
        void clear () {*this = Fields {};}
      };
    }

    // IC8TEM-Claude (22/12, voce 512): i record della coda del log ADIF con l'ora negli ultimi windowMs.
    //  - fromStart falso: la coda comincia a meta' di un record, che si scarta fino al primo <eor>;
    //  - fromStart vero: si salta l'intestazione fino a <eoh>, se c'e';
    //  - tag maiuscoli o minuscoli, con tipo (<CALL:6:S>), lunghezze in byte, CRLF o LF;
    //  - ora = qso_date_off + time_off, se mancano qso_date + time_on (UTC, ora a 4 o 6 cifre);
    //  - modo = SUBMODE se c'e', altrimenti MODE (FT4 e' MODE MFSK, SUBMODE FT4), come nbm::qsoKey;
    //  - si tengono i record con nominativo e con nowMs - windowMs < ora <= nowMs + 2 minuti; un'ora nel futuro
    //    (orologio del PC indietro) diventa nowMs, cosi' la guardia la tiene per 10 minuti pieni e non di piu'.
    // Un record in fondo senza <eor> (scrittura interrotta) non conta.
    inline QVector<RecentQso> recentQsos (QByteArray const& tail, bool fromStart, qint64 nowMs, qint64 windowMs)
    {
      QVector<RecentQso> out;
      int pos = 0;
      int const eoh = detail::findTag (tail, 0, "eoh");
      if (fromStart)
        {
          if (eoh >= 0) pos = eoh + 5;
        }
      else
        {
          int const eor = detail::findTag (tail, 0, "eor");
          if (eor < 0) return out;                        // nemmeno un record intero
          pos = (eoh >= 0 && eoh < eor) ? eoh + 5 : eor + 5;   // coda tagliata dentro l'intestazione
        }

      detail::Fields f;
      int const size = tail.size ();
      while (pos < size)
        {
          int const lt = tail.indexOf ('<', pos);
          if (lt < 0) break;
          // nome del tag fino a ':' o '>'
          int p = lt + 1;
          while (p < size && p - lt <= 64 && tail.at (p) != ':' && tail.at (p) != '>' && tail.at (p) != '<') ++p;
          if (p >= size) break;
          if (tail.at (p) != ':' && tail.at (p) != '>') {pos = lt + 1; continue;}   // non e' un tag
          QByteArray const name = tail.mid (lt + 1, p - lt - 1).trimmed ().toLower ();
          if (tail.at (p) == '>')
            {
              pos = p + 1;
              if (name == "eoh") {f.clear (); continue;}
              if (name != "eor") continue;
              // fine del record
              qint64 at = detail::utcMs (f.dateOff, f.timeOff);
              if (at < 0) at = detail::utcMs (f.date, f.timeOn);
              auto const call = QString::fromUtf8 (f.call).trimmed ();
              if (at >= 0 && !call.isEmpty () && at > nowMs - windowMs && at <= nowMs + kFutureSlackMs)
                {
                  RecentQso q;
                  q.call = call;
                  q.band = QString::fromUtf8 (f.band).trimmed ();
                  q.freqMHz = f.freq.trimmed ().toDouble ();
                  auto const sub = QString::fromUtf8 (f.submode).trimmed ();
                  q.mode = (sub.isEmpty () ? QString::fromUtf8 (f.mode).trimmed () : sub).toUpper ();
                  q.atMs = qMin (at, nowMs);
                  q.station = QString::fromUtf8 (f.station).trimmed ().toUpper ();
                  out << q;
                }
              f.clear ();
              continue;
            }
          // <nome:lunghezza> o <nome:lunghezza:tipo>
          int q = p + 1;
          while (q < size && tail.at (q) >= '0' && tail.at (q) <= '9') ++q;
          if (q >= size) break;
          if (q == p + 1) {pos = lt + 1; continue;}        // senza lunghezza: non e' un campo
          bool lenOk = false;
          int const len = tail.mid (p + 1, q - p - 1).toInt (&lenOk);
          if (tail.at (q) == ':')
            {
              while (q < size && tail.at (q) != '>' && tail.at (q) != '<') ++q;
              if (q >= size) break;
            }
          if (tail.at (q) != '>' || !lenOk || len < 0) {pos = lt + 1; continue;}
          int const dataStart = q + 1;
          if (len > size - dataStart) break;               // campo tagliato in fondo: record incompleto
          QByteArray const data = tail.mid (dataStart, len);
          pos = dataStart + len;
          if (name == "call") f.call = data;
          else if (name == "band") f.band = data;
          else if (name == "freq") f.freq = data;
          else if (name == "mode") f.mode = data;
          else if (name == "submode") f.submode = data;
          else if (name == "qso_date") f.date = data.trimmed ();
          else if (name == "time_on") f.timeOn = data.trimmed ();
          else if (name == "qso_date_off") f.dateOff = data.trimmed ();
          else if (name == "time_off") f.timeOff = data.trimmed ();
          else if (name == "station_callsign") f.station = data;
        }
      return out;
    }


    // IC8TEM-Claude (22/12, voce 512): i QSO ritrovati nella coda riempiono le due guardie dei doppioni come se fossero
    // appena stati registrati, all'ora scritta nel log: quella dei 10 minuti (MainWindow::m_nbmLogGuard, chiave
    // nbm::logguard::key) e quella della Multi Answer (m_nbmMaLogged, nominativo base). Solo i QSO della mia stazione
    // (STATION_CALLSIGN vuoto o col mio nominativo base): le guardie degli altri nominativi stanno nei sottoprofili.
    // bandOf: la banda come la calcola il programma dalla frequenza (Bands::find); vuota = campo BAND. Se una chiave c'e'
    // gia' vince l'ora piu' recente. Ritorna quanti QSO sono entrati
    inline int seedGuards (QVector<RecentQso> const& qsos, QString const& myCall,
                           std::function<QString (RecentQso const&)> const& bandOf,
                           QHash<QString, qint64>& logGuard, QHash<QString, qint64>& maGuard)
    {
      int n = 0;
      auto const mine = Radio::base_callsign (myCall.trimmed ().toUpper ());
      for (auto const& q : qsos)
        {
          if (!q.station.isEmpty () && !mine.isEmpty () && Radio::base_callsign (q.station) != mine) continue;
          auto band = bandOf ? bandOf (q) : QString {};
          if (band.isEmpty ()) band = q.band;
          auto const k = logguard::key (q.call, band, q.mode);
          if (logGuard.value (k, -1) < q.atMs) logGuard.insert (k, q.atMs);
          auto const mk = Radio::base_callsign (q.call.trimmed ().toUpper ());
          if (maGuard.value (mk, -1) < q.atMs) maGuard.insert (mk, q.atMs);
          ++n;
        }
      return n;
    }

    // IC8TEM-Claude (22/12, voce 512): gli ultimi maxBytes del file (tutto se e' piu' piccolo: allora *fromStart
    // diventa vero). Sola lettura; file assente o illeggibile: vuoto
    inline QByteArray readTail (QString const& path, qint64 maxBytes, bool * fromStart)
    {
      if (fromStart) *fromStart = false;
      QFile file {path};
      if (!file.open (QIODevice::ReadOnly)) return {};
      qint64 const size = file.size ();
      if (size > maxBytes)
        {
          if (maxBytes <= 0 || !file.seek (size - maxBytes)) return {};
          return file.read (maxBytes);
        }
      QByteArray all = file.readAll ();
      if (fromStart) *fromStart = true;
      return all;
    }
  }
}

#endif
