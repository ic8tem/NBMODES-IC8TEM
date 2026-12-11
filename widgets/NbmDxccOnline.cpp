// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 34 seguito): vedi NbmDxccOnline.hpp
#include "widgets/NbmDxccOnline.hpp"

#include <QCheckBox>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QDir>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHash>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMenu>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPointer>
#include <QPushButton>
#include <QSettings>
#include <QSslError>
#include <QStandardPaths>
#include <QTimer>
#include <QVBoxLayout>

#include "Logger.hpp"
#include "logbook/NbmNotify.hpp"
#include "widgets/NbmClubLogDxccFetch.hpp"
#include "widgets/NbmDxccAlert.hpp"
#include "widgets/NbmKeychain.hpp"
#include "widgets/NbmTelegram.hpp"

#include "moc_NbmDxccOnline.cpp"

namespace nbm
{
  namespace
  {
    QString const kClub {QStringLiteral ("NBMODES-IC8TEM/clublog")};   // = LogUpload::service (ClubLog)

    bool testMode () {return QStandardPaths::isTestModeEnabled ();}

    // deposito delle credenziali in --test-mode: in memoria, dalle variabili d'ambiente finte
    QHash<QString, QString>& testStore ()
    {
      static QHash<QString, QString> store = [] {
          QHash<QString, QString> h;
          auto const c = qEnvironmentVariable ("NBM_TEST_CLUBLOG_CRED").split ('|');
          QStringList const ca {"email", "password", "api-key", "api-token"};
          for (int i = 0; i < ca.size () && i < c.size (); ++i)
            if (!c[i].isEmpty ()) h.insert (kClub + '\n' + ca[i], c[i]);
          auto const t = qEnvironmentVariable ("NBM_TEST_TELEGRAM_CRED").split ('|');
          QStringList const ta {"bot-token", "chat-id"};
          for (int i = 0; i < ta.size () && i < t.size (); ++i)
            if (!t[i].isEmpty ()) h.insert (telegram::service () + '\n' + ta[i], t[i]);
          return h;
        } ();
      return store;
    }

    // in --test-mode solo un server finto sul PC stesso (revisione: si guarda l'host vero, non l'inizio del testo:
    // «http://127.0.0.1:1@clublog.org» andrebbe a clublog.org)
    QString localOnly (char const * var)
    {
      auto const text = qEnvironmentVariable (var).trimmed ();
      QUrl const u {text, QUrl::StrictMode};
      if (!u.isValid () || u.scheme () != "http" || !u.userInfo ().isEmpty () || u.port () <= 0) return {};
      if (u.host () != "127.0.0.1" && u.host () != "localhost") return {};
      return text;
    }

    QString const kStored {QT_TRANSLATE_NOOP ("nbm::DxccOnlineDialog", "(stored in the system keychain)")};
  }

  namespace online
  {
    QString load (QString const& service, QString const& account)
    {
      if (testMode ()) return testStore ().value (service + '\n' + account);
      return keychain::load (service, account);
    }

    bool store (QString const& service, QString const& account, QString const& secret)
    {
      if (testMode ()) {testStore ().insert (service + '\n' + account, secret); return true;}
      return keychain::store (service, account, secret);
    }

    bool remove (QString const& service, QString const& account)
    {
      if (testMode ()) return testStore ().remove (service + '\n' + account) > 0;
      return keychain::remove (service, account);
    }

    bool keychainAvailable () {return testMode () || keychain::available ();}

    QString clubLogBase ()
    {
      return testMode () ? localOnly ("NBM_TEST_CLUBLOG_URL") : QStringLiteral ("https://clublog.org");
    }

    QString telegramBase ()
    {
      return testMode () ? localOnly ("NBM_TEST_TELEGRAM_URL") : QStringLiteral ("https://api.telegram.org");
    }
  }

  // ---------------------------------------------------------------------------------------------------------------

