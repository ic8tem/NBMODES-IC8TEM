// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 12, decisione IC8TEM: «solo come conferma delle decodifiche (filtro a priori), da
// allargare; niente mappa ne' suggerimenti di propagazione»). Archivio comune delle risposte PSKReporter per banda:
// le risposte che il filtro a priori riceve gia' (una richiesta per banda, limite comune di 10 minuti) servono
// anche ad altri percorsi, SENZA nuove richieste di rete:
//  - banda larga (decoder MSHV, WideWatch): una a priori non ripetuta passa se il mittente e' nell'elenco fresco
//    della sua banda (prima: solo la ripetizione);
//  - fase tardiva sotto la soglia (righe <= -20 dB, #9): se il mittente e' gia' nell'elenco fresco della banda la
//    riga e' confermata subito, senza accodare un'altra richiesta per nominativo.
// Sempre e solo conferma: un mittente assente non scarta niente di piu' di prima. Solo logica (QtCore, orologio
// passato dal chiamante), si prova a parte con risposte finte.
#ifndef NBM_PSK_CONFIRM_HPP
#define NBM_PSK_CONFIRM_HPP

#include <QHash>
#include <QSet>
#include <QString>

namespace nbm
{
  class ApRepeatGate;

  enum class PskVerdict
  {
    Confirmed,    // mittente nell'elenco fresco della banda
    NotListed,    // elenco fresco e completo, mittente assente
    Partial,      // elenco fresco ma troncato dal server: l'assenza non prova niente
    Stale,        // l'ultimo elenco della banda e' piu' vecchio di 5 minuti
    NoData,       // nessuna risposta per la banda
    NetworkDown,  // l'ultima richiesta per la banda e' fallita (rete assente, limite 429, risposta non valida)
    Unverifiable  // mittente vuoto o "<...>"
  };
  QString pskVerdictName (PskVerdict);   // nome italiano per il registro

  class PskConfirmCache
  {
  public:
    static constexpr qint64 kFreshMs = 5 * 60 * 1000;

    // risposta PSKReporter per la banda (chiave di ApPskQuery::bandKey) chiesta a queryMs
    void noteAnswer (QString const& band, QSet<QString> const& senders, qint64 queryMs, bool complete = true);
    // richiesta fallita per la banda: l'elenco precedente resta valido fino alla sua scadenza
    void noteFailed (QString const& band, qint64 failMs);
    PskVerdict verdict (QString const& call, QString const& band, qint64 nowMs) const;
    bool confirmed (QString const& call, QString const& band, qint64 nowMs) const
    {
      return verdict (call, band, nowMs) == PskVerdict::Confirmed;
    }
    int bands () const {return bands_.size ();}
    void clear () {bands_.clear ();}

  private:
    struct Band
    {
      QSet<QString> senders;   // completi e base, maiuscoli
      qint64 ms {0};
      qint64 failMs {0};
      bool complete {true};
    };
    QHash<QString, Band> bands_;
  };

  // archivio unico del programma (thread della GUI)
  PskConfirmCache& pskConfirmCache ();

  // banda larga (MSHV FT8/FT4): la ripetizione come prima (ApRepeatGate); se manca, una a priori (non "a7") passa
  // quando il mittente e' confermato dall'elenco fresco della banda. why: motivo per il registro
  bool apWidePass (ApRepeatGate& gate, PskConfirmCache const& cache, QString const& scope, QString const& message,
                   QString const& tag, QString const& utc, int periodS, QString const& band, qint64 nowMs,
                   QString * why = nullptr);
}

#endif
