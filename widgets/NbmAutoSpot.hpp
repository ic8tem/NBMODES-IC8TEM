// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 838, IC8FAX: «nelle impostazioni generali del cluster inserisci pure la messa automatica dello
// spot sul cluster opzionale con un tickbox»): decide se il QSO appena messo a log diventa uno spot sul DX cluster. E' una
// pubblicazione a nome dell'operatore: spento di serie, e al primo dubbio lo spot non parte. Solo decisioni, niente rete:
// manda ClusterClient::sendAutoSpot, e solo se il cluster e' gia' collegato. Si prova con test_nbm_auto_spot.
#ifndef NBM_AUTO_SPOT_HPP
#define NBM_AUTO_SPOT_HPP

#include <QDateTime>
#include <QRegularExpression>
#include <QSet>
#include <QString>

namespace nbm
{
  namespace autospot
  {
    constexpr char const * kKey = "NBM/Cluster/AutoSpot";
    constexpr int kOldMin = 10;         // un QSO registrato in ritardo non dice piu' chi c'e' adesso

    struct Qso
    {
      bool enabled {false};
      bool testMode {true};             // --test-mode e prove grafiche
      bool fromFile {true};             // decodifiche da un file WAV
      bool closing {false};             // log scritto mentre il programma si chiude
      bool logged {false};              // il QSO e' davvero nel log
      bool dialKnown {false};           // la radio risponde ed e' sulla frequenza a video
      bool satellite {false};           // satellite e QO-100: la frequenza del log non e' quella da ascoltare
      double dialKHz {0.0};             // dial di adesso, come nello spot a mano
      double qsoDialKHz {0.0};          // dial quando il QSO e' finito (richiesta di log)
      QString call, grid, mode, report; // report = rapporto che ho mandato, cioe' il segnale ricevuto qui
      QString myCall;                   // nominativo del QSO
      QString clusterCall;              // nominativo con cui si e' nel cluster, senza SSID
      QDateTime end, now;
    };

    // perche' lo spot non parte (per il registro); vuoto = parte
    inline QString refusal (Qso const& q)
    {
      if (!q.enabled) return QStringLiteral ("spento");
      if (q.testMode) return QStringLiteral ("programma in prova");
      if (q.fromFile) return QStringLiteral ("decodifiche da un file WAV");
      if (q.closing) return QStringLiteral ("programma in chiusura");
      if (!q.logged) return QStringLiteral ("QSO non scritto nel log");
      if (q.satellite) return QStringLiteral ("QSO via satellite");
      if (!q.dialKnown) return QStringLiteral ("frequenza della radio non sicura");
      static QRegularExpression const call {QStringLiteral ("^(?=[A-Z0-9/]*[A-Z])(?=[A-Z0-9/]*[0-9])[A-Z0-9][A-Z0-9/]{1,11}[A-Z0-9]$")};
      if (!call.match (q.call).hasMatch ()) return QStringLiteral ("nominativo non valido");
      if (q.clusterCall.isEmpty () || q.myCall.trimmed ().toUpper () != q.clusterCall)
        return QStringLiteral ("il QSO e' di un altro nominativo");
      if (q.call == q.clusterCall) return QStringLiteral ("e' il mio nominativo");
      // mai con la frequenza del log (dial + audio): FT8 a 14074 + 1512 Hz sta entro 5 kHz anche dall'FT4 a 14080. Un kHz lascia
      // passare le correzioni Doppler
      if (q.dialKHz <= 0. || qAbs (q.dialKHz - q.qsoDialKHz) > 1.0) return QStringLiteral ("la radio non e' piu' sulla frequenza del QSO");
      auto const age = q.end.secsTo (q.now);
      if (!q.end.isValid () || age > kOldMin * 60 || age < -120) return QStringLiteral ("QSO finito da piu' di 10 minuti");
      return {};
    }

    // come lo spot a mano: «JN70 FT8 -12 dB»; il segnale solo se e' in dB
    inline QString comment (Qso const& q)
    {
      static QRegularExpression const grid {QStringLiteral ("^[A-R]{2}[0-9]{2}([A-X]{2})?$")};
      static QRegularExpression const db {QStringLiteral ("^[+-][0-9]{1,2}$")};
      auto const g = q.grid.trimmed ().toUpper ();
      QString out = grid.match (g).hasMatch () && g != QLatin1String ("RR73") ? g + QLatin1Char {' '} : QString {};
      out += q.mode;
      if (db.match (q.report.trimmed ()).hasMatch ()) out += QLatin1Char {' '} + q.report.trimmed () + QStringLiteral (" dB");
      return out;
    }

    // spot gia' partiti dal programma, a mano o da soli: una volta sola per nominativo e banda (generale, 29/12), finche' il
    // programma resta aperto e il nominativo del cluster non cambia
    class Sent
    {
    public:
      bool has (QString const& call, QString const& band) const {return sent_.contains (key (call, band));}
      void note (QString const& call, QString const& band) {sent_.insert (key (call, band));}
      void clear () {sent_.clear ();}
    private:
      static QString key (QString const& call, QString const& band) {return call.trimmed ().toUpper () + QLatin1Char {'|'} + band;}
      QSet<QString> sent_;
    };
  }
}

#endif
