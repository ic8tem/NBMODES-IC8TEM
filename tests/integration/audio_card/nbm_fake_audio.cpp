// NBMODES-IC8TEM - schede audio finte per le prove (GPLv3)
// IC8TEM-Claude (22/12, voci 571 e 593): plugin audio di Qt caricato da NBMODES vero (QT_PLUGIN_PATH). Le schede stanno in un
// file che la prova riscrive (NBM_FAKE_AUDIO), una per riga: «in 3 USB Audio CODEC», «out 5 USB Audio CODEC»; «guasto 3» = la
// scheda d'ingresso numero 3 da' un errore, «muta 3» = si apre ma non manda niente (codec USB bloccato). Come su Windows
// (sorgente di Qt 5.15) la scheda si apre per NUMERO, il nome non conta, e un cavo staccato non da' errori: i dati si fermano
// e basta. Ogni elenco letto e ogni scheda aperta va nel
// registro (NBM_FAKE_LOG), insieme al riquadro rosso e alle finestre che compaiono. NBM_FAKE_CMD: comandi della prova alla
// finestra principale, uno per riga. Nessuna scheda vera viene toccata.
// IC8TEM-Claude (22/12, voce 650): comandi per i profili completi (tests/integration/profiles), sempre sulla finestra principale a
// video: «profilo NOME» sceglie dal menu dei profili; «profili» scrive «PROFILI a|b*|c», * = in uso; «posti» scrive da dove si
// scelgono adesso, «POSTI pulsante=a|b*|c;tendina=a|b*|c;menu=a|b*|c» (pulsanti e tendina se si vedono, e ☰ › Profili); «misura
// L A» da' alla finestra questa larghezza e altezza; «riga banda TESTO» e «riga rx TESTO» aggiungono una riga ad Attivita' di
// banda o a Frequenza RX, «testo banda» e «testo rx» le rileggono («TESTO banda ...»);
// «doppio banda TESTO» fa doppio clic sull'ultima riga con quel testo e scrive «DOPPIO dx=... tx=acceso|spento»;
// «ascolto» scrive le schede d'ingresso aperte adesso. Per le finestre: «aspetta FINESTRA» finche' non e' a video; «scrivi CAMPO TESTO»;
// «voce ELENCO TESTO» sceglie una riga; «conferma FINESTRA» preme OK in una finestra non modale;
// «rispondi ok», «rispondi si» e «rispondi no» rispondono a un avviso (ogni altro comando prima lo chiude);
// «inceppa»: la prossima chiusura si ferma per due minuti e mezzo, come con un driver che non risponde (voce 652)
#include <QtMultimedia/qaudiosystem.h>
#include <QtMultimedia/qaudiosystemplugin.h>

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDateTime>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFile>
#include <QIODevice>
#include <QLabel>
#include <QLineEdit>
#include <QMap>
#include <QMenu>
#include <QMessageBox>
#include <QMetaObject>
#include <QMouseEvent>
#include <QMutex>
#include <QPushButton>
#include <QStringList>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QThread>
#include <QTimer>
#include <QToolButton>
#include <QStackedWidget>
#include <QTabWidget>
#include <QTreeWidget>

namespace
{
  QStringList linesOf (char const * variable)
  {
    QFile file {qEnvironmentVariable (variable)};
    if (!file.open (QIODevice::ReadOnly)) return {};
    return QString::fromUtf8 (file.readAll ()).split (QLatin1Char ('\n'), Qt::SkipEmptyParts);
  }

  void note (QString const& text)
  {
    static QMutex mutex;
    QMutexLocker lock {&mutex};
    QFile file {qEnvironmentVariable ("NBM_FAKE_LOG")};
    if (!file.open (QIODevice::WriteOnly | QIODevice::Append)) return;
    file.write ((QString::number (QDateTime::currentMSecsSinceEpoch ()) + QLatin1Char (' ')
                 + QString {text}.replace (QLatin1Char ('\n'), QLatin1String (" / ")) + QLatin1Char ('\n')).toUtf8 ());
  }

  struct Card
  {
    int number;
    QString name;
  };

