// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 11, decisioni di IC8TEM del 5/12 notte): parti comuni delle reti neurali (N1, N2, N5,
// N6, C15).
//  - «tutte le reti insieme al massimo il 5% sui PC vecchi; oltre il limite si spengono da sole (riga nel registro
//    verboso)»: NetBudget somma il tempo di calcolo di ogni rete nell'ultimo minuto e, se le reti insieme superano il
//    5% di tutta la CPU del PC, spegne quella che pesa di piu' per 10 minuti (alla terza volta fino al riavvio).
//    Una rete spenta non segna e non salta niente: il decoder lavora come senza la rete.
//  - «Le reti imparano anche IN LOCALE ... il file appreso sta nella cartella dati e si puo' azzerare»:
//    LearnedCalib e' una correzione piccola (due numeri, a*z+b sul logit della rete di serie) imparata sugli esiti
//    veri della stazione, sempre dentro limiti stretti e usata solo dopo un numero minimo di esiti; NetLearnFile
//    legge e scrive Reti-apprese.txt (cartella dati, una riga per rete) senza mai fidarsi di un file rovinato.
// Solo QtCore e orologio passato dal chiamante: si prova a parte (test_nbm_net_learn).
#ifndef NBM_NET_LEARN_HPP
#define NBM_NET_LEARN_HPP

#include <functional>
#include <QMap>
#include <QMutex>
#include <QString>
#include <QStringList>

namespace nbm
{
  // le reti sotto il tetto comune. Il riconoscitore MS a priori (voce 23) resta fuori: per lui IC8TEM ha scelto
  // l'8/12 «CPU: nessun limite» (e' un confronto di testo)
  enum class Net {N1 = 0, N2, N5, N6, C15, kCount};
  char const * netName (Net);

  class NetBudget
  {
  public:
    static constexpr double kLimitPct {5.};            // di tutta la CPU del PC (tutti i nuclei, come Aiuto › Risorse)
    static constexpr qint64 kWindowMs {60000};         // finestra della media
    static constexpr qint64 kOffMs {10 * 60000};       // una rete oltre il tetto resta spenta 10 minuti
    static constexpr int kMaxOffs {3};                 // alla terza volta resta spenta fino al riavvio
    using Clock = std::function<qint64 ()>;            // orologio monotono in nanosecondi
    explicit NetBudget (int cores, Clock clockNs = {});
    void setCores (int cores);
    void setLogSink (std::function<void (QString const&)> sink);
    // la rete puo' lavorare? (riaccende da sola, con una riga nel registro, quando sono passati i 10 minuti)
    bool allowed (Net);
    // aggiunge il tempo di calcolo di una rete e controlla il tetto
    void add (Net, qint64 ns);
    // IC8TEM-Claude (11/12, revisione): la N6 si misura ma non entra nel tetto e non si spegne: serve a saltare i canali
    // vuoti della banda larga, e spegnerla farebbe decodificare tutti i canali al decoder MSHV, molto piu' caro
    static bool switchable (Net);
    double sharePct (Net) const;      // quota della rete nell'ultimo minuto, in % di tutta la CPU
    double totalPct () const;         // tutte le reti insieme
    int offs (Net) const;             // quante volte si e' spenta
    qint64 nowNs () const;
    // misura il tempo del blocco; se la rete e' spenta on() e' falso e non si conta nulla
    class Scope
    {
    public:
      explicit Scope (Net n, NetBudget * b = nullptr);
      ~Scope ();
      bool on () const {return on_;}
      Scope (Scope const&) = delete;
      Scope& operator = (Scope const&) = delete;
    private:
      NetBudget * b_;
      Net n_;
      bool on_;
      qint64 t0_ {0};
    };
  private:
    static constexpr int kSlots {60};                  // un secchiello al secondo
    struct State
    {
      qint64 ns[kSlots] {};
      qint64 sec[kSlots] {};
      qint64 offUntil {0};    // 0 = accesa; -1 = spenta fino al riavvio
      int offs {0};
    };
    void roll (State&, qint64 sec) const;
    qint64 sumLocked (State const&, qint64 nowSec) const;
    double pctLocked (qint64 ns) const;
    void log (QString const&);
    mutable QMutex m_;
    int cores_;
    Clock clock_;
    std::function<void (QString const&)> sink_;
    State st_[int (Net::kCount)];
  };
  // il tetto del programma (nuclei del PC)
  NetBudget& netBudget ();

