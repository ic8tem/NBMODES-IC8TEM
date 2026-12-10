// SPDX-License-Identifier: GPL-3.0-or-later
#include "widgets/NbmCallInfo.hpp"

#include <QDialogButtonBox>
#include <QFile>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QTimer>
#include <QFileInfo>
#include <QLabel>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSettings>
#include <QTextBrowser>
#include <QUrl>
#include <QUrlQuery>
#include <QVBoxLayout>

#include "logbook/logbook.h"
#include "logbook/AD1CCty.hpp"
#include "widgets/NbmKeychain.hpp"
#include "Logger.hpp"
#include "moc_NbmCallInfo.cpp"

namespace
{
  QString const kQrzService {QStringLiteral ("NBMODES-IC8TEM/qrz-xml")};
  QString const kQrzUserKey {QStringLiteral ("NBM/QrzXml/User")};
  QUrl const kQrzUrl {QStringLiteral ("https://xmldata.qrz.com/xml/current/")};

  QLabel * heading (QString const& text, QWidget * parent)
  {
    auto * l = new QLabel {text, parent};
    auto f = l->font ();
    f.setBold (true);
    l->setFont (f);
    return l;
  }

  QTextBrowser * box (QWidget * parent)
  {
    auto * b = new QTextBrowser {parent};
    b->setOpenLinks (false);
    b->setFrameShape (QFrame::StyledPanel);
    return b;
  }
}

namespace nbm
{
  CallInfo::CallInfo (LogBook const& log, QSettings * settings, QWidget * parent)
    : QDialog {parent, Qt::Tool}
    , log_ {log}
    , settings_ {settings}
  {
    setObjectName (QStringLiteral ("nbmCallInfo"));
    setWindowTitle (QStringLiteral ("NBMODES-IC8TEM – ") + tr ("Callsign info"));
    auto * v = new QVBoxLayout {this};
    v->setContentsMargins (10, 10, 10, 10);
    v->setSpacing (6);
    v->addWidget (heading (tr ("From cty.dat and the log (new in bold)"), this));
    local_ = box (this);
    v->addWidget (local_, 4);
    auto * qrzRow = new QHBoxLayout;
    qrzRow->addWidget (heading (QStringLiteral ("QRZ.com"), this));
    qrzRow->addStretch (1);
    auto * access = new QPushButton {tr ("QRZ.com access…"), this};
    access->setObjectName (QStringLiteral ("nbmQrzAccessButton"));
    access->setToolTip (tr ("User and password of the QRZ.com XML subscription"));
    access->setAutoDefault (false);
    connect (access, &QPushButton::clicked, this, &CallInfo::editQrzAccess);
    qrzRow->addWidget (access);
    v->addLayout (qrzRow);
    qrz_ = box (this);
    v->addWidget (qrz_, 1);
    resize (360, 520);
    refresh ();
  }

  void CallInfo::setStation (QString const& call, QString const& grid, QString const& myGrid,
                             QString const& band, QString const& mode)
  {
    auto const c = call.trimmed ().toUpper ();
    auto const g = grid.trimmed ().toUpper ();
    if (c == call_ && g == grid_ && myGrid == myGrid_ && band == band_ && mode == mode_) return;
    bool const newCall = c != call_;
    call_ = c;
    grid_ = g;
    myGrid_ = myGrid.trimmed ().toUpper ();
    band_ = band;
    mode_ = mode;
    refresh ();
    if (newCall || qrz_->toPlainText ().isEmpty ()) lookupQrz ();
  }

  QStringList const& CallInfo::logRecords ()
  {
    // il log ADIF si rilegge solo se il file e' cambiato (solo lettura)
    return logCache_.records (log_.path ());
  }

  // IC8TEM-Claude (9/12, voce 89): il dialogo si nasconde e non si chiude: senza questo la copia del log restava
  // in memoria per tutta la sessione. Alla riapertura refresh () la rilegge (dati identici)
  void CallInfo::hideEvent (QHideEvent * e)
  {
    logCache_.release ();
    QDialog::hideEvent (e);
  }

