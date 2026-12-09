// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 102 (1.7.1): finestra del collaudo guidato IC-7300 in HF. Vedi NbmIc7300CheckupDialog.hpp.
#include "NbmIc7300CheckupDialog.hpp"

#include <QAction>
#include <QCoreApplication>
#include <QDateTime>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QSignalBlocker>
#include <QColor>
#include <QPalette>
#include <QTextStream>
#include <QTimer>
#include <QVBoxLayout>

#include "Logger.hpp"
#include "NbmIc7300Checkup.hpp"

namespace
{
  using namespace nbm::ic7300check;

  QString ttr (char const * s) {return QCoreApplication::translate ("NbmIc7300Checkup", s);}

  class CheckupDialog final : public QDialog
  {
  public:
    CheckupDialog (QWidget * parent, std::function<QString ()> logDir, QString const& version)
      : QDialog {parent}
      , logDir_ {logDir}
      , version_ {version}
    {
      setObjectName (QStringLiteral ("nbmIc7300Checkup"));
      setWindowTitle (ttr ("Guided test of the IC-7300 (HF)"));
      setAttribute (Qt::WA_DeleteOnClose);
      resize (900, 600);
      auto * v = new QVBoxLayout {this};
      v->setContentsMargins (14, 12, 14, 12);
      v->setSpacing (8);

      auto * head = new QLabel {ttr ("Guided test of the IC-7300 (HF)"), this};
      head->setStyleSheet (QStringLiteral ("font-size: 15pt; font-weight: bold;"));
      v->addWidget (head);
      auto * safe = new QLabel {ttr ("The test does not control the radio and never transmits: every transmission "
                                     "is started by you with the button named in the step. Use a dummy load "
                                     "or a tuned antenna and low power."), this};
      safe->setWordWrap (true);
      v->addWidget (safe);

      auto * body = new QHBoxLayout;
      body->setSpacing (12);
      list_ = new QListWidget {this};
      list_->setObjectName (QStringLiteral ("nbmIc7300Steps"));
      list_->setMinimumWidth (330);
      list_->setMaximumWidth (400);
      list_->setWordWrap (true);   // titoli lunghi a capo, mai tagliati (foto del 10/12)
      list_->setHorizontalScrollBarPolicy (Qt::ScrollBarAlwaysOff);
      body->addWidget (list_);

      auto * right = new QVBoxLayout;
      right->setSpacing (6);
      counter_ = new QLabel {this};
      right->addWidget (counter_);
      title_ = new QLabel {this};
      title_->setWordWrap (true);
      title_->setStyleSheet (QStringLiteral ("font-size: 13pt; font-weight: bold;"));
      right->addWidget (title_);
      auto section = [this, right] (QString const& caption) {
        auto * c = new QLabel {caption, this};
        c->setStyleSheet (QStringLiteral ("font-weight: bold; margin-top: 4px;"));
        right->addWidget (c);
        auto * l = new QLabel {this};
        l->setWordWrap (true);
        l->setTextInteractionFlags (Qt::TextSelectableByMouse);
        right->addWidget (l);
        return l;
      };
      action_ = section (ttr ("What to do"));
      expected_ = section (ttr ("Expected result"));
      tx_ = new QLabel {this};
      tx_->setObjectName (QStringLiteral ("nbmIc7300Tx"));
      tx_->setWordWrap (true);
      tx_->setStyleSheet (QStringLiteral ("background: #fff3cd; color: #5c4400; border: 1px solid #e0b100;"
                                          " border-radius: 4px; padding: 6px;"));
      right->addWidget (tx_);
      blocked_ = new QLabel {this};
      blocked_->setWordWrap (true);
      blocked_->setStyleSheet (QStringLiteral ("color: #b00020;"));
      right->addWidget (blocked_);
      auto * nc = new QLabel {ttr ("Note (optional)"), this};
      nc->setStyleSheet (QStringLiteral ("font-weight: bold; margin-top: 4px;"));
      right->addWidget (nc);
      note_ = new QPlainTextEdit {this};
      note_->setObjectName (QStringLiteral ("nbmIc7300Note"));
      note_->setPlaceholderText (ttr ("What you saw: COM port, values read, messages…"));
      note_->setMaximumHeight (76);
      right->addWidget (note_);
      auto * btns = new QHBoxLayout;
      auto button = [this, btns] (QString const& text, char const * name, QString const& color, Outcome o) {
        auto * b = new QPushButton {text, this};
        b->setObjectName (QString::fromLatin1 (name));
        b->setMinimumHeight (32);
        if (!color.isEmpty ())
          b->setStyleSheet (QStringLiteral ("QPushButton {background: %1; color: white; font-weight: bold;"
                                            " padding: 4px 14px; border-radius: 4px;}").arg (color));
        connect (b, &QPushButton::clicked, this, [this, o] {decide (o);});
        btns->addWidget (b);
      };
      button (ttr ("Passed"), "nbmIc7300Passed", QStringLiteral ("#2e7d32"), Outcome::Passed);
      button (ttr ("Failed"), "nbmIc7300Failed", QStringLiteral ("#c62828"), Outcome::Failed);
      button (ttr ("Skip"), "nbmIc7300Skip", {}, Outcome::Skipped);
      btns->addStretch ();
      right->addLayout (btns);
      right->addStretch ();
      body->addLayout (right, 1);
      v->addLayout (body, 1);

      auto * foot = new QHBoxLayout;
      summary_ = new QLabel {this};
      summary_->setWordWrap (true);
      summary_->setTextInteractionFlags (Qt::TextSelectableByMouse);
      foot->addWidget (summary_, 1);
      auto * save = new QPushButton {ttr ("Save report"), this};
      save->setObjectName (QStringLiteral ("nbmIc7300Save"));
      connect (save, &QPushButton::clicked, this, [this] {saveReport ();});
      foot->addWidget (save);
      auto * close = new QPushButton {ttr ("Close"), this};
      connect (close, &QPushButton::clicked, this, &QDialog::close);
      foot->addWidget (close);
      v->addLayout (foot);

      for (int i = 0; i < session_.count (); ++i) list_->addItem (QString {});
      connect (list_, &QListWidget::currentRowChanged, this, [this] (int row) {
          if (row < 0 || row == session_.current ()) return;
          session_.setNote (session_.current (), note_->toPlainText ());
          session_.setCurrent (row);
          refresh ();
        });
      refresh ();
      LOG_INFO ("Collaudo IC-7300: finestra aperta");
    }