  DxccOnline::DxccOnline (QSettings * settings, QString const& dataDir, std::function<QString ()> myCall, QObject * parent)
    : QObject {parent}
    , settings_ {settings}
    , myCall_ {std::move (myCall)}
    , nam_ {new QNetworkAccessManager {this}}
    , fetch_ {new ClubLogDxccFetch {nam_, QDir {dataDir}.absoluteFilePath ("clublog-dxcc.txt"), this}}
    , tg_ {new TelegramSender {nam_, this}}
  {
    // errore TLS (certificati radice vecchi su Windows 7, antivirus che ispeziona HTTPS): solo una riga nel registro,
    // nessun dialogo, nessun URL, e la richiesta fallisce (mai ignorare il certificato con le credenziali dentro)
    connect (nam_, &QNetworkAccessManager::sslErrors, this, [] (QNetworkReply *, QList<QSslError> const& errors) {
        LOG_INFO ("Club Log DXCC / Telegram: errore TLS (" << errors.size () << "), richiesta annullata");
      });
    fetch_->setStateStore (settings_);
    fetch_->setCallProvider (myCall_);
    // il nominativo si cambia nelle Impostazioni: un controllo al minuto (un confronto di stringhe), solo se acceso
    auto * callCheck = new QTimer {this};
    connect (callCheck, &QTimer::timeout, fetch_, &ClubLogDxccFetch::callMaybeChanged);
    callCheck->start (60000);
    fetch_->setCredentialProvider ([] {
        ClubLogDxccFetch::Credentials c;
        c.email = online::load (kClub, "email");
        c.password = online::load (kClub, "password");
        c.apiKey = online::load (kClub, "api-key");
        c.token = online::load (kClub, "api-token");
        return c;
      });
    if (testMode () && qEnvironmentVariableIsSet ("NBM_TEST_CLUBLOG_DELAY_MS"))
      fetch_->setStartupDelayMs (qEnvironmentVariableIntValue ("NBM_TEST_CLUBLOG_DELAY_MS"));
  }

  DxccOnline::~DxccOnline ()
  {
    setDxccAlertSink ({});
  }

  void DxccOnline::applySettings ()
  {
    bool const tgOn = settings_->value ("NBM/Telegram/On", false).toBool ();
    auto& rules = notifyRules ();
    rules.telegramAtno = tgOn && settings_->value ("NBM/Telegram/Atno", true).toBool ();
    rules.telegramNewBand = tgOn && settings_->value ("NBM/Telegram/NewBand", true).toBool ();
    tg_->setBaseUrl (online::telegramBase ());
    // portachiavi letto solo con Telegram acceso (su Linux ogni lettura e' un processo secret-tool)
    if (tgOn) tg_->setCredentials (online::load (telegram::service (), "bot-token"), online::load (telegram::service (), "chat-id"));
    else tg_->setCredentials ({}, {});
    if (tgOn && tg_->configured ())
      {
        QPointer<TelegramSender> tg {tg_};
        auto call = myCall_;
        setDxccAlertSink ([tg, call] (QString const& text, DxccAlertKind) {
            if (tg) tg->send (telegram::compose (text, call ? call () : QString {}, QDateTime::currentDateTimeUtc ()));
          });
      }
    else
      {
        setDxccAlertSink ({});
        if (tgOn) LOG_INFO ("TELEGRAM: acceso ma senza token o chat ID validi: nessun avviso");
      }
    fetch_->setBaseUrl (online::clubLogBase ());
    fetch_->setEnabled (settings_->value ("NBM/ClubLogDxcc/On", false).toBool ());
  }

  void DxccOnline::showDialog (QWidget * parent)
  {
    DxccOnlineDialog dlg {this, settings_, myCall_, parent};
    dlg.exec ();
  }

  // ---------------------------------------------------------------------------------------------------------------