  void CallInfo::refresh ()
  {
    callinfo::Facts f;
    f.call = call_;
    f.grid = grid_;
    f.band = band_;
    bool haveCty = false;
    AD1CCty::Record rec;
    if (!call_.isEmpty () && log_.countries ())
      {
        rec = log_.countries ()->lookup (call_);
        // IC8TEM-Claude (10/12, voce 116): stessa entita' del «nuovo» (log_.match): con le entita' WAE accese
        // IH9xxx e' «African Italy», non «Italy» segnato nuovo quando l'Italia e' gia' lavorata
        auto const& id = rec.identity (log_.entity_view ());
        if (!id.name.isEmpty ())
          {
            haveCty = true;
            f.entity = id.name;
            f.prefix = id.primary_prefix;
            f.continent = QString::fromLatin1 (AD1CCty::continent (rec.continent));
            f.cqZone = rec.CQ_zone;
            f.ituZone = rec.ITU_zone;
          }
        bool callB4, countryB4, gridB4, contB4, cqB4, ituB4;
        log_.match (call_, mode_, grid_, rec, callB4, countryB4, gridB4, contB4, cqB4, ituB4, band_);
        f.newCall = !callB4;
        f.newDxcc = haveCty && !countryB4;
        f.newGrid = !grid_.isEmpty () && !gridB4;
        f.newContinent = haveCty && !contB4;
        f.newCq = haveCty && !cqB4;
        f.newItu = haveCty && !ituB4;
        f.hist = callinfo::history (call_, logRecords ());
      }
    callinfo::setDistance (f, myGrid_, haveCty, rec.latitude, rec.longtitude);
    facts_ = f;
    local_->setHtml (callinfo::html (f));
  }

  void CallInfo::showQrz (callinfo::Qrz const& q, QString const& status)
  {
    qrz_->setHtml (callinfo::qrzHtml (q, status));
  }

