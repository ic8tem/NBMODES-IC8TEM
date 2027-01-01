// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (8/12, voce 23 = #12, riconoscitore MS a priori). Scelte di IC8TEM dell'8/12:
//  - «anche testo FSK441 completato»: nei pezzi di testo dei modi MS a caratteri (FSK441, FSK315, JTMS, ISCAT, JT6M)
//    il nominativo candidato che il pezzo ricorda si scrive accanto («?IC8TEM»), senza cambiare il testo decodificato;
//  - candidati a priori, in quest'ordine: «prima dx del qso in corso, poi attivi su pskreporter, poi call3 locale»
//    (il mio nominativo conta come il DX del QSO: un ping che lo contiene e' per me);
//  - riga sospetta: «mostrata, segnata, no auto-seq» (come la voce 74 nei modi MS: mai tolta), in grigio con «?»;
//  - CPU: «nessun limite» (confronto di testo; CALL3 si carica una volta in un thread a parte).
// Il gate di confidenza (piano #12 v1) e' una regressione logistica piccola, una per famiglia di modi (MSK144 e modi
// a caratteri), con pesi di partenza scelti a mano e appresi in linea: una riga il cui nominativo torna in un altro
// periodo entro 10 minuti e' «vera», una che non torna e' «non confermata». I pesi restano entro +-3 da quelli di
// partenza (l'apprendimento locale non puo' ribaltare il ruolo dei candidati) e stanno in un file di testo nella
// cartella dati, che si azzera cancellandolo. Solo logica (QtCore, orologio passato dal chiamante): si prova a parte.
#ifndef NBM_MS_PRIORI_HPP
#define NBM_MS_PRIORI_HPP

#include <array>
#include <memory>
#include <vector>

#include <QByteArray>
#include <QList>
#include <QSet>
#include <QString>
#include <QStringList>

namespace nbm
{
  // da quale fonte a priori viene un nominativo; l'ordine e' la priorita' scelta da IC8TEM
  enum class MsTier {None = 0, Qso = 1, Psk = 2, Call3 = 3};
  char const * msTierName (MsTier);

  // famiglia del modo: MSK144 (messaggi a 77 bit, completi) o modi a caratteri (testo libero, anche a pezzi)
  enum class MsFamily {None, Msk, Text};
  MsFamily msFamilyOf (QString const& mode);

  // nominativo base, maiuscolo, senza parentesi angolari ne' prefisso/suffisso con la barra
  QString msBaseCall (QString const& call);
  // il testo ha la forma di un nominativo (prefisso, cifra, suffisso di lettere; anche con la barra)
  bool msLooksLikeCall (QString const& token);
  // parola nota dei modi MS: CQ, DE, QRZ, TNX, 73, RRR, RO, rapporti (26, R27, +05, R-03, 2626), locatori
  bool msKnownWord (QString const& token);
  // IC8TEM-Claude (30/12, voce 905, IC8TEM: «righe senza niente di riconoscibile in grigio, mai tolte»): riga FSK441 (o
  // FSK315) senza un nominativo, un rapporto IARU, un locatore, CQ, RRR, 73 e senza un pezzo (da 3 caratteri) dei nominativi
  // del QSO (calls: il mio e quello del DX). Regola fissa: non dipende dai pesi appresi ne' dal tetto di CPU delle reti
  bool msFskMode (QString const& mode);
  bool msNothingRecognised (QString const& text, QStringList const& calls = {});

  // nominativi di CALL3.TXT (CALL,LOCATORE,...; righe // di commento), base e maiuscoli, senza doppioni
  QStringList msParseCall3 (QByteArray const& text);

  // IC8TEM-Claude (8/12, voce 23): CALL3.TXT di NBMODES ha 1,3 milioni di nominativi. Qui stanno compatti: codici
  // ordinati per sapere se un nominativo c'e' (ricerca binaria) e un testo unico "\nCALL\nCALL\n" scorso per i pezzi
  // (circa 20 MB in tutto). Si costruisce una volta (anche in un altro thread) e poi si legge soltanto.
  class MsCall3Index
  {
  public:
    static MsCall3Index fromText (QByteArray const& call3Text);
    static MsCall3Index fromCalls (QStringList const& calls);
    int size () const {return int (codes_.size ());}
    bool contains (QString const& baseCall) const;
    QByteArray const& blob () const {return blob_;}
  private:
    static MsCall3Index fromCodes (std::vector<quint64>&& codes);
    QByteArray blob_;
    std::vector<quint64> codes_;
  };

  struct MsGuess
  {
    QString fragment;   // pezzo di testo decodificato
    QString call;       // candidato che ricorda
    MsTier tier {MsTier::None};
  };

