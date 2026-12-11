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
  // IC8TEM-Claude (11/12, voce 178, proposta 9): durata e tipo del ping della riga FSK441 in Band activity («240 ms corto»),
  // messa dal MainWindow prima di mostrare la riga e azzerata dopo (vuota = niente)
  QString& decodePingMark ();

  // IC8TEM-Claude (5/12, filtro a priori): ora dell'ultima richiesta a retrieve.pskreporter.info di qualunque
  // funzione del programma (C8, #9, filtro a priori), per non mandarne due a ridosso
  qint64 pskLastRequestMs ();
  void pskNoteRequest (qint64 nowMs);
  // IC8TEM-Claude (5/12, filtro a priori, revisione): limite in tutte e due le direzioni. Ogni funzione chiede
  // pskMayRequest prima di partire (almeno gapMs dall'ultima richiesta di chiunque e niente richieste durante il
  // rallentamento comune); retryAtMs = quando riprovare. Un 429/503 visto da una funzione rallenta tutte
  // (5, 10, 20, 40 minuti), una risposta buona azzera il rallentamento.
  constexpr qint64 kPskMinGapMs = 60 * 1000;
  bool pskMayRequest (qint64 nowMs, qint64 gapMs, qint64 * retryAtMs = nullptr);
  qint64 pskBackoffUntilMs ();
  void pskNoteRateLimited (qint64 nowMs);
  void pskNoteAnswerOk ();

  // IC8TEM-Claude (8/12, IC8TEM: «inserire anche il cluster dm4x come ulteriore login per le sottolineature gialle»):
  // chi mi ha ricevuto secondo gli spot PSKReporter inoltrati dal cluster DM4X, subito (non ogni 10 minuti); vale 30 minuti
  // e resta anche quando arriva la risposta di retrieve.pskreporter.info
  void pskHeardAddLive (QString const& call, qint64 nowMs);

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
    QTimer * retry_;   // IC8TEM-Claude (5/12, revisione): riprova quando il limite comune lo permette
    QString call_;
    bool busy_ {false};
  };
}

#endif
