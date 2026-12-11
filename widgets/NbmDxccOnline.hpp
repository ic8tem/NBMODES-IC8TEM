// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 34 seguito): parte online degli avvisi DXCC, lato programma (rete e portachiavi):
//  - scarico dello stato DXCC da Club Log (NbmClubLogDxccFetch), spento di serie (NBM/ClubLogDxcc/On);
//  - avvisi su Telegram (NbmTelegram), spenti di serie (NBM/Telegram/On, …/Atno, …/NewBand);
//  - finestra «Club Log DXCC status and Telegram alerts…» nel menu dell'invio del log (QRZ, Club Log).
// In --test-mode niente portachiavi vero e niente server veri: credenziali finte da NBM_TEST_CLUBLOG_CRED
// («email|password|api|token») e NBM_TEST_TELEGRAM_CRED («token|chat»), server da NBM_TEST_CLUBLOG_URL e
// NBM_TEST_TELEGRAM_URL (solo 127.0.0.1); senza queste variabili in --test-mode non parte nessuna richiesta.
#ifndef NBM_DXCC_ONLINE_HPP
#define NBM_DXCC_ONLINE_HPP

#include <functional>

#include <QDialog>
#include <QPointer>
#include <QString>

class QCheckBox;
class QLabel;
class QLineEdit;
class QMainWindow;
class QNetworkAccessManager;
class QPushButton;
class QSettings;

namespace nbm
{
  class ClubLogDxccFetch;
  class TelegramSender;

  namespace online
  {
    // portachiavi; in --test-mode un deposito in memoria (mai il portachiavi vero dell'operatore)
    QString load (QString const& service, QString const& account);
    bool store (QString const& service, QString const& account, QString const& secret);
    bool remove (QString const& service, QString const& account);
    bool keychainAvailable ();
    // server da usare: quello vero, o in --test-mode solo quello finto (vuoto = nessuna richiesta)
    QString clubLogBase ();
    QString telegramBase ();
  }

  class DxccOnline final : public QObject
  {
    Q_OBJECT
  public:
    // rete propria (QNetworkAccessManager semplice): quello di WSJT-X, sugli errori TLS, apre un dialogo con l'URL,
    // che qui contiene il token di Telegram o la password di Club Log (revisione)
    DxccOnline (QSettings * settings, QString const& dataDir, std::function<QString ()> myCall, QObject * parent);
    ~DxccOnline ();
    ClubLogDxccFetch * fetcher () const {return fetch_;}
    TelegramSender * telegram () const {return tg_;}
    QSettings * settings () const {return settings_;}
    void applySettings ();      // dal .ini e dal portachiavi: regole, credenziali Telegram, scaricatore acceso/spento
    void showDialog (QWidget * parent);
  private:
    QSettings * settings_;
    std::function<QString ()> myCall_;
    QNetworkAccessManager * nam_;
    ClubLogDxccFetch * fetch_;
    TelegramSender * tg_;
  };

  class DxccOnlineDialog final : public QDialog
  {
    Q_OBJECT
  public:
    DxccOnlineDialog (DxccOnline * owner, QSettings * settings, std::function<QString ()> myCall, QWidget * parent);
    void accept () override;
    void reject () override;
  protected:
    void showEvent (QShowEvent *) override;
  private:
    void refreshStatus ();
    void fitHeight ();
    void askClubLogCredentials ();
    DxccOnline * owner_;
    QSettings * settings_;
    std::function<QString ()> myCall_;
    QCheckBox * clubOn_;
    QLabel * clubStatus_;
    QPushButton * clubNow_;
    QCheckBox * tgOn_;
    QCheckBox * tgAtno_;
    QCheckBox * tgNewBand_;
    QLineEdit * tgToken_;
    QLineEdit * tgChat_;
    QLabel * tgResult_;
  };

  // crea DxccOnline accanto alla finestra principale e aggiunge la voce al menu dell'invio del log
  DxccOnline * installDxccOnline (QMainWindow * window, QSettings * settings, std::function<QString ()> myCall);
}

#endif
