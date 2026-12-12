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
#include <QHelpEvent>
#include <QLabel>
#include <QSettings>
#include <QTextBrowser>
#include <QToolTip>
#include <QVBoxLayout>

#include "logbook/logbook.h"
#include "logbook/AD1CCty.hpp"
#include "widgets/NbmKeychain.hpp"
#include "widgets/NbmCallInfoOnline.hpp"
#include "Logger.hpp"
#include "moc_NbmCallInfo.cpp"

namespace
{
  QString const kQrzService {QStringLiteral ("NBMODES-IC8TEM/qrz-xml")};
  QString const kQrzUserKey {QStringLiteral ("NBM/QrzXml/User")};
  // voce 171: HamQTH, stesse regole di QRZ.com
  QString const kHamQthService {QStringLiteral ("NBMODES-IC8TEM/hamqth")};
  QString const kHamQthUserKey {QStringLiteral ("NBM/HamQth/User")};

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
    , online_ {new callinfo::OnlineClient {this}}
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
    onlineHead_ = heading (QStringLiteral ("QRZ.com"), this);
    onlineHead_->setObjectName (QStringLiteral ("nbmOnlineHead"));
    qrzRow->addWidget (onlineHead_);
    qrzRow->addStretch (1);
    auto * access = new QPushButton {tr ("QRZ.com access…"), this};
    access->setObjectName (QStringLiteral ("nbmQrzAccessButton"));
    access->setToolTip (tr ("User and password of the QRZ.com XML subscription"));
    access->setAutoDefault (false);
    connect (access, &QPushButton::clicked, this, &CallInfo::editQrzAccess);
    qrzRow->addWidget (access);
    // voce 171: HamQTH (gratuito) quando QRZ.com non e' configurato
    auto * hq = new QPushButton {tr ("HamQTH access…"), this};
    hq->setObjectName (QStringLiteral ("nbmHamQthAccessButton"));
    hq->setToolTip (tr ("User and password of HamQTH.com (free), used when QRZ.com is not configured"));
    hq->setAutoDefault (false);
    connect (hq, &QPushButton::clicked, this, &CallInfo::editHamQthAccess);
    qrzRow->addWidget (hq);
    v->addLayout (qrzRow);
    qrz_ = box (this);
    v->addWidget (qrz_, 1);
    connect (online_, &callinfo::OnlineClient::result, this,
             [this] (QString const& call, callinfo::Qrz const& r, QString const& status) {
        // nel registro niente credenziali: solo fonte ed esito
        LOG_INFO ("Info nominativo " << callinfo::onlineName (online_->source ()).toStdString () << ": "
                  << call.toStdString () << (r.found () ? " trovato" : " non trovato")
                  << (status.isEmpty () && r.error.isEmpty () ? std::string {}
                      : " - " + (status.isEmpty () ? r.error : status).toStdString ()));
        if (call != call_) return;   // nel frattempo e' cambiato il nominativo
        showQrz (r, status);
      });
    resize (360, 520);
    refresh ();
  }

  bool CallInfo::cachedOnline (QString const& call, callinfo::Qrz * out) const
  {
    return online_->cached (call, out);
  }

  void CallInfo::showOnlineHead ()
  {
    auto const n = callinfo::onlineName (online_->source ());
    onlineHead_->setText (n.isEmpty () ? QStringLiteral ("QRZ.com / HamQTH") : n);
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

  // IC8TEM-Claude (9/12, voce 89): il dialogo si nasconde e non si chiude: senza questo la copia del log restava
  // in memoria per tutta la sessione. Alla riapertura refresh () la rilegge (dati identici)
  // (voce 397 D5: ora si libera solo l'indice compatto, circa 16 byte per QSO)
  void CallInfo::hideEvent (QHideEvent * e)
  {
    logCache_.release ();
    QDialog::hideEvent (e);
  }

  void CallInfo::refresh ()
  {
    facts_ = factsFor (log_, logCache_, call_, grid_, myGrid_, band_, mode_);
    local_->setHtml (callinfo::html (facts_));
  }

  // voce 171: la stessa scheda per la finestra e per il fumetto della compatta (log letto da cache, solo lettura)
  callinfo::Facts CallInfo::factsFor (LogBook const& log, callinfo::LogCache& cache, QString const& call,
                                      QString const& grid, QString const& myGrid, QString const& band,
                                      QString const& mode)
  {
    callinfo::Facts f;
    f.call = call;
    f.grid = grid;
    f.band = band;
    bool haveCty = false;
    AD1CCty::Record rec;
    if (!call.isEmpty () && log.countries ())
      {
        rec = log.countries ()->lookup (call);
        // IC8TEM-Claude (10/12, voce 116): stessa entita' del «nuovo» (log_.match): con le entita' WAE accese
        // IH9xxx e' «African Italy», non «Italy» segnato nuovo quando l'Italia e' gia' lavorata
        auto const& id = rec.identity (log.entity_view ());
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
        log.match (call, mode, grid, rec, callB4, countryB4, gridB4, contB4, cqB4, ituB4, band);
        f.newCall = !callB4;
        f.newDxcc = haveCty && !countryB4;
        f.newGrid = !grid.isEmpty () && !gridB4;
        f.newContinent = haveCty && !contB4;
        f.newCq = haveCty && !cqB4;
        f.newItu = haveCty && !ituB4;
        // IC8TEM-Claude (12/12, voce 397 D5, IC8TEM: «Meno RAM»): dal file solo i record di questo nominativo
        // (indice compatto in LogCache), non piu' tutto il log in memoria; stessa storia di prima
        f.hist = cache.history (log.path (), call);
      }
    callinfo::setDistance (f, myGrid, haveCty, rec.latitude, rec.longtitude);
    return f;
  }

  void CallInfo::showQrz (callinfo::Qrz const& q, QString const& status)
  {
    qrz_->setHtml (callinfo::qrzHtml (q, status));
  }

  void CallInfo::lookupQrz ()
  {
    // solo le credenziali gia' inserite nel programma: niente richiesta se mancano. Voce 171: QRZ.com prima;
    // il portachiavi di HamQTH si legge solo se QRZ.com non e' configurato
    auto const access = [this] (QString const& key, QString const& service, QString& user, QString& pass) {
        user = settings_ ? settings_->value (key).toString ().trimmed () : QString {};
        pass = user.isEmpty () ? QString {} : keychain::load (service, user);
        return !user.isEmpty () && !pass.isEmpty ();
      };
    QString user, pass;
    auto src = callinfo::onlineSource (access (kQrzUserKey, kQrzService, user, pass), false);
    if (src == callinfo::Online::None)
      src = callinfo::onlineSource (false, access (kHamQthUserKey, kHamQthService, user, pass));
    online_->setAccess (src, user, pass);
    showOnlineHead ();   // revisione: titolo giusto (HamQTH) anche senza nominativo
    if (call_.isEmpty ()) {showQrz ({}, tr ("No DX call")); return;}
    if (src == callinfo::Online::None) {showQrz ({}, tr ("not configured")); return;}
    if (!online_->cached (call_)) showQrz ({}, tr ("searching…"));
    online_->lookup (call_);
  }

  void CallInfo::editQrzAccess ()
  {
    editAccess (callinfo::Online::Qrz);
  }

  void CallInfo::editHamQthAccess ()
  {
    editAccess (callinfo::Online::HamQth);
  }

  // voce 171: la stessa maschera per QRZ.com e HamQTH (solo testi, chiave e voce del portachiavi cambiano)
  void CallInfo::editAccess (callinfo::Online which)
  {
    if (!settings_) return;
    bool const isQrz = which == callinfo::Online::Qrz;
    auto const& userKey = isQrz ? kQrzUserKey : kHamQthUserKey;
    auto const& service = isQrz ? kQrzService : kHamQthService;
    auto const oldUser = settings_->value (userKey).toString ().trimmed ();
    bool const kc = keychain::available ();
    // si guarda solo se una password c'e': non si mostra mai
    bool const hasPass = kc && !oldUser.isEmpty () && !keychain::load (service, oldUser).isEmpty ();

    QDialog dlg {this};
    dlg.setObjectName (isQrz ? QStringLiteral ("nbmQrzAccess") : QStringLiteral ("nbmHamQthAccess"));
    dlg.setWindowTitle (isQrz ? tr ("QRZ.com access") : tr ("HamQTH access"));
    auto * v = new QVBoxLayout {&dlg};
    auto * intro = new QLabel {isQrz
                               ? tr ("Name, address and locator come from the QRZ.com XML service, which needs "
                                     "a QRZ.com XML subscription. The password is kept in the system keychain, "
                                     "never in the settings file.")
                               : tr ("Name, address and locator come from HamQTH.com (free account), used when "
                                     "QRZ.com is not configured. The password is kept in the system keychain, "
                                     "never in the settings file."), &dlg};
    intro->setWordWrap (true);
    v->addWidget (intro);
    auto * form = new QFormLayout;
    auto * user = new QLineEdit {oldUser, &dlg};
    user->setObjectName (isQrz ? QStringLiteral ("nbmQrzUser") : QStringLiteral ("nbmHamQthUser"));
    user->setPlaceholderText (isQrz ? tr ("your callsign on QRZ.com") : tr ("your user name on HamQTH"));
    auto * pass = new QLineEdit {&dlg};
    pass->setObjectName (isQrz ? QStringLiteral ("nbmQrzPassword") : QStringLiteral ("nbmHamQthPassword"));
    pass->setEchoMode (QLineEdit::Password);
    pass->setPlaceholderText (hasPass ? tr ("saved – leave empty to keep it")
                              : isQrz ? tr ("QRZ.com password") : tr ("HamQTH password"));
    pass->setEnabled (kc);
    form->addRow (tr ("User:"), user);
    form->addRow (tr ("Password:"), pass);
    v->addLayout (form);
    auto * note = new QLabel {&dlg};
    note->setObjectName (QStringLiteral ("nbmMuted"));
    note->setWordWrap (true);
    note->setText (!kc ? tr ("System keychain not available: the password cannot be saved.")
                   : isQrz ? tr ("Empty user and Save: the QRZ.com access is removed.")
                   : tr ("Empty user and Save: the HamQTH access is removed."));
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
    // (voce 171: NBM_HAMQTHFORM_GRAB per la maschera di HamQTH)
    char const * const grabVar = isQrz ? "NBM_QRZFORM_GRAB" : "NBM_HAMQTHFORM_GRAB";
    if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet (grabVar))
      QTimer::singleShot (1500, &dlg, [&dlg, grabVar] {
          auto const file = qEnvironmentVariable (grabVar);
          auto const ok = dlg.grab ().save (file);
          LOG_INFO ("Prova maschera accesso " << grabVar << ": salvata in " << file.toStdString () << (ok ? "" : " (errore)"));
          dlg.reject ();
        });
    if (dlg.exec () != QDialog::Accepted) return;

    auto const plan = callinfo::qrzSavePlan (oldUser, user->text (), kc ? pass->text () : QString {});
    if (!plan.removeUser.isEmpty () && kc) keychain::remove (service, plan.removeUser);
    if (plan.user.isEmpty ()) settings_->remove (userKey);
    else settings_->setValue (userKey, plan.user);
    bool stored = false;
    if (plan.storePass) stored = keychain::store (service, plan.user, pass->text ());
    // nel registro niente credenziali: solo cosa e' stato fatto
    std::string what {"tolto"};
    if (!plan.user.isEmpty ())
      what = std::string {"utente salvato, password "}
        + (plan.storePass ? (stored ? "nel portachiavi" : "NON salvata") : "invariata");
    LOG_INFO ("Accesso " << callinfo::onlineName (which).toStdString () << ": " << what);
    // nuova sessione con le credenziali nuove (anche se l'utente e la password restano uguali)
    online_->setAccess (callinfo::Online::None, {}, {});
    lookupQrz ();
  }

  // ---- voce 171: fumetto del Nominativo DX nella vista compatta ----
  CallInfoTip::CallInfoTip (LogBook const& log, QWidget * field, StationFn station, OnlineFn online, QObject * parent,
                            CacheFn shared)
    : QObject {parent}
    , log_ {log}
    , field_ {field}
    , station_ {std::move (station)}
    , online_ {std::move (online)}
    , shared_ {std::move (shared)}
    , release_ {new QTimer {this}}
  {
    release_->setSingleShot (true);
    release_->setInterval (60000);
    connect (release_, &QTimer::timeout, this, [this] {releaseNow ();});
    if (field_) field_->installEventFilter (this);
  }

  void CallInfoTip::releaseNow ()
  {
    cache_.release ();
    lastKey_.clear ();
    lastHtml_.clear ();
  }

  QString CallInfoTip::text ()
  {
    if (!station_) return {};
    auto const st = station_ ();
    auto const call = st.call.trimmed ().toUpper ();
    if (!st.on || call.isEmpty ()) return {};
    callinfo::Qrz online;
    bool const haveOnline = online_ && online_ (call, &online);
    // ultimo testo riusato se non e' cambiato niente (log compreso: data e dimensione del file)
    QFileInfo const fi {log_.path ()};
    // (revisione: anche le entita' WAE accese o spente, che cambiano il «nuovo» di IH9/IT9)
    auto const key = QStringList {call, st.grid.trimmed ().toUpper (), st.myGrid, st.band, st.mode,
                                  QString::number (int (log_.entity_view ())),
                                  fi.lastModified ().toString (Qt::ISODateWithMs), QString::number (fi.size ()),
                                  haveOnline ? online.service + online.call + online.name + online.grid : QString {}}
                       .join (QLatin1Char ('|'));
    release_->start ();
    if (key == lastKey_ && !lastHtml_.isEmpty ()) return lastHtml_;
    ++computed_;
    // revisione (11/12): con la finestra aperta si usa la sua copia del log (una sola copia in memoria)
    auto * const shared = shared_ ? shared_ () : nullptr;
    if (shared) cache_.release ();
    auto const f = CallInfo::factsFor (log_, shared ? *shared : cache_, call, st.grid.trimmed ().toUpper (), st.myGrid.trimmed ().toUpper (),
                                       st.band, st.mode);
    lastKey_ = key;
    lastHtml_ = callinfo::tipHtml (f, haveOnline ? online : callinfo::Qrz {});
    return lastHtml_;
  }

  bool CallInfoTip::eventFilter (QObject * o, QEvent * e)
  {
    if (o == field_ && e->type () == QEvent::ToolTip)
      {
        auto const t = text ();
        if (!t.isEmpty ())
          {
            QToolTip::showText (static_cast<QHelpEvent *> (e)->globalPos (), t, field_);
            return true;
          }
      }
    return QObject::eventFilter (o, e);
  }
}