  QList<Card> cardsNow (QAudio::Mode mode)
  {
    QString const kind = QAudio::AudioInput == mode ? QStringLiteral ("in ") : QStringLiteral ("out ");
    QList<Card> cards;
    for (auto const& line : linesOf ("NBM_FAKE_AUDIO"))
      if (line.startsWith (kind))
        {
          auto const rest = line.mid (kind.size ()).trimmed ();
          auto const space = rest.indexOf (QLatin1Char (' '));
          cards << Card {rest.left (space).toInt (), rest.mid (space + 1)};
        }
    return cards;
  }

  bool isThere (QAudio::Mode mode, QString const& name)
  {
    for (auto const& card : cardsNow (mode)) if (card.name == name) return true;
    return false;
  }

  // la scheda che ha questo numero adesso; vuoto = nessuna
  QString nameAt (QAudio::Mode mode, int number)
  {
    for (auto const& card : cardsNow (mode)) if (card.number == number) return card.name;
    return {};
  }

  int numberIn (QByteArray const& handle) {return handle.left (handle.indexOf ('|')).toInt ();}

  // voce 650: le schede d'ingresso aperte adesso. Con un ingresso: aperto su questa scheda, o chiuso se la scheda e' vuota
  QStringList openInputs (void const * input = nullptr, QString const& card = {})
  {
    static QMutex mutex;
    static QMap<void const *, QString> open;
    QMutexLocker lock {&mutex};   // le apre e le chiude il thread dell'audio
    if (card.isEmpty ()) open.remove (input);
    else open.insert (input, card);
    return open.values ();
  }

  // voce 650: la finestra principale a video. Durante un cambio di profilo non c'e': la vecchia e' chiusa, la nuova si costruisce
  QWidget * stationWindow ()
  {
    for (auto * top : QApplication::topLevelWidgets ())
      if (QLatin1String ("MainWindow") == QLatin1String (top->metaObject ()->className ()) && top->isVisible ()) return top;
    return nullptr;
  }

  // voce 650: le voci dei profili completi, come le trova chi apre il menu del pulsante dei profili
  QList<QAction *> fullProfiles (QMenu * from)
  {
    QList<QAction *> profiles;
    QList<QMenu *> menus;
    if (from) menus << from;
    while (!menus.isEmpty ())
      {
        auto * menu = menus.takeFirst ();
        QMetaObject::invokeMethod (menu, "aboutToShow");   // c'e' chi riempie il menu solo quando si apre
        for (auto * action : menu->actions ())
          {
            if (action->menu ()) menus << action->menu ();
            else if (QLatin1String ("nbmActConfigSwitch") == action->objectName ()) profiles << action;
          }
      }
    return profiles;
  }
  QList<QAction *> fullProfiles (QWidget * station)
  {
    auto * button = station->findChild<QToolButton *> (QStringLiteral ("nbmProfStatusBtn"));
    return fullProfiles (button ? button->menu () : nullptr);
  }
  // il menu di un pulsante dei profili che si vede: «▾» in basso, o la pillola della barra blu; nullptr = non e' uno di quelli
  QMenu * profileMenu (QWidget * widget)
  {
    if (!widget->objectName ().startsWith (QLatin1String ("nbmProf")) || widget->visibleRegion ().isEmpty ()) return nullptr;
    if (auto * tool = qobject_cast<QToolButton *> (widget)) return tool->menu ();
    auto * pill = qobject_cast<QPushButton *> (widget);
    return pill ? pill->menu () : nullptr;
  }
  QString namesOf (QList<QAction *> const& profiles)
  {
    QStringList names;
    for (auto * action : profiles)
      names << (action->isChecked () ? action->data ().toString () + QLatin1Char ('*') : action->data ().toString ());
    return names.join (QLatin1Char ('|'));
  }

  // voce 650: l'oggetto a video con questo nome, in qualunque finestra
  template<typename T> T * shown (QString const& name)
  {
    for (auto * widget : QApplication::allWidgets ())
      if (name == widget->objectName () && widget->isVisible ())
        if (auto * found = qobject_cast<T *> (widget)) return found;
    return nullptr;
  }

