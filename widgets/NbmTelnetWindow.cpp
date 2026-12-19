// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmTelnetWindow.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QCloseEvent>
#include <QDateTime>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QTextBlock>
#include <QTextCursor>
#include <QVBoxLayout>

namespace nbm
{
  namespace
  {
    int constexpr kStampLen = 11;   // «hh:mm:ss X »
  }

  TelnetWindow::TelnetWindow (ClusterClient * client, QSettings * settings, QWidget * parent)
    : QWidget {parent, Qt::Window}
    , client_ {client}
    , settings_ {settings}
  {
    setObjectName (QStringLiteral ("nbmTelnetWindow"));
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
    v->addLayout (head);

    view_ = new QPlainTextEdit {this};
    view_->setObjectName ("nbmTelnetView");
    view_->setReadOnly (true);
    view_->setUndoRedoEnabled (false);
    view_->setMaximumBlockCount (kMaxLines);
    view_->setFont (QFontDatabase::systemFont (QFontDatabase::FixedFont));
    view_->viewport ()->installEventFilter (this);
    v->addWidget (view_, 1);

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
    auto * copy = new QPushButton {tr ("Copy"), this};
    auto * clear = new QPushButton {tr ("Clear"), this};
    bottom->addWidget (pause_);
    bottom->addSpacing (12);
    bottom->addWidget (hint, 1);
    bottom->addWidget (copy);
    bottom->addWidget (clear);
    v->addLayout (bottom);

    connect (command_, &QLineEdit::returnPressed, this, &TelnetWindow::send);
    connect (sendB, &QPushButton::clicked, this, &TelnetWindow::send);
    connect (link_, &QPushButton::clicked, this, &TelnetWindow::toggleConnection);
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
    state_->setText (QString {"%1 · %2 · %3"}.arg (srv.section (':', 0, 0), client_->settings ().callsign,
                                                   state.isEmpty () ? (client_->isConnected () ? tr ("connected") : tr ("disconnected")) : state));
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
    if (settings_) settings_->setValue ("NBM/Telnet/Geometry", saveGeometry ());
    QWidget::closeEvent (event);
  }
}
