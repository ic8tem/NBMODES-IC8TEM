#ifndef EQSL_H
#define EQSL_H

#include <QObject>
#include <QString>
#include <QQueue>
//#include <QList>
//#include <QHash>
//#include <QQueue>
#include "Radio.hpp"


class QNetworkAccessManager;
class QTimer;
class QNetworkReply;

class EQSL : public QObject
{
  Q_OBJECT;

public:
  explicit EQSL(QObject *parent = nullptr);
  EQSL(QNetworkAccessManager * networkManager, QObject * parent);
    void upload(QString const& eqsl_username, QString const& eqsl_passwd, QString const& eqsl_nickname
                  , QString const& call, QString const& mode
                  , QDateTime const& QSO_date_on
                  , QString const& rpt_sent, QString const& band
                  , QString const& eqslcomments);

//signals:
//    void uploadStatus(QString);

public slots:
    void networkReply(QNetworkReply *);
    void work();

private:
    QNetworkAccessManager *networkManager;
    // IC8TEM-Claude (25/12, voce 789): prima un QSO nuovo annullava l'invio di quello prima, se non era finito: con due QSO
    // vicini (o tanti ricevuti via UDP) il primo si perdeva. Ora aspettano in fila, uno alla volta
    struct Item {QString adif, username, password;};
    QQueue<Item> queue;
    QTimer *uploadTimer;
    QNetworkReply *reply {nullptr};
    bool m_in_progress;
    void next ();
};

#endif // EQSL_H