  // voce 650: un comando per una finestra; falso = non e' ancora a video, e si aspetta
  bool onWindow (QWidget * modal, QString const& what, QString const& rest)
  {
    auto const name = rest.section (QLatin1Char (' '), 0, 0), text = rest.section (QLatin1Char (' '), 1);
    if (QLatin1String ("aspetta") == what) return shown<QWidget> (name);
    if (QLatin1String ("scrivi") == what)
      {
        auto * field = shown<QLineEdit> (name);
        if (field) field->setText (text);
        return field;
      }
    if (QLatin1String ("tendina") == what)   // voce 825: una scelta, o un testo libero se la tendina lo accetta
      {
        auto * box = modal ? modal->findChild<QComboBox *> (name) : nullptr;
        if (!box) return false;
        // la sua scheda delle Impostazioni davanti, come fa l'operatore: cosi' anche i pulsanti li' accanto sono a video
        for (QWidget * page = box; page && page != modal; page = page->parentWidget ())
          if (auto * pages = qobject_cast<QStackedWidget *> (page->parentWidget ()))
            {
              auto * tabs = qobject_cast<QTabWidget *> (pages->parentWidget ());
              if (tabs) tabs->setCurrentWidget (page); else pages->setCurrentWidget (page);
            }
        int const at = box->findText (text);
        if (at >= 0) box->setCurrentIndex (at);
        else if (box->isEditable ()) box->setEditText (text);
        else return false;
        return true;
      }
    if (QLatin1String ("voce") == what)
      {
        auto * list = shown<QTreeWidget> (name);
        auto const rows = list ? list->findItems (text, Qt::MatchExactly) : QList<QTreeWidgetItem *> {};
        if (!rows.isEmpty ()) list->setCurrentItem (rows.first ());
        return !rows.isEmpty ();
      }
    QAbstractButton * button {nullptr};
    if (QLatin1String ("conferma") == what)
      {
        auto * window = shown<QWidget> (name);
        auto * box = window ? window->findChild<QDialogButtonBox *> () : nullptr;
        if (box) button = box->button (QDialogButtonBox::Ok);
      }
    else if (auto * question = qobject_cast<QMessageBox *> (modal))
      {
        button = question->button (QLatin1String ("ok") == name ? QMessageBox::Ok : QLatin1String ("si") == name ? QMessageBox::Yes : QMessageBox::No);
      }
    if (button) QTimer::singleShot (0, button, &QAbstractButton::click);
    return button;
  }

