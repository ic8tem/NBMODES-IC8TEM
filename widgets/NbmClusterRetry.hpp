// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 506; IW2DNI 18/12: DM4X accetta il collegamento, non manda niente e chiude dopo 135 s, 26
// volte in un'ora e mezza; IC8TEM: «ok segna come commit per 1.12», «ogni 15min controllo»). Decisioni del client DX
// cluster, senza rete ne' timer: quando riprovare, su quale server, perche' il collegamento e' finito, quale SSID
// consigliare, colore della riga Rete. Si provano con test_nbm_cluster_retry.
#ifndef NBM_CLUSTER_RETRY_HPP
#define NBM_CLUSTER_RETRY_HPP

#include <QRegularExpression>
#include <QSettings>
#include <QString>

#include <algorithm>

namespace nbm
{
  namespace clusterretry
  {
    // riserva pronta di serie (host:porta), modificabile in Impostazioni DX cluster. Scelta da IC8TEM il 22/12 («si va
    // bene»): DXMAPS, orientato a VHF e superiori. Vuota = nessuna riserva di serie
    inline QString defaultBackup () {return QStringLiteral ("dxmaps.com:7300");}

    // durate in minuti; un minuto vale minuteMs, cosi' le prove non aspettano davvero
    constexpr int kSilentMin = 10;       // senza byte: si manda una riga vuota
    constexpr int kAnswerMin = 2;        // senza risposta alla riga vuota, al nominativo o al collegamento: si chiude
    constexpr int kMainCheckMin = 15;    // dalla riserva si riprova il principale
    constexpr int kSwitchAfter = 2;      // tentativi falliti di fila sul principale prima di passare alla riserva
    // collegamento chiuso entro 20 s: il server non lo vuole
    inline bool isQuick (qint64 livedMs, qint64 minuteMs) {return livedMs < minuteMs / 3;}

    // attesa dopo il tentativo fallito numero n (da 1): 1, 2, 4, 8 e poi sempre 15 minuti
    inline qint64 waitMs (int failures, qint64 minuteMs)
    {
      static int const minutes[] {1, 2, 4, 8, 15};
      return minutes[std::min (std::max (failures, 1), 5) - 1] * minuteMs;
    }

    struct Next
    {
      bool backup;
      qint64 waitMs;
    };

    // prossimo tentativo. mainFailures: tentativi falliti di fila sul principale (gia' contato l'ultimo); lastBackup:
    // l'ultimo era sulla riserva; lastWorked: su quel collegamento il server ha lavorato (risposto e non chiuso subito).
    // Con tutti e due i server fermi: principale, 5 s dopo la riserva, poi l'attesa: il principale resta ogni 15 minuti
    inline Next next (bool haveBackup, bool lastBackup, bool lastWorked, int mainFailures, qint64 minuteMs)
    {
      if (!haveBackup) return {false, waitMs (mainFailures, minuteMs)};
      if (lastBackup) return {lastWorked, waitMs (lastWorked ? 1 : mainFailures, minuteMs)};
      if (mainFailures < kSwitchAfter) return {false, waitMs (mainFailures, minuteMs)};
      return {true, minuteMs / 12};
    }

    // fine di un collegamento
    enum class End
    {
      NotReached,   // nessun collegamento: rete, nome, porta, tempo scaduto (il testo lo da' il sistema)
      Refused,      // chiuso subito, prima dell'invito «login:»
      Mute,         // collegato, mai un byte (o muto dopo il nominativo)
      Dropped,      // chiuso dopo il nominativo
      Dead          // aperto solo dal lato del PC: nessuna risposta alla riga vuota
    };

    inline End classify (bool connected, bool silentTimeout, bool served, bool loggedIn, qint64 bytes, bool quick)
    {
      if (!connected) return End::NotReached;
      if (silentTimeout) return served ? End::Dead : End::Mute;
      if (loggedIn || served) return End::Dropped;
      if (quick || bytes) return End::Refused;
      return End::Mute;
    }

    // il server chiede il nominativo
    inline bool asksCallsign (QString const& text)
    {
      return text.contains (QLatin1String ("login:"), Qt::CaseInsensitive) || text.contains (QLatin1String ("your call"), Qt::CaseInsensitive)
        || text.contains (QLatin1String ("call:"), Qt::CaseInsensitive);
    }

    // il server risponde: una riga (o un invito) dopo il nominativo che non e' l'eco del nominativo
    inline bool answers (QString const& text, QString const& callsign)
    {
      auto const t = text.trimmed ();
      return !t.isEmpty () && t.compare (callsign.trimmed (), Qt::CaseInsensitive) != 0;
    }

    // SSID da consigliare quando il nominativo e' gia' usato: IW2DNI -> IW2DNI-2, IW2DNI-2 -> IW2DNI-3 (mai IW2DNI-2-2)
    inline QString suggestSsid (QString const& callsign)
    {
      static QRegularExpression const re {QStringLiteral ("^(.+)-(\\d{1,2})$")};
      auto const call = callsign.trimmed ();
      auto const m = re.match (call);
      if (!m.hasMatch ()) return call + QStringLiteral ("-2");
      int const n = m.captured (2).toInt ();
      return m.captured (1) + QLatin1Char {'-'} + QString::number (n >= 99 ? 2 : n + 1);
    }

    // riserva da usare: quella dell'operatore se l'ha scritta o se ha salvato la finestra (anche vuota), se no quella di
    // serie. La finestra la mostra gia' scritta: salvata cosi' com'e' resta di serie, la password non ci va
    struct Backup
    {
      QString server;
      bool on;
      bool factory;   // di serie, non scelta dall'operatore: la password salvata non ci va
    };
    inline Backup backupFor (QString const& saved, bool savedOn, bool chosen, QString const& factory)
    {
      auto const own = saved.trimmed ();
      if (chosen || savedOn || !own.isEmpty ())
        return {own, savedOn && !own.isEmpty (), !own.isEmpty () && own.compare (factory, Qt::CaseInsensitive) == 0};
      return {factory, !factory.isEmpty (), true};
    }

    // quella delle impostazioni salvate (MainWindow e riquadro delle impostazioni del cluster)
    inline Backup savedBackup (QSettings const& s)
    {
      return backupFor (s.value ("NBM/Cluster/Backup").toString (), s.value ("NBM/Cluster/UseBackup", false).toBool (),
                        s.value ("NBM/Cluster/BackupChosen", false).toBool (), defaultBackup ());
    }

    // riga Rete: rosso solo per cluster principale, PSK Reporter, UDP, TCI e rigctld; gli altri servizi arancione
    inline bool primarySource (QString const& source)
    {
      for (auto const * s : {"DX cluster", "PSK Reporter", "UDP ", "TCI", "rigctld"})
        if (source.startsWith (QLatin1String (s))) return true;
      return false;
    }
    inline QString rowColour (QString const& source, bool working)
    {
      return primarySource (source) && !working ? QStringLiteral ("#d93025") : QStringLiteral ("#e8820c");
    }
  }
}

#endif