  // Correzione appresa in locale di una rete che da' una probabilita': p = 1/(1+exp(-(a*z+b))), z = logit di serie.
  // Prima di minOutcomes esiti si usa la rete di serie (a=1, b=0). Ogni esito sposta un poco a e b (discesa del
  // gradiente con richiamo verso 1 e 0), sempre dentro i limiti: l'apprendimento non puo' ribaltare la rete
  class LearnedCalib
  {
  public:
    struct Limits
    {
      double aLo {0.5}, aHi {2.0};
      double bLo {-2.0}, bHi {2.0};
      int minOutcomes {200};
      double rate {0.01};
      double pull {0.002};     // richiamo verso a=1, b=0 a ogni esito
    };
    LearnedCalib () = default;
    explicit LearnedCalib (Limits const& l) : lim_ {l} {}
    double zInUse (double zBase) const {return inUse () ? a_ * zBase + b_ : zBase;}
    double pInUse (double zBase) const;
    double pLearned (double zBase) const;
    void learn (double zBase, int y);
    bool inUse () const {return pos_ + neg_ >= lim_.minOutcomes;}
    int outcomes () const {return pos_ + neg_;}
    int positives () const {return pos_;}
    int negatives () const {return neg_;}
    double a () const {return a_;}
    double b () const {return b_;}
    Limits const& limits () const {return lim_;}
    void reset () {a_ = 1.; b_ = 0.; pos_ = neg_ = 0;}
    // "a b esiti_veri esiti_falsi"; load rifiuta (e lascia tutto com'era) numeri mancanti, non finiti, fuori dai
    // limiti o conteggi negativi
    QString save () const;
    bool load (QString const& text);
  private:
    Limits lim_ {};
    double a_ {1.}, b_ {0.};
    int pos_ {0}, neg_ {0};
  };

  double logit (double p);       // con p limitata a [1e-6, 1-1e-6]
  double sigmoid (double z);

  // N1, seconda rete (zone del periodo MS che si decodificano): correzione appresa sulle zone che la rete ha fatto
  // provare. Esito vero = una decodifica dentro la zona (mezzo secondo di margine) quando il periodo esce del tutto.
  LearnedCalib& n1Calib ();
  struct N1Zone {double t0, t1; double z; bool picked;};
  // impara dalle zone provate; ritorna quante
  int n1Learn (LearnedCalib&, QList<N1Zone> const& zones, QList<double> const& decodeTimes);

  // N6 (canali della banda larga): un neurone su 4 ingressi (1, occupazione, picco in dB, persistenza) che impara in
  // linea da quante decodifiche da' ogni canale. Prima i pesi stavano in QSettings (NBM/N6/w), senza limiti ne'
  // modo di azzerarli; ora stanno in Reti-apprese.txt, dentro limiti larghi, e un canale si salta solo se lo danno
  // per vuoto sia i pesi di serie sia quelli imparati: l'apprendimento puo' solo far saltare meno canali
  struct N6Neuron
  {
    static constexpr int kN {4};
    static double const prior[kN];
    static double const lo[kN];
    static double const hi[kN];
    double w[kN] {-5.0, 8.0, 0.12, 5.0};
    int outcomes {0};
    static double score (double const wt[kN], float const x[kN]);
    double scoreLearned (float const x[kN]) const {return score (w, x);}
    double scorePrior (float const x[kN]) const {return score (prior, x);}
    // il canale si puo' saltare (coda lunga): entrambe le reti sotto la soglia
    bool skippable (float const x[kN], double threshold = 0.1) const {return scoreLearned (x) < threshold && scorePrior (x) < threshold;}
    void learn (float const x[kN], int decodes);
    void reset ();
    QString save () const;           // "w0 w1 w2 w3 esiti"
    bool load (QString const& text); // rifiuta numeri non finiti o fuori dai limiti
  };
  N6Neuron& n6Neuron ();

  // Reti-apprese.txt: righe «NOME dati», commenti con #. parse ignora le righe che non capisce (un file rovinato
  // non ferma il programma: le reti senza riga valida ripartono da quelle di serie)
  struct NetLearnFile
  {
    static QString fileName () {return QStringLiteral ("Reti-apprese.txt");}
    static QMap<QString, QString> parse (QString const& text);
    static QString compose (QMap<QString, QString> const& entries);
  };
}

#endif