  // voce 650: un comando sulla finestra principale; falso = quello che serve non c'e'
  bool onStation (QWidget * station, QString const& command)
  {
    auto const what = command.section (QLatin1Char (' '), 0, 0);
    auto const rest = command.section (QLatin1Char (' '), 1);
    if (QLatin1String ("ascolto") == what)
      {
        note (QStringLiteral ("ASCOLTO ") + openInputs ().join (QLatin1Char ('|')));
        return true;
      }
    if (QLatin1String ("profilo") == what)
      {
        for (auto * action : fullProfiles (station))
          if (action->data ().toString () == rest)
            {
              QTimer::singleShot (0, action, &QAction::trigger);
              return true;
            }
        return false;
      }
    if (QLatin1String ("profili") == what)
      {
        note (QStringLiteral ("PROFILI ") + namesOf (fullProfiles (station)));
        return true;
      }
    if (QLatin1String ("misura") == what)
      {
        station->resize (rest.section (QLatin1Char (' '), 0, 0).toInt (), rest.section (QLatin1Char (' '), 1).toInt ());
        return true;
      }
    if (QLatin1String ("posti") == what)
      {
        QStringList places;
        for (auto * widget : QApplication::allWidgets ())
          {
            if (auto * menu = profileMenu (widget))
              {
                places << widget->objectName () + QLatin1Char ('=') + namesOf (fullProfiles (menu));
              }
            else if (auto * list = qobject_cast<QComboBox *> (widget))   // la tendina della fascia in alto
              {
                QStringList names;
                for (int i = 0; i < list->count (); ++i)
                  {
                    auto const full = list->itemData (i).toString ();
                    if (full.startsWith (QLatin1String ("full:")))
                      names << full.mid (5) + (list->itemText (i).startsWith (QStringLiteral ("✓")) ? QStringLiteral ("*") : QString {});
                  }
                if (!names.isEmpty () && !list->visibleRegion ().isEmpty ()) places << QStringLiteral ("tendina=") + names.join (QLatin1Char ('|'));
              }
            else if (QLatin1String ("nbmMenuProfiles") == widget->objectName ())
              {
                places << QStringLiteral ("menu=") + namesOf (fullProfiles (qobject_cast<QMenu *> (widget)));
              }
          }
        note (QStringLiteral ("POSTI ") + places.join (QLatin1Char (';')));
        return true;
      }
    auto const which = rest.section (QLatin1Char (' '), 0, 0);
    auto * pane = station->findChild<QTextEdit *> (QLatin1String ("banda") == which ? QStringLiteral ("decodedTextBrowser")
                                                                                    : QStringLiteral ("decodedTextBrowser2"));
    if (!pane) return false;
    if (QLatin1String ("testo") == what)
      {
        note (QStringLiteral ("TESTO ") + which + QLatin1Char (' ') + pane->toPlainText ());
        return true;
      }
    if (QLatin1String ("doppio") == what)
      {
        auto const text = rest.section (QLatin1Char (' '), 1);
        auto row = pane->document ()->lastBlock ();
        while (row.isValid () && !row.text ().contains (text)) row = row.previous ();
        auto * dx = station->findChild<QLineEdit *> (QStringLiteral ("dxCallEntry"));
        auto * tx = station->findChild<QAbstractButton *> (QStringLiteral ("autoButton"));
        if (!row.isValid () || !dx || !tx) return false;
        QTextCursor cursor {row};
        pane->setTextCursor (cursor);
        pane->ensureCursorVisible ();
        QPointF const at = pane->cursorRect (cursor).center () + QPoint {6, 0};
        for (auto type : {QEvent::MouseButtonPress, QEvent::MouseButtonRelease, QEvent::MouseButtonDblClick, QEvent::MouseButtonRelease})
          {
            QMouseEvent event {type, at, pane->viewport ()->mapToGlobal (at.toPoint ()), Qt::LeftButton
                               , QEvent::MouseButtonRelease == type ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier};
            QApplication::sendEvent (pane->viewport (), &event);
          }
        note (QStringLiteral ("DOPPIO dx=%1 tx=%2").arg (dx->text (), tx->isChecked () ? QStringLiteral ("acceso") : QStringLiteral ("spento")));
        return true;
      }
    return QMetaObject::invokeMethod (pane, "insertText", Q_ARG (QString, rest.section (QLatin1Char (' '), 1)));
  }
}

class FakeInfo final
  : public QAbstractAudioDeviceInfo
{
  Q_OBJECT

public:
  explicit FakeInfo (QByteArray const& handle) : name_ {QString::fromUtf8 (handle.mid (handle.indexOf ('|') + 1))} {}
  QAudioFormat preferredFormat () const override
  {
    QAudioFormat format;
    format.setSampleRate (48000);
    format.setChannelCount (1);
    format.setSampleSize (16);
    format.setSampleType (QAudioFormat::SignedInt);
    format.setCodec (QStringLiteral ("audio/pcm"));
    return format;
  }
  bool isFormatSupported (QAudioFormat const&) const override {return true;}
  QString deviceName () const override {return name_;}
  QStringList supportedCodecs () override {return {QStringLiteral ("audio/pcm")};}
  QList<int> supportedSampleRates () override {return {48000};}
  QList<int> supportedChannelCounts () override {return {1, 2};}
  QList<int> supportedSampleSizes () override {return {16};}
  QList<QAudioFormat::Endian> supportedByteOrders () override {return {QAudioFormat::LittleEndian};}
  QList<QAudioFormat::SampleType> supportedSampleTypes () override {return {QAudioFormat::SignedInt};}

private:
  QString name_;
};