  DxccOnlineDialog::DxccOnlineDialog (DxccOnline * owner, QSettings * settings, std::function<QString ()> myCall,
                                      QWidget * parent)
    : QDialog {parent}
    , owner_ {owner}
    , settings_ {settings}
    , myCall_ {std::move (myCall)}
  {
    setObjectName ("nbmDxccOnlineDialog");
    setWindowTitle (tr ("Club Log DXCC status and Telegram alerts"));
    auto * outer = new QVBoxLayout {this};

    // ---- Club Log ----
    auto * club = new QGroupBox {tr ("DXCC status from Club Log"), this};
    auto * cl = new QVBoxLayout {club};
    clubOn_ = new QCheckBox {tr ("Download the DXCC status from Club Log (at start-up and every 6 hours)"), club};
    clubOn_->setChecked (settings_->value ("NBM/ClubLogDxcc/On", false).toBool ());
    auto * clubInfo = new QLabel {tr ("Worked and confirmed DXCC per band, paper QSLs and QSOs made with other programs "
                                      "included, joined to the local log for the ATNO and new band alerts. It uses the "
                                      "Club Log credentials of the log upload (e-mail, application password, API key) "
                                      "or a Club Log API token."), club};
    clubInfo->setWordWrap (true);
    clubStatus_ = new QLabel {club};
    clubStatus_->setWordWrap (true);
    clubNow_ = new QPushButton {tr ("Download now"), club};
    auto * clubCred = new QPushButton {tr ("Club Log credentials…"), club};
    auto * ch = new QHBoxLayout;
    ch->addWidget (clubNow_);
    ch->addWidget (clubCred);
    ch->addStretch (1);
    cl->addWidget (clubOn_);
    cl->addWidget (clubInfo);
    cl->addWidget (clubStatus_);
    cl->addLayout (ch);
    outer->addWidget (club);

    // ---- Telegram ----
    auto * tg = new QGroupBox {tr ("Telegram alerts"), this};
    auto * tl = new QVBoxLayout {tg};
    tgOn_ = new QCheckBox {tr ("Send the DXCC alerts to Telegram"), tg};
    tgOn_->setChecked (settings_->value ("NBM/Telegram/On", false).toBool ());
    tgAtno_ = new QCheckBox {tr ("New DXCC (ATNO)"), tg};
    tgAtno_->setChecked (settings_->value ("NBM/Telegram/Atno", true).toBool ());
    tgNewBand_ = new QCheckBox {tr ("DXCC new on the band"), tg};
    tgNewBand_->setChecked (settings_->value ("NBM/Telegram/NewBand", true).toBool ());
    auto * th = new QHBoxLayout;
    th->addSpacing (20);
    th->addWidget (tgAtno_);
    th->addWidget (tgNewBand_);
    th->addStretch (1);
    auto * form = new QFormLayout;
    tgToken_ = new QLineEdit {tg};
    tgToken_->setEchoMode (QLineEdit::Password);
    bool const haveToken = !online::load (telegram::service (), "bot-token").isEmpty ();
    tgToken_->setPlaceholderText (haveToken ? tr (kStored.toUtf8 ().constData ()) : tr ("123456789:AA… (from @BotFather)"));
    tgChat_ = new QLineEdit {online::load (telegram::service (), "chat-id"), tg};
    tgChat_->setPlaceholderText (tr ("your user number, or @channel"));
    form->addRow (tr ("Bot token:"), tgToken_);
    form->addRow (tr ("Chat ID:"), tgChat_);
    auto * tgInfo = new QLabel {tr ("Create a bot with @BotFather and send it a message once; the chat ID is your Telegram "
                                    "user number. The token is kept only in the system keychain, never in the settings "
                                    "file or in the log."), tg};
    tgInfo->setWordWrap (true);
    auto * tgTest = new QPushButton {tr ("Test"), tg};
    auto * tgForget = new QPushButton {tr ("Forget token"), tg};
    tgForget->setEnabled (haveToken);
    tgResult_ = new QLabel {tg};
    tgResult_->setWordWrap (true);
    auto * tb = new QHBoxLayout;
    tb->addWidget (tgTest);
    tb->addWidget (tgForget);
    tb->addWidget (tgResult_, 1);
    tl->addWidget (tgOn_);
    tl->addLayout (th);
    tl->addLayout (form);
    tl->addWidget (tgInfo);
    tl->addLayout (tb);
    outer->addWidget (tg);

    if (!online::keychainAvailable ())
      {
        auto * warn = new QLabel {tr ("No system keychain: credentials last only for this session."), this};
        warn->setWordWrap (true);
        outer->addWidget (warn);
      }

    auto * buttons = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this};
    outer->addWidget (buttons);
    connect (buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect (buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto enableTg = [this] (bool on) {tgAtno_->setEnabled (on); tgNewBand_->setEnabled (on);};
    connect (tgOn_, &QCheckBox::toggled, this, enableTg);
    enableTg (tgOn_->isChecked ());
    connect (clubOn_, &QCheckBox::toggled, this, [this] {refreshStatus ();});
    connect (clubCred, &QPushButton::clicked, this, [this] {askClubLogCredentials ();});
    connect (clubNow_, &QPushButton::clicked, this, [this] {
        // «Scarica ora» accende subito lo scarico (la casella e' gia' spuntata)
        // (non salvato: con Annulla applySettings lo rispegne)
        if (!owner_->fetcher ()->enabled ())
          {
            owner_->fetcher ()->setBaseUrl (online::clubLogBase ());
            owner_->fetcher ()->setEnabled (true);
          }
        owner_->fetcher ()->fetchNow ();
        refreshStatus ();
      });
    connect (owner_->fetcher (), &ClubLogDxccFetch::updated, this, [this] {refreshStatus ();});
    connect (tgForget, &QPushButton::clicked, this, [this, tgForget] {
        online::remove (telegram::service (), "bot-token");
        tgToken_->clear ();
        tgToken_->setPlaceholderText (tr ("123456789:AA… (from @BotFather)"));
        tgForget->setEnabled (false);
        tgResult_->setText (tr ("Token removed from the keychain."));
        fitHeight ();
        owner_->applySettings ();
      });
    connect (tgTest, &QPushButton::clicked, this, [this] {
        auto token = tgToken_->text ().trimmed ();
        if (token.isEmpty ()) token = online::load (telegram::service (), "bot-token");
        auto const chat = tgChat_->text ().trimmed ();
        if (!telegram::validToken (token)) {tgResult_->setText (tr ("The bot token is not valid.")); return;}
        if (!telegram::validChatId (chat)) {tgResult_->setText (tr ("The chat ID is not valid.")); return;}
        auto const base = online::telegramBase ();
        if (base.isEmpty ()) {tgResult_->setText (tr ("No Telegram server in test mode.")); return;}
        owner_->telegram ()->setBaseUrl (base);
        tgResult_->setText (tr ("Sending…"));
        fitHeight ();
        QPointer<DxccOnlineDialog> self {this};
        owner_->telegram ()->test (token, chat,
                                   telegram::compose (tr ("Test message: the DXCC alerts will arrive here."),
                                                      myCall_ ? myCall_ () : QString {}, QDateTime::currentDateTimeUtc ()),
                                   [self] (bool ok, QString detail) {
                                     if (!self) return;
                                     self->tgResult_->setText (ok ? tr ("Test: message sent.")
                                                                  : tr ("Test failed: %1").arg (detail));
                                     self->fitHeight ();
                                   });
      });
    refreshStatus ();
  }

  void DxccOnlineDialog::refreshStatus ()
  {
    auto * f = owner_->fetcher ();
    clubStatus_->setText (f->statusText ());
    clubNow_->setEnabled (clubOn_->isChecked () && !f->busy ());
    fitHeight ();
  }

  // IC8TEM-Claude (11/12, voce 34 seguito, prova a vista): un testo che va a capo dopo l'apertura (stato dello
  // scarico, esito della prova) non allunga da solo la finestra e l'ultima riga di spiegazione restava tagliata;
  // qui la finestra cresce in altezza (mai si restringe, mai cambia larghezza)
  void DxccOnlineDialog::showEvent (QShowEvent * e)
  {
    QDialog::showEvent (e);
    // all'apertura con lo stato gia' su due righe la prima misura di Qt veniva bassa (pulsanti schiacciati)
    QTimer::singleShot (0, this, [this] {fitHeight ();});
  }

  void DxccOnlineDialog::fitHeight ()
  {
    auto * l = layout ();
    if (!l || !isVisible ()) return;
    l->activate ();
    int const need = qMax (l->totalMinimumSize ().height (),
                           l->hasHeightForWidth () ? l->totalHeightForWidth (width ()) : l->totalSizeHint ().height ());
    if (need > height ()) resize (width (), need);
  }

  void DxccOnlineDialog::askClubLogCredentials ()
  {
    QDialog d {this};
    d.setWindowTitle (tr ("Club Log credentials (system keychain)"));
    auto * form = new QFormLayout {&d};
    auto * email = new QLineEdit {online::load (kClub, "email"), &d};
    auto secret = [&d] (QString const& account) {
        auto * e = new QLineEdit {&d};
        e->setEchoMode (QLineEdit::Password);
        if (!online::load (kClub, account).isEmpty ()) e->setPlaceholderText (tr (kStored.toUtf8 ().constData ()));
        return e;
      };
    auto * pass = secret ("password");
    auto * api = secret ("api-key");
    auto * token = secret ("api-token");
    form->addRow (tr ("E-mail:"), email);
    form->addRow (tr ("Application password:"), pass);
    form->addRow (tr ("Application API key:"), api);
    form->addRow (tr ("API token (cl_…, optional):"), token);
    auto * hint = new QLabel {tr ("The same credentials are used for the QSO upload to Club Log. Empty fields keep the "
                                  "stored value."), &d};
    hint->setWordWrap (true);
    form->addRow (hint);
    auto * bb = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &d};
    form->addRow (bb);
    connect (bb, &QDialogButtonBox::accepted, &d, &QDialog::accept);
    connect (bb, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    if (d.exec () != QDialog::Accepted) return;
    bool okAll = true;
    if (!email->text ().trimmed ().isEmpty ()) okAll &= online::store (kClub, "email", email->text ().trimmed ());
    if (!pass->text ().isEmpty ()) okAll &= online::store (kClub, "password", pass->text ());
    if (!api->text ().trimmed ().isEmpty ()) okAll &= online::store (kClub, "api-key", api->text ().trimmed ());
    if (!token->text ().trimmed ().isEmpty ()) okAll &= online::store (kClub, "api-token", token->text ().trimmed ());
    if (!okAll) QMessageBox::warning (this, windowTitle (), tr ("The system keychain did not accept the credentials."));
    owner_->fetcher ()->credentialsChanged ();
    refreshStatus ();
  }

  void DxccOnlineDialog::accept ()
  {
    auto const token = tgToken_->text ().trimmed ();
    auto const chat = tgChat_->text ().trimmed ();
    if (!token.isEmpty () && !telegram::validToken (token))
      {
        QMessageBox::warning (this, windowTitle (), tr ("The bot token is not valid."));
        return;
      }
    if (!chat.isEmpty () && !telegram::validChatId (chat))
      {
        QMessageBox::warning (this, windowTitle (), tr ("The chat ID is not valid."));
        return;
      }
    if (!token.isEmpty () && !online::store (telegram::service (), "bot-token", token))
      QMessageBox::warning (this, windowTitle (), tr ("The system keychain did not accept the bot token."));
    if (chat.isEmpty ()) online::remove (telegram::service (), "chat-id");
    else online::store (telegram::service (), "chat-id", chat);
    settings_->setValue ("NBM/ClubLogDxcc/On", clubOn_->isChecked ());
    settings_->setValue ("NBM/Telegram/On", tgOn_->isChecked ());
    settings_->setValue ("NBM/Telegram/Atno", tgAtno_->isChecked ());
    settings_->setValue ("NBM/Telegram/NewBand", tgNewBand_->isChecked ());
    owner_->applySettings ();
    if (tgOn_->isChecked () && !owner_->telegram ()->configured ())
      QMessageBox::information (this, windowTitle (), tr ("Telegram alerts need a valid bot token and chat ID."));
    QDialog::accept ();
  }

  void DxccOnlineDialog::reject ()
  {
    owner_->applySettings ();   // «Scarica ora» puo' aver acceso lo scarico solo per questa finestra
    QDialog::reject ();
  }

  // ---------------------------------------------------------------------------------------------------------------

  DxccOnline * installDxccOnline (QMainWindow * window, QSettings * settings, std::function<QString ()> myCall)
  {
    auto const dataDir = QStandardPaths::writableLocation (QStandardPaths::DataLocation);
    auto * online = new DxccOnline {settings, dataDir, std::move (myCall), window};
    online->applySettings ();
    QPointer<QMainWindow> w {window};
    QPointer<DxccOnline> o {online};
    // il menu dell'invio del log (mainwindow_nbmnew.cpp) nasce nello stesso costruttore: si cerca dopo
    QTimer::singleShot (0, window, [w, o] {
        if (!w || !o) return;
        auto * menu = w->findChild<QMenu *> (QStringLiteral ("nbmMenuLogUpload"));
        if (!menu)
          {
            LOG_INFO ("Club Log DXCC / Telegram: menu dell'invio del log non trovato, voce non aggiunta");
            return;
          }
        menu->addSeparator ();
        auto * a = menu->addAction (QCoreApplication::translate ("nbm::DxccOnlineDialog",
                                                                 "Club Log DXCC status and Telegram alerts…"));
        a->setObjectName (QStringLiteral ("nbmActionDxccOnline"));
        QObject::connect (a, &QAction::triggered, o, [w, o] {if (w && o) o->showDialog (w);});
      });
    // prova a vista (solo --test-mode + NBM_TEST_GUI + NBM_DXCC_ONLINE_DEMO): apre la finestra (non modale) dopo 3 s
    // e, con NBM_GRAB_DXCC_DIALOG=<png>, ne salva la foto 4 s dopo (dopo lo scarico dal server finto)
    if (testMode () && qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_DXCC_ONLINE_DEMO"))
      QTimer::singleShot (3000, window, [w, o] {
          if (!w || !o) return;
          auto * dlg = new DxccOnlineDialog {o, o->settings (), {}, w};
          dlg->setAttribute (Qt::WA_DeleteOnClose);
          dlg->show ();
          auto const png = qEnvironmentVariable ("NBM_GRAB_DXCC_DIALOG");
          if (!png.isEmpty ())
            QTimer::singleShot (4000, dlg, [dlg, png] {
                LOG_INFO ("Demo Club Log DXCC / Telegram: foto della finestra " << (dlg->grab ().save (png) ? "salvata" : "NON salvata"));
              });
        });
    return online;
  }
}
