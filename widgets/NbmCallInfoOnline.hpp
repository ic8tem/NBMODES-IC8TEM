// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 171 = 137, voce 66: «nome/indirizzo/locatore da QRZ.com XML se c'e' l'abbonamento,
// altrimenti HamQTH»): ricerca in rete del nominativo per la finestra «Info nominativo», tolta dal dialogo per
// provarla con un QNetworkAccessManager finto (nessuna rete, nessuna credenziale vera).
// - QRZ.com: accesso e nominativo nella stessa richiesta, poi la chiave di sessione (come nella voce 66).
// - HamQTH: prima l'accesso (session_id, vale un'ora), poi la ricerca; sessione scaduta = nuovo accesso, una volta.
// Le credenziali le passa il dialogo (lette dal portachiavi solo al bisogno): qui non si salvano e non vanno nel
// registro. Una sola richiesta alla volta; il gestore di rete si crea al primo uso (PC vecchi).
#ifndef NBM_CALL_INFO_ONLINE_HPP
#define NBM_CALL_INFO_ONLINE_HPP

#include <QDateTime>
#include <QHash>
#include <QObject>
#include <QPointer>
#include <QString>

#include "widgets/NbmCallInfoData.hpp"

class QNetworkAccessManager;
class QNetworkReply;

namespace nbm
{
  namespace callinfo
  {
    class OnlineClient final : public QObject
    {
      Q_OBJECT
    public:
      explicit OnlineClient (QObject * parent = nullptr);
      // prove: gestore di rete finto (non preso in carico). Nel .cpp: QPointer vuole il tipo completo
      void setNetwork (QNetworkAccessManager * net);
      // fonte e credenziali in uso; se cambiano si butta la sessione e cio' che si e' gia' trovato
      void setAccess (Online source, QString const& user, QString const& pass);
      Online source () const {return source_;}
      // risposta subito se gia' trovato, altrimenti dopo la richiesta (segnale result)
      void lookup (QString const& call);
      bool cached (QString const& call, Qrz * out = nullptr) const;
      int requests () const {return requests_;}   // prove: quante richieste sono partite
      // prove: si finge che la sessione HamQTH sia stata aperta a quest'ora
      void setSessionTime (QDateTime const& t) {sessionTime_ = t;}
      QString session () const {return session_;}
    Q_SIGNALS:
      // status non vuoto = errore da mostrare nel riquadro (mai un popup)
      void result (QString const& call, nbm::callinfo::Qrz const& data, QString const& status);
    private:
      void send ();
      void onQrz (QNetworkReply *, QString const& call, bool withKey);
      void onHamQth (QNetworkReply *, QString const& call, bool login);
      void done (QString const& call, Qrz const& r, QString const& status);
      static QString netError (QNetworkReply *);
      QPointer<QNetworkAccessManager> net_;
      Online source_ {Online::None};
      QString user_;
      QString pass_;
      QString session_;          // chiave QRZ o session_id HamQTH
      QDateTime sessionTime_;
      QString pending_;          // nominativo da cercare
      bool busy_ {false};
      int retries_ {0};          // nuovi accessi per sessione scaduta, per il nominativo in corso
      int requests_ {0};
      int gen_ {0};              // cresce a ogni cambio di credenziali
      QString refused_;          // HamQTH ha rifiutato utente/password: niente altri accessi fino al cambio
      QHash<QString, Qrz> cache_;
    };
  }
}

#endif
