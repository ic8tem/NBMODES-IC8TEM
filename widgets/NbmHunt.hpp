// NBMODES-IC8TEM - Caccia W&P+ (GPLv3)
// Funzioni studiate da WSJT-Z (SQ9FVE e collaboratori, GPLv3, https://github.com/sq9fve/wsjt-z):
// Pounce, coda di priorita', Auto Call Next, priorita' PSKReporter, Auto CQ, Auto Answer, alternanza,
// limiti di sessione, fase di solo ascolto, RR73 rapido. Bozzetto «Caccia-proposta» approvato il 30/11.
// Qui le impostazioni, la finestra delle opzioni e la scelta del prossimo da chiamare; l'azione
// (chiamata, CQ, TX) resta alla finestra principale.
#ifndef NBM_HUNT_HPP
#define NBM_HUNT_HPP

#include <QDialog>
#include <QObject>
#include <QString>
#include <QStringList>

class QSettings;
class QEvent;
class QHBoxLayout;
class QLabel;
class QLineEdit;

namespace nbm
{
  struct HuntSettings
  {
    bool pounce {true};
    bool queueOn {true};
    QStringList queue;
    bool newDxcc {true};
    bool newGridBand {true};
    // IC8TEM-Claude (28/12, voce 804, IZ8ESX Davide): stato USA e quadrato, ognuno per conto suo. Spente di serie;
    // newGridBand qui sopra (quadrato o nominativo nuovo sulla banda, insieme) resta com'era
    bool newState {false};         // stato USA mai lavorato
    bool newStateBand {false};     // stato USA nuovo sulla banda
    bool newGrid {false};          // quadrato mai lavorato
    bool newGridOnBand {false};    // quadrato nuovo sulla banda
    QStringList onlyStates;        // solo questi stati e questi quadrati (vuoti tutti e due = nessun limite)
    QStringList onlyGrids;
    bool lotwOnly {false};
    bool lotwUnconfirmed {false};  // 10/12 (voce 201): solo DXCC non confermati su LoTW (conferme dal log)
    bool pskFirst {true};
    int minSnr {-18};
    QString continents {"*"};      // "*" = tutti, "!MY" = fuori dal proprio continente, altrimenti sigle (EU AS ...)
    bool farthest {false};         // 1/12: criterio «il piu' lontano» (distanza dal mio locatore)
    bool pathTieBreak {true};      // 10/12 (voce 200): a pari punteggio prima la tratta piu' aperta
    bool answerCallers {true};     // 1/12: rispondi a chi mi chiama dopo il mio CQ
    bool answerAllCallers {false}; // voce 133: al mio CQ si risponde anche ai gia' a log (questa e altre bande)
    QString myContinent;           // non salvato: continente del mio nominativo
    bool autoCq {true};
    int autoCqTimes {10};
    bool autoAnswer {true};
    bool alternate {false};
    int qsoLimit {20};
    int listenEvery {10};
    int listenCycles {2};
    bool rr73 {true};
    bool idleStop {true};
    int idleMinutes {10};
    bool snrTrend {true};          // IC8TEM-Claude (10/12, voce 182, idea di VU3EXH dal firmware sBITX)

    void load (QSettings * s);
    void save (QSettings * s) const;
  };

  // candidato del periodo: un CQ decodificato con i fatti gia' noti
  struct HuntCandidate
  {
    QString call;
    int snr {-99};
    bool newDxcc {false};
    bool newGridBand {false};
    // voce 804: gli stessi fatti dei colori «Nuovo stato» e «Nuovo quadrato», gia' calcolati per la riga
    QString state;                 // stato USA sicuro (nbm::sureUsState), vuoto = non USA o incerto
    QString grid;                  // quadrato a 4 caratteri, vuoto = non noto
    bool newState {false};
    bool newStateBand {false};
    bool newGrid {false};
    bool newGridOnBand {false};
    bool newCallBand {false};
    bool workedCallBand {false};
    bool lotw {false};
    bool lotwKnown {false};        // 10/12 (voce 201): il log ha conferme LoTW (altrimenti il filtro non vale)
    bool dxccUnconfirmed {false};  // 10/12 (voce 201): DXCC lavorato o no, ma non confermato su LoTW
    bool heardMe {false};
    bool callsMe {false};          // mi chiama (risposta al mio CQ)
    int km {-1};                   // distanza dal mio locatore, -1 se non nota
    int path {0};                  // 10/12 (voce 200): tratta aperta 0-100, solo spareggio (0 = spento)
    QString continent;
    int trend {0};                 // voce 182: +1 SNR in salita, -1 in calo, 0 stabile o non noto
  };

  // voce 804: elenchi scritti dall'operatore («WY, ND», «JN63 KM71»): maiuscole, senza doppioni; i quadrati a 6
  // caratteri valgono per i primi 4. Quello che non e' uno stato USA o un quadrato va in *bad
  QStringList parseHuntStates (QString const& text, QStringList * bad = nullptr);
  QStringList parseHuntGrids (QString const& text, QStringList * bad = nullptr);

  // posizione nella coda (0 = primo) o -1; punteggio per gli altri (piu' alto = prima); <0 = da scartare
  int huntScore (HuntSettings const&, HuntCandidate const&, QString * reason);
  // distanza in km fra due locatori (4 o 6 caratteri), -1 se uno non e' valido
  int gridDistanceKm (QString const& a, QString const& b);

  // ultimo tasto o clic dell'operatore (per lo stop per inattivita')
  qint64 lastUserInputMs ();
  void installUserActivityWatch ();

  class HuntDialog : public QDialog
  {
    Q_OBJECT
  public:
    HuntDialog (HuntSettings * s, QWidget * parent);
    void refreshQueue ();
  Q_SIGNALS:
    void changed ();
  protected:
    bool event (QEvent *) override;
  private:
    void applyLists ();            // voce 804: i due elenchi, a scrittura finita
    HuntSettings * s_;
    QHBoxLayout * chips_ {nullptr};
    QLineEdit * states_ {nullptr};
    QLineEdit * grids_ {nullptr};
    QLabel * listError_ {nullptr};
  };
}

#endif
