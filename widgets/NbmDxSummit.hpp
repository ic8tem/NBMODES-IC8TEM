// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (4/12, JTDX-2): spot di una stazione decodificata su DXSummit (dxsummit.fi),
// come in JTDX. Si invia SOLO su richiesta dell'operatore (menu sulla riga decodificata +
// finestra di conferma): niente invii automatici, niente ritentativi, niente coda.
// Una sola richiesta alla volta; lo stesso call sulla stessa banda non si rimanda entro 2 minuti.
#ifndef NBM_DX_SUMMIT_HPP
#define NBM_DX_SUMMIT_HPP

#include <QHash>
#include <QObject>
#include <QString>

class QNetworkAccessManager;

namespace nbm
{
  class DxSummit final : public QObject
  {
    Q_OBJECT
  public:
    // IC8TEM-Claude (4/12, JTDX-2): indirizzo preso dalle stringhe del programma JTDX 2.2.160.
    // NON VERIFICATO con una cattura reale: metodo, nomi dei campi e unita' della frequenza
    // sono una ricostruzione (vedi NbmDxSummit.cpp).
    // IC8TEM-Claude (4/12, JTDX-2): https diretto, perche' il sito gira su https e un rinvio
    // http->https farebbe perdere i dati del POST (vedi NbmDxSummit.cpp).
    static constexpr char const * kDxSummitSendSpotUrl = "https://www.dxsummit.fi/SendSpot.aspx";
    static constexpr int kMaxInfoLength = 30;

    explicit DxSummit (QNetworkAccessManager * nam, QObject * parent = nullptr);

    // Manda lo spot. Ritorna una stringa vuota se la richiesta e' partita (l'esito arriva con
    // result()), altrimenti il motivo per cui non e' partita (in inglese, per il registro e la barra di stato).
    QString sendDxSummitSpot (QString const& spotter, QString const& dxCall, double kHz, QString const& info);

    bool busy () const { return busy_; }

    Q_SIGNAL void result (bool ok, QString detail);

  private:
    QNetworkAccessManager * nam_;
    bool busy_ {false};
    QHash<QString, qint64> recent_;   // "CALL|MHz" -> ms UTC dell'ultimo spot (anti doppio clic)
  };
}

#endif
