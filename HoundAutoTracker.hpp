#ifndef HOUND_AUTO_TRACKER_HPP_
#define HOUND_AUTO_TRACKER_HPP_

// IC8TEM-Claude (9/12, voce 7): Hound automatico.
// Logica pura (solo QtCore, nessuna finestra): legge le decodifiche FT8, riconosce un Fox dai messaggi composti
// della DXpedition («A RR73; B <FOX> -10»), decide quando passare in Hound e quando tornare all'FT8 normale
// (QSO col Fox finito, Fox muto = fine DXpedition) e stima la coda del Fox con la mia posizione.
// Nessuna trasmissione parte da qui: MainWindow applica le decisioni (mainwindow_houndauto.cpp) e non abilita mai il TX.
// IC8TEM-Claude (10/12, voce 117): anche il SuperFox. In FT8 normale il decoder fa una prova SuperFox nei periodi
// pari (lib/nbm_sfprobe.f90) e le righe arrivano marcate (Decode::superFox): solo quelle possono far riconoscere un
// SuperFox, mai i messaggi FT8 normali (per il Fox classico servono i messaggi composti «RR73;»).

#include <QHash>
#include <QList>
#include <QString>

namespace HoundAuto
{
  enum class Action
  {
    None,
    SwitchToHound,     // passa in Hound (la frequenza della radio non cambia)
    ReturnToNormal     // torna all'FT8 normale rimettendo le impostazioni di prima
  };

  enum class ReturnReason
  {
    None,
    QsoComplete,       // il Fox mi ha mandato RR73
    FoxSilent          // il Fox non si sente piu' (fine DXpedition o cambio banda)
  };

  struct Decode
  {
    QString message;   // solo il messaggio, es. «K1ABC RR73; IC8TEM <KH1/KH7Z> -08»
    int frequency {0}; // Hz nel passabanda
    qint64 period {0}; // numero del periodo (secondi UTC / durata del periodo)
    bool superFox {false}; // riga del decoder SuperFox (prova in FT8 normale)
  };

  // una riga di nbm_superfox.txt (sfox_unpack: «HHMMSS snr dt df ~  messaggio», df = scarto dai 750 Hz)
  struct SuperFoxLine
  {
    bool valid {false};
    QString utc;          // HHMMSS
    int snr {0};
    double dt {0.0};
    int offset {0};       // Hz dai 750 nominali
    QString message;
  };

  struct Context
  {
    bool enabled {true};      // opzione «Hound automatico» accesa
    QString myCall;
    bool normalFt8 {false};   // modo FT8 senza attivita' speciale
    bool houndActive {false}; // modo Hound attivo (comunque attivato)
    bool txEnabled {false};   // «Abilita TX» acceso
    QString dxCall;           // nominativo DX scritto nella finestra
  };

  struct QueueEstimate
  {
    bool valid {false};
    QString foxCall;
    int callers {0};          // chi chiama il Fox nell'ultimo minuto, senza i gia' collegati
    int myPosition {0};       // 0 = non sto chiamando
    double qsoPerMinute {0.0};
    int waitMinutes {-1};     // -1 = ritmo del Fox non ancora noto
    int worked {0};           // QSO del Fox contati da quando lo ascolto
  };

  class Tracker
  {
  public:
    static int const confirmPeriods = 2;      // periodi distinti con messaggi composti prima di riconoscere il Fox
    static int const silentPeriods = 20;      // 5 minuti in FT8 senza il Fox = fine DXpedition
    static int const callerWindow = 4;        // un minuto: chi chiama da piu' tempo non conta nella coda
    static int const rateWindow = 20;         // 5 minuti per il ritmo dei QSO
    static int const suppressPeriods = 120;   // 30 minuti senza ripassare in Hound dopo un'uscita a mano

    // una decodifica; restituisce l'azione da applicare subito
    Action observe (Decode const&, Context const&);
    // a ogni periodo (anche senza decodifiche): ritorno ritardato dopo l'RR73, Fox muto
    Action tick (qint64 period, Context const&);

    // MainWindow conferma cosa ha fatto
    void switchedToHound (qint64 period);
    void returnedToNormal ();
    void manualExit (qint64 period);   // l'operatore ha tolto l'Hound a mano: niente ritorni automatici
    void reset ();

    bool autoActive () const {return m_autoActive;}
    ReturnReason lastReturnReason () const {return m_reason;}
    QString foxCall () const {return m_foxCall;}
    int foxFrequency () const {return m_foxFrequency;}
    bool foxKnown () const {return !m_foxCall.isEmpty ();}
    QueueEstimate queue (qint64 period) const;
    int trackedCallers () const {return m_callers.size ();}   // per le prove (voce 89)

    bool foxIsSuperFox () const {return m_foxSuperFox;}   // il Fox riconosciuto e' un SuperFox

    static QString baseCall (QString const&);
    static SuperFoxLine parseSuperFoxLine (QString const&);
    // il Fox di un messaggio SuperFox («CQ FOX GRID», «HOUND FOX -10», «HOUND FOX RR73», «$VERIFY$ FOX 123456»);
    // vuoto per il testo libero o per una riga che non sembra un nominativo
    static QString superFoxCall (QString const& message);

  private:
    struct Caller
    {
      qint64 first {0};
      qint64 last {0};
    };
    void foxHeard (QString const& call, int frequency, qint64 period);
    void houndWorked (QString const& call, qint64 period);
    void noteCaller (QString const& call, qint64 period);

    QString m_candidate;
    bool m_candidateSuperFox {false};
    bool m_foxSuperFox {false};
    QList<qint64> m_candidatePeriods;
    QString m_foxCall;
    int m_foxFrequency {0};
    qint64 m_foxLast {0};
    qint64 m_foxFirst {0};
    QHash<QString, Caller> m_callers;
    QList<qint64> m_qsoPeriods;
    int m_worked {0};
    qint64 m_myFirstCall {-1};
    bool m_autoActive {false};
    qint64 m_returnAt {-1};
    ReturnReason m_reason {ReturnReason::None};
    QString m_suppressedFox;
    qint64 m_suppressedUntil {-1};
  };
}

#endif
