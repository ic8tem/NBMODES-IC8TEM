// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (5/12, filtro a priori): chi e' attivo nella banda secondo PSKReporter negli ultimi 5 minuti.
// UNA sola richiesta per tutta la banda (frange = dial .. dial+5 kHz, modo corrente, flowStartSeconds=-300,
// rronly=1, noactive=1) che restituisce l'insieme dei mittenti sentiti, invece di una richiesta per nominativo.
// Nessun carico fisso: si chiede solo quando c'e' una decodifica a priori in attesa, al massimo una volta ogni
// 5 minuti (indicazione di pskdev.html), almeno 60 s dopo l'ultima richiesta delle altre funzioni PSKReporter
// del programma (C8, #9) e con attesa raddoppiata fino a 40 minuti se il server risponde «troppe richieste».
// Nessun dato personale: niente nominativo, email o appcontact, solo frequenze e modo.
// La risposta si legge a pezzi mentre arriva, con un tetto di 4 MB (PC vecchi, Win7 4 GB) e 30 s di tempo massimo.
#ifndef NBM_AP_PSK_QUERY_HPP
#define NBM_AP_PSK_QUERY_HPP

#include <QObject>
#include <QPointer>
#include <QSet>
#include <QString>

#include "NbmApFilter.hpp"

class QNetworkAccessManager;
class QNetworkReply;
class QTimer;

namespace nbm
{
  struct ApPskStatus
  {
    qint64 lastQueryMs {0};     // ultima richiesta partita
    qint64 lastOkMs {0};        // ultima risposta valida
    int setSize {0};            // nominativi nell'ultimo elenco
    int reports {0};
    int coverageS {0};          // secondi coperti dall'elenco (il server tronca le bande affollate)
    bool truncated {false};     // risposta tagliata dal nostro tetto
    int queries {0};
    int errors {0};
    QString lastError;
    QString band;               // banda e modo dell'ultimo elenco
    qint64 nextAllowedMs {0};
    bool busy {false};
  };

  class ApPskQuery final : public QObject
  {
    Q_OBJECT
  public:
    static constexpr qint64 kMinIntervalMs = 5 * 60 * 1000;
    static constexpr qint64 kMaxIntervalMs = 40 * 60 * 1000;
    static constexpr qint64 kSharedGapMs = 60 * 1000;
    static constexpr qint64 kMaxBytes = 4 * 1024 * 1024;

    explicit ApPskQuery (QNetworkAccessManager * nam, QObject * parent = nullptr);
    // band = chiave "MODO dialHz" usata dal filtro; parte solo se il limite lo permette
    bool requestIfAllowed (qint64 dialHz, QString const& mode, QString const& band, qint64 nowMs);
    qint64 nextAllowedMs () const;
    ApPskStatus status () const;
    static QString bandKey (qint64 dialHz, QString const& mode);

    Q_SIGNAL void answered (QSet<QString> senders, QString band, qint64 queryMs);
    Q_SIGNAL void failed (QString why, qint64 queryMs);

  private:
    void done (bool aborted);
    QNetworkAccessManager * nam_;
    QPointer<QNetworkReply> reply_;
    QTimer * timeout_;
    ApPskParser parser_;
    qint64 bytes_ {0};
    qint64 intervalMs_ {kMinIntervalMs};
    QString pendingBand_;
    bool tooBig_ {false};
    ApPskStatus st_;
  };
}

#endif
