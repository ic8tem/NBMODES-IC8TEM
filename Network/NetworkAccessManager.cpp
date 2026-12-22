#include "Network/NetworkAccessManager.hpp"

#include <QString>
#include <QNetworkReply>
#include <QPointer>

#include "moc_NetworkAccessManager.cpp"

NetworkAccessManager::NetworkAccessManager (QWidget * parent)
  : QNetworkAccessManager (parent)
  , parent_widget_ {parent}
{
  // handle SSL errors that have not been cached as allowed
  // exceptions and offer them to the user to add to the ignored
  // exception cache
  connect (this, &QNetworkAccessManager::sslErrors, this, &NetworkAccessManager::filter_SSL_errors);
}

void NetworkAccessManager::filter_SSL_errors (QNetworkReply * reply, QList<QSslError> const& errors)
{
  QString message;
  QList<QSslError> new_errors;
  for (auto const& error: errors)
    {
      if (!allowed_ssl_errors_.contains (error))
        {
          new_errors << error;
          message += '\n' + reply->request ().url ().toDisplayString () + ": " + error.errorString ();
        }
    }
  // IC8TEM-Claude (17/12, voce 487, IC8TEM: "cerca prima eventuali fonti di blocco del programma"): molte richieste
  // HTTPS partono da sole (G7VRD, PSKReporter, filtro AP, log); su Windows 7 con certificati radice vecchi ognuna
  // apriva la sua domanda modale sopra la precedente. Una sola alla volta: le altre richieste, finche' l'utente non ha
  // risposto, falliscono come con "Abort" (nessuna eccezione nuova accettata senza chiedere)
  // IC8TEM-Claude (23/12, voce 698): la domanda non ferma piu' il programma (copriva Halt TX, e le richieste automatiche
  // tornano anche a stazione incustodita). Questa richiesta quindi fallisce; dopo «Ignore» le prossime passano
  static QPointer<QMessageBox> box;
  if (new_errors.size () && box)
    {
      // revisione: nel registro quale richiesta e' andata persa (i servizi che non riprovano da soli si rifanno a mano)
      qWarning ("SSL: richiesta %s non fatta, c'e' gia' una domanda aperta sui certificati",
                qPrintable (reply->request ().url ().toDisplayString ()));
      return;
    }
  if (new_errors.size ())
    {
      QString certs;
      for (auto const& cert : reply->sslConfiguration ().peerCertificateChain ())
        {
          certs += cert.toText () + '\n';
        }
      box = new MessageBox {MessageBox::Question, tr ("Network SSL/TLS Errors"), MessageBox::Abort | MessageBox::Ignore
                            , parent_widget_};
      box->setAttribute (Qt::WA_DeleteOnClose);
      box->setAttribute (Qt::WA_ShowWithoutActivating);   // non ruba la tastiera a chi sta scrivendo
      box->setInformativeText (message + QStringLiteral ("\n\n")
                               + tr ("This request was not made. After \"Ignore\" the next ones go through: if you asked for it yourself, repeat it."));
      box->setDetailedText (certs);
      box->setDefaultButton (MessageBox::Abort);
      connect (box.data (), &QMessageBox::finished, this, [this, new_errors] (int button) {
          // accumulate new SSL error exceptions that have been allowed
          if (MessageBox::Ignore == button) allowed_ssl_errors_.append (new_errors);
        });
      box->setModal (false);
      box->show ();
    }
  else
    {
      // no new exceptions so silently ignore the ones already allowed
      reply->ignoreSslErrors (allowed_ssl_errors_);
    }
}

QNetworkReply * NetworkAccessManager::createRequest (Operation operation, QNetworkRequest const& request
                                                     , QIODevice * outgoing_data)
{
  auto reply = QNetworkAccessManager::createRequest (operation, request, outgoing_data);
  // errors are usually certificate specific so passing all cached
  // exceptions here is ok
  reply->ignoreSslErrors (allowed_ssl_errors_);
  return reply;
}
