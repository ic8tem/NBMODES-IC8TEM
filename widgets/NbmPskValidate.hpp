// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (#9): validazione su richiesta delle decodifiche tardive/deboli.
// Interroga retrieve.pskreporter.info SOLO quando c'e' una riga da validare (nessun
// carico fisso), con un intervallo minimo di 10 minuti fra una richiesta e l'altra
// (lo stesso limite severo della C8, che condivide il collegamento). Solo lettura,
// nessun invio di spot. E' SOLO una conferma: NON comanda l'auto-sequenza.
// L'insieme dei call confermati attivi serve anche come fonte candidata al #12.
#ifndef NBM_PSK_VALIDATE_HPP
#define NBM_PSK_VALIDATE_HPP

#include <QObject>
#include <QHash>
#include <QSet>
#include <QString>
#include <QStringList>

class QNetworkAccessManager;
class QTimer;

namespace nbm
{
  // insieme condiviso dei call confermati attivi su PSKReporter (letto da DisplayText,
  // thread della GUI; usato anche dal riconoscitore MS #12 come fonte candidata)
  QSet<QString>& pskValidated ();

  class PskValidate final : public QObject
  {
    Q_OBJECT
  public:
    PskValidate (QNetworkAccessManager * nam, QObject * parent = nullptr);
    void setEnabled (bool on);
    bool enabled () const { return enabled_; }
    // chiamato quando nasce una riga tardiva/dubbia: accoda il mittente per la validazione
    void request (QString const& call);
    Q_SIGNAL void validated (QString call, bool active);   // esito di una query
  private:
    void pump ();                       // lancia la prossima query se il throttle lo permette
    void query (QString const& call);
    QNetworkAccessManager * nam_;
    QTimer * timer_;                    // ritenta quando il throttle si libera
    QStringList queue_;                 // call in attesa (il piu' recente in testa)
    QSet<QString> pending_;             // call gia' in coda o in volo (dedup)
    QHash<QString, qint64> cacheAt_;    // ultima validazione per call (ms), per dedup ~30 min
    qint64 lastFetch_ {0};
    qint64 throttleMs_ {10 * 60 * 1000};
    bool busy_ {false};
    bool enabled_ {false};
  };
}

#endif
