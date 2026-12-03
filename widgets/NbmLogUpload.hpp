// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM L7 (richiesta del 2/12 07:04): invio automatico del QSO a fine collegamento a QRZ Logbook e
// Club Log (LoTW resta com'era). Credenziali solo nel portachiavi del sistema (nbm::keychain). I record che
// non partono restano in coda (file uploads-in-coda.adi accanto al log) e si riprovano al QSO successivo.
#ifndef NBM_LOG_UPLOAD_HPP
#define NBM_LOG_UPLOAD_HPP

#include <QObject>
#include <QString>
#include <QSet>
#include <QStringList>

class QNetworkAccessManager;

namespace nbm
{
  class LogUpload final : public QObject
  {
    Q_OBJECT
  public:
    enum class Service {Qrz, ClubLog};
    LogUpload (QNetworkAccessManager * nam, QString const& queueFile, QObject * parent = nullptr);
    void setEnabled (Service s, bool on);
    bool enabled (Service s) const {return s == Service::Qrz ? qrzOn_ : clubOn_;}
    void setMyCall (QString const& call) {myCall_ = call;}
    // record ADIF di un QSO appena registrato: si mette in coda e si prova subito
    void submit (QString const& adifRecord);
    void retryQueued ();
    static QString service (Service s) {return s == Service::Qrz ? "NBMODES-IC8TEM/qrz-logbook" : "NBMODES-IC8TEM/clublog";}
    Q_SIGNAL void result (QString service, bool ok, QString detail);
  private:
    void send (Service s, QString const& record);
    void saveQueue ();
    QNetworkAccessManager * nam_;
    QString queueFile_;
    QStringList queueQrz_, queueClub_;
    QSet<QString> inflight_;
    QString myCall_;
    bool qrzOn_ {false}, clubOn_ {false};
  };
}

#endif