class FakeInput final
  : public QAbstractAudioInput
{
  Q_OBJECT

public:
  explicit FakeInput (QByteArray const& handle)
    : number_ {numberIn (handle)}
  {
    timer_.setInterval (85);
    connect (&timer_, &QTimer::timeout, this, &FakeInput::deliver);
  }
  ~FakeInput () override {openInputs (this);}

  void start (QIODevice * sink) override
  {
    sink_ = sink;
    name_ = nameAt (QAudio::AudioInput, number_);
    note (QStringLiteral ("RX APERTA %1 %2").arg (number_).arg (name_.isEmpty () ? QStringLiteral ("(nessuna)") : name_));
    if (name_.isEmpty ())
      {
        become (QAudio::StoppedState, QAudio::OpenError);
        return;
      }
    first_ = true;
    timer_.start ();
    openInputs (this, QStringLiteral ("%1 %2").arg (number_).arg (name_));
    become (QAudio::ActiveState, QAudio::NoError);
  }
  QIODevice * start () override {return nullptr;}   // NBMODES da' sempre lui il ricevitore dei dati
  void stop () override
  {
    timer_.stop ();
    openInputs (this);
    become (QAudio::StoppedState, QAudio::NoError);
  }
  void reset () override {stop ();}
  void suspend () override
  {
    timer_.stop ();
    become (QAudio::SuspendedState, QAudio::NoError);
  }
  void resume () override
  {
    if (QAudio::SuspendedState != state_) return;
    timer_.start ();
    become (QAudio::ActiveState, QAudio::NoError);
  }
  int bytesReady () const override {return 0;}
  int periodSize () const override {return 8192;}
  void setBufferSize (int value) override {buffer_ = value;}
  int bufferSize () const override {return buffer_;}
  void setNotifyInterval (int value) override {notify_ = value;}
  int notifyInterval () const override {return notify_;}
  qint64 processedUSecs () const override {return processed_;}
  qint64 elapsedUSecs () const override {return processed_;}
  QAudio::Error error () const override {return error_;}
  QAudio::State state () const override {return state_;}
  void setFormat (QAudioFormat const& format) override {format_ = format;}
  QAudioFormat format () const override {return format_;}
  void setVolume (qreal) override {}
  qreal volume () const override {return 1.;}

private:
  void deliver ()
  {
    auto const lines = linesOf ("NBM_FAKE_AUDIO");
    if (lines.contains (QStringLiteral ("guasto %1").arg (number_)))
      {
        note (QStringLiteral ("RX GUASTO %1").arg (number_));
        timer_.stop ();
        openInputs (this);
        become (QAudio::StoppedState, QAudio::IOError);
        return;
      }
    // una scheda gia' aperta resta quella, anche se i numeri cambiano
    if (lines.contains (QStringLiteral ("muta %1").arg (number_)) || !isThere (QAudio::AudioInput, name_)) return;
    if (first_) note (QStringLiteral ("RX AUDIO %1 %2").arg (number_).arg (name_));
    first_ = false;
    QByteArray block (8192, '\0');
    auto * samples = reinterpret_cast<qint16 *> (block.data ());
    for (int i = 0; i < 4096; ++i)
      {
        seed_ = seed_ * 1103515245u + 12345u;
        samples[i] = qint16 (int ((seed_ >> 16) % 2001u) - 1000);   // rumore: tutti zeri sarebbe «audio muto»
      }
    processed_ += 85333;
    if (sink_) sink_->write (block);
  }
  void become (QAudio::State state, QAudio::Error error)
  {
    bool const errorIsNew = error != error_, stateIsNew = state != state_;
    error_ = error;
    state_ = state;
    if (errorIsNew) Q_EMIT errorChanged (error);
    if (stateIsNew) Q_EMIT stateChanged (state);
  }

  int number_;
  QString name_;               // la scheda che aveva quel numero quando si e' aperta
  QTimer timer_ {this};
  QIODevice * sink_ {nullptr};
  QAudioFormat format_;
  QAudio::State state_ {QAudio::StoppedState};
  QAudio::Error error_ {QAudio::NoError};
  int buffer_ {0};
  int notify_ {1000};
  qint64 processed_ {0};
  quint32 seed_ {1};
  bool first_ {true};
};

