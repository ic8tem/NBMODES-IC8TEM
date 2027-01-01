// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmTelnetWindow.hpp"
#include "NbmClusterCall.hpp"
#include "NbmClusterSettingsPanel.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QCloseEvent>
#include <QDateTime>
#include <QFontDatabase>
#include <QFontDialog>
#include <QFontInfo>
#include <QFontMetricsF>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScreen>
#include <QScrollArea>
#include <QSettings>
#include <QSignalBlocker>
#include <QSplitter>
#include <QTextBlock>
#include <QTextCursor>
#include <QVBoxLayout>

namespace nbm
{
  namespace
  {
    int constexpr kStampLen = 11;   // «hh:mm:ss X »
    char const * const kFontKey = "NBM/Telnet/Font";
    int constexpr kPanelWidth = 420;
  }

  TelnetWindow::TelnetWindow (ClusterClient * client, QSettings * settings, QWidget * parent)
    : QWidget {parent, Qt::Window}
    , client_ {client}
    , settings_ {settings}
  {
    setObjectName (QStringLiteral ("nbmTelnetWindow"));
    setProperty ("nbmWindow", true);   // foto della 1.19 (1/1/2027): sfondo del tema, se no nei temi scuri restava chiara
    setAttribute (Qt::WA_StyledBackground);
    setAttribute (Qt::WA_DeleteOnClose);
    setWindowTitle (tr ("Telnet cluster"));
    auto * v = new QVBoxLayout {this};
    auto * head = new QHBoxLayout;
    auto * title = new QLabel {QString {"⌨ "} + tr ("Telnet cluster"), this};
    title->setObjectName ("nbmCardTitle");
    state_ = new QLabel {this};
    state_->setObjectName ("nbmMuted");
    link_ = new QPushButton {this};
    head->addWidget (title);
    head->addStretch (1);
    head->addWidget (state_);
    head->addWidget (link_);
    settingsButton_ = new QPushButton {tr ("Settings"), this};   // voce 839
    settingsButton_->setObjectName ("nbmTelnetSettings");
    settingsButton_->setCheckable (true);
    head->addWidget (settingsButton_);
    v->addLayout (head);

    view_ = new QPlainTextEdit {this};
    view_->setObjectName ("nbmTelnetView");
    view_->setReadOnly (true);
    view_->setUndoRedoEnabled (false);
    view_->setMaximumBlockCount (kMaxLines);
    view_->viewport ()->installEventFilter (this);
    split_ = new QSplitter {Qt::Horizontal, this};
    split_->setChildrenCollapsible (false);
    split_->addWidget (view_);
    v->addWidget (split_, 1);
    setTextFont (savedFont (settings_));

    auto * cmdRow = new QHBoxLayout;
    cmdRow->addWidget (new QLabel {tr ("Command:"), this});
    command_ = new QLineEdit {this};
    command_->setObjectName ("nbmTelnetCommand");
    command_->setPlaceholderText (tr ("e.g. sh/dx 20, sh/wwv, sh/qrz"));
    command_->installEventFilter (this);
    auto * sendB = new QPushButton {tr ("Send"), this};
    cmdRow->addWidget (command_, 1);
    cmdRow->addWidget (sendB);
    v->addLayout (cmdRow);

    auto * bottom = new QHBoxLayout;
    pause_ = new QCheckBox {tr ("Stop scrolling"), this};
    auto * hint = new QLabel {tr ("Double click on a «DX de» line: QSY and DX call, never TX"), this};
    hint->setObjectName ("nbmMuted");
    auto * font = new QPushButton {tr ("Font…"), this};   // voce 839
    font->setObjectName ("nbmTelnetFont");
    auto * copy = new QPushButton {tr ("Copy"), this};
    auto * clear = new QPushButton {tr ("Clear"), this};
    bottom->addWidget (pause_);
    bottom->addSpacing (12);
    bottom->addWidget (hint, 1);
    bottom->addWidget (font);
    bottom->addWidget (copy);
    bottom->addWidget (clear);
    v->addLayout (bottom);

    connect (command_, &QLineEdit::returnPressed, this, &TelnetWindow::send);
    connect (sendB, &QPushButton::clicked, this, &TelnetWindow::send);
    connect (link_, &QPushButton::clicked, this, &TelnetWindow::toggleConnection);
    connect (settingsButton_, &QPushButton::toggled, this, &TelnetWindow::showSettings);
    connect (font, &QPushButton::clicked, this, &TelnetWindow::chooseFont);
    connect (pause_, &QCheckBox::toggled, this, [this] (bool on) {if (!on) flush ();});
    connect (copy, &QPushButton::clicked, this, [this] {
        // a schermo le password sono gia' sostituite: negli appunti va solo quello che si vede
        auto const sel = view_->textCursor ().selectedText ().replace (QChar::ParagraphSeparator, '\n');
        QApplication::clipboard ()->setText (sel.isEmpty () ? view_->toPlainText () : sel);
      });
    connect (clear, &QPushButton::clicked, this, [this] {
        view_->clear ();
        waiting_.clear ();
        partial_.clear ();
      });

    if (client_)
      {
        connect (client_, &ClusterClient::line, this, [this] (QString const& text) {
            auto const t = telnet::clean (text);
            if (telnet::asksPassword (t)) {secret_ = true; command_->setEchoMode (QLineEdit::Password);}
            appendLine (t, ' ');
          });
        connect (client_, &ClusterClient::fragment, this, &TelnetWindow::onFragment);
        // IC8TEM-Claude (17/12, voce 460, revisione): l'invito «password:» ha messo il campo a pallini, ma ha risposto
        // la password salvata: il prossimo comando dell'operatore non e' segreto
        connect (client_, &ClusterClient::savedPasswordSent, this, [this] {
            secret_ = false;
            command_->setEchoMode (QLineEdit::Normal);
          });
        connect (client_, &ClusterClient::sent, this, [this] (QString const& shown, bool queued) {
            appendLine (queued ? shown + ' ' + tr ("(waiting for the connection)") : shown, '>');
          });
        connect (client_, &ClusterClient::stateChanged, this, [this] (QString const& st) {
            updateState (st);
            if (panel_) panel_->callsignChanged ();
            appendLine (st, QChar {0x00B7});
          });
      }
    updateState ();
    if (settings_)
      {
        auto const g = settings_->value ("NBM/Telnet/Geometry").toByteArray ();
        if (g.isEmpty () || !restoreGeometry (g)) resize (780, 480);
      }
    else
      resize (780, 480);
    command_->setFocus ();
  }

