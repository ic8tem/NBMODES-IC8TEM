// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (19/12, voce 525 seguito, IC8TEM: «il server tci, utile per far passare audio e cat ad altri software,
// che si crea nel menù, deve avere i parametri cambiabili»): i campi dei parametri del server TCI per gli altri
// programmi. Lo stesso pezzo sta in Impostazioni › Segnalazione e nella finestrina di Strumenti › Server per gli altri
// programmi › Parametri del server TCI…: tutte e due leggono e scrivono le stesse chiavi (tcirelay::loadParams /
// saveParams), cosi' restano allineate.
#ifndef NBM_TCI_SERVER_PARAMS_HPP
#define NBM_TCI_SERVER_PARAMS_HPP

#include <QWidget>

#include "NbmTciRelay.hpp"

class QSpinBox;
class QComboBox;
class QCheckBox;
class QLabel;

namespace nbm
{
  class TciServerParamsEditor final : public QWidget
  {
    Q_OBJECT
  public:
    explicit TciServerParamsEditor (QWidget * parent = nullptr);
    void setParams (tcirelay::ServerParams const& p);
    tcirelay::ServerParams params () const;
    // la porta va bene? radioTciPort e rigctldPort come tcirelay::portIssue; savedPort e savedLan = porta e indirizzo
    // salvati, serverOn = il nostro server e' acceso (la porta salvata non si prova se la tiene lui). Ritorna il perche'
    // del no (vuoto = va bene) e lo mostra in rosso.
    QString check (int radioTciPort, int rigctldPort, int savedPort, bool savedLan, bool serverOn);
    void clearError ();
    QWidget * portField () const;

    // scritte che dicono l'indirizzo vero: la voce di menu e il nome della connessione nell'indicatore di rete
    static QString menuText (tcirelay::ServerParams const& p);
    static QString sourceName (tcirelay::ServerParams const& p);
    // il primo indirizzo IPv4 della rete locale di questo PC (vuoto se non c'e')
    static QString lanAddress ();

  private:
    void follow ();
    QSpinBox * port_;
    QComboBox * address_;
    QLabel * lanWarning_;
    QCheckBox * audio_;
    QComboBox * cat_;
    QComboBox * rate_;
    QComboBox * type_;
    QComboBox * channels_;
    QLabel * error_;
  };
}

#endif
