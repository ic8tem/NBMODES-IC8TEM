// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 660, IC8TEM: «se trovi da internet i dati kepleriani puoi applicare anche il doppler per il
// passaggio»): dati orbitali di RS-44 (NORAD 44909). Li chiede il programma a CelesTrak e, se non risponde bene, ad AMSAT; al
// massimo una volta al giorno (https://celestrak.org/usage-policy.php), solo con la banda RS-44 scelta. La copia salvata vale
// senza Internet, oppure si incollano a mano. In modalita' prova non si va mai in rete.
#ifndef NBM_SAT_ELEMENTS_HPP
#define NBM_SAT_ELEMENTS_HPP

#include <QObject>
#include <QString>

#include "NbmSatOrbit.hpp"

class QNetworkAccessManager;
class QSettings;

namespace nbm
{
  class SatElements final
    : public QObject
  {
    Q_OBJECT

  public:
    static constexpr int kRs44 = 44909;   // numero NORAD

    SatElements (QSettings *, QNetworkAccessManager *, QObject * parent = nullptr);

    bool valid () const {return tle_.epochMs > 0;}
    sat::Tle const& tle () const {return tle_;}
    QString source () const {return source_;}   // «CelesTrak», «AMSAT»; vuoto = incollati a mano
    bool busy () const {return busy_;}
    QString lastError () const {return error_;}
    qint64 askedMs () const;                    // ultima risposta di un sito (0 = mai)
    bool mayAsk (qint64 nowMs) const;           // il pulsante «Aggiorna» adesso servirebbe a qualcosa

    // chiede i dati se sono passate 24 ore dall'ultima risposta. byHand: il pulsante «Aggiorna», che puo' dopo 2 ore
    void want (qint64 nowMs, bool byHand = false);
    // testo incollato: la riga 1 e la riga 2, col nome sopra o senza
    bool paste (QString const& text, QString * why);

    // cambiati i dati, o finita una richiesta (anche male)
    Q_SIGNAL void changed ();

  private:
    void ask (int site);
    void answer (int site, int http, QString const& netError, QByteArray const& body);
    void finish (qint64 answeredMs, QString const& error);
    bool take (QString const& text, QString const& source, bool newerOnly, QString * why);

    QSettings * settings_;
    QNetworkAccessManager * net_;
    sat::Tle tle_;
    QString source_;
    QString error_;
    bool busy_ {false};
    bool answered_ {false};   // almeno un sito ha risposto, anche male
  };
}

#endif