  TelnetWindow::~TelnetWindow () = default;

  TelnetWindow * TelnetWindow::find (QObject * parent)
  {
    return parent ? parent->findChild<TelnetWindow *> (QStringLiteral ("nbmTelnetWindow"), Qt::FindDirectChildrenOnly) : nullptr;
  }

  QFont TelnetWindow::defaultFont ()
  {
    int const points = qMax (QApplication::font ().pointSize (), 10);
    QFont f {QStringLiteral ("Courier New"), points};
    if (!QFontDatabase {}.families ().contains (f.family ())) f.setFamily (QFontDatabase::systemFont (QFontDatabase::FixedFont).family ());
    f.setStyleHint (QFont::Monospace);
    f.setFixedPitch (true);
    return f;
  }

  QFont TelnetWindow::savedFont (QSettings const * settings)
  {
    auto const serie = defaultFont ();
    auto const text = settings ? settings->value (kFontKey).toString () : QString {};
    QFont f;
    if (text.isEmpty () || !f.fromString (text)) return serie;
    if (!QFontDatabase {}.families ().contains (f.family ())) f.setFamily (serie.family ());   // impostazioni portate da un altro PC
    if (f.pointSize () < 6 || f.pointSize () > 40) f.setPointSize (serie.pointSize ());
    return f;
  }

  // IC8TEM-Claude (29/12, voce 839, IC8FAX: «un carattere diverso, più vicino a courier new o simili, ma modificabile»): la
  // finestra chiedeva gia' un carattere a larghezza fissa con setFont, ma il foglio di stile del programma («* {font-family…}»,
  // carattere dell'interfaccia) vince su setFont, e le colonne degli spot erano storte. Qui un foglio di stile suo
  void TelnetWindow::setTextFont (QFont const& font)
  {
    auto family = font.family ();
    view_->setFont (font);
    view_->setStyleSheet (QStringLiteral ("QPlainTextEdit {font-family: \"%1\"; font-size: %2pt; font-weight: %3; font-style: %4;}")
                          .arg (family.remove (QLatin1Char {'"'})).arg (font.pointSize () > 0 ? font.pointSize () : 10)
                          .arg (font.bold () ? QStringLiteral ("bold") : QStringLiteral ("normal"),
                                font.italic () ? QStringLiteral ("italic") : QStringLiteral ("normal")));
    setTabs ();
  }

