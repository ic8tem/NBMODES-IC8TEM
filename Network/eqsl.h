// Invio di un QSO a eQSL (da JTDX). IC8TEM-Claude (1/1/2027, voce 939): coda, nuovi tentativi e avvisi sono quelli di QRZ e Club Log
// (widgets/NbmLogUpload.cpp); qui restano solo il record e la richiesta.
#ifndef EQSL_H
#define EQSL_H

#include <QString>

class QNetworkAccessManager;
class QNetworkReply;
class QUrl;

namespace eqsl
{
  // testo ADIF da mandare, da un record del log. Il nome della posizione (QTH nickname) sta nel record, in APP_EQSL_QTH_NICKNAME
  QString adif (QString const& record);
  // url = .../qslcard/importADIF.cfm; la risposta resta al chiamante
  QNetworkReply * post (QNetworkAccessManager * manager, QUrl const& url, QString const& user, QString const& password, QString const& adif);
}

#endif // EQSL_H
