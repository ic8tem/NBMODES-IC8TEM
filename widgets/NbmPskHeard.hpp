// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (C8): chi mi ha ricevuto secondo PSKReporter negli ultimi 30 minuti.
// Le righe di quelle stazioni sono sottolineate in giallo. Solo lettura (retrieve API),
// al massimo una richiesta ogni 5 minuti come chiede PSKReporter; nessun invio di spot.
#ifndef NBM_PSK_HEARD_HPP
#define NBM_PSK_HEARD_HPP

#include <QObject>
#include <QSet>
#include <QString>

class QNetworkAccessManager;
class QTimer;

namespace nbm
{
  // insieme condiviso letto da DisplayText (thread della GUI)
  QSet<QString>& pskHeardMe ();

  // doppia passata MSK144: provenienza della riga in Band activity (0 = nessuna, 'W' = WSJT-X,
  // 'M' = MSHV). Impostata dal MainWindow prima di mostrare la riga, letta da DisplayText che
  // appende "(W)"/"(M)" vicino al pallino LoTW. Resta 0 se la doppia passata è spenta.
  char& decodeSourceMark ();

  // IC8TEM-Claude (5/12, filtro a priori): ora dell'ultima richiesta a retrieve.pskreporter.info di qualunque
  // funzione del programma (C8, #9, filtro a priori), per non mandarne due a ridosso
  qint64 pskLastRequestMs ();
  void pskNoteRequest (qint64 nowMs);

  // estrae i receiverCallsign dalla risposta XML di retrieve.pskreporter.info
  QSet<QString> parsePskReceivers (QByteArray const& xml);

  class PskHeard final : public QObject
  {
    Q_OBJECT
  public:
    PskHeard (QNetworkAccessManager * nam, QObject * parent = nullptr);
    void setMyCall (QString const& call);
    void setEnabled (bool on);
    Q_SIGNAL void updated (int count);
  private:
    void fetch ();
    QNetworkAccessManager * nam_;
    QTimer * timer_;
    QString call_;
    bool busy_ {false};
  };
}

#endif