// una TX non deve partire mai: basta scriverlo
class FakeOutput final
  : public QAbstractAudioOutput
{
  Q_OBJECT

public:
  explicit FakeOutput (QByteArray const& handle) : number_ {numberIn (handle)} {}
  void start (QIODevice *) override {opened ();}
  QIODevice * start () override {opened (); return nullptr;}
  void stop () override {become (QAudio::StoppedState);}
  void reset () override {become (QAudio::StoppedState);}
  void suspend () override {become (QAudio::SuspendedState);}
  void resume () override {become (QAudio::ActiveState);}
  int bytesFree () const override {return buffer_;}
  int periodSize () const override {return 8192;}
  void setBufferSize (int value) override {buffer_ = value;}
  int bufferSize () const override {return buffer_;}
  void setNotifyInterval (int value) override {notify_ = value;}
  int notifyInterval () const override {return notify_;}
  qint64 processedUSecs () const override {return 0;}
  qint64 elapsedUSecs () const override {return 0;}
  QAudio::Error error () const override {return QAudio::NoError;}
  QAudio::State state () const override {return state_;}
  void setFormat (QAudioFormat const& format) override {format_ = format;}
  QAudioFormat format () const override {return format_;}

private:
  void opened ()
  {
    note (QStringLiteral ("TX APERTA %1 %2").arg (number_).arg (nameAt (QAudio::AudioOutput, number_)));
    become (QAudio::ActiveState);
  }
  void become (QAudio::State state)
  {
    if (state == state_) return;
    state_ = state;
    Q_EMIT stateChanged (state);
  }

  int number_;
  QAudioFormat format_;
  QAudio::State state_ {QAudio::StoppedState};
  int buffer_ {16384};
  int notify_ {1000};
};