  // i tabulatori dei nodi valgono 8 caratteri, come su un terminale; anche dopo un cambio di stile del programma
  void TelnetWindow::setTabs ()
  {
    view_->ensurePolished ();
    view_->setTabStopDistance (8 * QFontMetricsF {view_->font ()}.horizontalAdvance (QLatin1Char {' '}));
  }

  void TelnetWindow::changeEvent (QEvent * event)
  {
    QWidget::changeEvent (event);
    if (event->type () == QEvent::StyleChange && view_) setTabs ();
  }

  void TelnetWindow::chooseFont ()
  {
    bool ok {false};
    auto const f = QFontDialog::getFont (&ok, savedFont (settings_), this, tr ("Font of the cluster text"), QFontDialog::MonospacedFonts);
    if (!ok) return;
    setTextFont (f);
    if (settings_) settings_->setValue (kFontKey, f.toString ());
  }

  void TelnetWindow::showSettings (bool on)
  {
    if (!client_ || !settings_) on = false;
    {
      QSignalBlocker const quiet {settingsButton_};
      settingsButton_->setChecked (on);
    }
    if (on == (panelArea_ && !panelArea_->isHidden ())) return;
    if (!on)
      {
        panelArea_->hide ();
        // si toglie solo quello che si era aggiunto: una larghezza cambiata a mano intanto resta. Da massimizzata si aspetta il
        // ritorno alla misura normale (closeEvent o la prossima chiusura del riquadro)
        if (widened_ && !isMaximized () && !isFullScreen ())
          {
            resize (qMax (minimumSizeHint ().width (), width () - widened_), height ());
            widened_ = 0;
          }
        return;
      }
    if (!panel_)
      {
        auto call = myCall_ ? myCall_ : [this] {return clustercall::withoutSsid (client_->settings ().callsign);};
        panelArea_ = new QScrollArea {split_};   // schermi bassi: il riquadro scorre, la finestra non cresce
        panelArea_->setFrameShape (QFrame::NoFrame);
        panelArea_->setWidgetResizable (true);
        panel_ = new ClusterSettingsPanel {client_, settings_, call, panelArea_};
        panelArea_->setWidget (panel_);
        split_->addWidget (panelArea_);
        split_->setStretchFactor (0, 1);
        split_->setStretchFactor (1, 0);
        connect (panel_, &ClusterSettingsPanel::saved, this, [this] {
            Q_EMIT settingsSaved ();
            updateState ();
            showSettings (false);
          });
        connect (panel_, &ClusterSettingsPanel::cancelled, this, [this] {showSettings (false);});
      }
    else panel_->load ();   // sempre i valori salvati, anche se intanto li ha cambiati qualcun altro
    if (!widened_ && !isMaximized () && !isFullScreen ())
      {
        auto const free = screen ()->availableGeometry ();
        int const wanted = qMin (width () + kPanelWidth, free.width () - (frameGeometry ().width () - width ()));
        if (wanted > width ())
          {
            settings_->setValue ("NBM/Telnet/Geometry", saveGeometry ());
            widened_ = wanted - width ();
            resize (wanted, height ());
            if (frameGeometry ().right () > free.right ())
              move (qMax (free.left (), free.right () + 1 - frameGeometry ().width ()), y ());
          }
      }
    panelArea_->show ();
    split_->setSizes ({qMax (200, split_->width () - kPanelWidth), kPanelWidth});
  }

  QStringList TelnetWindow::shownLines () const
  {
    QStringList out;
    for (auto b = view_->document ()->begin (); b.isValid (); b = b.next ())
      if (!b.text ().isEmpty ()) out << b.text ().mid (9);   // «X testo»: segno e testo, senza l'ora
    return out;
  }

