// NBMODES-IC8TEM - prova dell'importazione QSO dalla finestra vera (GPLv3)
// IC8TEM-Claude (30/12, voce 846): plugin «generic» di Qt caricato in NBMODES con QT_QPA_GENERIC_PLUGINS. Fa quello che fa
// l'operatore: ☰ › Importa QSO, sceglie il file nella finestra, legge il messaggio finale e lo chiude. Il programma non ha codice
// apposta per la prova.
// NBM_IMPORT_STEPS: un passo per riga, «numero della voce nel menu|file». NBM_IMPORT_OUT: una riga per ogni finestra chiusa
#include <QApplication>
#include <QFile>
#include <QFileDialog>
#include <QGenericPlugin>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPointer>
#include <QTimer>

namespace
{
  void note (QString const& line)
  {
    QFile f {qEnvironmentVariable ("NBM_IMPORT_OUT")};
    if (f.open (QIODevice::WriteOnly | QIODevice::Append)) f.write (line.toUtf8 () + '\n');
  }

  class Driver final
    : public QObject
  {
  public:
    explicit Driver (QObject * parent)
      : QObject {parent}
    {
      QFile f {qEnvironmentVariable ("NBM_IMPORT_STEPS")};
      if (f.open (QIODevice::ReadOnly)) steps_ = QString::fromUtf8 (f.readAll ()).split ('\n', Qt::SkipEmptyParts);
      connect (&timer_, &QTimer::timeout, this, [this] {look ();});
      timer_.start (500);
    }

  private:
    void look ()
    {
      auto * modal = QApplication::activeModalWidget ();
      if (auto * files = qobject_cast<QFileDialog *> (modal))
        {
          if (files == done_) return;
          done_ = files;
          auto * name = files->findChild<QLineEdit *> (QStringLiteral ("fileNameEdit"));
          if (!name) {note (QStringLiteral ("ERRORE finestra dei file senza casella")); return;}
          note (QStringLiteral ("FILE ") + files->windowTitle ());
          name->setText (steps_.value (step_ - 1).section ('|', 1));
          QMetaObject::invokeMethod (files, "accept", Qt::QueuedConnection);
          return;
        }
      if (auto * box = qobject_cast<QMessageBox *> (modal))
        {
          if (box == done_) return;
          done_ = box;
          note (QStringLiteral ("MESSAGGIO ") + (box->text () + ' ' + box->informativeText ()).simplified ());
          if (step_ && waiting_) waiting_ = false;
          QTimer::singleShot (0, box, &QDialog::accept);
          return;
        }
      if (modal || waiting_) return;
      QWidget * station {nullptr};
      for (auto * w : QApplication::topLevelWidgets ())
        if (w->isVisible () && QLatin1String ("MainWindow") == QLatin1String (w->metaObject ()->className ())) station = w;
      if (!station || ++calm_ < 16) return;   // 8 s: avvio finito
      if (step_ >= steps_.size ())
        {
          note (QStringLiteral ("FINE"));
          timer_.stop ();
          QTimer::singleShot (0, station, &QWidget::close);
          return;
        }
      auto * menu = station->findChild<QMenu *> (QStringLiteral ("nbmMenuImportQso"));
      auto * action = menu ? menu->actions ().value (steps_.at (step_).section ('|', 0, 0).toInt ()) : nullptr;
      if (!action) {note (QStringLiteral ("ERRORE voce di menu assente")); step_ = steps_.size (); return;}
      if (!menu->isEnabled ()) return;
      note (QStringLiteral ("VOCE ") + action->text ());
      ++step_;
      waiting_ = true;
      QTimer::singleShot (0, action, &QAction::trigger);
    }

    QTimer timer_;
    QStringList steps_;
    QPointer<QWidget> done_;
    int step_ {0};
    int calm_ {0};
    bool waiting_ {false};
  };
}

class ImportDriverPlugin final
  : public QGenericPlugin
{
  Q_OBJECT
  Q_PLUGIN_METADATA (IID QGenericPluginFactoryInterface_iid FILE "nbm_import_driver.json")

public:
  QObject * create (QString const&, QString const&) override {return new Driver {qApp};}
};

#include "nbm_import_driver.moc"