    Session& session () {return session_;}

    void decide (Outcome o)
    {
      int const i = session_.current ();
      session_.setOutcome (i, o, note_->toPlainText ());
      LOG_INFO ("Collaudo IC-7300: passo " << session_.step (i).id.toStdString () << " "
                << outcomeWord (o).toStdString ());
      if (session_.isComplete () && !autoSaved_)
        {
          autoSaved_ = true;   // alla fine il rapporto si salva da solo, una volta
          saveReport ();
        }
      refresh ();
    }

    QString saveReport ()
    {
      session_.setNote (session_.current (), note_->toPlainText ());
      auto const now = QDateTime::currentDateTimeUtc ();
      QDir dir {logDir_ ? logDir_ () : QString {}};
      auto const path = dir.absoluteFilePath (Session::reportFileName (now));
      QFile f {path};
      if (!f.open (QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
        {
          saved_ = ttr ("The report could not be saved in %1").arg (QDir::toNativeSeparators (path));
          LOG_WARN ("Collaudo IC-7300: rapporto non salvato in " << path.toStdString ());
        }
      else
        {
          QTextStream out {&f};
          out.setCodec ("UTF-8");
          out << session_.report (version_, now);
          saved_ = ttr ("Report saved: %1").arg (QDir::toNativeSeparators (path));
          LOG_INFO ("Collaudo IC-7300: rapporto salvato in " << path.toStdString ());
        }
      refresh ();
      return path;
    }

    void refresh ()
    {
      for (int i = 0; i < session_.count (); ++i)
        {
          auto const& s = session_.step (i);
          QString mark;
          QColor color;
          switch (s.outcome)
            {
            case Outcome::Passed: mark = QStringLiteral ("✔"); color = QColor {0x2e, 0x7d, 0x32}; break;
            case Outcome::Failed: mark = QStringLiteral ("✘"); color = QColor {0xc6, 0x28, 0x28}; break;
            case Outcome::Skipped: mark = QStringLiteral ("↷"); color = QColor {0x75, 0x75, 0x75}; break;
            default: mark = QStringLiteral ("○"); color = palette ().color (QPalette::Text); break;
            }
          auto * it = list_->item (i);
          it->setText (QStringLiteral ("%1  %2. %3%4").arg (mark).arg (i + 1).arg (s.title,
                                                                                    s.needsTx () ? QStringLiteral (" (TX)") : QString {}));
          it->setForeground (color);
        }
      int const i = session_.current ();
      auto const& s = session_.step (i);
      {
        QSignalBlocker b {list_};
        list_->setCurrentRow (i);
      }
      counter_->setText (ttr ("Step %1 of %2").arg (i + 1).arg (session_.count ()));
      title_->setText (s.title);
      action_->setText (s.action);
      expected_->setText (s.expected);
      tx_->setVisible (s.needsTx ());
      if (s.needsTx ())
        tx_->setText (ttr ("This step needs a transmission. Start it yourself with «%1» in the main window "
                           "and stop it yourself: the test never transmits.").arg (s.txButton));
      auto const blocked = session_.blockedBy (i);
      blocked_->setVisible (!blocked.isEmpty ());
      blocked_->setText (ttr ("Depends on a step that did not pass: %1. You can do it anyway or skip it.")
                         .arg (blocked.join (QStringLiteral (", "))));
      if (note_->toPlainText () != s.note) note_->setPlainText (s.note);
      QString sum = ttr ("Passed %1 · failed %2 · skipped %3 · to do %4")
        .arg (session_.countOf (Outcome::Passed)).arg (session_.countOf (Outcome::Failed))
        .arg (session_.countOf (Outcome::Skipped)).arg (session_.countOf (Outcome::Pending));
      if (session_.isComplete ()) sum += QStringLiteral (" — ") + ttr ("test complete");
      if (!saved_.isEmpty ()) sum += QLatin1Char ('\n') + saved_;
      summary_->setText (sum);
    }

  private:
    Session session_;
    std::function<QString ()> logDir_;
    QString version_;
    QListWidget * list_;
    QLabel * counter_;
    QLabel * title_;
    QLabel * action_;
    QLabel * expected_;
    QLabel * tx_;
    QLabel * blocked_;
    QPlainTextEdit * note_;
    QLabel * summary_;
    QString saved_;
    bool autoSaved_ {false};
  };

  // solo per le foto (NBM_TEST_GUI + NBM_IC7300_DEMO=<cartella>, programma in --test-mode): apre la finestra,
  // dà qualche esito finto e salva le immagini; nessun comando verso la radio
  void demo (CheckupDialog * d, QString const& dir)
  {
    QDir {}.mkpath (dir);
    auto grab = [d, dir] (char const * name) {
      d->grab ().save (QDir {dir}.absoluteFilePath (QString::fromLatin1 (name)));
      LOG_INFO ("Collaudo IC-7300 (foto): " << name);
    };
    QTimer::singleShot (1500, d, [d, grab] {
        grab ("1-primo-passo.png");
        auto& s = d->session ();
        s.setOutcome (0, Outcome::Passed, QStringLiteral ("COM5, 115200 baud"));
        s.setOutcome (1, Outcome::Passed);
        s.setOutcome (2, Outcome::Passed);
        s.setOutcome (3, Outcome::Passed);
        s.setOutcome (4, Outcome::Failed, QStringLiteral ("PTT: CAT non risponde (prova)"));
        s.setCurrent (7);   // Tune: avviso TX e dipendenza dal PTT non riuscito
        d->refresh ();
      });
    QTimer::singleShot (3000, d, [d, grab] {
        grab ("2-passo-tune.png");
        auto& s = d->session ();
        s.setCurrent (5);
        d->refresh ();
      });
    QTimer::singleShot (4500, d, [d, grab] {
        grab ("3-passo-potenza.png");
        auto& s = d->session ();
        for (int i = 5; i < s.count () - 1; ++i)
          s.setOutcome (i, i == 13 ? Outcome::Skipped : Outcome::Passed);
        s.setCurrent (s.count () - 1);
        d->decide (Outcome::Passed);   // ultimo passo: rapporto salvato da solo
      });
    QTimer::singleShot (6000, d, [grab] {grab ("4-fine.png");});
  }
}

namespace nbm
{
  void installIc7300Checkup (QMenu * tools, QWidget * parent, std::function<QString ()> logDir,
                             QString const& programVersion)
  {
    if (!tools) return;
    auto * act = new QAction {QCoreApplication::translate ("NbmIc7300Checkup", "Guided test of the IC-7300 (HF)…"),
                              tools};
    act->setObjectName (QStringLiteral ("nbmActIc7300Checkup"));
    auto open = [parent, logDir, programVersion] () -> CheckupDialog * {
      static QPointer<CheckupDialog> dlg;   // una sola finestra; non modale per usare la finestra principale
      if (!dlg) dlg = new CheckupDialog {parent, logDir, programVersion};
      dlg->show ();
      dlg->raise ();
      dlg->activateWindow ();
      return dlg;
    };
    QObject::connect (act, &QAction::triggered, tools, [open] {open ();});
    tools->addSeparator ();
    tools->addAction (act);
    if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_IC7300_DEMO"))
      QTimer::singleShot (5000, tools, [open] {demo (open (), qEnvironmentVariable ("NBM_IC7300_DEMO"));});
  }
}