  void TelnetWindow::updateState (QString const& state)
  {
    if (!client_) return;
    auto const srv = client_->currentServer ().isEmpty () ? client_->settings ().server : client_->currentServer ();
    QStringList parts {srv.section (':', 0, 0), client_->settings ().callsign,
                       state.isEmpty () ? (client_->isConnected () ? tr ("connected") : tr ("disconnected")) : state};
    parts.removeAll (QString {});   // 31/12: senza server scelto la riga cominciava con un punto
    state_->setText (parts.join (QString {" · "}));
    link_->setText (client_->isConnected () ? tr ("Disconnect") : tr ("Connect"));
  }

  void TelnetWindow::appendLine (QString const& text, QChar mark)
  {
    auto const line = QDateTime::currentDateTimeUtc ().toString ("hh:mm:ss") + ' ' + mark + ' ' + text;
    bool const replace = mark == QLatin1Char {' '} && !partial_.isEmpty () && text.startsWith (partial_);
    partial_.clear ();
    if (pause_->isChecked ())
      {
        if (replace && !waiting_.isEmpty ()) waiting_.last () = line;
        else
          {
            waiting_ << line;
            while (waiting_.size () > kMaxLines) waiting_.removeFirst ();
          }
        return;
      }
    if (replace)
      {
        QTextCursor c {view_->document ()->lastBlock ()};
        c.movePosition (QTextCursor::StartOfBlock);
        c.movePosition (QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
        c.insertText (line);
        return;
      }
    view_->appendPlainText (line);
  }

  void TelnetWindow::onFragment (QString const& text)
  {
    auto parts = text.split ('\n');
    while (!parts.isEmpty () && parts.last ().trimmed ().isEmpty ()) parts.removeLast ();
    for (int i = 0; i < parts.size (); ++i) appendLine (parts.at (i), ' ');
    if (!parts.isEmpty ())
      {
        partial_ = parts.last ();
        if (telnet::asksPassword (partial_)) {secret_ = true; command_->setEchoMode (QLineEdit::Password);}
      }
  }

  void TelnetWindow::flush ()
  {
    for (auto const& l : waiting_) view_->appendPlainText (l);
    waiting_.clear ();
  }

  void TelnetWindow::send ()
  {
    auto const text = command_->text ();
    if (text.trimmed ().isEmpty () || !client_) return;
    // la riga e' segreta se la finestra o il client hanno visto un «password:» (testo pulito da colori e IAC)
    bool const secret = secret_ || client_->expectsSecret ();
    if (!secret) history_.add (text);   // la storia non tiene mai i comandi con la password
    secret_ = false;
    command_->setEchoMode (QLineEdit::Normal);
    command_->clear ();
    client_->sendCommand (secret ? text : text.trimmed (), secret);
  }

  bool TelnetWindow::eventFilter (QObject * watched, QEvent * event)
  {
    if (watched == command_ && event->type () == QEvent::KeyPress && !secret_)
      {
        auto const key = static_cast<QKeyEvent *> (event)->key ();
        if (key == Qt::Key_Up) {command_->setText (history_.older (command_->text ())); return true;}
        if (key == Qt::Key_Down) {command_->setText (history_.newer (command_->text ())); return true;}
      }
    if (watched == view_->viewport () && event->type () == QEvent::MouseButtonDblClick)
      {
        auto const text = view_->cursorForPosition (static_cast<QMouseEvent *> (event)->pos ()).block ().text ().mid (kStampLen);
        ClusterSpot s;
        if (ClusterSpot::parse (text, s))
          {
            Q_EMIT spotActivated (s);
            return true;
          }
      }
    return QWidget::eventFilter (watched, event);
  }

  void TelnetWindow::closeEvent (QCloseEvent * event)
  {
    showSettings (false);   // si ricorda la larghezza senza le impostazioni
    if (widened_)
      {
        if (isMaximized () || isFullScreen ())   // allargata e poi massimizzata: resta la misura salvata prima di allargarla
          {
            QWidget::closeEvent (event);
            return;
          }
        resize (qMax (minimumSizeHint ().width (), width () - widened_), height ());
        widened_ = 0;
      }
    if (settings_) settings_->setValue ("NBM/Telnet/Geometry", saveGeometry ());
    QWidget::closeEvent (event);
  }
}