// nel thread della finestra: scrive nel registro quello che vede l'operatore ed esegue i comandi della prova
class Driver final
  : public QObject
{
  Q_OBJECT

public:
  Driver ()
  {
    connect (&timer_, &QTimer::timeout, this, &Driver::look);
    timer_.start (100);
  }

private:
  void look ()
  {
    QString banner, window;
    for (auto * widget : QApplication::allWidgets ())
      if (auto * label = qobject_cast<QLabel *> (widget))
        if (QLatin1String ("nbmErrorBanner") == label->objectName () && !label->isHidden ()) banner = label->text ();
    if (banner != banner_) note (banner.isEmpty () ? QStringLiteral ("RIQUADRO via") : QStringLiteral ("RIQUADRO ") + banner);
    banner_ = banner;
    auto * modal = QApplication::activeModalWidget ();
    if (modal) window = QString::fromLatin1 (modal->metaObject ()->className ()) + QLatin1Char (' ') + modal->windowTitle ();
    if (auto * box = qobject_cast<QMessageBox *> (modal)) window += QStringLiteral (": ") + box->text () + QLatin1Char (' ') + box->informativeText ();
    else if (modal && !modal->objectName ().isEmpty ()) window += QStringLiteral (" [") + modal->objectName () + QLatin1Char (']');   // voce 650
    if (window != window_) note (window.isEmpty () ? QStringLiteral ("FINESTRA chiusa") : QStringLiteral ("FINESTRA ") + window);
    window_ = window;

    auto const commands = linesOf ("NBM_FAKE_CMD");
    if (done_ >= commands.size ()) return;
    auto const words = commands.at (done_).split (QLatin1Char (' '));
    if (qobject_cast<QMessageBox *> (modal) && QLatin1String ("rispondi") != words.at (0))   // voce 650: a «rispondi» serve aperto
      {
        // un avviso sopra le Impostazioni (la radio finta che non risponde): si chiude, e il comando aspetta la sua finestra
        note (QStringLiteral ("AVVISO chiuso"));
        QTimer::singleShot (0, modal, &QWidget::close);
        return;
      }
    bool const ok = QLatin1String ("ok") == words.at (0);
    if (ok || QLatin1String ("annulla") == words.at (0))
      {
        // pulsante della finestra aperta: finche' non c'e' si aspetta (le Impostazioni possono aspettare la fine del periodo)
        auto * box = modal ? modal->findChild<QDialogButtonBox *> () : nullptr;
        QAbstractButton * const button = box ? box->button (ok ? QDialogButtonBox::Ok : QDialogButtonBox::Cancel) : nullptr;
        if (!button) return;
        ++done_;
        for (auto const * name : {"sound_input_combo_box", "sound_output_combo_box"})
          if (auto * combo = modal->findChild<QComboBox *> (QLatin1String (name))) note (QStringLiteral ("SCELTA ") + combo->currentText ());
        note (QStringLiteral ("COMANDO ") + words.at (0));
        QTimer::singleShot (0, button, &QAbstractButton::click);
        return;
      }
    bool const browse = QLatin1String ("tendine") == words.at (0), choose = QLatin1String ("scegli") == words.at (0);
    if (browse || choose)
      {
        // come chi apre le due tendine delle schede per guardare e le richiude con Esc, o ne sceglie un'altra
        if (!modal) return;
        for (auto const * name : {"sound_input_combo_box", "sound_output_combo_box"})
          if (auto * combo = modal->findChild<QComboBox *> (QLatin1String (name)))
            {
              combo->showPopup ();
              if (choose) combo->setCurrentIndex (combo->findText (commands.at (done_).section (QLatin1Char (' '), 1)));
              combo->hidePopup ();
            }
      }
    // voce 650
    for (auto const * name : {"aspetta", "scrivi", "tendina", "voce", "conferma", "rispondi"})
      if (QLatin1String (name) == words.at (0))
        {
          auto const command = commands.at (done_);
          if (!onWindow (modal, words.at (0), command.section (QLatin1Char (' '), 1))) return;
          ++done_;
          note (QStringLiteral ("COMANDO ") + command);
          return;
        }
    // voce 650: durante un cambio di profilo si aspetta la finestra nuova
    for (auto const * name : {"profilo", "profili", "posti", "misura", "riga", "testo", "doppio", "ascolto"})
      if (QLatin1String (name) == words.at (0))
        {
          auto * station = stationWindow ();
          if (!station) return;
          auto const command = commands.at (done_++);
          note (QStringLiteral ("COMANDO ") + command);
          if (!onStation (station, command)) note (QStringLiteral ("COMANDO non trovato"));
          return;
        }
    ++done_;
    note (QStringLiteral ("COMANDO ") + commands.at (done_ - 1));
    if (QLatin1String ("pronta") == words.at (0) || browse || choose) return;
    if (QLatin1String ("inceppa") == words.at (0))   // voce 650: dopo closeEvent, prima che la finestra sia distrutta
      {
        connect (qApp, &QCoreApplication::aboutToQuit, this, [] {QThread::sleep (150);});
        return;
      }
    for (auto * top : QApplication::topLevelWidgets ())
      {
        if (QLatin1String ("azione") == words.at (0))
          {
            if (auto * action = top->findChild<QAction *> (words.value (1)))
              {
                QTimer::singleShot (0, action, &QAction::trigger);
                return;
              }
          }
        else if (QLatin1String ("clic") == words.at (0) || QLatin1String ("accendi") == words.at (0))
          {
            if (auto * button = top->findChild<QAbstractButton *> (words.value (1)))
              {
                // accendi: solo se e' spento, e lo si guarda al momento del clic (il programma puo' accenderlo da solo intanto)
                bool const always = QLatin1String ("clic") == words.at (0);
                QTimer::singleShot (0, button, [button, always] {if (always || !button->isChecked ()) button->click ();});
                return;
              }
          }
        else if (QLatin1String ("chiudi") == words.at (0) && QLatin1String ("MainWindow") == QLatin1String (top->metaObject ()->className ()))
          {
            QTimer::singleShot (0, top, [top] {top->close ();});
            return;
          }
      }
    note (QStringLiteral ("COMANDO non trovato"));
  }

  QTimer timer_ {this};
  QString banner_;
  QString window_;
  int done_ {0};
};

class FakePlugin final
  : public QAudioSystemPlugin
{
  Q_OBJECT
  Q_PLUGIN_METADATA (IID QAudioSystemFactoryInterface_iid FILE "nbm_fake_audio.json")

public:
  QList<QByteArray> availableDevices (QAudio::Mode mode) const override
  {
    static Driver * driver {nullptr};
    if (!driver && qApp && QThread::currentThread () == qApp->thread ()) driver = new Driver;
    note (QAudio::AudioInput == mode ? QStringLiteral ("ELENCO in") : QStringLiteral ("ELENCO out"));
    QList<QByteArray> handles;
    for (auto const& card : cardsNow (mode)) handles << QByteArray::number (card.number) + '|' + card.name.toUtf8 ();
    return handles;
  }
  QAbstractAudioInput * createInput (QByteArray const& device) override {return new FakeInput {device};}
  QAbstractAudioOutput * createOutput (QByteArray const& device) override {return new FakeOutput {device};}
  QAbstractAudioDeviceInfo * createDeviceInfo (QByteArray const& device, QAudio::Mode) override {return new FakeInfo {device};}
};

#include "nbm_fake_audio.moc"
