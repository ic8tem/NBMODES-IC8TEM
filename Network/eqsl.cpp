#include "eqsl.h"
#include "logbook/AdifQso.hpp"
#include "widgets/NbmLogBook.hpp"

#include <QHttpMultiPart>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>
#include <QVariant>

namespace
{
  QHttpPart formField (char const * name, QString const& value)
  {
    QHttpPart part;
    part.setHeader (QNetworkRequest::ContentDispositionHeader,
                    QVariant {QStringLiteral ("form-data; name=\"%1\"").arg (QLatin1String {name})});
    part.setBody (value.toUtf8 ());
    return part;
  }

  QString tag (char const * name, QString const& value)
  {
    return QStringLiteral ("<%1:%2>%3").arg (QLatin1String {name}).arg (value.toUtf8 ().size ()).arg (value);
  }
}

QString eqsl::adif (QString const& record)
{
  auto const field = [&record] (char const * name) {return nbm::logbook::field (record, QLatin1String {name});};
  auto mode = field ("MODE").toUpper ();
  auto submode = field ("SUBMODE").toUpper ();
  if (submode.isEmpty () && AdifQso::base_mode (mode) != mode)   // log di altri programmi: MODE FT4 senza SUBMODE
    {
      submode = mode;
      mode = AdifQso::base_mode (mode);
    }
  auto const comment = field ("COMMENT");
  return QStringLiteral ("<ADIF_VER:5>3.1.8<PROGRAMID:4>JTDX<EOH>")
    + tag ("APP_EQSL_QTH_NICKNAME", field ("APP_EQSL_QTH_NICKNAME"))
    + tag ("CALL", field ("CALL"))
    + tag ("MODE", mode)
    + (submode.isEmpty () ? QString {} : tag ("SUBMODE", submode))
    + tag ("QSO_DATE", field ("QSO_DATE"))
    + tag ("TIME_ON", field ("TIME_ON").left (4))
    + tag ("RST_SENT", field ("RST_SENT"))
    + tag ("BAND", field ("BAND"))
    + (comment.isEmpty () ? QString {} : tag ("QSLMSG", comment))
    + QStringLiteral ("<EOR>");
}

QNetworkReply * eqsl::post (QNetworkAccessManager * manager, QUrl const& url, QString const& user, QString const& password, QString const& adif)
{
#if QT_VERSION < QT_VERSION_CHECK (5, 15, 0)
  if (QNetworkAccessManager::Accessible != manager->networkAccessible ()) {
    // try and recover network access for QNAM
    manager->setNetworkAccessible (QNetworkAccessManager::Accessible);
  }
#endif
  QNetworkRequest request {url};
  request.setAttribute (QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
  request.setTransferTimeout (30000);   // una linea appesa non deve fermare la fila per sempre
  auto * form = new QHttpMultiPart {QHttpMultiPart::FormDataType};
  form->append (formField ("EQSL_USER", user));
  form->append (formField ("EQSL_PSWD", password));
  QHttpPart file;
  file.setHeader (QNetworkRequest::ContentDispositionHeader,
                  QVariant {QStringLiteral ("form-data; name=\"Filename\"; filename=\"wsjtx.adi\"")});
  file.setHeader (QNetworkRequest::ContentTypeHeader, QVariant {QStringLiteral ("application/octet-stream")});
  file.setBody (adif.toUtf8 ());
  form->append (file);
  auto * reply = manager->post (request, form);
  form->setParent (reply);
  return reply;
}