  struct MsVerdict
  {
    bool judged {false};       // riga di un modo MS esaminata
    bool doubtful {false};     // probabilita' sotto la soglia: grigia con «?», non comanda l'auto-sequenza
    double p {1.0};            // probabilita' stimata che la riga sia vera
    MsTier tier {MsTier::None};   // fonte migliore fra i nominativi della riga (esatti o completati)
    QStringList calls;         // nominativi della riga (esatti, base)
    QStringList unknownCalls;  // con la forma di un nominativo ma in nessuna fonte
    QList<MsGuess> guesses;    // pezzi completati (solo modi a caratteri)
    QString reason;            // per il registro
    // testo da aggiungere in fondo alla riga: «?IC8TEM ?IK2XYZ» per i pezzi, «?» per una riga dubbia senza pezzi
    QString mark () const;
  };

  class MsPrioriGate
  {
  public:
    static constexpr int kFeatures = 8;
    using Vec = std::array<double, kFeatures>;
    // 0 costante, 1 DX del QSO o mio nominativo, 2 attivo su PSKReporter, 3 in CALL3, 4 nominativo sconosciuto,
    // 5 quota di parole riconosciute, 6 dB/10, 7 letto da tutti e due i motori (W+M)
    static Vec initial (MsFamily);
    MsPrioriGate ();
    double probability (MsFamily, Vec const& x) const;
    void learn (MsFamily, Vec const& x, bool truth);
    Vec weights (MsFamily f) const {return f == MsFamily::Msk ? msk_ : text_;}
    int updates (MsFamily f) const {return f == MsFamily::Msk ? nMsk_ : nText_;}
    QString save () const;
    bool load (QString const& text);   // false (pesi di partenza) se il testo non e' valido
    void reset ();
    static constexpr double kRate = 0.05;
    static constexpr double kSpan = 3.0;
  private:
    Vec msk_, text_;
    int nMsk_ {0}, nText_ {0};
  };

  struct MsPrioriInput
  {
    QString mode;          // modo della riga (anche del secondo canale)
    QString utc;           // periodo (hhmmss)
    QString message;       // testo decodificato
    int snr {0};
    char source {0};       // 'W', 'M', 'B' (tutti e due) o 0
  };

  class MsPrioriCore
  {
  public:
    static constexpr qint64 kConfirmMs = 10 * 60 * 1000;   // il nominativo torna entro 10 minuti: riga vera
    static constexpr double kThreshold = 0.5;
    static constexpr int kMaxPending = 500;

    // fonti a priori (nominativi completi o base, qualsiasi maiuscolo)
    void setMyCall (QString const& call);
    void setQsoCalls (QStringList const& calls);
    void setPskActive (QSet<QString> const& calls);
    void setCall3 (std::shared_ptr<MsCall3Index const> index) {call3_ = std::move (index);}
    int call3Count () const {return call3_ ? call3_->size () : 0;}
    MsTier tierOf (QString const& call) const;

    // esamina una riga; impara dalle righe precedenti che questa conferma o che scadono
    MsVerdict judge (MsPrioriInput const&, qint64 nowMs);
    // pezzo di testo -> candidato (la prima fonte in ordine di priorita' con un solo candidato migliore)
    // lineCalls: nominativi gia' riconosciuti nella stessa riga (si cercano per primi: il ping ripete il messaggio)
    MsGuess complete (QString const& fragment, QStringList const& lineCalls = {}) const;

    MsPrioriGate& gate () {return gate_;}
    MsPrioriGate const& gate () const {return gate_;}
    int pendingCount () const {return pending_.size ();}
    // righe confermate e scadute finora (per il registro e le prove)
    int learnedTrue () const {return learnedTrue_;}
    int learnedFalse () const {return learnedFalse_;}

  private:
    struct Pending {QString utc; QStringList calls; MsFamily fam; MsPrioriGate::Vec x; qint64 ms; MsTier tier;};
    void expire (qint64 nowMs);
    void confirm (QStringList const& calls, QString const& utc);
    QString myCall_;
    QStringList qso_;
    QStringList psk_;
    QSet<QString> pskSet_;
    QSet<QString> qsoSet_;
    std::shared_ptr<MsCall3Index const> call3_;
    MsPrioriGate gate_;
    QList<Pending> pending_;
    int learnedTrue_ {0}, learnedFalse_ {0};
  };

  // IC8TEM-Claude (8/12, voce 23): segno della riga appena mostrata, letto da DisplayText e azzerato dal chiamante
  // (come decodeSourceMark); thread della GUI
  struct MsPrioriMark
  {
    QString text;          // da aggiungere in fondo alla riga
    bool doubtful {false}; // riga in grigio
  };
  MsPrioriMark& msPrioriMark ();
}

#endif