  void CallInfo::lookupQrz ()
  {
    if (call_.isEmpty ()) {showQrz ({}, tr ("No DX call")); return;}
    // solo le credenziali gia' inserite nel programma: niente richiesta se mancano
    auto const user = settings_ ? settings_->value (kQrzUserKey).toString ().trimmed () : QString {};
    auto const pass = user.isEmpty () ? QString {} : keychain::load (kQrzService, user);
    if (user.isEmpty () || pass.isEmpty ()) {showQrz ({}, tr ("not configured")); return;}
    if (qrzCache_.contains (call_)) {showQrz (qrzCache_.value (call_)); return;}
    if (!net_) net_ = new QNetworkAccessManager {this};
    showQrz ({}, tr ("searching…"));
    qrzPending_ = call_;
    QUrlQuery q;
    if (qrzKey_.isEmpty ())
      {
        q.addQueryItem ("username", user);
        q.addQueryItem ("password", pass);
        q.addQueryItem ("agent", "NBMODES-IC8TEM");
      }
    else q.addQueryItem ("s", qrzKey_);
    q.addQueryItem ("callsign", call_);
    QNetworkRequest req {kQrzUrl};
    req.setHeader (QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
    req.setRawHeader ("User-Agent", "NBMODES-IC8TEM");
    auto * reply = net_->post (req, q.query (QUrl::FullyEncoded).toUtf8 ());
    auto const asked = call_;
    bool const withKey = !qrzKey_.isEmpty ();
    connect (reply, &QNetworkReply::finished, this, [this, reply, asked, withKey] {
        reply->deleteLater ();
        auto const r = callinfo::parseQrz (reply->readAll ());
        if (!r.sessionKey.isEmpty ()) qrzKey_ = r.sessionKey;
        // sessione scaduta: si rifa' l'accesso una volta sola
        if (withKey && r.sessionKey.isEmpty () && !r.found ()) qrzKey_.clear ();
        // nel registro niente credenziali: solo esito
        LOG_INFO ("Info nominativo QRZ: " << asked.toStdString () << (r.found () ? " trovato" : " non trovato")
                  << (r.error.isEmpty () ? std::string {} : " - " + r.error.toStdString ()));
        if (r.found () || r.error.contains ("not found", Qt::CaseInsensitive)) qrzCache_.insert (asked, r);
        if (asked != call_) return;   // nel frattempo e' cambiato il nominativo
        if (withKey && qrzKey_.isEmpty ()) {lookupQrz (); return;}
        showQrz (r, reply->error () != QNetworkReply::NoError && !r.found () && r.error.isEmpty ()
                 ? reply->errorString () : QString {});
      });
  }

  void CallInfo::editQrzAccess ()
  {
    if (!settings_) return;
    auto const oldUser = settings_->value (kQrzUserKey).toString ().trimmed ();
    bool const kc = keychain::available ();
    // si guarda solo se una password c'e': non si mostra mai
    bool const hasPass = kc && !oldUser.isEmpty () && !keychain::load (kQrzService, oldUser).isEmpty ();

    QDialog dlg {this};
    dlg.setObjectName (QStringLiteral ("nbmQrzAccess"));
    dlg.setWindowTitle (tr ("QRZ.com access"));
    auto * v = new QVBoxLayout {&dlg};
    auto * intro = new QLabel {tr ("Name, address and locator come from the QRZ.com XML service, which needs "
                                   "a QRZ.com XML subscription. The password is kept in the system keychain, "
                                   "never in the settings file."), &dlg};
    intro->setWordWrap (true);
    v->addWidget (intro);
    auto * form = new QFormLayout;
    auto * user = new QLineEdit {oldUser, &dlg};
    user->setObjectName (QStringLiteral ("nbmQrzUser"));
    user->setPlaceholderText (tr ("your callsign on QRZ.com"));
    auto * pass = new QLineEdit {&dlg};
    pass->setObjectName (QStringLiteral ("nbmQrzPassword"));
    pass->setEchoMode (QLineEdit::Password);
    pass->setPlaceholderText (hasPass ? tr ("saved – leave empty to keep it") : tr ("QRZ.com password"));
    pass->setEnabled (kc);
    form->addRow (tr ("User:"), user);
    form->addRow (tr ("Password:"), pass);
    v->addLayout (form);
    auto * note = new QLabel {&dlg};
    note->setObjectName (QStringLiteral ("nbmMuted"));
    note->setWordWrap (true);
    note->setText (kc ? tr ("Empty user and Save: the QRZ.com access is removed.")
                      : tr ("System keychain not available: the password cannot be saved."));
    v->addWidget (note);
    auto * buttons = new QDialogButtonBox {QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dlg};
    auto * removeBtn = buttons->addButton (tr ("Remove access"), QDialogButtonBox::DestructiveRole);
    removeBtn->setEnabled (!oldUser.isEmpty () || hasPass);
    connect (buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect (buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    connect (removeBtn, &QPushButton::clicked, &dlg, [&dlg, user, pass] {
        user->clear ();
        pass->clear ();
        dlg.accept ();
      });
    v->addWidget (buttons);
    if (oldUser.isEmpty ()) user->setFocus (); else pass->setFocus ();
    // prova a vista: immagine della maschera e chiusura con Annulla, senza salvare nulla
    if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_QRZFORM_GRAB"))
      QTimer::singleShot (1500, &dlg, [&dlg] {
          auto const file = qEnvironmentVariable ("NBM_QRZFORM_GRAB");
          auto const ok = dlg.grab ().save (file);
          LOG_INFO ("Prova maschera accesso QRZ: salvata in " << file.toStdString () << (ok ? "" : " (errore)"));
          dlg.reject ();
        });
    if (dlg.exec () != QDialog::Accepted) return;

    auto const plan = callinfo::qrzSavePlan (oldUser, user->text (), kc ? pass->text () : QString {});
    if (!plan.removeUser.isEmpty () && kc) keychain::remove (kQrzService, plan.removeUser);
    if (plan.user.isEmpty ()) settings_->remove (kQrzUserKey);
    else settings_->setValue (kQrzUserKey, plan.user);
    bool stored = false;
    if (plan.storePass) stored = keychain::store (kQrzService, plan.user, pass->text ());
    // nel registro niente credenziali: solo cosa e' stato fatto
    std::string what {"tolto"};
    if (!plan.user.isEmpty ())
      what = std::string {"utente salvato, password "}
        + (plan.storePass ? (stored ? "nel portachiavi" : "NON salvata") : "invariata");
    LOG_INFO ("Accesso QRZ.com: " << what);
    // nuova sessione con le credenziali nuove
    qrzKey_.clear ();
    qrzCache_.clear ();
    lookupQrz ();
  }
}
