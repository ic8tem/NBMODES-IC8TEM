#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDialog>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QMouseEvent>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QPushButton>
#include <QScrollBar>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QTextBlock>
#include <QTextCursor>
#include <QToolButton>
#include <QLabel>
#include <QAbstractTextDocumentLayout>
#include <QTranslator>

#include <cstdio>
#include <memory>

#include "commons.h"
#include "widgets/NbmFalseDecode.hpp"
#include "widgets/NbmPanelLines.hpp"
#include "Configuration.hpp"
#include "MetaDataRegistry.hpp"
#include "JttyReceiveLine.hpp"
#include "Decoder/decodedtext.h"
#include "logbook/logbook.h"
#include "logbook/NbmMaLogFile.hpp"   // IC8TEM-Claude (22/12, voce 553)
#include "models/DecodeHighlightingModel.hpp"
#include "widgets/JttyMessages.hpp"
#include "widgets/NbmNotifyPage.hpp"
#include "widgets/displaytext.h"
#include "widgets/NbmContrast.hpp"

namespace
{
  dec_data_t test_dec_data {};
  int constexpr tone_buffer_size {250};
}

// The transceiver objects linked through wsjt_qt reference globals normally owned by MainWindow.
dec_data_t& dec_data = test_dec_data;
int volatile itone[tone_buffer_size] {};
int volatile icw[tone_buffer_size] {};

float gran ()
{
  return 0.0f;
}

class TestDisplayText final
  : public QObject
{
  Q_OBJECT

  QTemporaryDir directory_;
  QNetworkAccessManager network_;
  std::unique_ptr<QSettings> settings_;
  std::unique_ptr<Configuration> configuration_;

private:
  static QPoint positionWithin (DisplayText const& display, QString const& text)
  {
    auto cursor = display.document ()->find (text);
    cursor.setPosition (cursor.selectionStart () + text.size () / 2);
    return display.cursorRect (cursor).center ();
  }

  static QPoint positionWithinPart (DisplayText const& display, QString const& token,
                                    QString const& part)
  {
    auto cursor = display.document ()->find (token);
    auto const position = cursor.selectionStart () + token.indexOf (part) + part.size () / 2;
    cursor.setPosition (position);
    return display.cursorRect (cursor).center ();
  }

  static void sendMouseEvent (DisplayText& display, QEvent::Type type, QPoint const& position,
                              Qt::MouseButton button, Qt::MouseButtons buttons,
                              Qt::KeyboardModifiers modifiers = Qt::NoModifier)
  {
    QMouseEvent event {type, position, button, buttons, modifiers};
    QApplication::sendEvent (display.viewport (), &event);
  }

  static void sendClick (DisplayText& display, QPoint const& position)
  {
    sendMouseEvent (display, QEvent::MouseButtonPress, position, Qt::LeftButton, Qt::LeftButton);
    sendMouseEvent (display, QEvent::MouseButtonRelease, position, Qt::LeftButton, Qt::NoButton);
  }

  static void sendDoubleClick (DisplayText& display, QPoint const& position,
                               Qt::KeyboardModifiers modifiers = Qt::NoModifier)
  {
    sendMouseEvent (display, QEvent::MouseButtonDblClick, position, Qt::LeftButton,
                    Qt::LeftButton, modifiers);
    sendMouseEvent (display, QEvent::MouseButtonRelease, position, Qt::LeftButton,
                    Qt::NoButton, modifiers);
  }

  static void populateForScrolling (DisplayText& display, int count = 80)
  {
    for (int i = 0; i < count; ++i)
      {
        display.insertText (QString {"%1 decode"}.arg (i, 3, 10, QLatin1Char {'0'}));
      }
    QApplication::processEvents ();
  }

  static QString topVisibleLine (DisplayText const& display)
  {
    return display.cursorForPosition (QPoint {1, 1}).block ().text ();
  }

  static QString topVisibleDecode (DisplayText const& display)
  {
    return display.cursorForPosition (QPoint {1, 6}).block ().text ();
  }

  static void addPeriod (DisplayText& display, QString const& period, int count)
  {
    display.new_period ();
    for (int i = 0; i < count; ++i)
      {
        display.insertText (QString {"%1 decode %2"}.arg (period).arg (i, 2, 10, QLatin1Char {'0'}));
      }
    QApplication::processEvents ();
  }

  void createConfiguration (bool decodes_from_top, bool include_wae = false, bool show_countries = false)
  {
    configuration_.reset ();
    settings_.reset (new QSettings {directory_.filePath ("settings.ini"), QSettings::IniFormat});
    settings_->clear ();
    settings_->setValue ("Configuration/DecodesFromTop", decodes_from_top);
    settings_->setValue ("Configuration/IncludeWAEEntities", include_wae);
    settings_->setValue ("Configuration/AlwaysShowCountryNames", show_countries);
    if (show_countries)
      {
        auto highlights = DecodeHighlightingModel::default_items ();
        for (auto& highlight : highlights)
          highlight.enabled_ = highlight.type_ == DecodeHighlightingModel::Highlight::CQ;
        settings_->setValue ("Configuration/DecodeHighlighting", QVariant::fromValue (highlights));
      }
    settings_->sync ();
    configuration_.reset (new Configuration {&network_, QDir {directory_.path ()}, settings_.get (), nullptr});
  }

  // IC8TEM-Claude (4/12, C13): tutte le categorie «nuovo» accese, come in NBMODES/JTDX
  void createConfigurationAllHighlights ()
  {
    createConfiguration (false);
    auto highlights = DecodeHighlightingModel::default_items ();
    for (auto& h : highlights) h.enabled_ = true;
    configuration_.reset ();
    settings_->setValue ("Configuration/DecodeHighlighting", QVariant::fromValue (highlights));
    settings_->sync ();
    configuration_.reset (new Configuration {&network_, QDir {directory_.path ()}, settings_.get (), nullptr});
  }

  static QTextCursor lastBlockOf (DisplayText const& display)
  {
    QTextCursor c {display.document ()};
    c.movePosition (QTextCursor::End);
    return c;
  }

  // IC8TEM-Claude (8/12, immagine di JTDX 2.2.160 rc9): lo sfondo della riga sta sul blocco (righe normali) oppure
  // sui caratteri fino al carattere di controllo (righe stile JTDX). Torna quello effettivo del primo carattere.
  static QColor lineBg (QTextCursor const& c)
  {
    auto const block = c.block ();
    if (block.blockFormat ().background ().style () != Qt::NoBrush) return block.blockFormat ().background ().color ();
    for (auto it = block.begin (); !it.atEnd (); ++it)
      {
        auto const f = it.fragment ();
        if (f.isValid () && f.position () == block.position ())
          return f.charFormat ().background ().style () != Qt::NoBrush ? f.charFormat ().background ().color () : QColor {};
      }
    return QColor {};
  }

  // colore della sola cella del carattere di controllo (un frammento di un carattere con sfondo, dopo l'inizio)
  static QColor markerBg (QTextCursor const& c)
  {
    auto const block = c.block ();
    for (auto it = block.begin (); !it.atEnd (); ++it)
      {
        auto const f = it.fragment ();
        if (f.isValid () && f.position () > block.position () && f.length () == 1
            && f.charFormat ().background ().style () != Qt::NoBrush)
          return f.charFormat ().background ().color ();
      }
    return QColor {};
  }

  bool enableDecodesFromTopInSettings ()
  {
    QDialog * dialog {};
    for (auto * widget : QApplication::topLevelWidgets ())
      {
        auto * candidate = qobject_cast<QDialog *> (widget);
        if (candidate && candidate->findChild<QCheckBox *> ("decodes_from_top_check_box"))
          {
            dialog = candidate;
            break;
          }
      }
    if (!dialog) return false;

    auto * checkbox = dialog->findChild<QCheckBox *> ("decodes_from_top_check_box");
    checkbox->setChecked (true);
    auto ensure_option = [dialog] (char const * object_name, char const * option) {
      if (auto * combo = dialog->findChild<QComboBox *> (object_name);
          combo && combo->currentIndex () < 0)
        {
          combo->addItem (option);
        }
    };
    ensure_option ("sound_input_combo_box", "Test input");
    ensure_option ("sound_input_channel_combo_box", "Mono");
    ensure_option ("sound_output_combo_box", "Test output");

    QTimer dismiss_message;
    dismiss_message.setSingleShot (true);
    connect (&dismiss_message, &QTimer::timeout, [] {
      for (auto * widget : QApplication::topLevelWidgets ())
        {
          if (auto * message = qobject_cast<QMessageBox *> (widget))
            {
              message->accept ();
            }
        }
    });
    dismiss_message.start (1000);
    auto const invoked = QMetaObject::invokeMethod (dialog, "accept", Qt::DirectConnection);
    dismiss_message.stop ();
    return invoked && configuration_->decodes_from_top ();
  }

private slots:
  // voce 887 B2: l'evidenza «solo periodo in corso» colora tutte le righe dell'ultimo orario, dal fondo, e nessuna delle altre
  void highlightsOnlyTheLastPeriod ()
  {
    DisplayText display;
    auto const row = [] (char const * time, char const * call) {return QStringLiteral ("%1 -10  0.1 1500 ~  CQ %2 FN42").arg (time).arg (call);};
    auto const coloured = [&display] {
      QStringList rows;
      for (auto b = display.document ()->begin (); b.isValid (); b = b.next ())
        for (auto i = b.begin (); !i.atEnd (); ++i)
          if (i.fragment ().charFormat ().background ().color () == QColor (1, 2, 3)) {rows << b.text ().left (6) + ' ' + i.fragment ().text (); break;}
      return rows.join (',');
    };
    auto const mark = [&display] (char const * call) {display.highlight_callsign (QString::fromLatin1 (call), QColor (1, 2, 3), QColor (255, 255, 255), true);};

    display.insertText (row ("120000", "K1ABC"));
    mark ("K1ABC");   // una riga sola, in cima al documento
    QCOMPARE (coloured (), QStringLiteral ("120000 K1ABC"));
    display.clear ();

    for (auto const * time : {"120000", "120015"}) for (auto const * call : {"K1ABC", "W9XYZ", "K1ABC"}) display.insertText (row (time, call));
    mark ("K1ABC");
    QCOMPARE (coloured (), QStringLiteral ("120015 K1ABC,120015 K1ABC"));
    mark ("G3ABC");   // non c'e'
    QCOMPARE (coloured (), QStringLiteral ("120015 K1ABC,120015 K1ABC"));

    display.insertLineSpacer (QString {40, '-'});   // il separatore spezza il periodo
    display.insertText (row ("120015", "W9XYZ"));
    mark ("W9XYZ");
    QCOMPARE (coloured (), QStringLiteral ("120015 K1ABC,120015 K1ABC,120015 W9XYZ"));

    // righe tolte dalla cima a meta' periodo: resta solo il periodo nuovo, colorato per intero
    display.document ()->setMaximumBlockCount (4);
    for (int i = 0; i < 6; ++i) display.insertText (row ("120030", i % 2 ? "K1ABC" : "W9XYZ"));
    mark ("K1ABC");
    auto const last = coloured ().split (',');
    QVERIFY (last.size () >= 1);
    for (auto const& r : last) QCOMPARE (r, QStringLiteral ("120030 K1ABC"));
    int shown = 0;
    for (auto b = display.document ()->begin (); b.isValid (); b = b.next ()) shown += b.text ().contains (QStringLiteral ("K1ABC"));
    QCOMPARE (last.size (), shown);
  }

  // voce 481 A14, poi voce 738 (IC8TEM: «1000 sui PC da 4 GB»): 1000 righe sui PC con 4 GB o meno
  void panelLinesFollowRam ()
  {
    QCOMPARE (nbm::panelMaxLines (3263, false), 1000);    // 4 GB, Windows 7 a 32 bit
    QCOMPARE (nbm::panelMaxLines (4007, false), 1000);    // 4 GB con scheda integrata
    QCOMPARE (nbm::panelMaxLines (5978, false), 5000);    // 6 GB
    QCOMPARE (nbm::panelMaxLines (16310, false), 5000);
    QCOMPARE (nbm::panelMaxLines (0, false), 5000);       // RAM non nota
    QCOMPARE (nbm::panelMaxLines (3263, true), 1000);     // voce 738: 4 GB, anche a 32 bit
    // IC8TEM (18/12): «Sì, sempre 2000 nella x86», sopra i 4 GB
    QCOMPARE (nbm::panelMaxLines (16310, true), 2000);
    QCOMPARE (nbm::panelMaxLines (0, true), 2000);
    QCOMPARE (nbm::panelMaxLines (16310), sizeof (void *) == 4 ? 2000 : 5000);   // questa compilazione
    QCOMPARE (DisplayText::nbmMaxLines (), 5000);
    DisplayText::setNbmMaxLines (nbm::panelMaxLines (4007, false));
    {
      DisplayText display;
      QCOMPARE (display.document ()->maximumBlockCount (), 1000);
      QTextCursor cursor {display.document ()};
      for (int i = 0; i < 2500; ++i) cursor.insertText (QStringLiteral ("riga %1\n").arg (i));
      QCOMPARE (display.document ()->blockCount (), 1000);
      QVERIFY (display.document ()->lastBlock ().previous ().text ().startsWith (QStringLiteral ("riga 2499")));
    }
    DisplayText::setNbmMaxLines (nbm::kPanelLinesDefault);
    DisplayText display;
    QCOMPARE (display.document ()->maximumBlockCount (), 5000);
  }

  // IC8TEM-Claude (20/12, voce 550): a pannello pieno ogni riga nuova toglieva la prima e Qt ridisponeva tutto il
  // documento (costo per riga proporzionale alle righe tenute). Ora si tolgono 200 righe in una volta: il costo di una
  // riga a pannello pieno resta vicino a quello a pannello mezzo vuoto, e il pannello non supera mai il tetto.
  void fullPanelInsertCost ()
  {
    DisplayText::setNbmMaxLines (2000);   // PC fino a 4 GB e x86
    auto const line = [] (int i) {
      return QStringLiteral ("%1 -12  0.3 1234 ~  CQ IK0ABC JN61                  Italy").arg (100000 + i);
    };
    auto const fill = [&] (DisplayText& d, int n) {
      for (int i = 0; i < n; ++i) d.insertText (line (i));
    };
    auto const cost = [&] (DisplayText& d, int n) {
      QElapsedTimer t;
      t.start ();
      for (int i = 0; i < n; ++i) d.insertText (line (900000 + i));
      return t.nsecsElapsed () / 1e6 / n;
    };
    DisplayText half;
    half.resize (900, 400);
    half.show ();
    fill (half, 1000);
    DisplayText full;
    full.resize (900, 400);
    full.show ();
    fill (full, 2100);
    QVERIFY (full.document ()->blockCount () <= 2000);
    double const h = cost (half, 300);
    double const f = cost (full, 300);
    qInfo ("voce 550: riga a pannello mezzo vuoto %.3f ms, a pannello pieno %.3f ms (x%.1f)", h, f, f / h);
    QVERIFY (full.document ()->blockCount () <= 2000);
    QVERIFY (full.document ()->blockCount () >= 1700);
    // la cima si taglia 200 righe alla volta (prima a ogni riga: 300 ridisposizioni su 300 righe)
    int cuts {0};
    auto first = full.document ()->firstBlock ().text ();
    for (int i = 0; i < 300; ++i)
      {
        full.insertText (line (900000 + i));
        auto const now = full.document ()->firstBlock ().text ();
        if (now != first) ++cuts;
        first = now;
      }
    QVERIFY2 (cuts >= 1 && cuts <= 2, qPrintable (QString::number (cuts)));
    QVERIFY (full.document ()->lastBlock ().text ().contains (QStringLiteral ("1000299"))
             || full.document ()->lastBlock ().previous ().text ().contains (QStringLiteral ("1000299")));
    DisplayText::setNbmMaxLines (nbm::kPanelLinesDefault);
  }
  void workedFactsRespectSharedMatchingOptions_data ()
  {
    QTest::addColumn<bool> ("byMode");
    QTest::addColumn<bool> ("includeWae");
    for (bool byMode : {false, true})
      for (bool includeWae : {false, true})
        QTest::newRow (qPrintable (QString {"mode-%1-wae-%2"}.arg (byMode).arg (includeWae)))
          << byMode << includeWae;
  }

  void workedFactsRespectSharedMatchingOptions ()
  {
    QFETCH (bool, byMode);
    QFETCH (bool, includeWae);
    createConfiguration (false, includeWae);
    configuration_.reset ();
    configuration_.reset (new Configuration {&network_, QDir {directory_.path ()}, settings_.get (), nullptr});
    // NBMODES: «per modo» scelto riga per riga nella scheda Notifiche (come JTDX)
    nbm::notifyRules ().perMode.fill (byMode);
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    QVERIFY (logbook.add ("TA2ABC", "KN40", "20m", "FT8", QByteArray {}));

    auto const sameCall = classifyDecode (DecodedText {"060522 -10  0.3  815 ~ CQ TA2ABC KN40"},
                                           "FT4", "20m", logbook);
    QVERIFY (sameCall.workedOnBand);
    QCOMPARE (sameCall.workedOnBand->call, !byMode);
    auto const otherEntity = classifyDecode (DecodedText {"060522 -10  0.3  815 ~ CQ TA1ABC KN40"},
                                              "FT4", "20m", logbook);
    QVERIFY (otherEntity.worked);
    QCOMPARE (otherEntity.worked->entity, !byMode && !includeWae);
    nbm::notifyRules ().perMode.fill (false);
  }

  // IC8TEM-Claude (22/12, voce 553, IC8TEM: «se unito o diviso»): log diviso della Multi Answer. Il QSO va solo nel file
  // della sessione (con l'intestazione ADIF), non nel log di sempre, conta subito come lavorato e anche dopo una nuova
  // lettura del log (la cartella MultiAnswer accanto al log entra nel caricamento)
  void maSplitLogCountsAsWorked ()
  {
    createConfiguration (false);
    configuration_.reset ();
    configuration_.reset (new Configuration {&network_, QDir {directory_.path ()}, settings_.get (), nullptr});
    QString primary;
    QString split;
    {
      LogBook logbook {configuration_.get ()};
      QSignalSpy loaded {&logbook, &LogBook::finished_loading};
      QTRY_VERIFY (!loaded.isEmpty ());
      primary = logbook.path ();
      auto const dir = nbm::malog::folder (primary);
      QVERIFY (QDir {}.mkpath (dir));
      split = QDir {dir}.absoluteFilePath (nbm::malog::fileName (QDateTime::currentDateTimeUtc ()));
      QByteArray const rec {"<call:6>DL3DCW <gridsquare:4>JO40 <mode:3>FT8 <qso_date:8>20261222 <time_on:6>192700 <band:2>2m"};
      QVERIFY (logbook.add ("DL3DCW", "JO40", "2m", "FT8", rec, split));
      QVERIFY (logbook.worked_before ().call_worked ("DL3DCW", "FT8", "2M"));
      QFile f {split};
      QVERIFY (f.open (QIODevice::ReadOnly));
      auto const text = f.readAll ();
      QVERIFY (text.startsWith ("ADIF Export"));
      QVERIFY (text.contains ("<eoh>"));
      QVERIFY (text.contains ("<call:6>DL3DCW"));
      QVERIFY (text.contains ("<eor>"));
      QFile p {primary};
      QVERIFY (!p.exists () || (p.open (QIODevice::ReadOnly) && !p.readAll ().contains ("DL3DCW")));
    }
    {
      LogBook again {configuration_.get ()};   // come dopo un riavvio
      QSignalSpy loaded {&again, &LogBook::finished_loading};
      QTRY_VERIFY (!loaded.isEmpty ());
      QVERIFY (again.worked_before ().call_worked ("DL3DCW", "FT8", "2M"));
    }
    QFile::remove (split);
    QDir {}.rmdir (nbm::malog::folder (primary));
  }

  // NBMODES-IC8TEM: colore su tutte le righe (anche rapporti) e "gia' lavorato" barrato
  void bandGroupColours ()
  {
    createConfiguration (false);
    {
      auto vhf = DecodeHighlightingModel::default_items ();
      for (auto& h : vhf) h.enabled_ = false;
      configuration_.reset ();
      settings_->setValue ("Configuration/DecodeHighlighting_VHF", QVariant::fromValue (vhf));
      settings_->sync ();
      configuration_.reset (new Configuration {&network_, QDir {directory_.path ()}, settings_.get (), nullptr});
    }
    // colori per gruppo di bande tolti (30/11 notte): le chiavi vecchie non contano piu'
    QCOMPARE (configuration_->decode_highlighting_for_band ("2m").items (), configuration_->decode_highlighting ().items ());
    QCOMPARE (configuration_->decode_highlighting_for_band ("20m").items (), configuration_->decode_highlighting ().items ());
    QCOMPARE (configuration_->decode_highlighting_for_band ("70cm").items (), configuration_->decode_highlighting ().items ());
    configuration_.reset ();
    settings_->remove ("Configuration/DecodeHighlighting_VHF");
  }

  void everyLineColouredAndWorkedStruck ()
  {
    createConfiguration (false);
    {
      // come in NBMODES/JTDX: tutte le categorie "nuovo" attive
      auto highlights = DecodeHighlightingModel::default_items ();
      for (auto& h : highlights) h.enabled_ = true;
      configuration_.reset ();
      settings_->setValue ("Configuration/DecodeHighlighting", QVariant::fromValue (highlights));
      settings_->sync ();
      configuration_.reset (new Configuration {&network_, QDir {directory_.path ()}, settings_.get (), nullptr});
    }
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    QVERIFY (logbook.add ("TA2ABC", "KN40", "20m", "FT4", QByteArray {}));
    auto& style = nbm::workedStyle ();
    style = nbm::WorkedStyle {};
    DisplayText display;
    display.set_configuration (configuration_.get ());
    auto lastBlock = [&display] {
        QTextCursor c {display.document ()};
        c.movePosition (QTextCursor::End);
        return c;
      };
    // rapporto (non CQ) da una stazione mai lavorata: come JTDX rc9 (immagine dell'8/12) la riga resta bianca e
    // in carattere normale, il colore della novita' va solo nel carattere di controllo davanti al paese
    QVERIFY (display.displayDecodedText (DecodedText {"060522 -10  0.3  815 ~ K1ABC VK2XYZ -12"},
                                         "W1AAA", "FT4", true, logbook, "20m"));
    auto c = lastBlock ();
    QVERIFY (!lineBg (c).isValid ());
    QVERIFY (markerBg (c).isValid ());
    QVERIFY (c.blockCharFormat ().fontWeight () != int (QFont::Bold));
    QVERIFY (!c.blockCharFormat ().fontStrikeOut ());
    // 73 da una stazione gia' lavorata in banda e modo: verde (sulla riga se e' una riga 73, altrimenti nel segno)
    QVERIFY (display.displayDecodedText (DecodedText {"060537 -10  0.3  815 ~ K1ABC TA2ABC 73"},
                                         "W1AAA", "FT4", true, logbook, "20m"));
    c = lastBlock ();
    QCOMPARE (lineBg (c).isValid () ? lineBg (c) : markerBg (c), style.color);
    // opzione spenta: torna come WSJT-X (nessun colore sui rapporti)
    style.everyLine = false;
    QVERIFY (display.displayDecodedText (DecodedText {"060552 -10  0.3  815 ~ K1ABC VK2XYZ R-08"},
                                         "W1AAA", "FT4", true, logbook, "20m"));
    c = lastBlock ();
    QVERIFY (!lineBg (c).isValid ());
    style = nbm::WorkedStyle {};
    // C2: il mio DX che lavora un'altra stazione va in grigio, non in grassetto
    nbm::currentDxCall () = "VK2XYZ";
    QVERIFY (display.displayDecodedText (DecodedText {"060607 -10  0.3  815 ~ K9ZZZ VK2XYZ -05"},
                                         "W1AAA", "FT4", true, logbook, "20m"));
    c = lastBlock ();
    QCOMPARE (c.blockCharFormat ().foreground ().color (), QColor (0x80, 0x80, 0x80));
    QVERIFY (c.blockCharFormat ().fontWeight () != int (QFont::Bold));
    nbm::currentDxCall ().clear ();
  }

  // IC8TEM-Claude (4/12, C13): voci JTDX della scheda Notifiche. Le righe usano il formato vero
  // (due spazi dopo «~»), cosi' il primo nominativo del messaggio e' riconosciuto; ogni riga ha un
  // periodo diverso, altrimenti la riga dopo dello stesso mittente sostituisce quella prima.
  void otherStandardMessageColour ()
  {
    createConfigurationAllHighlights ();
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    QVERIFY (logbook.add ("TA2ABC", "KN40", "20m", "FT4", QByteArray {}));
    auto& style = nbm::workedStyle ();
    style = nbm::WorkedStyle {};
    style.n2Mode = 0;
    style.everyLine = true;
    style.otherStd = QColor {0x12, 0x34, 0x56};
    DisplayText display;
    display.set_configuration (configuration_.get ());
    // rapporto da una stazione gia' lavorata (nessuna novita'): testo nel colore «altro messaggio standard»
    QVERIFY (display.displayDecodedText (DecodedText {"060522 -10  0.3  815 ~  K1ABC TA2ABC -12"},
                                         "W1AAA", "FT4", true, logbook, "20m"));
    auto c = lastBlockOf (display);
    QCOMPARE (c.blockCharFormat ().foreground ().color (), style.otherStd);
    // rapporto da una stazione nuova: come JTDX rc9, novita' nel carattere di controllo, riga bianca e normale
    QVERIFY (display.displayDecodedText (DecodedText {"060537 -10  0.3  815 ~  K1ABC VK2XYZ -12"},
                                         "W1AAA", "FT4", true, logbook, "20m"));
    c = lastBlockOf (display);
    QVERIFY (!lineBg (c).isValid ());
    QVERIFY (markerBg (c).isValid ());
    QVERIFY (c.blockCharFormat ().fontWeight () != int (QFont::Bold));
    QVERIFY (c.blockCharFormat ().foreground ().style () != Qt::NoBrush);
    // revisione C13: chi chiama me non resta nel colore «altro messaggio standard»
    QVERIFY (display.displayDecodedText (DecodedText {"060607 -10  0.3  815 ~  W1AAA TA2ABC -12"},
                                         "W1AAA", "FT4", true, logbook, "20m"));
    c = lastBlockOf (display);
    QVERIFY (c.blockCharFormat ().foreground ().color () != style.otherStd);
    // revisione C13: con la spunta RR73/73 la riga 73 tiene i colori CQ/73
    if (configuration_->highlight_73 ())
      {
        QVERIFY (display.displayDecodedText (DecodedText {"060622 -10  0.3  815 ~  K1ABC TA2ABC RR73"},
                                             "W1AAA", "FT4", true, logbook, "20m"));
        c = lastBlockOf (display);
        QVERIFY (c.blockCharFormat ().foreground ().color () != style.otherStd);
      }
    // C2: il mio DX con un'altra stazione prende il colore scelto, non piu' il grigio fisso
    nbm::currentDxCall () = "VK2XYZ";
    QVERIFY (display.displayDecodedText (DecodedText {"060552 -10  0.3  815 ~  K9ZZZ VK2XYZ -05"},
                                         "W1AAA", "FT4", true, logbook, "20m"));
    c = lastBlockOf (display);
    QCOMPARE (c.blockCharFormat ().foreground ().color (), style.otherStd);
    style = nbm::WorkedStyle {};
    nbm::currentDxCall ().clear ();
  }

  // IC8TEM-Claude (8/12, IC8TEM: «bisogna colorare tutto il rigo»): la novita' di una riga non CQ colora lo sfondo
  // dell'intera riga anche con «segno altri messaggi standard» acceso, ed anche senza «colora ogni riga»
  void otherStandardColorsWholeLine ()
  {
    createConfigurationAllHighlights ();
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    auto& style = nbm::workedStyle ();
    for (bool every : {true, false})
      {
        style = nbm::WorkedStyle {};
        style.n2Mode = 0;
        style.everyLine = every;
        style.markOther = true;
        DisplayText display;
        display.set_configuration (configuration_.get ());
        QVERIFY (display.displayDecodedText (DecodedText {"060522 -10  0.3  815 ~  K1ABC VK2XYZ -12"},
                                             "W1AAA", "FT4", true, logbook, "20m"));
        auto const c = lastBlockOf (display);
        // IC8TEM-Claude (8/12, immagine di JTDX rc9): la novita' delle righe non CQ va nel carattere di controllo
        QVERIFY2 (!lineBg (c).isValid () && markerBg (c).isValid (), every ? "colora ogni riga" : "senza colora ogni riga");
        int const st = c.block ().userState ();
        QVERIFY (st <= 0 || !(st & 32));   // niente segno a fine riga
      }
    style = nbm::WorkedStyle {};
  }

  // IC8TEM-Claude (23/12, voce 755, IK0NHT: «la barratura delle decodifiche di stazioni non avviene più»): barrato,
  // sottolineato e sfondo del «già lavorato» valgono anche con «colora ogni riga» spento, com'è di serie
  void workedStruckWithoutEveryLine_data ()
  {
    QTest::addColumn<bool> ("novelties");
    QTest::newRow ("tutte le novita' accese") << true;
    QTest::newRow ("tutte le novita' spente") << false;   // chi non e' a log non va barrato comunque
  }

  void workedStruckWithoutEveryLine ()
  {
    QFETCH (bool, novelties);
    createConfigurationAllHighlights ();
    if (!novelties)
      {
        auto items = DecodeHighlightingModel::default_items ();
        for (auto& h : items) h.enabled_ = false;
        configuration_.reset ();
        settings_->setValue ("Configuration/DecodeHighlighting", QVariant::fromValue (items));
        settings_->sync ();
        configuration_.reset (new Configuration {&network_, QDir {directory_.path ()}, settings_.get (), nullptr});
      }
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    QVERIFY (logbook.add ("TA2ABC", "KN40", "20m", "FT4", QByteArray {}));
    auto& style = nbm::workedStyle ();
    style = nbm::WorkedStyle {};
    style.n2Mode = 0;
    style.everyLine = false;
    style.background = false;
    DisplayText display;
    display.set_configuration (configuration_.get ());
    int second {0};
    auto row = [&] (char const * text, char const * band = "20m") {
        auto const line = QStringLiteral ("0605%1 -10  0.3  815 ~  %2").arg (second++, 2, 10, QChar {'0'}).arg (text);
        [&] {QVERIFY (display.displayDecodedText (DecodedText {line}, "W1AAA", "FT4", true, logbook, band));} ();
        return lastBlockOf (display);
      };
    QVERIFY (row ("CQ TA2ABC KN40").blockCharFormat ().fontStrikeOut ());          // gia' a log: barrato
    QVERIFY (!row ("CQ VK2XYZ QF56").blockCharFormat ().fontStrikeOut ());         // mai lavorato
    QVERIFY (!row ("CQ TA2ABC KN40", "40m").blockCharFormat ().fontStrikeOut ());  // a log su un'altra banda
    QVERIFY (row ("K1ABC TA2ABC -12").blockCharFormat ().fontStrikeOut ());        // voce 924: anche i rapporti
    QVERIFY (row ("W1AAA TA2ABC -12").blockCharFormat ().fontStrikeOut ());        // voce 924: anche chi chiama me
    style.strike = false;
    QVERIFY (!row ("CQ TA2ABC KN40").blockCharFormat ().fontStrikeOut ());         // spento dall'operatore
    style.background = true;
    QCOMPARE (lineBg (row ("CQ TA2ABC KN40")), style.color);
    style = nbm::WorkedStyle {};
  }

  // IC8TEM-Claude (31/12, voce 924, IZ8EDJ, FT8 in 15 m, 14:03:30-14:04:00 UTC: «EA5CMP TT1GD RR73» barrata, «EA5CMP TT1GD -03»
  // no): chi e' a log e' barrato in ogni messaggio, dal log importato e appena registrato, con «ogni riga» acceso e spento
  // IC8TEM-Claude (31/12, voce 864): coi temi ad alto contrasto ogni carattere scritto si legge (almeno 4,5:1 sul suo fondo),
  // sul pannello nero e su quello bianco, con i colori di serie dei due temi e con «Show DX»
  void highContrastRowsReadable_data ()
  {
    QTest::addColumn<bool> ("dark");
    QTest::addColumn<bool> ("darkColours");
    for (bool dark : {true, false})
      for (bool colours : {true, false})
        QTest::newRow (qPrintable (QStringLiteral ("pannello %1, colori %2").arg (dark ? "nero" : "bianco", colours ? "scuri" : "chiari"))) << dark << colours;
  }

  void highContrastRowsReadable ()
  {
    QFETCH (bool, dark);
    QFETCH (bool, darkColours);
    createConfigurationAllHighlights ();
    configuration_->apply_nbm_decode_colors (darkColours);
    struct Cleanup {~Cleanup () {nbm::workedStyle () = nbm::WorkedStyle {};}} cleanup;
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    auto& style = nbm::workedStyle ();
    style = nbm::WorkedStyle {};
    style.contrast = true;
    style.showDx = true;
    DisplayText display;
    auto pal = display.palette ();
    pal.setColor (QPalette::Base, dark ? Qt::black : Qt::white);
    pal.setColor (QPalette::Text, dark ? Qt::white : Qt::black);
    display.setPalette (pal);
    display.set_configuration (configuration_.get ());
    int second {0};
    for (char const * text : {"CQ TA2ABC KN40", "K1ABC TA2ABC KN40", "K1ABC TA2ABC -12", "K1ABC TA2ABC RR73", "K1ABC TA2ABC 73", "W1AAA TA2ABC -12",
                              "CQ DX VK2XYZ QF56", "TA2ABC W1AAA -12"})
      {
        auto const line = QStringLiteral ("%1 -10  0.3  815 ~  %2").arg (60000 + second++).arg (text);
        QVERIFY (display.displayDecodedText (DecodedText {line}, "W1AAA", "FT8", true, logbook, "20m"));
      }
    display.displayTransmittedText ("K1ABC W1AAA FN42", "FT8", 1500, false, 15., false);
    int seen {0};
    for (auto block = display.document ()->begin (); block.isValid (); block = block.next ())
      for (auto it = block.begin (); !it.atEnd (); ++it)
        {
          auto const part = it.fragment ();
          if (part.text ().trimmed ().isEmpty ()) continue;
          auto const f = part.charFormat ();
          QColor const back = f.background ().style () != Qt::NoBrush ? f.background ().color ()
            : block.blockFormat ().background ().style () != Qt::NoBrush ? block.blockFormat ().background ().color () : pal.base ().color ();
          QColor const fore = f.foreground ().style () != Qt::NoBrush ? f.foreground ().color () : pal.text ().color ();
          double const r = nbm::contrastRatio (fore, back);
          QVERIFY2 (r >= 4.5, qPrintable (QStringLiteral ("«%1» %2 su %3: %4").arg (part.text (), fore.name (), back.name ()).arg (r)));
          ++seen;
        }
    QVERIFY (seen >= 9);
  }

  void workedStruckOnEveryMessage_data ()
  {
    QTest::addColumn<QString> ("mode");
    QTest::addColumn<bool> ("everyLine");
    QTest::addColumn<bool> ("imported");
    for (char const * mode : {"FT8", "FT4", "MSK144"})
      for (bool every : {true, false})
        for (bool imported : {true, false})
          QTest::newRow (qPrintable (QStringLiteral ("%1, %2, %3").arg (mode).arg (every ? "tutte le righe" : "solo CQ e 73")
                                     .arg (imported ? "log importato" : "QSO appena aggiunto"))) << QString {mode} << every << imported;
  }

  void workedStruckOnEveryMessage ()
  {
    QFETCH (QString, mode);
    QFETCH (bool, everyLine);
    QFETCH (bool, imported);
    createConfigurationAllHighlights ();
    QString path;
    {
      LogBook first {configuration_.get ()};
      QSignalSpy loaded {&first, &LogBook::finished_loading};
      QTRY_VERIFY (!loaded.isEmpty ());
      path = first.path ();
    }
    struct Cleanup {QString path; ~Cleanup () {QFile::remove (path); nbm::workedStyle () = nbm::WorkedStyle {}; nbm::notifyRules ().perMode.fill (false);}} cleanup {path};
    QFile::remove (path);
    if (imported)
      {
        QFile f {path};
        QVERIFY (f.open (QIODevice::WriteOnly));
        f.write ("ADIF Export<eoh>\n");
        for (char const * call : {"TA2ABC", "W1AAA "})
          f.write (QStringLiteral ("<call:%1>%2 <gridsquare:4>KN40 <mode:%3>%4 <qso_date:8>20200102 <time_on:6>120000 <band:3>20m <eor>\n")
                   .arg (QString {call}.trimmed ().size ()).arg (QString {call}.trimmed ()).arg (mode.size ()).arg (mode).toLatin1 ());
      }
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    auto& style = nbm::workedStyle ();
    style = nbm::WorkedStyle {};
    style.n2Mode = 0;
    style.everyLine = everyLine;
    style.background = false;
    DisplayText display;
    display.set_configuration (configuration_.get ());
    int second {0};
    auto row = [&] (char const * text, char const * band = "20m") {
        auto const line = QStringLiteral ("%1 -10  0.3  815 %2  %3").arg (60000 + 100 * (second / 60) + second % 60, 6, 10, QChar {'0'})
          .arg (mode == "FT8" ? '~' : mode == "FT4" ? '+' : '&').arg (text);
        ++second;
        [&] {QVERIFY (display.displayDecodedText (DecodedText {line}, "W1AAA", mode, true, logbook, band));} ();
        return lastBlockOf (display);
      };
    auto struck = [&] (char const * text, char const * band = "20m") {return row (text, band).blockCharFormat ().fontStrikeOut ();};
    if (!imported)
      {
        QVERIFY (!struck ("K1ABC TA2ABC -12"));   // non ancora a log
        QVERIFY (logbook.add ("TA2ABC", "KN40", "20m", mode, QByteArray {}));
        QVERIFY (logbook.add ("W1AAA", "FN42", "20m", mode, QByteArray {}));
      }
    for (char const * text : {"CQ TA2ABC KN40", "K1ABC TA2ABC KN40", "K1ABC TA2ABC -12", "K1ABC TA2ABC R-12", "K1ABC TA2ABC RRR",
                              "K1ABC TA2ABC RR73", "K1ABC TA2ABC 73", "<K1ABC> TA2ABC -12", "K1ABC <TA2ABC> -12"})
      QVERIFY2 (struck (text), text);
    // conta chi trasmette, non il destinatario; e solo la banda in uso
    for (char const * text : {"CQ VK2XYZ QF56", "TA2ABC VK2XYZ QF56", "TA2ABC VK2XYZ -12", "TA2ABC VK2XYZ RR73"})
      QVERIFY2 (!struck (text), text);
    QVERIFY (!struck ("K1ABC TA2ABC -12", "40m"));
    // quadrato nuovo: barrato, e il colore della novita' resta
    auto c = row ("CQ TA2ABC KN41");
    QVERIFY (c.blockCharFormat ().fontStrikeOut ());
    QVERIFY (lineBg (c).isValid ());
    QVERIFY (struck ("K1ABC TA2ABC KN41"));
    // chi chiama me: barrato, sempre rosso e in grassetto
    for (char const * text : {"W1AAA TA2ABC KN40", "W1AAA TA2ABC -12", "W1AAA TA2ABC RR73"})
      {
        c = row (text);
        QVERIFY2 (c.blockCharFormat ().fontStrikeOut (), text);
        QCOMPARE (c.blockCharFormat ().fontWeight (), int (QFont::Bold));
        QCOMPARE (lineBg (c), (QColor {0xff, 0x66, 0x66}));
      }
    QVERIFY (!struck ("W1AAA VK2XYZ -12"));
    QVERIFY (!struck ("TA2ABC W1AAA -12"));   // la mia riga, anche se il mio nominativo e' a log
    // messaggio composto della DXpedition: tutti e due i righi
    c = row ("K1ABC RR73; W9XYZ <TA2ABC> -10");
    QVERIFY (c.blockCharFormat ().fontStrikeOut ());
    QVERIFY (c.block ().previous ().charFormat ().fontStrikeOut ());
    // le scelte dell'operatore
    style.strike = false;
    for (char const * text : {"CQ TA2ABC KN40", "K1ABC TA2ABC -12", "K1ABC TA2ABC RR73", "W1AAA TA2ABC -12"})
      QVERIFY2 (!struck (text), text);
    style.underline = true;
    c = row ("K1ABC TA2ABC -12");
    QVERIFY (c.blockCharFormat ().fontUnderline () && !c.blockCharFormat ().fontStrikeOut ());
    style.underline = false;
    style.strike = true;
    // «per modo» sui nominativi: a log in un altro modo non basta
    nbm::notifyRules ().perMode[nbm::NotifyCall] = true;
    QVERIFY (struck ("K1ABC TA2ABC -12"));
    QVERIFY (logbook.add ("DL1ABC", "JO62", "20m", "CW", QByteArray {}));
    QVERIFY (!struck ("K1ABC DL1ABC -12"));
    nbm::notifyRules ().perMode.fill (false);
    QVERIFY (struck ("K1ABC DL1ABC -12"));
  }

  // IC8TEM-Claude (30/12, voce 847, IK3BNO): «Colore su tutte le righe» e' acceso di serie, quindi la regola della voce 755
  // deve valere anche li': «gia' lavorato» solo col nominativo a log su questa banda. Regge perche' facts.highlights
  // contiene anche le novita' delle categorie spente: chi non e' a log qui ha sempre una novita'
  void everyLineWorkedOnlyIfLogged_data ()
  {
    QTest::addColumn<bool> ("newCall");
    QTest::addColumn<bool> ("everyLine");
    QTest::newRow ("nuovo nominativo acceso, tutte le righe (di serie)") << true << true;
    QTest::newRow ("nuovo nominativo spento, tutte le righe") << false << true;
    QTest::newRow ("nuovo nominativo acceso, solo CQ e 73") << true << false;
    QTest::newRow ("nuovo nominativo spento, solo CQ e 73") << false << false;
  }

  void everyLineWorkedOnlyIfLogged ()
  {
    QFETCH (bool, newCall);
    QFETCH (bool, everyLine);
    createConfigurationAllHighlights ();
    {
      auto items = DecodeHighlightingModel::default_items ();
      for (auto& h : items) h.enabled_ = newCall && h.type_ == DecodeHighlightingModel::Highlight::Call;
      configuration_.reset ();
      settings_->setValue ("Configuration/DecodeHighlighting", QVariant::fromValue (items));
      settings_->sync ();
      configuration_.reset (new Configuration {&network_, QDir {directory_.path ()}, settings_.get (), nullptr});
    }
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    QVERIFY (logbook.add ("TA2ABC", "KN40", "20m", "FT4", QByteArray {}));
    auto& style = nbm::workedStyle ();
    style = nbm::WorkedStyle {};
    style.n2Mode = 0;
    style.everyLine = everyLine;
    style.background = true;
    style.strike = false;
    style.color = QColor {0x01, 0xfe, 0x02};
    DisplayText display;
    display.set_configuration (configuration_.get ());
    int second {0};
    auto row = [&] (char const * text, char const * band = "20m") {
        auto const line = QStringLiteral ("0605%1 -10  0.3  815 ~  %2").arg (second++, 2, 10, QChar {'0'}).arg (text);
        [&] {QVERIFY (display.displayDecodedText (DecodedText {line}, "W1AAA", "FT4", true, logbook, band));} ();
        return lastBlockOf (display);
      };
    QCOMPARE (lineBg (row ("CQ TA2ABC KN40")), style.color);              // a log qui: gia' lavorato
    // anche nei rapporti, nel segno; con l'opzione spenta i rapporti restano senza colore
    QCOMPARE (markerBg (row ("K1ABC TA2ABC -12")), everyLine ? style.color : QColor {});
    QVERIFY (lineBg (row ("CQ VK2XYZ QF56")) != style.color);             // mai lavorato
    QVERIFY (markerBg (row ("K1ABC VK2XYZ -12")) != style.color);
    // a log solo su un'altra banda: il colore normale di quel tipo di messaggio
    auto const elsewhere = row ("CQ TA2ABC KN40", "40m");
    QVERIFY (lineBg (elsewhere) != style.color);
    auto const report = row ("K1ABC TA2ABC -12", "40m");
    QVERIFY (!lineBg (report).isValid () && !markerBg (report).isValid ());
    if (everyLine) QCOMPARE (report.blockCharFormat ().foreground ().color (), style.otherStd);
    style = nbm::WorkedStyle {};
  }

  // IC8TEM-Claude (8/12, IC8TEM: «copia questo come impilaggio delle righe, dei caratteri, e dei colori», immagine
  // di JTDX 2.2.160 rc9): CQ da una stazione nuova, il colore copre la riga fino al carattere di controllo; il
  // carattere di controllo e il paese restano sul fondo del pannello
  void cqRowColouredUpToMarker ()
  {
    createConfigurationAllHighlights ();
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    auto& style = nbm::workedStyle ();
    style = nbm::WorkedStyle {};
    style.n2Mode = 0;
    DisplayText display;
    display.set_configuration (configuration_.get ());
    QVERIFY (display.displayDecodedText (DecodedText {"060522 -10  0.3  815 ~  CQ VK2XYZ QF56"},
                                         "W1AAA", "FT4", true, logbook, "20m"));
    auto const c = lastBlockOf (display);
    QVERIFY (lineBg (c).isValid ());
    QCOMPARE (c.block ().blockFormat ().background ().style (), Qt::NoBrush);   // non tutto il blocco
    QVERIFY (!markerBg (c).isValid ());                                         // segno su fondo bianco
    QTextCursor end {c.block ()};
    end.setPosition (c.block ().position () + c.block ().length () - 1);       // ultimo carattere (paese)
    QCOMPARE (end.charFormat ().background ().style (), Qt::NoBrush);
    style = nbm::WorkedStyle {};
  }

  // voce 722: sui temi scuri il paese dopo il segno si legge anche nelle righe con lo sfondo chiaro e il testo nero
  void textAfterMarkerReadableOnDarkPanel ()
  {
    createConfigurationAllHighlights ();
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    auto& style = nbm::workedStyle ();
    style = nbm::WorkedStyle {};
    style.n2Mode = 0;
    auto const luma = [] (QColor const& c) {return 0.299 * c.redF () + 0.587 * c.greenF () + 0.114 * c.blueF ();};
    for (auto const * line : {"060522 -10  0.3  815 ~  W1AAA VK2XYZ -12", "060522 -10  0.3  815 ~  CQ VK2XYZ QF56"})
      {
        DisplayText display;
        display.set_configuration (configuration_.get ());
        auto dark = display.palette ();
        dark.setColor (QPalette::Base, QColor {"#111A2E"});
        dark.setColor (QPalette::Text, QColor {"#DBE4F5"});
        display.setPalette (dark);
        QVERIFY (display.displayDecodedText (DecodedText {line}, "W1AAA", "FT4", true, logbook, "20m"));
        auto const c = lastBlockOf (display);
        QVERIFY2 (lineBg (c).isValid (), line);
        QTextCursor end {c.block ()};
        end.setPosition (c.block ().position () + c.block ().length () - 1);
        QCOMPARE (end.charFormat ().background ().style (), Qt::NoBrush);
        QVERIFY2 (luma (end.charFormat ().foreground ().color ()) - luma (QColor {"#111A2E"}) >= 0.25, line);
      }
    style = nbm::WorkedStyle {};
  }

  // N5 (8/12, voce 24): nei modi MS a testo la riga sospetta resta in Attivita' di banda, grigia con ⚠;
  // la riga buona e MSK144 non si toccano
  void n5MsSuspectLinesMarkedNotHidden ()
  {
    createConfiguration (false);
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    nbm::workedStyle () = nbm::WorkedStyle {};
    nbm::currentDxCall () = "DL5WP";
    DisplayText display;
    display.set_configuration (configuration_.get ());
    auto const show = [&] (QString const& lineMode, QString const& msg) {
        nbm::n5LineMode () = lineMode;
        bool const shown = display.displayDecodedText (
          DecodedText {QString::asprintf ("%06d%4d%5.1f%5d &  ", 113045, 12, 5.4, 387) + msg.leftJustified (37)},
          "IC8TEM", "MSK144", false, logbook, "6m");
        return shown ? lastBlockOf (display) : QTextCursor {};
      };
    auto const grey = [] (QTextCursor const& c) {
        QTextCursor x {c.block ()};
        x.setPosition (c.block ().position () + 12);
        return x.charFormat ().foreground ().color () == QColor (0x9a, 0x9a, 0x9a);
      };
    auto c = show ("FSK441", "0# V !*0 K31 ,WX!3 ESK P K");     // falsa vera, dal banco con le scintille
    QVERIFY (!c.isNull ());
    QVERIFY (c.block ().text ().contains (QStringLiteral ("⚠")));
    QVERIFY (grey (c));
    c = show ("JTMS", "IC8TEM DL5WP 26");
    QVERIFY (!c.isNull ());
    QVERIFY (!c.block ().text ().contains (QStringLiteral ("⚠")));
    c = show ("FSK441", "RRR TEM");                               // IC8TEM: in FSK441 si usa anche «RRR TEM»
    QVERIFY (!c.block ().text ().contains (QStringLiteral ("⚠")));
    c = show ("ISCAT-A", "EJ9EGKVJDLG1WDHG8EUX H0AF");
    QVERIFY (c.block ().text ().contains (QStringLiteral ("⚠")));
    c = show ("MSK144", "EJ9EGKVJDLG1WDHG8EUX H0AF");             // MSK144: 0 false misurate, non si giudica
    QVERIFY (!c.isNull ());
    QVERIFY (!c.block ().text ().contains (QStringLiteral ("⚠")));
    nbm::n5LineMode ().clear ();
    nbm::currentDxCall ().clear ();
  }

  // voce 794 (IK4ICZ): la riga di un Ricercato e' in grassetto anche quando non e' un CQ, dove lo stile JTDX lo toglie;
  // le altre righe, quelle dubbie e quelle con la categoria spenta restano normali
  void wantedRowsAreBold ()
  {
    createConfigurationAllHighlights ();
    auto logbook = std::make_unique<LogBook> (configuration_.get ());
    QSignalSpy loaded {logbook.get (), &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    auto& style = nbm::workedStyle ();
    style = nbm::WorkedStyle {};
    style.n2Mode = 0;
    auto const before = nbm::wantedList ().entries;
    nbm::wantedList ().entries = QStringList {"VK2XYZ"};
    auto const bold = [&] (QString const& line, quint64 held = 0) {
        DisplayText display;
        display.set_configuration (configuration_.get ());
        display.setNbmHeldRow (held);
        display.displayDecodedText (DecodedText {line}, "W1AAA", "FT8", true, *logbook, "20m");
        return lastBlockOf (display).blockCharFormat ().fontWeight () == int (QFont::Bold);
      };
    bool const report = bold ("060515 -10  0.3  815 ~  K1ABC VK2XYZ -12");
    bool const cq = bold ("060530 -10  0.3  815 ~  CQ VK2XYZ QF56");
    bool const late = bold ("060545 -10  0.3  815 ~  K1ABC VK2XYZ R-12                     (L)");
    bool const other = bold ("060515 -10  0.3  915 ~  K1ABC VK3AAA -12");
    bool const doubtful = bold ("060515 -24  0.3  815 ~  K1ABC VK2XYZ -12                      a1  [BYP]", 7);
    auto highlights = DecodeHighlightingModel::default_items ();
    for (auto& h : highlights) h.enabled_ = h.type_ != DecodeHighlightingModel::Highlight::Wanted;
    logbook.reset ();
    configuration_.reset ();
    settings_->setValue ("Configuration/DecodeHighlighting", QVariant::fromValue (highlights));
    settings_->sync ();
    configuration_.reset (new Configuration {&network_, QDir {directory_.path ()}, settings_.get (), nullptr});
    logbook = std::make_unique<LogBook> (configuration_.get ());
    QSignalSpy reloaded {logbook.get (), &LogBook::finished_loading};
    QTRY_VERIFY (!reloaded.isEmpty ());
    bool const off = bold ("060515 -10  0.3  815 ~  K1ABC VK2XYZ -12");
    nbm::wantedList ().entries = before;
    style = nbm::WorkedStyle {};
    QVERIFY (report);
    QVERIFY (cq);
    QVERIFY (late);
    QVERIFY (!other);
    QVERIFY (!doubtful);
    QVERIFY (!off);
  }

  // IC8TEM-Claude (31/12, voce 771, IK0NHT: «Manca il flag [S]?»): segno del solo SDR nel doppio ascolto
  void sdrOnlyMark ()
  {
    createConfigurationAllHighlights ();
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    auto& style = nbm::workedStyle ();
    style = nbm::WorkedStyle {};
    style.n2Mode = 0;
    DisplayText display;
    display.set_configuration (configuration_.get (), true);
    auto const line = [] (char const * head, char const * msg, bool sdr) {
        return QString {head} + QString {msg}.leftJustified (37) + (sdr ? " [S]" : "");
      };
    auto const show = [&] (QString const& l) {
        return display.displayDecodedText (DecodedText {l}, "IC8TEM", "FT8", true, logbook, "20m");
      };
    auto const text = [&] (int n) {return display.document ()->findBlockByNumber (n).text ();};
    for (char const * msg : {"W1XX N5AAA -12", "CQ N5AAA EM12"})
      {
        display.clear ();
        QVERIFY (show (line ("060515 -12  0.3 1900 ~  ", msg, true)));
        QCOMPARE (display.document ()->blockCount (), 1);
        // il segno sta dopo lo spazio fisso: il doppio clic legge lo stesso messaggio della riga senza segno
        QVERIFY (text (0).contains ("[S]") && text (0).indexOf ("[S]") > text (0).indexOf (QChar::Nbsp));
        DecodedText const clicked {DisplayText::nbmLineText (display.document ()->firstBlock ())};
        QCOMPARE (clicked.message ().trimmed (), QString {msg});
        QVERIFY (clicked.isStandardMessage ());
        // un'altra riga non prende il segno; la sua si', una volta sola
        QVERIFY (!display.nbmUpgradeSdrMark ("060515", "W1XX N5AAA RR73", "S+R"));
        QVERIFY (!display.nbmUpgradeSdrMark ("060530", msg, "S+R"));
        QVERIFY (display.nbmUpgradeSdrMark ("060515", msg, "S+R, S +3 dB"));
        QVERIFY (text (0).contains ("[S+R, S +3 dB]") && !text (0).contains ("[S]"));
        QVERIFY (!display.nbmUpgradeSdrMark ("060515", msg, "S+R"));
        QVERIFY (display.nbmAppendLineMark ("060515", msg, "S+R"));   // gia' segnata: niente secondo segno
        QCOMPARE (text (0).count ("[S+R"), 1);
        // la riga della radio, stessa frequenza, prende il posto di quella dell'SDR e poi il segno
        QVERIFY (show (line ("060515 -15  0.3 1902 ~  ", msg, false)));
        QCOMPARE (display.document ()->blockCount (), 1);
        QCOMPARE (text (0).count ("[S"), 1);   // lo stesso messaggio: il segno gia' messo resta
        QVERIFY (text (0).contains ("[S+R, S +3 dB]"));
        // se il segno e' ancora «[S]» la riga della radio parte senza, e lo prende subito dopo
        display.clear ();
        QVERIFY (show (line ("060515 -12  0.3 1900 ~  ", msg, true)));
        QVERIFY (show (line ("060515 -15  0.3 1902 ~  ", msg, false)));
        QCOMPARE (display.document ()->blockCount (), 1);
        QVERIFY (!text (0).contains ("[S"));
        QVERIFY (display.nbmAppendLineMark ("060515", msg, "S+R"));
        QVERIFY (text (0).endsWith ("[S+R]"));
        // due ping dello stesso messaggio, lontani in frequenza: cambiano segno tutti e due
        display.clear ();
        QVERIFY (show (line ("060515 -12  0.3 1500 ~  ", msg, true)));
        QVERIFY (show (line ("060515 -12  0.3 1900 ~  ", msg, true)));
        QCOMPARE (display.document ()->blockCount (), 2);
        QVERIFY (display.nbmUpgradeSdrMark ("060515", msg, "S+R"));
        QVERIFY (text (0).contains ("[S+R]") && text (1).contains ("[S+R]"));
      }
    // DXpedition con due messaggi: il segno su tutti e due i righi
    display.clear ();
    QVERIFY (show (line ("060515 -12  0.3  700 ~  ", "K1ABC RR73; W9XYZ <KH1DX> -10", true)));
    QCOMPARE (display.document ()->blockCount (), 2);
    QVERIFY (text (0).contains ("[S]") && text (1).contains ("[S]"));
    QVERIFY (display.nbmUpgradeSdrMark ("060515", "K1ABC RR73; W9XYZ <KH1DX> -10", "S+R"));
    QVERIFY (text (0).contains ("[S+R]") && text (1).contains ("[S+R]"));
    display.clear ();
    QVERIFY (show (line ("060515 -12  0.3  700 ~  ", "K1ABC RR73; W9XYZ <KH1DX> -10", false)));
    QVERIFY (display.nbmAppendLineMark ("060515", "K1ABC RR73; W9XYZ <KH1DX> -10", "S+R"));
    QVERIFY (text (0).endsWith ("[S+R]") && text (1).endsWith ("[S+R]"));
  }

  // voce 646: con Bypass le a priori non confermate si vedono grigie. Non prendono il posto di quella buona della stessa stazione,
  // e quando arriva la conferma si tolgono senza toccare le righe accanto
  void heldRowIsGreyAndLeavesOnConfirmation ()
  {
    createConfigurationAllHighlights ();
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    auto& style = nbm::workedStyle ();
    style = nbm::WorkedStyle {};
    style.n2Mode = 0;
    DisplayText display;
    display.set_configuration (configuration_.get (), true);
    auto const show = [&] (QString const& line, quint64 held = 0) {
        display.setNbmHeldRow (held);
        bool const shown = display.displayDecodedText (DecodedText {line}, "IC8TEM", "FT8", true, logbook, "20m");
        display.setNbmHeldRow (0);
        return shown;
      };
    auto const grey = [] (QTextBlock const& b) {
        QTextCursor c {b};
        c.setPosition (b.position () + 12);
        // stesso grigio delle righe dubbie, che pero' hanno il ⚠
        return !b.text ().contains (QChar {0x26A0}) && c.charFormat ().foreground ().color () == QColor (0x9a, 0x9a, 0x9a);
      };
    auto const at = [&] (int n) {return display.document ()->findBlockByNumber (n);};

    // 1) quella buona c'e' gia': la non confermata della stessa stazione (stesso periodo, stessa frequenza) va sotto, in grigio
    QVERIFY (show ("060515 -12  0.3 1900 ~  CQ N5AAA EM12"));
    QVERIFY (show ("060515 -24  0.3 1903 ~  W1XX N5AAA EM12                      a1  [BYP]", 7));
    QCOMPARE (display.document ()->blockCount (), 2);
    QVERIFY (at (0).text ().contains ("CQ N5AAA EM12") && !grey (at (0)) && !DisplayText::nbmHeldRow (at (0)));
    // la marca sta entro i 60 caratteri di serie del pannello, prima finiva alla colonna 65
    QVERIFY (at (1).text ().contains ("[BYP]") && at (1).text ().indexOf ("[BYP]") < 50 && grey (at (1)));
    QCOMPARE (DisplayText::nbmHeldRow (at (1)), quint64 (7));
    // la riga dopo e' normale: colori e numero non si ereditano, e la regola «una riga per stazione» vale ancora per la buona
    QVERIFY (show ("060515 -12  0.3 1901 ~  IK0NHT N5AAA -10"));
    QCOMPARE (display.document ()->blockCount (), 2);
    QVERIFY (at (0).text ().contains ("[BYP]") && at (1).text ().contains ("IK0NHT N5AAA -10"));
    QVERIFY (!DisplayText::nbmHeldRow (at (1)) && !grey (at (1)));

    // 2) riga doppia di una DXpedition in mezzo alle altre: due righi grigi, tutti e due col numero; via tutti e due
    QVERIFY (show ("060515 -23  0.3  700 ~  K1ABC RR73; W9XYZ <KH1DX> -10        a8  [BYP]", 8));
    QVERIFY (show ("060515 -10  0.3 1200 ~  IC8TEM W4ABC EM75"));   // mi chiama: rossa, con i suoi segni
    QVERIFY (show ("060515 -23  0.3 2100 ~  CQ G4AAA IO91                        a1  [BYP]", 9));
    QCOMPARE (display.document ()->blockCount (), 6);
    QCOMPARE (DisplayText::nbmHeldRow (at (2)), quint64 (8));
    QCOMPARE (DisplayText::nbmHeldRow (at (3)), quint64 (8));
    QVERIFY (grey (at (2)) && grey (at (3)));
    QVERIFY (at (2).text ().contains ("K1ABC <KH1DX> RR73") && at (2).text ().contains ("[BYP]"));   // la marca su tutti e due
    QVERIFY (at (3).text ().contains ("W9XYZ <KH1DX> -10") && at (3).text ().contains ("[BYP]"));
    int const above = at (1).userState (), below = at (4).userState ();
    auto const belowFormat = at (4).blockFormat ();
    QVERIFY (display.nbmRemoveHeldRow (8));
    QCOMPARE (display.document ()->blockCount (), 4);
    QVERIFY (at (1).text ().contains ("IK0NHT N5AAA -10") && at (2).text ().contains ("IC8TEM W4ABC EM75"));
    QCOMPARE (at (1).userState (), above);
    QCOMPARE (at (2).userState (), below);
    QVERIFY (at (2).blockFormat () == belowFormat);
    QVERIFY (!DisplayText::nbmHeldRow (at (1)) && !DisplayText::nbmHeldRow (at (2)));
    QVERIFY (!display.nbmRemoveHeldRow (8));   // gia' tolta
    QVERIFY (!display.nbmRemoveHeldRow (0));   // 0 = riga normale: mai

    // 3) la prima riga del pannello, e l'ultima
    QVERIFY (display.nbmRemoveHeldRow (7));
    QCOMPARE (display.document ()->blockCount (), 3);
    QVERIFY (at (0).text ().contains ("IK0NHT N5AAA -10"));
    QCOMPARE (at (0).userState (), above);
    int const last = at (1).userState ();
    QVERIFY (display.nbmRemoveHeldRow (9));
    QCOMPARE (display.document ()->blockCount (), 2);
    QVERIFY (at (1).text ().contains ("IC8TEM W4ABC EM75"));
    QCOMPARE (at (1).userState (), last);

    // 4) sola nel pannello; poi pannello svuotato
    display.clear ();
    QVERIFY (show ("060530 -23  0.3 2100 ~  CQ G4AAA IO91                        a1  [BYP]", 10));
    QVERIFY (display.nbmRemoveHeldRow (10));
    QVERIFY (display.document ()->isEmpty ());
    QVERIFY (show ("060530 -23  0.3 2100 ~  CQ G4AAA IO91                        a1  [PSK]"));
    QVERIFY (!DisplayText::nbmHeldRow (at (0)) && !grey (at (0)));
    QVERIFY (show ("060545 -23  0.3 2100 ~  CQ G4AAA IO91                        a1  [BYP]", 11));
    display.clear ();
    QVERIFY (!display.nbmRemoveHeldRow (11));

    // anche quella confermata da PSK Reporter si aggiunge e non toglie quella buona; una riga normale prende il posto di quella buona,
    // o di quella confermata se e' sola
    display.clear ();
    QVERIFY (show ("060600  -4  0.3 2130 ~  IC8TEM IW8ELR R-05"));
    QVERIFY (show ("060600 -23  0.3 2128 ~  JY4CH IW8ELR JN70                     a9  [PSK]"));
    QCOMPARE (display.document ()->blockCount (), 2);
    QVERIFY (at (0).text ().contains ("IC8TEM IW8ELR R-05") && at (1).text ().contains ("[PSK]") && !grey (at (1)));
    QVERIFY (show ("060600  -4  0.3 2130 ~  IC8TEM IW8ELR R-06"));
    QCOMPARE (display.document ()->blockCount (), 2);
    QVERIFY (at (0).text ().contains ("[PSK]") && at (1).text ().contains ("R-06"));
    display.clear ();
    QVERIFY (show ("060600 -23  0.3 2128 ~  JY4CH IW8ELR JN70                     a9  [PSK]"));
    QVERIFY (show ("060600  -4  0.3 2130 ~  IC8TEM IW8ELR R-05"));
    QCOMPARE (display.document ()->blockCount (), 1);
    display.clear ();

    // DXpedition con piu' messaggi insieme: via la grigia, la riga buona che arriva dopo non toglie quella dell'altra frequenza
    QVERIFY (show ("060615 -10  0.3 1000 ~  K1ABC N5AAA -10"));
    QVERIFY (show ("060615 -23  0.3 1060 ~  W9XYZ N5AAA R-12                     a3  [BYP]", 12));
    QVERIFY (display.nbmRemoveHeldRow (12));
    QVERIFY (show ("060615 -18  0.3 1060 ~  W9XYZ N5AAA R-12"));
    QCOMPARE (display.document ()->blockCount (), 2);
    QVERIFY (at (0).text ().contains ("K1ABC N5AAA -10") && at (1).text ().contains ("W9XYZ N5AAA R-12"));
    // CQ, RR73 e 73 col mittente non riconosciuto: la marca e la sigla a priori restano come sulle altre righe
    for (auto const * text : {"CQ <...> KN12", "IC8TEM <...> RR73", "W9XYZ <...> 73", "IC8TEM <...> -12"})
      {
        QVERIFY (show ("060620 -24  0.3 1800 ~  " + QString {text}.leftJustified (36) + " a2  [BYP]", 13));
        auto const row = display.document ()->lastBlock ().text ();
        QVERIFY2 (row.contains ("[BYP]") && row.contains ("a2"), qPrintable (row));
        QVERIFY (display.nbmRemoveHeldRow (13));
      }
    // quello che esce col replay UDP: le colonne di WSJT-X, dove il messaggio comincia alla 24
    auto const udp = DisplayText::nbmLineText (at (1));
    QCOMPARE (udp.left (udp.indexOf (QChar::Nbsp)).mid (24).trimmed (), QString {"W9XYZ N5AAA R-12"});
    display.clear ();

    // 5) l'operatore legge le righe vecchie: togliere una riga piu' in alto o piu' in basso non gli sposta la vista
    display.resize (420, 160);
    display.show ();
    for (int i = 0; i < 60; ++i)
      QVERIFY (show (QString::asprintf ("0606%02d -12  0.3 %4d ~  CQ K%dAB%c EM12", i, 300 + 30 * i, i % 10, 'A' + i % 26) + (i == 5 || i == 58 ? "  a1  [BYP]" : ""),
                     i == 5 ? 20 : i == 58 ? 21 : 0));
    QApplication::processEvents ();
    auto * const bar = display.verticalScrollBar ();
    bar->triggerAction (QAbstractSlider::SliderPageStepSub);
    bar->triggerAction (QAbstractSlider::SliderPageStepSub);
    QApplication::processEvents ();
    QVERIFY (bar->value () > 0 && bar->value () < bar->maximum ());
    auto const reading = topVisibleLine (display);
    QVERIFY (display.nbmRemoveHeldRow (20));
    QApplication::processEvents ();
    QCOMPARE (topVisibleLine (display), reading);
    QVERIFY (display.nbmRemoveHeldRow (21));
    QApplication::processEvents ();
    QCOMPARE (topVisibleLine (display), reading);

    // 6) la striscia «chi mi chiama»: anche li' la non confermata non toglie quella buona, e la confermata la sostituisce
    display.clear ();
    QVERIFY (show ("060700 -23  0.3  900 ~  IC8TEM F4ABC JN18                    a2  [BYP]", 30));
    QCOMPARE (display.nbmCallsMe ().entries ().size (), 1);              // da sola si vede
    QVERIFY (show ("060715 -10  0.3  900 ~  IC8TEM F4ABC -05"));
    QVERIFY (show ("060715 -24  0.3  904 ~  IC8TEM F4ABC RR73                    a4  [BYP]", 31));
    QCOMPARE (display.nbmCallsMe ().entries ().size (), 1);
    QVERIFY (display.nbmCallsMe ().entries ().first ().text.contains ("F4ABC -05"));

    // 7) voce 938: per me ma senza elenco PSK Reporter: grigia col «?», non rossa, non nella striscia, neanche con «solo CQ»
    display.clear ();
    auto const toMe = [&] (QString const& mark, bool cqOnly) {
        display.setNbmHeldRow (32);
        bool const shown = display.displayDecodedText (DecodedText {"060730 -24  0.3  900 ~  IC8TEM F4ABC JN18                    a2  " + mark},
                                                       "IC8TEM", "FT8", true, logbook, "20m", false, cqOnly);
        display.setNbmHeldRow (0);
        return shown;
      };
    int const strip = display.nbmCallsMe ().entries ().size ();
    QVERIFY (toMe ("[?]", false));
    auto const unsure = display.document ()->lastBlock ();
    QVERIFY (unsure.text ().contains ("[?]") && unsure.text ().contains ("a2") && grey (unsure));
    QCOMPARE (DisplayText::nbmHeldRow (unsure), quint64 (32));
    QVERIFY (!toMe ("[?]", true));
    style.inverse = true;   // resta grigia anche con «Inverti testo e sfondo»
    QVERIFY (toMe ("[?]", false));
    QVERIFY (grey (display.document ()->lastBlock ()));
    style.inverse = false;
    QCOMPARE (display.nbmCallsMe ().entries ().size (), strip);
    // la conferma prende il suo posto, rossa
    QVERIFY (display.nbmRemoveHeldRow (32));
    QVERIFY (show ("060730 -24  0.3  900 ~  IC8TEM F4ABC JN18                    a2  [PSK]"));
    QVERIFY (!grey (display.document ()->lastBlock ()));
    QCOMPARE (display.nbmCallsMe ().entries ().size (), 1);
    style = nbm::WorkedStyle {};

    // ne' il posto di un'altra stazione: tre posti in tutto
    nbm::CallsMeList l;
    auto const senders = [&l] {
        QStringList s;
        for (auto const& e : l.entries ()) s << e.sender + (e.held ? "?" : "");
        return s.join (' ');
      };
    l.add ("a", "K1AAA", false, 1);
    l.add ("b", "K2BBB", false, 1, true);
    l.add ("c", "K3CCC", false, 1, true);
    QCOMPARE (senders (), QString {"K3CCC? K2BBB? K1AAA"});    // c'e' posto: si vedono
    l.add ("d", "K4DDD", false, 2);
    QCOMPARE (senders (), QString {"K4DDD K3CCC? K1AAA"});     // chi chiama davvero prende il posto di una non confermata
    l.add ("e", "K5EEE", false, 2);
    QCOMPARE (senders (), QString {"K5EEE K4DDD K1AAA"});
    l.add ("f", "K6FFF", false, 2, true);
    QCOMPARE (senders (), QString {"K5EEE K4DDD K1AAA"});      // e tre che chiamano davvero restano tutti
    l.add ("g", "K1AAA", false, 2, true);
    QCOMPARE (senders (), QString {"K5EEE K4DDD K1AAA"});
    l.clear ();
    l.add ("h", "K6FFF", false, 3, true);
    l.add ("i", "K6FFF/P", false, 3, true);
    QCOMPARE (senders (), QString {"K6FFF/P?"});               // la piu' recente della stessa stazione
    l.add ("l", "K6FFF", false, 3);
    QCOMPARE (senders (), QString {"K6FFF"});                  // confermata
  }

  // voce 646, revisione: una riga scritta sotto una FT8 non ne eredita le colonne compatte. Nel replay UDP la WSPR usciva su
  // 14,000000 MHz col nominativo «0», e il doppio clic su «SuperFox ...» leggeva «K1 RAA KH1Z -12»
  void rowBelowACompactOneKeepsItsColumns ()
  {
    createConfiguration (false);
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    DisplayText display;
    display.set_configuration (configuration_.get (), true);
    auto const show = [&] (QString const& line, char const * mode) {
        return display.displayDecodedText (DecodedText {line}, "IC8TEM", mode, true, logbook, "20m");
      };
    QVERIFY (show ("060515 -12  0.3 1900 ~  CQ N5AAA EM12", "FT8"));
    display.insertText ("0608  -23   0.3   14.097100    0   K1ABC         FN42     23");
    display.insertText ("SuperFox 060530 -12  K1RAA KH1Z -12");
    QVERIFY (show ("060530 -23  0.3  700 ~  K1ABC RR73; W9XYZ <KH1DX> -10", "FT8"));
    QVERIFY (show ("060530   5 12.3 1500 &  CQ K1ABC FN42", "MSK144"));
    QVERIFY (show ("0606  -5  0.3 1000 @  CQ K1ABC FN42", "JT9"));
    auto const first = display.document ()->firstBlock ();
    QVERIFY (DisplayText::nbmLineText (first) != first.text ());   // la FT8 e' compattata e si rilegge allargata
    QCOMPARE (DisplayText::nbmLineText (first).mid (24, 13), QString {"CQ N5AAA EM12"});
    int n = 0, dual = 0;
    for (auto b = first.next (); b.isValid (); b = b.next (), ++n)
      if (b.text ().contains ("<KH1DX>")) ++dual;   // voce 849: compattate anche loro, vedi compoundRowsHaveOneSpaceAfterTheMode
      else QCOMPARE (DisplayText::nbmLineText (b), b.text ());
    QCOMPARE (n, 6);
    QCOMPARE (dual, 2);
    // e sotto quelle la FT8 torna compattata
    QVERIFY (show ("060545 -12  0.3 1900 ~  CQ N5AAA EM12", "FT8"));
    QCOMPARE (DisplayText::nbmLineText (display.document ()->lastBlock ()).mid (24, 13), QString {"CQ N5AAA EM12"});
  }

  // voce 853 (IZ7NLJ): nominativi fra < > un punto piu' piccoli, a scelta; il testo della riga non cambia, il pallino delle
  // righe corte resta in colonna, quello delle righe lunghe torna indietro; spegnendo tutto torna com'era
  void smallHashCallsAreOptional ()
  {
    createConfiguration (false, false, true);   // col paese: senza, la riga finisce prima del pallino
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    DisplayText::setNbmSmallHash (false);
    DisplayText display;
    display.resize (900, 400);
    display.setContentFont (QFont {"Courier New", 20});   // a 14 e 13 punti i caratteri veri sono larghi uguali (11 px)
    display.set_configuration (configuration_.get (), true);
    display.show ();
    auto const show = [&] (QString const& line) {
        return display.displayDecodedText (DecodedText {line}, "IC8TEM", "FT8", true, logbook, "20m");
      };
    QStringList const rows {"175415   2  0.1 1203 ~  CQ IK1DOL JN69", "175445   0  0.1 1203 ~  <F1PBZ> IK1DOL 73",
                            "175415  -1  0.1  941 ~  <PJ4/K1ABC/P> JA1FCH R-19"};
    for (auto const& r : rows) QVERIFY (show (r));
    QCOMPARE (display.document ()->blockCount (), 3);   // stesso mittente, periodo e frequenza: ne resterebbe una
    auto const block = [&] (int i) {return display.document ()->findBlockByNumber (i);};
    // misura del primo carattere di s nella riga
    auto const size = [&] (int i, QString const& s) {
        QTextCursor c {block (i)};
        c.setPosition (block (i).position () + block (i).text ().indexOf (s) + 1);
        return c.charFormat ().fontPointSize ();
      };
    auto const dotX = [&] (int i) {
        QTextCursor c {block (i)};
        c.setPosition (block (i).position () + DisplayText::nbmMarkerAt (block (i)));
        return display.cursorRect (c).left ();
      };
    for (int i = 0; i < 3; ++i) QVERIFY2 (DisplayText::nbmMarkerAt (block (i)) > 0, qPrintable (block (i).text ()));
    QStringList texts; QList<int> dots;
    for (int i = 0; i < 3; ++i) {texts << block (i).text (); dots << dotX (i);}
    QCOMPARE (dots[0], dots[1]);
    QVERIFY (dots[2] > dots[0]);
    QCOMPARE (size (1, "<F1PBZ>"), 20.);   // spento di serie
    auto const check = [&] {
        QCOMPARE (size (0, "CQ IK1DOL"), 20.);
        QCOMPARE (size (1, "<F1PBZ>"), 19.);
        QCOMPARE (size (1, "IK1DOL"), 20.);
        QCOMPARE (size (2, "<PJ4/K1ABC/P>"), 19.);
        QCOMPARE (size (2, "JA1FCH"), 20.);
        for (int i = 0; i < 3; ++i) QCOMPARE (block (i).text (), texts[i]);
        QVERIFY2 (qAbs (dotX (1) - dots[0]) <= 1, qPrintable (QString {"%1 %2"}.arg (dotX (1)).arg (dots[0])));
        QVERIFY2 (dotX (2) < dots[2] && dotX (2) >= dots[0] - 1, qPrintable (QString {"%1 %2"}.arg (dotX (2)).arg (dots[2])));
      };
    DisplayText::setNbmSmallHash (true);
    display.nbmSmallHashRows ();
    check ();
    display.clear ();
    for (auto const& r : rows) QVERIFY (show (r));   // righe nuove con la scelta accesa
    check ();
    DisplayText::setNbmSmallHash (false);
    display.nbmSmallHashRows ();
    QCOMPARE (size (1, "<F1PBZ>"), 20.);
    for (int i = 0; i < 3; ++i) QCOMPARE (dotX (i), dots[i]);
  }

  // voce 862: una riga si' e una no su un altro fondo; le righe gia' scritte non lo cambiano quando ne arrivano altre, e i
  // colori delle righe restano sopra
  void alternateRowsAreOptional_data ()
  {
    QTest::addColumn<bool> ("top");
    QTest::addColumn<bool> ("dark");
    QTest::newRow ("nuove in fondo") << false << false;
    QTest::newRow ("periodo in alto") << true << false;
    QTest::newRow ("tema scuro") << false << true;
  }
  void alternateRowsAreOptional ()
  {
    QFETCH (bool, top);
    QFETCH (bool, dark);
    createConfiguration (top);
    DisplayText display;
    display.resize (500, 400);
    QPalette pal = display.palette ();
    pal.setColor (QPalette::Base, dark ? QColor {0x10, 0x18, 0x28} : QColor {Qt::white});
    pal.setColor (QPalette::Text, dark ? QColor {0xe0, 0xe0, 0xe0} : QColor {Qt::black});
    display.setPalette (pal);
    display.set_configuration (configuration_.get (), true);
    display.setContentFont (QFont {"Courier New", 12});
    display.show ();
    auto const add = [&] (QString const& t, QColor bg = {}) {display.insertText (t, bg);};
    for (int i = 0; i < 5; ++i) add (QString {"riga %1"}.arg (i));
    add ("verde", QColor {0, 200, 0});
    add ("dopo");
    QApplication::processEvents ();
    QColor const base = pal.color (QPalette::Base), stripe = DisplayText::nbmStripeColor (base, pal.color (QPalette::Text));
    QVERIFY (stripe != base);
    // colore a destra del testo, nella riga che contiene t
    auto const colourOf = [&] (QString const& t) {
        auto const c = display.document ()->find (t);
        auto const img = display.viewport ()->grab ().toImage ();
        return img.pixelColor (int (300 * img.devicePixelRatio ()), int (display.cursorRect (c).center ().y () * img.devicePixelRatio ()));
      };
    for (int i = 0; i < 5; ++i) QCOMPARE (colourOf (QString {"riga %1"}.arg (i)), base);   // spente di serie
    display.setNbmStripes (true);
    QList<QColor> seen;
    for (int i = 0; i < 5; ++i) seen << colourOf (QString {"riga %1"}.arg (i));
    for (int i = 0; i < 5; ++i) QCOMPARE (seen[i], (seen[0] == stripe) == (i % 2 == 0) ? stripe : base);
    QCOMPARE (colourOf ("verde").green (), 200);
    QVERIFY (colourOf ("verde").red () == 0);
    add ("ultima");
    QApplication::processEvents ();
    for (int i = 0; i < 5; ++i) QCOMPARE (colourOf (QString {"riga %1"}.arg (i)), seen[i]);
    display.setNbmStripes (false);
    QCOMPARE (colourOf ("riga 1"), base);
    QCOMPARE (colourOf ("riga 2"), base);
  }

  // voce 863: Ctrl e rotella chiedono un carattere piu' grande o piu' piccolo; senza Ctrl la rotella scorre
  void controlWheelAsksForAnotherSize ()
  {
    createConfiguration (false);
    DisplayText display;
    display.resize (400, 200);
    display.set_configuration (configuration_.get (), true);
    display.setContentFont (QFont {"Courier New", 12});
    display.show ();
    populateForScrolling (display);
    QSignalSpy zoom {&display, &DisplayText::nbmZoom};
    auto const wheel = [&] (int dy, Qt::KeyboardModifiers m) {
        QPointF const at {20, 20};
        QWheelEvent e {at, display.viewport ()->mapToGlobal (at.toPoint ()), {}, {0, dy}, Qt::NoButton, m, Qt::NoScrollPhase, false};
        QApplication::sendEvent (display.viewport (), &e);
      };
    int const before = display.verticalScrollBar ()->value ();
    QFont const own = display.font ();
    wheel (120, Qt::ControlModifier);
    QCOMPARE (zoom.count (), 1);
    QCOMPARE (zoom.takeFirst ().at (0).toInt (), 1);
    for (int i = 0; i < 3; ++i) wheel (-40, Qt::ControlModifier);   // touchpad: tre terzi di scatto
    QCOMPARE (zoom.count (), 1);
    QCOMPARE (zoom.takeFirst ().at (0).toInt (), -1);
    QCOMPARE (display.verticalScrollBar ()->value (), before);
    QCOMPARE (display.font (), own);
    wheel (120, Qt::NoModifier);
    QCOMPARE (zoom.count (), 0);
    QVERIFY (display.verticalScrollBar ()->value () < before);
  }

  // voce 849 (IZ7NLJ, riga delle 145600 del 30/12): i due righi di un SMSG hanno un solo spazio dopo il «~», come le altre
  // righe, e si rileggono nelle colonne di WSJT-X (doppio clic)
  void compoundRowsHaveOneSpaceAfterTheMode ()
  {
    createConfiguration (false);
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    DisplayText display;
    display.set_configuration (configuration_.get (), true);
    for (auto const * mark : {"~", "+"})
      {
        display.clear ();
        QString const head = QString {"145600  -3  0.1 1328 %1"}.arg (mark);
        auto const * mode = *mark == '~' ? "FT8" : "FT4";
        QVERIFY (display.displayDecodedText (DecodedText {head + "  CQ CO2JD EL83"}, "IC8TEM", mode, true, logbook, "15m"));
        QVERIFY (display.displayDecodedText (DecodedText {head + "  F2QD RR73; DG0LGG <CT3MD> -06"}, "IC8TEM", mode, true, logbook, "15m"));
        QStringList const messages {"CQ CO2JD EL83", "F2QD <CT3MD> RR73", "DG0LGG <CT3MD> -06"};
        QCOMPARE (display.document ()->blockCount (), 3);
        for (int i = 0; i < 3; ++i)
          {
            auto const b = display.document ()->findBlockByNumber (i);
            QVERIFY2 (b.text ().startsWith (head + ' ' + messages[i]), qPrintable (b.text ()));
            QVERIFY (DisplayText::nbmLineText (b).startsWith (head + "  " + messages[i]));
            QVERIFY (DecodedText {DisplayText::nbmLineText (b)}.message ().startsWith (QString {messages[i]}.remove ('<').remove ('>')));
          }
      }
  }

  // voce 646, revisione: con «Nuovo periodo in alto» le grigie che si tolgono stanno sopra la vista: il periodo in corso non si sposta
  void currentPeriodStaysOnTopWhenHeldRowsLeave ()
  {
    createConfiguration (true);
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    DisplayText display;
    display.set_configuration (configuration_.get (), true);
    display.resize (520, 220);
    display.show ();
    auto const show = [&] (QString const& line, quint64 held = 0) {
        display.setNbmHeldRow (held);
        bool const shown = display.displayDecodedText (DecodedText {line}, "IC8TEM", "FT8", true, logbook, "20m");
        display.setNbmHeldRow (0);
        return shown;
      };
    for (int p = 0; p < 4; ++p)
      {
        auto const time = QString::asprintf ("0605%02d", 15 * p);
        display.nbmPeriodLine (time + " -12", 15.0);
        display.insertLineSpacer ("------ " + time + " ------");
        for (int i = 0; i < 7; ++i)
          QVERIFY (show (time + QString::asprintf (" -12  0.3 %4d ~  CQ K%d%cBC EM12", 300 + 100 * i, i, 'A' + p)));
        if (p < 3)
          QVERIFY (show (time + QString::asprintf (" -24  0.3 1500 ~  CQ N0%cBX EM12                        a1  [BYP]", 'A' + p), 40 + p));
        QApplication::processEvents ();
      }
    QVERIFY2 (topVisibleLine (display).contains ("060545"), qPrintable (topVisibleLine (display)));
    for (int p = 0; p < 3; ++p)
      {
        QVERIFY (display.nbmRemoveHeldRow (40 + p));
        QVERIFY (show (QString::asprintf ("0605%02d -24  0.3 1500 ~  CQ N0%cBX EM12                        a1  [PSK]", 15 * p, 'A' + p)));
        QApplication::processEvents ();
        QVERIFY2 (topVisibleLine (display).contains ("------ 060545"), qPrintable (topVisibleLine (display)));
      }
  }

  // IC8TEM-Claude (8/12, schermo compatto): un periodo senza righe mostrate non lascia la sua riga grigia
  void emptyPeriodSeparatorReplaced ()
  {
    DisplayText display;
    display.insertLineSpacer ("------ 2026-12-08 - 15:09:45 UTC - 20m - FT8 ------");
    display.insertLineSpacer ("------ 2026-12-08 - 15:10:00 UTC - 20m - FT8 ------");
    display.insertLineSpacer ("------ 2026-12-08 - 15:10:15 UTC - 20m - FT8 ------");
    QCOMPARE (display.document ()->blockCount (), 1);
    QVERIFY (display.document ()->lastBlock ().text ().contains ("15:10:15"));
    display.insertText ("151015 -11  0.1  395 ~  F4MOU PD0MJC JO32");
    display.insertLineSpacer ("------ 2026-12-08 - 15:10:30 UTC - 20m - FT8 ------");
    QCOMPARE (display.document ()->blockCount (), 3);
    QVERIFY (display.document ()->firstBlock ().text ().contains ("15:10:15"));
  }

  // IC8TEM-Claude (16/12, IC8TEM: «tutti i chiamanti verso la stazione che opera devono uscire sempre in rosso!»)
  void callersToMeAreAlwaysRed ()
  {
    createConfiguration (false);
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    nbm::workedStyle () = nbm::WorkedStyle {};
    nbm::workedStyle ().n2Mode = 0;
    nbm::workedStyle ().inverse = true;   // anche con «testo/sfondo invertiti»
    DisplayText display;
    display.set_configuration (configuration_.get ());
    QVERIFY (display.displayDecodedText (DecodedText {"060522 -10  0.3  815 ~  W1AAA K1ABC -10"},
                                         "W1AAA", "FT4", true, logbook, "20m"));
    QTextCursor c = lastBlockOf (display);
    c.movePosition (QTextCursor::StartOfBlock);
    c.movePosition (QTextCursor::NextCharacter, QTextCursor::KeepAnchor);
    QBrush bg = c.charFormat ().background ();
    if (bg.style () == Qt::NoBrush) bg = lastBlockOf (display).blockFormat ().background ();
    QCOMPARE (bg.color (), (QColor {0xff, 0x66, 0x66}));

    // mio nominativo senza /P, chi scrive col /P; e l'evidenza di un nominativo non copre il rosso
    QVERIFY (display.displayDecodedText (DecodedText {"060537 -10  0.3  815 ~  W1AAA/P K1ABC -10"},
                                         "W1AAA", "FT4", true, logbook, "20m"));
    display.highlight_callsign ("K1ABC", QColor {Qt::green}, QColor {Qt::blue}, false);
    c = lastBlockOf (display);
    int const at = lastBlockOf (display).block ().text ().indexOf ("K1ABC");
    QVERIFY (at >= 0);
    c.setPosition (lastBlockOf (display).block ().position () + at);
    c.movePosition (QTextCursor::NextCharacter, QTextCursor::KeepAnchor);
    bg = c.charFormat ().background ();
    if (bg.style () == Qt::NoBrush) bg = lastBlockOf (display).blockFormat ().background ();
    QCOMPARE (bg.color (), (QColor {0xff, 0x66, 0x66}));
    nbm::workedStyle () = nbm::WorkedStyle {};
  }

  void myCallMarkers ()
  {
    createConfiguration (false);
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    auto& style = nbm::workedStyle ();
    style = nbm::WorkedStyle {};
    style.n2Mode = 0;
    style.markMyCall = true;
    DisplayText display;
    display.set_configuration (configuration_.get ());
    // qualcuno mi chiama: segno rosso
    QVERIFY (display.displayDecodedText (DecodedText {"060522 -10  0.3  815 ~  W1AAA K1ABC -10"},
                                         "W1AAA", "FT4", true, logbook, "20m"));
    int st = lastBlockOf (display).block ().userState ();
    QVERIFY (st > 0 && (st & 8) && !(st & 16));
    // e' il DX del QSO in corso: segno blu al posto del rosso
    style.markPartner = true;
    nbm::currentDxCall () = "K1ABC";
    QVERIFY (display.displayDecodedText (DecodedText {"060537 -10  0.3  815 ~  W1AAA K1ABC R-10"},
                                         "W1AAA", "FT4", true, logbook, "20m"));
    st = lastBlockOf (display).block ().userState ();
    QVERIFY (st > 0 && (st & 16) && !(st & 8));
    // segni spenti: niente
    style.markMyCall = false;
    QVERIFY (display.displayDecodedText (DecodedText {"060552 -10  0.3  815 ~  W1AAA K1ABC RR73"},
                                         "W1AAA", "FT4", true, logbook, "20m"));
    st = lastBlockOf (display).block ().userState ();
    QVERIFY (st == -1 || (st & 24) == 0);
    style = nbm::WorkedStyle {};
    nbm::currentDxCall ().clear ();
  }

  // IC8TEM-Claude (9/12, voce 8): elenco «chi mi chiama»: una riga per mittente, la piu' recente in cima,
  // al massimo 3, via dopo 4 periodi
  void callsMeListNewestPerSenderAndExpires ()
  {
    nbm::CallsMeList l;
    l.add ("a", "K1ABC", false, 0);
    l.add ("b", "W2XYZ", true, 0);
    l.add ("c", "K1ABC/P", false, 1);   // stesso nominativo base: sostituisce la riga di prima
    QCOMPARE (l.entries ().size (), 2);
    QCOMPARE (l.entries ().at (0).text, QString {"c"});
    QCOMPARE (l.entries ().at (1).text, QString {"b"});
    QVERIFY (l.entries ().at (1).partner);
    l.add ("d", "DL1AA", false, 2);
    l.add ("e", "F5BB", false, 3);
    QCOMPARE (l.entries ().size (), nbm::CallsMeList::kMaxLines);
    QCOMPARE (l.entries ().at (0).text, QString {"e"});
    l.retext ("e", "e (WM)");
    QCOMPARE (l.entries ().at (0).text, QString {"e (WM)"});
    l.expire (4);   // la riga del periodo 0 non c'e' piu' (gia' uscita per il massimo), quella del periodo 1 resta
    QCOMPARE (l.entries ().size (), 3);
    l.expire (5);   // periodo 1 via
    QCOMPARE (l.entries ().size (), 2);
    l.expire (7);
    QCOMPARE (l.entries ().size (), 0);
  }

  // voce 8: la riga di chi mi chiama scorre via -> striscia in cima; clic -> la riga torna in vista;
  // doppio clic -> come il doppio clic sul nominativo; dopo 4 periodi la striscia sparisce
  void callsMeStripStaysVisible ()
  {
    createConfiguration (false);
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    auto& style = nbm::workedStyle ();
    style = nbm::WorkedStyle {};
    style.n2Mode = 0;
    DisplayText display;
    display.set_configuration (configuration_.get (), true);
    display.resize (640, 160);
    display.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&display));
    auto const * strip = display.nbmCallsMeStrip ();
    QVERIFY (strip);
    QVERIFY (display.displayDecodedText (DecodedText {"060522 -10  0.3  815 ~  W1AAA K1ABC FN42"},
                                         "W1AAA", "FT8", true, logbook, "20m"));
    QApplication::processEvents ();
    QCOMPARE (display.nbmCallsMe ().entries ().size (), 1);
    QVERIFY (!strip->isVisible ());   // la riga si vede: niente striscia
    populateForScrolling (display, 40);
    QVERIFY (strip->isVisible ());     // la riga e' uscita in alto: striscia
    QVERIFY (strip->text ().contains ("K1ABC"));
    QVERIFY (strip->text ().contains ("#e02020"));   // rosso
    QVERIFY (strip->geometry ().top () < 10);
    // voce 834: una riga nuova rifa' la striscia una volta sola (prima tre: intervallo della barra, valore, fine riga)
    int const updates = display.nbmStripUpdates ();
    display.insertText (QStringLiteral ("060600 -12  0.1 1200 ~  CQ W9XYZ EN37"));
    QCOMPARE (display.nbmStripUpdates (), updates + 1);
    QVERIFY (strip->isVisible ());
    QVERIFY (strip->geometry ().top () < 10);

    // clic: la riga torna in vista, la striscia si nasconde
    auto const centre = strip->rect ().center ();
    QTest::mouseClick (const_cast<QLabel *> (strip), Qt::LeftButton, {}, centre);
    QTRY_VERIFY (!strip->isVisible ());   // dopo l'intervallo del doppio clic
    bool seen {false};
    for (auto b = display.cursorForPosition (QPoint {1, 1}).block (); b.isValid (); b = b.next ())
      {
        if (display.document ()->documentLayout ()->blockBoundingRect (b).top () - display.verticalScrollBar ()->value ()
            > display.viewport ()->height ()) break;
        if (b.text ().contains ("K1ABC")) seen = true;
      }
    QVERIFY (seen);

    // torno al vivo: la striscia ricompare; doppio clic = selezione del nominativo
    display.scrollToLiveActivity ();
    QApplication::processEvents ();
    QVERIFY (strip->isVisible ());
    QStringList selected;
    connect (&display, &DisplayText::selectCallsign,
             [&selected] (QString const& line, QString const& word, Qt::KeyboardModifiers, QString const&) {
               selected << line << word;
             });
    QTest::mouseDClick (const_cast<QLabel *> (strip), Qt::LeftButton, {}, strip->rect ().center ());
    QCOMPARE (selected.size (), 2);
    QCOMPARE (selected.at (1), QString {"K1ABC"});
    QVERIFY (selected.at (0).contains ("W1AAA K1ABC FN42"));
    QTest::qWait (QApplication::doubleClickInterval () + 100);
    QVERIFY (strip->isVisible ());   // il doppio clic non porta anche alla riga

    // il DX del QSO in corso: blu
    nbm::currentDxCall () = "W2XYZ";
    QVERIFY (display.displayDecodedText (DecodedText {"060537 -12  0.1 1200 ~  W1AAA W2XYZ -05"},
                                         "W1AAA", "FT8", true, logbook, "20m"));
    QCOMPARE (display.nbmCallsMe ().entries ().size (), 2);
    QVERIFY (display.nbmCallsMe ().entries ().at (0).partner);
    nbm::currentDxCall ().clear ();

    // dopo 4 periodi non c'e' piu'
    for (int i = 0; i < nbm::CallsMeList::kKeepPeriods; ++i) display.new_period ();
    QApplication::processEvents ();
    QCOMPARE (display.nbmCallsMe ().entries ().size (), 0);
    QVERIFY (!strip->isVisible ());
    style = nbm::WorkedStyle {};
  }

  // IC8TEM-Claude (22/12, voce 597, seguito): un periodo si conta una volta sola, quante che siano le sue righe
  void periodStartsOnce ()
  {
    nbm::PeriodStart starts;
    auto const at = [&starts] (int secs, double tr = 15, qint64 sinceMs = 15000) {return starts.at (secs, tr, sinceMs);};
    QVERIFY (!at (-1));                // riga senza ora
    QVERIFY (at (43200));
    QVERIFY (!at (43200));             // stesso periodo
    QVERIFY (at (43215));
    QVERIFY (!at (43200));             // riga arrivata tardi, dal periodo di prima
    QVERIFY (!at (43215));             // e quello in corso non ricomincia
    // il secondo canale scrive l'ora di un ping o di un clic: 12:00:17, 12:00:20, 12:00:29 sono dello stesso periodo della radio
    for (int const ping : {43217, 43220, 43229}) QVERIFY (!at (ping));
    QVERIFY (at (43232));              // 12:00:32: periodo nuovo, anche se la radio non ha ancora scritto
    QVERIFY (!at (43230));
    QVERIFY (at (86385));
    QVERIFY (at (0));                  // mezzanotte
    QVERIFY (!at (86385));             // riga arrivata tardi, a cavallo della mezzanotte
    QVERIFY (at (15));
    // orologio rimesso indietro di 2 minuti, o ricevitore riacceso il giorno dopo un po' prima dell'ora di ieri: si riparte da li'
    QVERIFY (at (86400 + 15 - 120));
    QVERIFY (!at (86400 + 15 - 180));
    QVERIFY (at (86400 + 15 - 180, 15, nbm::PeriodStart::lateMs (15)));
    // l'operatore vero misura il tempo da solo: qui sono passati pochi millisecondi
    QVERIFY (!starts (86400 + 15 - 180, 15));
    QVERIFY (starts (86400 + 15 - 165, 15));
  }

  // i periodi di FT4 (7,5 s) hanno l'ora troncata; un secondo canale a 30 s non ne aggiunge a una radio in Q65-60
  void periodsOfOtherLengths ()
  {
    nbm::PeriodStart ft4;
    for (int const secs : {0, 7, 15, 22, 30, 37, 45, 52, 60}) QVERIFY2 (ft4.at (secs, 7.5, 7500), qPrintable (QString::number (secs)));
    QVERIFY (!ft4.at (52, 7.5, 7500));
    nbm::PeriodStart q65;
    QVERIFY (q65.at (21900, 60, 60000));    // 0605
    QVERIFY (!q65.at (21930, 60, 30000));   // 060530, dal secondo canale
    QVERIFY (q65.at (21960, 60, 60000));
    QVERIFY (!q65.at (21930, 60, 60000));
    QCOMPARE (nbm::PeriodStart::lateMs (15), qint64 {120000});
    QCOMPARE (nbm::PeriodStart::lateMs (300), qint64 {600000});
  }

  // la striscia «chi mi chiama» resta kKeepPeriods periodi, che i filtri nascondano tutto il resto o niente; e un periodo di
  // cui non si vede niente non sposta la vista
  void callsMeOutlivesHiddenLines ()
  {
    createConfiguration (true);     // «Nuovo periodo in alto»
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    auto& style = nbm::workedStyle ();
    style = nbm::WorkedStyle {};
    style.n2Mode = 0;
    for (bool const visible : {false, true})
      {
        DisplayText display;
        display.set_configuration (configuration_.get (), true);
        display.resize (420, 160);
        display.show ();
        QVERIFY (QTest::qWaitForWindowExposed (&display));
        auto const row = [] (int period, int i) {
            return QTime {6, 5}.addSecs (15 * period).toString ("hhmmss") + QString {" -12  0.1 %1 ~  CQ DL1ABC JO62"}.arg (300 + 40 * i, 4);
          };
        QString const mine {"060500 -10  0.3  815 ~  W1AAA K1ABC FN42"};
        display.nbmPeriodHeard (mine, 15);
        display.nbmPeriodLine (mine, 15);
        QVERIFY (display.displayDecodedText (DecodedText {mine}, "W1AAA", "FT8", true, logbook, "20m"));
        for (int i = 0; i < 40; ++i) display.insertText (row (0, i));
        display.nbmPeriodHeard (row (1, 0), 15);   // il periodo dopo comincia in cima: chi mi chiama esce dalla vista
        display.nbmPeriodLine (row (1, 0), 15);
        display.insertText (row (1, 0));
        QApplication::processEvents ();
        QCOMPARE (display.nbmCallsMe ().entries ().size (), 1);
        QVERIFY (display.nbmCallsMeStrip ()->isVisible ());
        auto * bar = display.verticalScrollBar ();
        QPair<int, int> const before {bar->value (), bar->maximum ()};
        for (int p = 2; p <= nbm::CallsMeList::kKeepPeriods; ++p)
          {
            for (int i = 0; i < 30; ++i)
              {
                display.nbmPeriodHeard (row (p, i), 15);
                if (visible) display.nbmPeriodLine (row (p, i), 15);
              }
            QCOMPARE (display.nbmCallsMe ().entries ().size (), p < nbm::CallsMeList::kKeepPeriods ? 1 : 0);
            QCOMPARE (display.nbmCallsMeStrip ()->isVisible (), p < nbm::CallsMeList::kKeepPeriods);
          }
        if (!visible) QCOMPARE ((QPair<int, int> {bar->value (), bar->maximum ()}), before);
      }
    style = nbm::WorkedStyle {};
  }

  // IC8TEM-Claude (10/12, voce 132, IC8TEM 1.7.0): righe di Attivita' di banda piu' larghe del pannello. Dopo righe
  // nuove, un nuovo periodo e un'evidenza la barra orizzontale torna a sinistra (ora e dB si vedono), e la striscia
  // «mi chiamano», figlia della vista, non scorre con il testo.
  void bandActivityStaysScrolledLeft ()
  {
    createConfiguration (false);
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    auto& style = nbm::workedStyle ();
    style = nbm::WorkedStyle {};
    style.n2Mode = 0;
    DisplayText display;
    display.set_configuration (configuration_.get (), true);
    display.resize (260, 160);
    display.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&display));
    auto * h = display.horizontalScrollBar ();
    auto const longLine = [] (int i) {
        return QString {"0658%1 -15  0.2 1782 ~  CQ IU8PYW JN71 lunghissima riga di prova %2"}
          .arg (i % 60, 2, 10, QLatin1Char {'0'}).arg (QString (40, QLatin1Char {'x'}));
      };
    for (int i = 0; i < 30; ++i) display.insertText (longLine (i));
    QApplication::processEvents ();
    QVERIFY (h->maximum () > 0);   // le righe sono piu' larghe del pannello
    QCOMPARE (h->value (), 0);

    // la vista spostata a destra (barra trascinata, rotella orizzontale, selezione): la riga nuova la riporta a sinistra
    h->setValue (h->maximum ());
    QVERIFY (h->value () > 0);
    display.insertText (longLine (31));
    QApplication::processEvents ();
    QCOMPARE (h->value (), 0);

    // anche con la vista ferma in alto (non «in diretta»)
    display.verticalScrollBar ()->triggerAction (QAbstractSlider::SliderToMinimum);
    QApplication::processEvents ();
    h->setValue (h->maximum ());
    display.insertText (longLine (32));
    QApplication::processEvents ();
    QCOMPARE (h->value (), 0);
    display.scrollToLiveActivity ();

    // nuovo periodo (separatore «------ 2026-12-10 ...») e riga decodificata
    h->setValue (h->maximum ());
    display.new_period ();
    display.insertLineSpacer ("------ 2026-12-10 - 06:58:15 UTC - 15m - FT8 ------");
    QVERIFY (display.displayDecodedText (DecodedText {"065815 -15  0.2 1782 ~  CQ IU8PYW JN71"},
                                         "W1AAA", "FT8", true, logbook, "15m"));
    QApplication::processEvents ();
    QCOMPARE (h->value (), 0);
    QVERIFY (display.document ()->lastBlock ().text ().startsWith ("0658"));

    // evidenza / ricerca di un nominativo
    h->setValue (h->maximum ());
    display.highlight_callsign ("IU8PYW", QColor {Qt::yellow}, QColor {}, false);
    QApplication::processEvents ();
    QCOMPARE (h->value (), 0);

    // clic vicino al bordo destro e selezione trascinata verso destra
    QPoint const edge {display.viewport ()->width () - 2, 20};
    sendMouseEvent (display, QEvent::MouseButtonPress, edge, Qt::LeftButton, Qt::LeftButton);
    QCOMPARE (h->value (), 0);
    h->setValue (h->maximum ());   // come lo scorrimento automatico della selezione
    sendMouseEvent (display, QEvent::MouseButtonRelease, edge, Qt::LeftButton, Qt::NoButton);
    QApplication::processEvents ();
    QCOMPARE (h->value (), 0);
    QTest::qWait (QApplication::doubleClickInterval () + 50);

    // la striscia «mi chiamano» resta al suo posto anche con la vista spostata
    QVERIFY (display.displayDecodedText (DecodedText {"065830 -10  0.3  815 ~  W1AAA R9WXK KO85"},
                                         "W1AAA", "FT8", true, logbook, "15m"));
    for (int i = 0; i < 30; ++i) display.insertText (longLine (i));
    QApplication::processEvents ();
    auto const * strip = display.nbmCallsMeStrip ();
    QVERIFY (strip->isVisible ());
    int const stripLeft = strip->geometry ().left ();
    h->setValue (h->maximum ());
    QApplication::processEvents ();
    QVERIFY (h->value () > 0);
    QCOMPARE (strip->geometry ().left (), stripLeft);
    QVERIFY (strip->geometry ().left () >= 0);

    // con il taglio «…» della voce 109 (come nel programma) la barra non si sposta proprio
    display.setNbmElideLines (true);
    QCOMPARE (h->value (), 0);
    h->setValue (h->maximum ());
    QCOMPARE (h->value (), 0);
    display.insertText (longLine (33));
    QApplication::processEvents ();
    QCOMPARE (h->value (), 0);
    QCOMPARE (strip->geometry ().left (), stripLeft);
    style = nbm::WorkedStyle {};
  }

  // voce 8: con «solo CQ» la riga a me non si scrive ma va nella striscia; la finestra Frequenza Rx non ha striscia
  // IC8TEM-Claude (9/12, voce 8): Attivita' di banda stretta (1366): la striscia non taglia il messaggio a destra
  void callsMeStripFitsNarrowView ()
  {
    createConfiguration (false);
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    nbm::workedStyle () = nbm::WorkedStyle {};
    nbm::workedStyle ().n2Mode = 0;
    DisplayText display;
    display.set_configuration (configuration_.get (), true);
#ifdef Q_OS_WIN
    // IC8TEM-Claude (9/12, voce 103): il carattere di serie e' «Courier» (bitmap di Windows); in offscreen Qt non
    // lo trova e ne mette uno qualsiasi, piu' largo, e il messaggio non sta piu' in 220 px. Qui carattere fisso.
    display.setContentFont (QFont {"Courier New", 10});
#endif
    display.resize (220, 160);
    display.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&display));
    QVERIFY (display.displayDecodedText (DecodedText {"060522 -10  0.3  815 ~  W1AAA K1ABC FN42"},
                                         "W1AAA", "FT8", true, logbook, "20m"));
    populateForScrolling (display, 40);
    auto const * strip = display.nbmCallsMeStrip ();
    QVERIFY (strip->isVisible ());
    QTextDocument doc;
    doc.setHtml (strip->text ());
    auto const plain = doc.toPlainText ();
    QVERIFY2 (plain.contains ("-10 W1AAA K1ABC FN42"), qPrintable (plain));   // segnale e messaggio, senza ora/DT/frequenza
    QVERIFY (!plain.contains ("060522"));
    QVERIFY (QFontMetrics {strip->font ()}.horizontalAdvance (plain) <= strip->contentsRect ().width ());
    // nessuna riga tagliata a meta': la striscia parte dal bordo alto e finisce sul fondo di una riga
    QCOMPARE (strip->geometry ().top (), 0);
    int const bottom = strip->geometry ().bottom () + 1;
    int const dy = display.verticalScrollBar ()->value ();
    for (auto b = display.cursorForPosition (QPoint {1, 1}).block (); b.isValid (); b = b.next ())
      {
        auto const r = display.document ()->documentLayout ()->blockBoundingRect (b).translated (0, -dy);
        if (r.top () > bottom) break;
        QVERIFY2 (!(r.top () < bottom - 1 && r.bottom () > bottom + 1), qPrintable (b.text ()));
      }
    nbm::workedStyle () = nbm::WorkedStyle {};
  }

  void callsMeStripWithCqOnlyAndNotInRxWindow ()
  {
    createConfiguration (false);
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    nbm::workedStyle () = nbm::WorkedStyle {};
    nbm::workedStyle ().n2Mode = 0;
    DisplayText band;
    band.set_configuration (configuration_.get (), true);
    band.resize (640, 160);
    band.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&band));
    QVERIFY (!band.displayDecodedText (DecodedText {"060522 -10  0.3  815 ~  W1AAA K1ABC FN42"},
                                       "W1AAA", "FT8", true, logbook, "20m", false, true));
    QApplication::processEvents ();
    QCOMPARE (band.nbmCallsMe ().entries ().size (), 1);
    QVERIFY (band.nbmCallsMeStrip ()->isVisible ());
    QVERIFY (band.nbmCallsMeStrip ()->text ().contains (QStringLiteral ("·")));
    // un CQ non e' per me
    QVERIFY (band.displayDecodedText (DecodedText {"060522 -10  0.3  900 ~  CQ DL1AA JO62"},
                                      "W1AAA", "FT8", true, logbook, "20m", false, true));
    QCOMPARE (band.nbmCallsMe ().entries ().size (), 1);

    DisplayText rx;
    rx.set_configuration (configuration_.get ());
    QVERIFY (rx.displayDecodedText (DecodedText {"060522 -10  0.3  815 ~  W1AAA K1ABC FN42"},
                                    "W1AAA", "FT8", true, logbook, "20m"));
    QCOMPARE (rx.nbmCallsMe ().entries ().size (), 0);
    nbm::workedStyle () = nbm::WorkedStyle {};
  }

  // IC8TEM-Claude (9/12, voce 40): righe sotto «TX 00/30» = solo quelle dell'ultimo periodo decodificato
  void txCallsMeLastPeriod ()
  {
    QCOMPARE (nbm::callsMeLineSecs ("074615 -14  0.2 1512 ~  IC8TEM SP9HWY JO90"), 7 * 3600 + 46 * 60 + 15);
    QCOMPARE (nbm::callsMeLineSecs ("0746 -14  0.2 1512 :  IC8TEM SP9HWY JO90"), 7 * 3600 + 46 * 60);
    QCOMPARE (nbm::callsMeLineSecs ("CQ DL1AA JO62"), -1);
    QCOMPARE (nbm::callsMeLineSecs ("256000 -1"), -1);
    auto const e = [] (QString const& t, QString const& who) {return nbm::CallsMeEntry {t, who, false, 0};};
    QList<nbm::CallsMeEntry> const l {e ("074630 -10  0.1  900 ~  IC8TEM K1ABC FN42", "K1ABC"),
                                      e ("074630 -14  0.2 1512 ~  IC8TEM SP9HWY JO90", "SP9HWY"),
                                      e ("074600 -06  0.1  610 ~  IC8TEM DL1ABC -12", "DL1ABC")};
    int const t0 = 7 * 3600 + 46 * 60 + 30;
    auto out = nbm::callsMeLastPeriod (l, t0 + 14, 15.0);   // appena decodificato il periodo 07:46:30
    QCOMPARE (out.size (), 2);
    QCOMPARE (out.at (0).sender, QString {"K1ABC"});
    QCOMPARE (out.at (1).sender, QString {"SP9HWY"});
    QCOMPARE (nbm::callsMeLastPeriod (l, t0 + 15 + 30, 15.0).size (), 2);   // trasmetto il periodo dopo: restano
    QCOMPARE (nbm::callsMeLastPeriod (l, t0 + 15 + 31, 15.0).size (), 0);   // passati 2 periodi: via
    QCOMPARE (nbm::callsMeLastPeriod ({}, t0, 15.0).size (), 0);
    // a cavallo della mezzanotte
    QList<nbm::CallsMeEntry> const night {e ("235945 -10  0.1  900 ~  IC8TEM K1ABC FN42", "K1ABC")};
    QCOMPARE (nbm::callsMeLastPeriod (night, 5, 15.0).size (), 1);
    // FT4: periodi di 7,5 s, l'ora della riga e' troncata al secondo
    QList<nbm::CallsMeEntry> const ft4 {e ("074607 -10  0.1  900 +  IC8TEM K1ABC FN42", "K1ABC"),
                                        e ("074600 -10  0.1  900 +  IC8TEM W2XYZ FN31", "W2XYZ")};
    out = nbm::callsMeLastPeriod (ft4, t0 - 30 + 15, 7.5);
    QCOMPARE (out.size (), 1);
    QCOMPARE (out.at (0).sender, QString {"K1ABC"});
    // riga accorciata per il riquadro: senza ora e DT
    QCOMPARE (nbm::callsMeShortLine ("074630 -14  0.2 1512 ~  IC8TEM SP9HWY JO90"), QString {"-14 1512  IC8TEM SP9HWY JO90"});
    QCOMPARE (nbm::callsMeShortLine ("IC8TEM SP9HWY JO90"), QString {"IC8TEM SP9HWY JO90"});
  }

  // voce 40: il clic sotto «TX 00/30» risponde come il doppio clic sulla riga in Attivita' di banda
  void txCallsMeAnswerLikeDoubleClick ()
  {
    createConfiguration (false);
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    nbm::workedStyle () = nbm::WorkedStyle {};
    nbm::workedStyle ().n2Mode = 0;
    DisplayText band;
    band.set_configuration (configuration_.get (), true);
    QVERIFY (band.displayDecodedText (DecodedText {"060530 -10  0.3  815 ~  W1AAA K1ABC FN42"},
                                      "W1AAA", "FT8", true, logbook, "20m"));
    QCOMPARE (band.nbmCallsMe ().entries ().size (), 1);
    auto const last = nbm::callsMeLastPeriod (band.nbmCallsMe ().entries (), 6 * 3600 + 5 * 60 + 44, 15.0);
    QCOMPARE (last.size (), 1);
    QSignalSpy select {&band, &DisplayText::selectCallsign};
    band.nbmAnswerCallsMe (last.at (0), Qt::NoModifier);
    QCOMPARE (select.size (), 1);
    QVERIFY (select.at (0).at (0).toString ().contains (QStringLiteral ("W1AAA K1ABC FN42")));
    QCOMPARE (select.at (0).at (1).toString (), QString {"K1ABC"});
    band.nbmAnswerCallsMe (nbm::CallsMeEntry {}, Qt::NoModifier);   // riga vuota: niente
    QCOMPARE (select.size (), 1);
    nbm::workedStyle () = nbm::WorkedStyle {};
  }

  void hideHintChar ()
  {
    createConfiguration (false);
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    auto& style = nbm::workedStyle ();
    style = nbm::WorkedStyle {};
    style.n2Mode = 0;
    DisplayText display;
    display.set_configuration (configuration_.get ());
    QVERIFY (display.displayDecodedText (DecodedText {"060522 -10  0.3  815 ~  K1ABC VK2XYZ -12 a1"},
                                         "W1AAA", "FT4", true, logbook, "20m"));
    // IC8TEM-Claude (5/12, test_displaytext): la sigla AP sta nella parte aggiunta della riga, che
    // leftJustifyAppendage apre con uno spazio non separabile (QChar::Nbsp, segnaposto usato dal
    // doppio clic per riconoscere l'inizio delle aggiunte; anche WSJT-X originale fa cosi'): nel
    // testo del blocco prima di «a1» c'e' U+00A0, non uno spazio normale. A video e' uno spazio.
    // La prova cercava " a1" con lo spazio normale e falliva da quando e' nata (ea5d42fa8), con la
    // sigla correttamente visibile: si controlla che «a1» ci sia come parola a se', dopo lo spazio
    // non separabile.
    // IC8TEM-Claude (7/12, stile JTDX): la sigla sta dopo il carattere di controllo e il paese, nella parte
    // aggiunta (dopo il primo nbsp)
    {
      auto const t = lastBlockOf (display).block ().text ();
      QVERIFY (t.indexOf (QChar::Nbsp) > 0);
      QVERIFY (t.mid (t.indexOf (QChar::Nbsp)).contains (QStringLiteral (" a1")));
    }
    style.hideHint = true;
    QVERIFY (display.displayDecodedText (DecodedText {"060537 -10  0.3  815 ~  K1ABC VK2XYZ -12 a1"},
                                         "W1AAA", "FT4", true, logbook, "20m"));
    QVERIFY (!lastBlockOf (display).block ().text ().contains ("a1"));
    // decodifica incerta: la sigla sparisce, il «?» resta
    QVERIFY (display.displayDecodedText (DecodedText {"060552 -10  0.3  815 ~  K1ABC VK2XYZ -12 ? a2"},
                                         "W1AAA", "FT4", true, logbook, "20m"));
    auto const text = lastBlockOf (display).block ().text ();
    QVERIFY (!text.contains ("a2"));
    QVERIFY (text.contains ("?"));
    // voce 541: drift trovato con un aiuto a priori («a3 d»): la sigla sparisce, la «d» resta, il messaggio e' pulito
    QVERIFY (display.displayDecodedText (DecodedText {"060607 -24  0.3  815 ~  K1ABC VK2XYZ -12                      a3 d"},
                                         "W1AAA", "FT8", true, logbook, "20m"));
    {
      auto const t = lastBlockOf (display).block ().text ();
      QVERIFY (!t.contains ("a3"));
      QVERIFY (t.contains ("K1ABC VK2XYZ -12"));
      QVERIFY (t.indexOf (QChar::Nbsp) > 0);
      QVERIFY (t.mid (t.indexOf (QChar::Nbsp)).contains (QRegularExpression {QStringLiteral ("[\\s\\x{00A0}]d(\\s|$)")}));
    }
    style.hideHint = false;
    QVERIFY (display.displayDecodedText (DecodedText {"060622 -24  0.3  815 ~  K1ABC VK2XYZ -12                      a3 d"},
                                         "W1AAA", "FT8", true, logbook, "20m"));
    {
      auto const t = lastBlockOf (display).block ().text ();
      QVERIFY (t.indexOf (QChar::Nbsp) > 0);
      QVERIFY (t.mid (t.indexOf (QChar::Nbsp)).contains (QStringLiteral ("a3 d")));   // nelle aggiunte, non nel messaggio
      QVERIFY (!t.left (t.indexOf (QChar::Nbsp)).contains ("a3"));
    }
    // voce 716: «q0 (B)» del Q65 nelle aggiunte; con le sigle nascoste resta «(B)», che dice quale metrica ha letto la riga
    for (bool hide : {false, true})
      {
        style.hideHint = hide;
        QVERIFY (display.displayDecodedText (DecodedText {"0606 -27  2.5  815 :  K1ABC VK2XYZ -12                      q0 (B)"},
                                             "W1AAA", "Q65", true, logbook, "2m"));
        auto const t = lastBlockOf (display).block ().text ();
        QVERIFY (t.indexOf (QChar::Nbsp) > 0);
        QVERIFY (!t.left (t.indexOf (QChar::Nbsp)).contains ("(B)"));
        QVERIFY (t.mid (t.indexOf (QChar::Nbsp)).contains ("(B)"));
        QCOMPARE (t.contains ("q0"), !hide);
      }
    style = nbm::WorkedStyle {};
  }

  void inverseSwapsColours ()
  {
    createConfiguration (false, false, true);   // solo CQ acceso
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    auto& style = nbm::workedStyle ();
    style = nbm::WorkedStyle {};
    style.n2Mode = 0;
    DisplayText display;
    display.set_configuration (configuration_.get ());
    auto colours = [] (QTextCursor const& c) {
        auto const fg = c.blockCharFormat ().foreground ();
        return qMakePair (lineBg (c),
                          fg.style () == Qt::NoBrush ? QColor {} : fg.color ());
      };
    // riga di CQ: senza e con «inverti»
    QVERIFY (display.displayDecodedText (DecodedText {"060522 -10  0.3  815 ~  CQ K1ABC FN42"},
                                         "W1AAA", "FT4", true, logbook, "20m"));
    auto const plain = colours (lastBlockOf (display));
    QVERIFY (plain.first.isValid () || plain.second.isValid ());
    style.inverse = true;
    QVERIFY (display.displayDecodedText (DecodedText {"060537 -10  0.3  815 ~  CQ K1ABC FN42"},
                                         "W1AAA", "FT4", true, logbook, "20m"));
    auto const inverted = colours (lastBlockOf (display));
    QCOMPARE (inverted.first, plain.second.isValid () ? plain.second : display.palette ().text ().color ());
    QCOMPARE (inverted.second, plain.first.isValid () ? plain.first : display.palette ().base ().color ());
    // riga trasmessa (il mio nominativo non e' il primo): non si inverte
    style.inverse = false;
    QVERIFY (display.displayDecodedText (DecodedText {"060552 -10  0.3  815 ~  K1ABC W1AAA FN42"},
                                         "W1AAA", "FT4", true, logbook, "20m"));
    auto const txPlain = colours (lastBlockOf (display));
    style.inverse = true;
    QVERIFY (display.displayDecodedText (DecodedText {"060607 -10  0.3  815 ~  K1ABC W1AAA FN42"},
                                         "W1AAA", "FT4", true, logbook, "20m"));
    auto const txInverse = colours (lastBlockOf (display));
    QCOMPARE (txInverse.first, txPlain.first);
    QCOMPARE (txInverse.second, txPlain.second);
    style = nbm::WorkedStyle {};
  }

  void noMarkLeakAfterEarlyReturn ()
  {
    createConfiguration (false);
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    auto& style = nbm::workedStyle ();
    style = nbm::WorkedStyle {};
    style.n2Mode = 0;
    style.markMyCall = true;
    DisplayText display;
    display.set_configuration (configuration_.get ());
    // «solo CQ»: la riga per me esce prima di essere scritta
    QVERIFY (!display.displayDecodedText (DecodedText {"060522 -10  0.3  815 ~  W1AAA K1ABC -10"},
                                          "W1AAA", "FT4", true, logbook, "20m", false, true));
    QVERIFY (display.displayDecodedText (DecodedText {"060537 -10  0.3  815 ~  K9ZZZ VK2XYZ -05"},
                                         "W1AAA", "FT4", true, logbook, "20m"));
    int const st = lastBlockOf (display).block ().userState ();
    QVERIFY (st == -1 || (st & 24) == 0);
    style = nbm::WorkedStyle {};
  }

  void notifyPageMirrorsRr73 ()
  {
    createConfiguration (false);
    auto findBox = [] (QWidget& page, QString const& text) -> QCheckBox * {
        for (auto * b : page.findChildren<QCheckBox *> ()) if (b->text () == text) return b;
        return nullptr;
      };
    auto findButton = [] (QWidget& page, QString const& text) -> QPushButton * {
        for (auto * b : page.findChildren<QPushButton *> ()) if (b->text () == text) return b;
        return nullptr;
      };
    QCheckBox target;
    DecodeHighlightingModel model;
    nbm::NotifyPage page {&model, settings_.get (), false};
    page.bindRr73 (&target);
    QVERIFY (findButton (page, "CQ in message"));
    auto * rr73 = findBox (page, "RR73/73");
    QVERIFY (rr73);
    QVERIFY (!rr73->isChecked ());
    rr73->setChecked (true);
    QVERIFY (target.isChecked ());
    QVERIFY (findButton (page, "CQ/73 in message"));
    target.setChecked (false);
    QVERIFY (!rr73->isChecked ());
    // «inverti» va in NBM/Notify/Inverse
    page.load ();
    auto * inverse = findBox (page, "Inverse text/background color");
    QVERIFY (inverse);
    QVERIFY (!inverse->isChecked ());
    inverse->setChecked (true);
    QVERIFY (page.save ());
    QCOMPARE (settings_->value ("NBM/Notify/Inverse").toBool (), true);
    QCOMPARE (settings_->value ("NBM/Notify/MarkMyCall").toBool (), true);
    // IC8TEM-Claude (7/12, serie chiara/scura come JTDX): il colore «altro messaggio standard» segue il tema
    // attraverso le due serie (al cambio di tema la serie giusta torna nella chiave in uso), quindi ora si salvano
    // tutte e due e la chiave in uso; prima (revisione C13) quella in uso restava vuota
    QVERIFY (settings_->contains ("NBM/Notify/Set/light/OtherStdColor"));
    QVERIFY (settings_->contains ("NBM/Notify/Set/dark/OtherStdColor"));
    QVERIFY (settings_->contains ("NBM/Notify/OtherStdColor"));
  }

  void japaneseCatalogPreservesDecodeFacts ()
  {
    createConfiguration (false);
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    DecodedText cq {"060522 -10  0.3  815 ~ CQ TA2ABC KN40"};
    auto const original = classifyDecode (cq, "FT4", "20m", logbook);
    QTranslator translator;
    QVERIFY (translator.load (QString::fromUtf8 (WSJT_JAPANESE_QM)));
    QCoreApplication::installTranslator (&translator);
    QVERIFY (DecodeHighlightingModel::highlight_name (DecodeHighlightingModel::Highlight::DXCC) != "New DXCC");
    auto const translated = classifyDecode (cq, "FT4", "20m", logbook);
    QCOMPARE (translated.sender, original.sender);
    QCOMPARE (translated.grid, original.grid);
    QVERIFY (translated.highlights == original.highlights);
    QCOMPARE (translated.worked->entity, original.worked->entity);
    QCOMPARE (translated.workedOnBand->call, original.workedOnBand->call);
    DisplayText display;
    display.set_configuration (configuration_.get ());
    QVERIFY (display.displayDecodedText (cq, "W1AAA", "FT4", true, logbook, "20m",
                                         false, false, false, 0.0, false, -99, {}, false, &translated));
    auto const withFacts = display.toPlainText ();
    display.clear ();
    QVERIFY (display.displayDecodedText (cq, "W1AAA", "FT4", true, logbook, "20m"));
    QCOMPARE (display.toPlainText (), withFacts);
    QCoreApplication::removeTranslator (&translator);
  }

  void classificationUsesIdentityAndHasNoWidgetHistory ()
  {
    class Translator final : public QTranslator
    {
      QString translate (char const *, char const * source, char const *, int) const override
      {
        return QString {source}.startsWith ("New ") ? QStringLiteral ("Duplicate translated label") : QString {};
      }
    } translator;
    createConfiguration (false);
    LogBook logbook {configuration_.get ()};
    DisplayText display;
    display.set_configuration (configuration_.get ());
    DecodedText cq {"060522 -10  0.3  815 ~ CQ TA2ABC KN40"};
    QVERIFY (display.displayDecodedText (cq, "W1AAA", "FT4", true, logbook, "20m"));
    auto const facts = classifyDecode (cq, "FT4", "20m", logbook);
    QVERIFY (facts.worked);
    auto const original = display.toPlainText ();
    QCoreApplication::installTranslator (&translator);
    QCOMPARE (DecodeHighlightingModel::highlight_name (DecodeHighlightingModel::Highlight::DXCC),
              QStringLiteral ("Duplicate translated label"));
    display.clear ();
    QVERIFY (display.displayDecodedText (cq, "W1AAA", "FT4", true, logbook, "20m"));
    auto const translated = classifyDecode (cq, "FT4", "20m", logbook);
    QVERIFY (translated.highlights == facts.highlights);
    QCOMPARE (translated.sender, facts.sender);
    QCOMPARE (translated.grid, facts.grid);
    QCOMPARE (translated.worked->entity, facts.worked->entity);
    QCOMPARE (translated.workedOnBand->call, facts.workedOnBand->call);
    QCOMPARE (display.toPlainText (), original);
    DecodedText reply {"060522 -10  0.3  815 ~ W1AAA TA2ABC -10"};
    QVERIFY (!display.displayDecodedText (reply, "W1AAA", "FT4", true, logbook, "20m", false, true));
    auto const missing = classifyDecode (DecodedText {"."}, "FT4", "20m", logbook);
    QVERIFY (!missing.worked);
    QVERIFY (!missing.workedOnBand);
    QVERIFY (missing.highlights.empty ());
    QVERIFY (missing.sender.isEmpty ());
    QVERIFY (display.displayDecodedText (cq, "W1AAA", "FT4", false, logbook, "20m"));
    QCoreApplication::removeTranslator (&translator);
  }

  void workedStatusDoesNotFollowWinningHighlight ()
  {
    createConfiguration (false);
    configuration_.reset ();
    auto highlights = DecodeHighlightingModel::default_items ();
    for (auto& highlight : highlights)
      highlight.enabled_ = highlight.type_ == DecodeHighlightingModel::Highlight::DXCC
        || highlight.type_ == DecodeHighlightingModel::Highlight::CQ;
    settings_->setValue ("Configuration/DecodeHighlighting", QVariant::fromValue (highlights));
    configuration_.reset (new Configuration {&network_, QDir {directory_.path ()}, settings_.get (), nullptr});
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    DisplayText display;
    display.set_configuration (configuration_.get ());
    DecodedText cq {"060522 -10  0.3  815 ~ CQ TA2ABC KN40"};
    QVERIFY (display.displayDecodedText (cq, "W1AAA", "FT4", true, logbook, "20m"));
    auto facts = classifyDecode (cq, "FT4", "20m", logbook);
    auto priority = [&] {
      return DecodeHighlightingModel::resolve_colors (highlights, facts.highlights, {}, {}).type_;
    };
    QVERIFY (priority () == DecodeHighlightingModel::Highlight::DXCC);
    QVERIFY (facts.workedOnBand);
    QVERIFY (!facts.workedOnBand->call);
    QVERIFY (logbook.add ("TA2ABC", "KN40", "20m", "FT4", QByteArray {}));
    QVERIFY (display.displayDecodedText (cq, "W1AAA", "FT4", true, logbook, "20m"));
    facts = classifyDecode (cq, "FT4", "20m", logbook);
    QVERIFY (priority () == DecodeHighlightingModel::Highlight::CQ);
    QVERIFY (facts.workedOnBand->call);
    QVERIFY (display.displayDecodedText (cq, "W1AAA", "FT4", true, logbook, "40m"));
    facts = classifyDecode (cq, "FT4", "40m", logbook);
    QVERIFY (!facts.workedOnBand->call);
    facts = classifyDecode (cq, "FT4", "", logbook);
    QVERIFY (!facts.workedOnBand);
  }

  // voce 840: locatore fuori dal paese, segno accanto al paese; la riga resta e non e' grigia
  void gridDoubtMark ()
  {
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    nbm::gridcountry::heard ().clear ();
    DisplayText display;
    display.set_configuration (configuration_.get ());
    QVERIFY (display.displayDecodedText (DecodedText {"060522 -10  0.3  815 ~ CQ TA2ABC PB21"}, "W1AAA", "FT8", true, logbook, "20m"));
    QVERIFY2 (display.toPlainText ().contains ("locator?"), qPrintable (display.toPlainText ()));
    QVERIFY (display.toPlainText ().contains ("CQ TA2ABC PB21"));
    display.clear ();
    QVERIFY (display.displayDecodedText (DecodedText {"060537 -10  0.3  815 ~ CQ TA2ABC KN40"}, "W1AAA", "FT8", true, logbook, "20m"));
    QVERIFY (!display.toPlainText ().contains ("locator?"));
    nbm::gridcountry::heard ().clear ();
  }

  void initTestCase ()
  {
    register_types ();
    QStandardPaths::setTestModeEnabled (true);
    QCoreApplication::setApplicationName ("test_displaytext");
    QVERIFY (directory_.isValid ());
    QDir data_dir {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
    QVERIFY (QDir {}.mkpath (data_dir.path ()));
    QFile countries {data_dir.filePath ("cty.dat")};
    QVERIFY (countries.open (QIODevice::WriteOnly | QIODevice::Text));
    QByteArray const contents {
      "Asiatic Turkey:20:39:AS:39:-35:-3:TA\nTA;\n"
      "European Turkey:20:39:EU:41:-28:-3:*TA1\nTA1;\n"
      "Asiatic Russia:17:30:AS:55:-80:-6:UA9\nUA9;\n"
      "Italy:15:28:EU:42:-12:-1:I\nI;\n"
      "Japan:25:45:AS:36:-138:-9:JA\nJA,JN;\n"};
    QCOMPARE (countries.write (contents), qint64 {contents.size ()});
  }

  void cleanupTestCase ()
  {
    configuration_.reset ();
    QFile::remove (QDir {QStandardPaths::writableLocation (QStandardPaths::DataLocation)}.filePath ("cty.dat"));
  }

  void countryLabelsRespectEntityView_data ()
  {
    QTest::addColumn<bool> ("include_wae");
    QTest::addColumn<bool> ("cq");
    QTest::addColumn<bool> ("principal_prefix");
    QTest::addColumn<QString> ("call");
    QTest::addColumn<QString> ("expected");
    for (bool include_wae : {false, true})
      for (bool cq : {false, true})
        for (bool principal_prefix : {false, true})
          for (auto const * call : {"TA1ABC", "TA2ABC", "UA9ABC"})
            {
              bool const european_turkey = QString {call}.startsWith ("TA1");
              bool const russia = QString {call}.startsWith ("UA9");
              QString const expected = principal_prefix
                ? (russia ? "UA9" : include_wae && european_turkey ? "TA1" : "TA")
                : (russia ? "AS Russia" : !include_wae ? "Turkey" : european_turkey ? "EU Turkey" : "AS Turkey");
              auto const row = QString {"%1-%2-%3-%4"}.arg (include_wae ? "WAE" : "DXCC")
                .arg (cq ? "CQ" : "reply").arg (principal_prefix ? "prefix" : "name").arg (call);
              QTest::newRow (qPrintable (row)) << include_wae << cq << principal_prefix << QString {call} << expected;
            }
  }

  void countryLabelsRespectEntityView ()
  {
    QFETCH (bool, include_wae);
    QFETCH (bool, cq);
    QFETCH (bool, principal_prefix);
    QFETCH (QString, call);
    QFETCH (QString, expected);
    createConfiguration (false, include_wae, true);
    LogBook logbook {configuration_.get ()};
    DecodedText decoded {QString {"060522 -10  0.3  815 ~ %1 %2 %3"}
      .arg (cq ? "CQ" : "W1AAA").arg (call).arg (cq ? "KN40" : "-10")};
    QString sender;
    QString grid;
    decoded.deCallAndGrid (sender, grid);
    QCOMPARE (sender, call);

    DisplayText display;
    display.set_configuration (configuration_.get ());
    QVERIFY (display.displayDecodedText (decoded, "W1AAA", "FT8", true, logbook, "20m", principal_prefix));
    auto const rendered = display.toPlainText ();
    QVERIFY (rendered.startsWith (decoded.string ()));
    QCOMPARE (rendered.mid (decoded.string ().size ()).trimmed (), expected);
  }

  // voce 844 (IZ7NLJ): la riga come nella foto. Prima dopo «IZ0DZX JN61» c'era scritto «Japan»
  void freeTextCallGridShowsTheCallCountry ()
  {
    createConfiguration (false, false, true);
    LogBook logbook {configuration_.get ()};
    DisplayText display;
    display.set_configuration (configuration_.get ());
    auto const country = [&] (QString const& message) {
        display.clear ();
        DecodedText const decoded {"142930  -9  0.5 2635 ~  " + message};
        display.displayDecodedText (decoded, "W1AAA", "FT8", true, logbook, "15m", false);
        return display.toPlainText ().mid (decoded.string ().size ()).trimmed ();
      };
    QCOMPARE (country ("IZ0DZX JN61"), QString {"Italy"});
    QCOMPARE (country ("JN1ABC PM95"), QString {"Japan"});
    QCOMPARE (country ("IZ7NLJ JN1ABC PM95"), QString {"Japan"});
    QCOMPARE (country ("IZ7NLJ IZ0DZX JN61"), QString {"Italy"});
    QCOMPARE (country ("TNX JN61"), QString {});
  }

  void jttyTransmitHighlightDoesNotLeakIntoNewLines_data ()
  {
    QTest::addColumn<QString> ("message");
    QTest::newRow ("single line") << QString {"CQ TEST"};
    QTest::newRow ("multiple lines") << QString {"CQ TEST\nSECOND LINE"};
    QTest::newRow ("wrapped line") << QString (90, QLatin1Char {'A'});
  }

  void jttyTransmitHighlightDoesNotLeakIntoNewLines ()
  {
    QFETCH (QString, message);
    DisplayText display;
    JttyReceiveLine sent;
    JttyReceiveLine::Presentation const presentation {
      0, 1, QDateTime {}, 0.0, 1500, message, -10, true, Qt::yellow, Qt::black};
    auto const cursor = sent.render (*display.document (), presentation, {}, display.contentFont ());
    QVERIFY (!cursor.isNull ());
    display.setTextCursor (cursor);
    auto const transmitted = display.document ()->toPlainText ();

    display.insertText ("FT8 received message", Qt::green);
    auto received = display.document ()->lastBlock ();
    QCOMPARE (received.blockFormat ().background (), QBrush {Qt::green});
    QCOMPARE (received.charFormat ().background ().style (), Qt::NoBrush);
    for (auto fragment = received.begin (); !fragment.atEnd (); ++fragment)
      {
        QCOMPARE (fragment.fragment ().charFormat ().background ().style (), Qt::NoBrush);
      }

    display.insertText ("Another FT8 received message");
    received = display.document ()->lastBlock ();
    QCOMPARE (received.blockFormat ().background ().style (), Qt::NoBrush);
    QCOMPARE (received.charFormat ().background ().style (), Qt::NoBrush);
    QVERIFY (display.toPlainText ().startsWith (transmitted + '\n'));
    QTextCursor sent_text {display.document ()};
    sent_text.movePosition (QTextCursor::NextCharacter, QTextCursor::KeepAnchor);
    QCOMPARE (sent_text.charFormat ().background (), QBrush {Qt::yellow});
  }

  void insertionDoesNotRetargetDoubleClick ()
  {
    DisplayText display;
    display.resize (640, 240);
    display.insertText ("K1ABC intended decode");
    display.show ();
    QApplication::processEvents ();

    auto const position = positionWithin (display, "K1ABC");
    QCOMPARE (display.cursorForPosition (position).block ().text (), QString {"K1ABC intended decode"});

    QString selected_line;
    QString selected_word;
    Qt::KeyboardModifiers selected_modifiers;
    int selection_count {0};
    connect (&display, &DisplayText::selectCallsign,
             [&] (QString const& line, QString const& word, Qt::KeyboardModifiers modifiers) {
               selected_line = line;
               selected_word = word;
               selected_modifiers = modifiers;
               ++selection_count;
             });

    sendClick (display, position);
    display.insertText ("K9XYZ newest decode");

    QCOMPARE (display.textCursor ().block ().text (), QString {"K9XYZ newest decode"});
    QCOMPARE (display.cursorForPosition (position).block ().text (), QString {"K1ABC intended decode"});

    sendDoubleClick (display, position, Qt::ControlModifier);

    QCOMPARE (selection_count, 1);
    QCOMPARE (selected_line, QString {"K1ABC intended decode"});
    QCOMPARE (selected_word, QString {"K1ABC"});
    QCOMPARE (selected_modifiers, Qt::KeyboardModifiers {Qt::ControlModifier});
  }

  void movedContentKeepsFirstPressedTarget ()
  {
    DisplayText display;
    display.resize (640, 240);
    display.insertText ("K1ABC intended decode");
    display.show ();
    QApplication::processEvents ();

    auto const position = positionWithin (display, "K1ABC");
    QString selected_line;
    QString selected_word;
    connect (&display, &DisplayText::selectCallsign,
             [&] (QString const& line, QString const& word, Qt::KeyboardModifiers) {
               selected_line = line;
               selected_word = word;
             });

    sendClick (display, position);
    QTextCursor insertion {display.document ()};
    insertion.insertText ("K9XYZ inserted above\n");
    QApplication::processEvents ();

    QCOMPARE (display.cursorForPosition (position).block ().text (), QString {"K9XYZ inserted above"});

    sendDoubleClick (display, position);

    QCOMPARE (selected_line, QString {"K1ABC intended decode"});
    QCOMPARE (selected_word, QString {"K1ABC"});
  }

  void doubleClickWithoutPressUsesEventPosition ()
  {
    DisplayText display;
    display.resize (640, 240);
    display.insertText ("N0CALL direct target");
    display.show ();
    QApplication::processEvents ();

    auto const position = positionWithin (display, "N0CALL");
    QString selected_line;
    QString selected_word;
    connect (&display, &DisplayText::selectCallsign,
             [&] (QString const& line, QString const& word, Qt::KeyboardModifiers) {
               selected_line = line;
               selected_word = word;
             });

    sendDoubleClick (display, position);

    QCOMPARE (selected_line, QString {"N0CALL direct target"});
    QCOMPARE (selected_word, QString {"N0CALL"});
  }

  void doubleClickSelectsQtWordsWithinSlashedCallsigns ()
  {
    DisplayText display;
    display.resize (640, 240);
    display.insertText ("N0LL/P\nVE3/W1AW\nW1AW/QRP\nN0LL/P N0LL/M");
    display.show ();
    QApplication::processEvents ();

    QString selected_word;
    QString clicked_token;
    connect (&display, &DisplayText::selectCallsign,
             [&] (QString const&, QString const& word, Qt::KeyboardModifiers,
                  QString const& token) {
               selected_word = word;
               clicked_token = token;
             });

    sendDoubleClick (display, positionWithinPart (display, "N0LL/P", "N0LL"));
    QCOMPARE (selected_word, QString {"N0LL"});
    QCOMPARE (clicked_token, QString {"N0LL/P"});
    sendDoubleClick (display, positionWithinPart (display, "N0LL/P", "P"));
    QCOMPARE (selected_word, QString {"P"});
    QCOMPARE (clicked_token, QString {"N0LL/P"});

    sendDoubleClick (display, positionWithinPart (display, "VE3/W1AW", "VE3"));
    QCOMPARE (selected_word, QString {"VE3"});
    QCOMPARE (clicked_token, QString {"VE3/W1AW"});
    sendDoubleClick (display, positionWithinPart (display, "VE3/W1AW", "W1AW"));
    QCOMPARE (selected_word, QString {"W1AW"});
    QCOMPARE (clicked_token, QString {"VE3/W1AW"});

    sendDoubleClick (display, positionWithinPart (display, "W1AW/QRP", "W1AW"));
    QCOMPARE (selected_word, QString {"W1AW"});
    QCOMPARE (clicked_token, QString {"W1AW/QRP"});
    sendDoubleClick (display, positionWithinPart (display, "W1AW/QRP", "QRP"));
    QCOMPARE (selected_word, QString {"QRP"});
    QCOMPARE (clicked_token, QString {"W1AW/QRP"});

    sendDoubleClick (display, positionWithinPart (display, "N0LL/M", "N0LL"));
    QCOMPARE (selected_word, QString {"N0LL"});
    QCOMPARE (clicked_token, QString {"N0LL/M"});
  }

  void jttyClickTrimsAttachedChatPunctuation ()
  {
    DisplayText display;
    display.resize (640, 240);
    display.insertText ("(N0LL/P),: VE3/W1AW; W1AW/QRP. K1ABC, W9XYZ");
    display.show ();
    QApplication::processEvents ();

    QString clicked_token;
    connect (&display, &DisplayText::selectCallsign,
             [&] (QString const&, QString const&, Qt::KeyboardModifiers,
                  QString const& token) { clicked_token = token; });

    sendDoubleClick (display, positionWithinPart (display, "(N0LL/P),:", "N0LL"));
    QCOMPARE (clicked_token, QString {"(N0LL/P),:"});
    QCOMPARE (Jtty::trimJttyChatPunctuation (clicked_token), QString {"N0LL/P"});

    sendDoubleClick (display, positionWithinPart (display, "VE3/W1AW;", "VE3"));
    QCOMPARE (Jtty::trimJttyChatPunctuation (clicked_token), QString {"VE3/W1AW"});

    sendDoubleClick (display, positionWithinPart (display, "W1AW/QRP.", "QRP"));
    QCOMPARE (Jtty::trimJttyChatPunctuation (clicked_token), QString {"W1AW/QRP"});

    sendDoubleClick (display, positionWithinPart (display, "K1ABC,", "K1ABC"));
    QCOMPARE (Jtty::trimJttyChatPunctuation (clicked_token), QString {"K1ABC"});

    sendDoubleClick (display, positionWithin (display, "W9XYZ"));
    QCOMPARE (clicked_token, QString {"W9XYZ"});
    QCOMPARE (Jtty::trimJttyChatPunctuation (clicked_token), QString {"W9XYZ"});
  }

  void standardDecodeClickKeepsExistingWordSelection ()
  {
    DisplayText display;
    display.resize (640, 240);
    display.insertText ("CQ K1ABC FN42");
    display.show ();
    QApplication::processEvents ();

    QString selected_word;
    connect (&display, &DisplayText::selectCallsign,
             [&] (QString const&, QString const& word, Qt::KeyboardModifiers) {
               selected_word = word;
             });

    sendDoubleClick (display, positionWithin (display, "K1ABC"));

    QCOMPARE (selected_word, QString {"K1ABC"});
  }

  void eraseCancelsCapturedTarget ()
  {
    DisplayText display;
    display.resize (640, 240);
    display.insertText ("K1ABC stale target");
    display.show ();
    QApplication::processEvents ();

    auto const stale_position = positionWithin (display, "K1ABC");
    int selection_count {0};
    connect (&display, &DisplayText::selectCallsign,
             [&] (QString const&, QString const&, Qt::KeyboardModifiers) {
               ++selection_count;
             });

    sendClick (display, stale_position);
    display.erase ();
    display.insertText ("K9XYZ replacement target");
    QApplication::processEvents ();

    sendDoubleClick (display, positionWithin (display, "K9XYZ"));

    QCOMPARE (selection_count, 0);
  }

  void canceledDoubleClickRestoresDirectFallback ()
  {
    DisplayText display;
    display.resize (640, 240);
    display.insertText ("K1ABC stale target");
    display.show ();
    QApplication::processEvents ();

    auto const stale_position = positionWithin (display, "K1ABC");
    QString selected_line;
    QString selected_word;
    int selection_count {0};
    connect (&display, &DisplayText::selectCallsign,
             [&] (QString const& line, QString const& word, Qt::KeyboardModifiers) {
               selected_line = line;
               selected_word = word;
               ++selection_count;
             });

    sendClick (display, stale_position);
    display.clear ();
    display.insertText ("K9XYZ replacement target");
    QApplication::processEvents ();
    auto const replacement_position = positionWithin (display, "K9XYZ");

    sendDoubleClick (display, replacement_position);
    QCOMPARE (selection_count, 0);

    sendDoubleClick (display, replacement_position);
    QCOMPARE (selection_count, 1);
    QCOMPARE (selected_line, QString {"K9XYZ replacement target"});
    QCOMPARE (selected_word, QString {"K9XYZ"});
  }

  void pressAfterClearCapturesReplacement ()
  {
    DisplayText display;
    display.resize (640, 240);
    display.insertText ("K1ABC stale target");
    display.show ();
    QApplication::processEvents ();

    auto const stale_position = positionWithin (display, "K1ABC");
    QString selected_line;
    QString selected_word;
    connect (&display, &DisplayText::selectCallsign,
             [&] (QString const& line, QString const& word, Qt::KeyboardModifiers) {
               selected_line = line;
               selected_word = word;
             });

    sendClick (display, stale_position);
    display.clear ();
    display.insertText ("K9XYZ replacement target");
    QApplication::processEvents ();
    auto const replacement_position = positionWithin (display, "K9XYZ");

    sendClick (display, replacement_position);
    sendDoubleClick (display, replacement_position);

    QCOMPARE (selected_line, QString {"K9XYZ replacement target"});
    QCOMPARE (selected_word, QString {"K9XYZ"});
  }

  void stickyScrollPreservesParkedContent ()
  {
    DisplayText display;
    display.set_configuration (nullptr);
    display.resize (360, 140);
    display.show ();
    populateForScrolling (display);

    auto * scroll_bar = display.verticalScrollBar ();
    auto * return_button = display.findChild<QToolButton *> ("returnToLiveActivityButton");
    QVERIFY (return_button);
    QCOMPARE (scroll_bar->value (), scroll_bar->maximum ());

    scroll_bar->triggerAction (QAbstractSlider::SliderPageStepSub);
    QApplication::processEvents ();
    QVERIFY (scroll_bar->value () < scroll_bar->maximum ());
    QVERIFY (return_button->isVisible ());
    auto const parked_line = topVisibleLine (display);

    display.insertText ("new live decode");
    QApplication::processEvents ();

    QCOMPARE (topVisibleLine (display), parked_line);
    QVERIFY (return_button->isVisible ());
  }

  void formerLivePositionDoesNotResumeFollowing ()
  {
    DisplayText display;
    display.set_configuration (nullptr);
    display.resize (360, 140);
    display.show ();
    populateForScrolling (display);

    auto * scroll_bar = display.verticalScrollBar ();
    auto * return_button = display.findChild<QToolButton *> ("returnToLiveActivityButton");
    QVERIFY (return_button);
    auto const former_live_position = scroll_bar->maximum ();

    scroll_bar->triggerAction (QAbstractSlider::SliderPageStepSub);
    display.insertText ("first newer decode");
    QApplication::processEvents ();
    QVERIFY (scroll_bar->maximum () > former_live_position);

    scroll_bar->setSliderPosition (former_live_position);
    QVERIFY (QMetaObject::invokeMethod (scroll_bar, "sliderMoved",
                                        Q_ARG (int, former_live_position)));
    QApplication::processEvents ();
    QCOMPARE (scroll_bar->value (), former_live_position);
    QVERIFY (return_button->isVisible ());
    auto const parked_line = topVisibleLine (display);

    display.insertText ("second newer decode");
    QApplication::processEvents ();

    QCOMPARE (topVisibleLine (display), parked_line);
    QVERIFY (scroll_bar->value () < scroll_bar->maximum ());
  }

  void returnControlIsAccessibleAndViewportBounded ()
  {
    DisplayText display;
    display.set_configuration (nullptr);
    display.resize (360, 140);
    display.show ();
    populateForScrolling (display);

    auto * scroll_bar = display.verticalScrollBar ();
    auto * return_button = display.findChild<QToolButton *> ("returnToLiveActivityButton");
    QVERIFY (return_button);
    scroll_bar->triggerAction (QAbstractSlider::SliderPageStepSub);
    QApplication::processEvents ();

    auto large_font = return_button->font ();
    large_font.setPointSize (30);
    return_button->setFont (large_font);
    display.resize (120, 80);
    QApplication::processEvents ();

    QVERIFY (return_button->isVisible ());
    QCOMPARE (return_button->focusPolicy (), Qt::StrongFocus);
    QVERIFY (return_button->styleSheet ().isEmpty ());
    QVERIFY (display.viewport ()->rect ().contains (return_button->geometry ()));

    QTest::keyClick (return_button, Qt::Key_Space);

    QCOMPARE (scroll_bar->value (), scroll_bar->maximum ());
    QVERIFY (!return_button->isVisible ());
  }

  void unconfiguredDisplayKeepsOriginalFollowBehavior ()
  {
    DisplayText display;
    display.resize (360, 140);
    display.show ();
    populateForScrolling (display);

    auto * scroll_bar = display.verticalScrollBar ();
    auto * return_button = display.findChild<QToolButton *> ("returnToLiveActivityButton");
    QVERIFY (return_button);
    scroll_bar->triggerAction (QAbstractSlider::SliderPageStepSub);
    QApplication::processEvents ();
    QVERIFY (scroll_bar->value () < scroll_bar->maximum ());

    display.insertText ("queue update");
    QApplication::processEvents ();

    QCOMPARE (display.textCursor ().block ().text (), QString {"queue update"});
    QVERIFY (display.viewport ()->rect ().intersects (display.cursorRect (display.textCursor ())));
    QVERIFY (!return_button->isVisible ());
  }

  void fontChangePreservesParkedContent ()
  {
    DisplayText display;
    display.set_configuration (nullptr);
    display.resize (360, 140);
    display.show ();
    populateForScrolling (display);

    auto * scroll_bar = display.verticalScrollBar ();
    auto * return_button = display.findChild<QToolButton *> ("returnToLiveActivityButton");
    QVERIFY (return_button);
    scroll_bar->triggerAction (QAbstractSlider::SliderPageStepSub);
    QApplication::processEvents ();
    auto const parked_line = topVisibleLine (display);

    auto larger_font = display.contentFont ();
    larger_font.setPointSize (larger_font.pointSize () + 2);
    display.setContentFont (larger_font);
    QApplication::processEvents ();

    QCOMPARE (topVisibleLine (display), parked_line);
    QVERIFY (return_button->isVisible ());
  }

  // voce 720: cambiare carattere (cambio di modo) lascia a ogni riga i suoi colori
  void fontChangeKeepsLineColours ()
  {
    DisplayText display;
    QTextCursor cursor {display.document ()};
    QTextCharFormat light;
    light.setForeground (QColor {"#DBE4F5"});
    cursor.insertText ("prima riga", light);
    cursor.insertBlock ();
    QTextCharFormat mine;
    mine.setForeground (QColor {"#000000"});
    mine.setBackground (QColor {"#FF6666"});
    cursor.insertText ("riga per me", mine);

    display.setContentFont (QFont {"Courier New", 14});

    QTextCursor look {display.document ()};
    look.setPosition (3);
    QCOMPARE (look.charFormat ().foreground ().color (), QColor {"#DBE4F5"});
    QCOMPARE (look.charFormat ().background ().style (), Qt::NoBrush);
    QCOMPARE (look.charFormat ().font ().pointSize (), 14);
    look.movePosition (QTextCursor::End);
    QCOMPARE (look.charFormat ().foreground ().color (), QColor {"#000000"});
    QCOMPARE (look.charFormat ().background ().color (), QColor {"#FF6666"});
    QCOMPARE (look.charFormat ().font ().pointSize (), 14);
  }

  void decodesFromTopKeepsFollowingAcrossPeriods ()
  {
    createConfiguration (true);
    QVERIFY (configuration_->decodes_from_top ());

    DisplayText display;
    display.set_configuration (configuration_.get (), true);
    display.resize (360, 140);
    display.show ();
    auto * return_button = display.findChild<QToolButton *> ("returnToLiveActivityButton");
    QVERIFY (return_button);

    addPeriod (display, "P0", 30);
    addPeriod (display, "P1", 30);
    addPeriod (display, "P2", 30);
    QCOMPARE (topVisibleDecode (display), QString {"P2 decode 00"});

    auto * scroll_bar = display.verticalScrollBar ();
    auto const live_position = scroll_bar->value ();
    scroll_bar->triggerAction (QAbstractSlider::SliderSingleStepAdd);
    QApplication::processEvents ();

    QVERIFY (scroll_bar->value () > live_position);
    QVERIFY (topVisibleDecode (display).startsWith ("P2"));
    QVERIFY (!return_button->isVisible ());

    addPeriod (display, "P3", 10);

    QCOMPARE (topVisibleDecode (display), QString {"P3 decode 00"});
    QVERIFY (!return_button->isVisible ());
  }

  void rxFrequencyKeepsStickyScrollingWithDecodesFromTopSetting ()
  {
    createConfiguration (true);

    DisplayText display;
    display.set_configuration (configuration_.get ());
    display.resize (360, 140);
    display.show ();
    populateForScrolling (display);

    auto * scroll_bar = display.verticalScrollBar ();
    auto * return_button = display.findChild<QToolButton *> ("returnToLiveActivityButton");
    QVERIFY (return_button);
    scroll_bar->triggerAction (QAbstractSlider::SliderPageStepSub);
    QApplication::processEvents ();
    QVERIFY (return_button->isVisible ());
    auto const parked_line = topVisibleLine (display);

    display.insertText ("new live decode");
    QApplication::processEvents ();

    QCOMPARE (topVisibleLine (display), parked_line);
    QVERIFY (return_button->isVisible ());
  }

  void enablingDecodesFromTopResumesFollowing ()
  {
    createConfiguration (false);

    DisplayText display;
    display.set_configuration (configuration_.get (), true);
    display.resize (360, 140);
    display.show ();
    auto * return_button = display.findChild<QToolButton *> ("returnToLiveActivityButton");
    QVERIFY (return_button);

    addPeriod (display, "P0", 30);
    addPeriod (display, "P1", 30);

    auto * scroll_bar = display.verticalScrollBar ();
    scroll_bar->triggerAction (QAbstractSlider::SliderPageStepSub);
    QApplication::processEvents ();
    QVERIFY (return_button->isVisible ());

    QVERIFY (enableDecodesFromTopInSettings ());

    QVERIFY (!return_button->isVisible ());
    addPeriod (display, "P2", 10);
    QCOMPARE (topVisibleDecode (display), QString {"P2 decode 00"});
  }

  // IC8TEM-Claude (19/12, voce 533, IK0NHT 1.11.0: «Attivita' di banda non scrive piu' le decodifiche», FT8 su 80 m
  // affollati): guardia contro le regressioni, non prova del difetto (che non si e' riprodotto). Pannello pieno (tetto di
  // righe della voce 481) con righe intere e righe tagliate come nella vista normale: ogni periodo nuovo deve restare in
  // vista in fondo, senza il pulsante «Torna all'attivita' in corso».
  void fullPanelKeepsFollowing_data ()
  {
    QTest::addColumn<bool> ("wholeLines");
    QTest::addColumn<int> ("maxLines");
    QTest::addColumn<int> ("periods");
    QTest::newRow ("righe intere, 150") << true << 150 << 12;
    QTest::newRow ("normale, 150") << false << 150 << 12;
    QTest::newRow ("righe intere, 2000 (PC da 4 GB)") << true << 2000 << 52;
  }

  void fullPanelKeepsFollowing ()
  {
    QFETCH (bool, wholeLines);
    QFETCH (int, maxLines);
    QFETCH (int, periods);
    createConfiguration (false);
    auto const savedMaxLines = DisplayText::nbmMaxLines ();
    DisplayText::setNbmMaxLines (maxLines);
    {
      DisplayText display;
      DisplayText::setNbmMaxLines (savedMaxLines);
      display.set_configuration (configuration_.get (), true);
      display.setNbmElideLines (true);
      display.setNbmWholeLines (wholeLines);
      display.resize (360, 300);
      display.show ();
      QVERIFY (QTest::qWaitForWindowExposed (&display));
      auto * scroll_bar = display.verticalScrollBar ();
      auto * return_button = display.findChild<QToolButton *> ("returnToLiveActivityButton");
      QVERIFY (return_button);
      for (int p = 0; p < periods; ++p)
        {
          auto const period = QStringLiteral ("%1").arg (180000 + p * 15, 6, 10, QLatin1Char {'0'});
          display.new_period ();
          display.insertLineSpacer (QStringLiteral ("------ ") + period);
          for (int i = 0; i < 45; ++i)
            {
              display.insertText (QStringLiteral ("%1 -12  0.2 %2 ~ CQ IK%3ABC JN61").arg (period).arg (300 + i * 50).arg (i % 10));
            }
          QApplication::processEvents ();
          auto const last = display.document ()->lastBlock ();
          auto const r = display.document ()->documentLayout ()->blockBoundingRect (last).translated (0, -scroll_bar->value ());
          QVERIFY2 (r.top () >= 0 && r.bottom () <= display.viewport ()->height () + 1,
                    qPrintable (QStringLiteral ("periodo %1: ultima riga fuori vista (y %2-%3, vista %4, barra %5/%6, righe %7)")
                                .arg (p).arg (r.top ()).arg (r.bottom ()).arg (display.viewport ()->height ())
                                .arg (scroll_bar->value ()).arg (scroll_bar->maximum ()).arg (display.document ()->blockCount ())));
          QCOMPARE (scroll_bar->value (), scroll_bar->maximum ());
          QVERIFY (!return_button->isVisible ());
        }
      QVERIFY (display.document ()->blockCount () <= maxLines);
    }
  }

  // IC8TEM-Claude (19/12, voce 533): il controllo di Attivita' di banda (ogni 15 s) riaccende un ridisegno rimasto spento
  // su un contenitore, riporta in fondo una vista che segue ma non mostra l'ultima riga e lascia ferma quella spostata
  // dall'operatore
  void bandActivityCheckRepairs ()
  {
    createConfiguration (false);
    QWidget holder;
    auto * display = new DisplayText {&holder};
    display->set_configuration (configuration_.get (), true);
    display->setNbmBandActivityChecks (true, false);   // senza il timer di 15 s: il controllo lo chiama la prova
    display->resize (360, 200);
    holder.resize (360, 200);
    holder.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&holder));
    for (int p = 0; p < 4; ++p) addPeriod (*display, QStringLiteral ("18%1").arg (p * 15, 4, 10, QLatin1Char {'0'}), 30);
    auto * sb = display->verticalScrollBar ();
    QCOMPARE (sb->value (), sb->maximum ());

    holder.setUpdatesEnabled (false);
    QVERIFY (!display->updatesEnabled ());
    display->nbmCheckBandActivity ();
    QVERIFY (holder.updatesEnabled ());
    QVERIFY (display->updatesEnabled ());

    sb->setValue (0);   // non e' una mossa dell'operatore: la vista dice ancora «in diretta»
    display->nbmCheckBandActivity ();
    QCOMPARE (sb->value (), sb->maximum ());

    sb->triggerAction (QAbstractSlider::SliderPageStepSub);   // l'operatore sale: resta ferma
    QApplication::processEvents ();
    auto const parked = sb->value ();
    QVERIFY (parked < sb->maximum ());
    display->nbmCheckBandActivity ();
    QCOMPARE (sb->value (), parked);
    auto * back = display->findChild<QToolButton *> ("returnToLiveActivityButton");
    QVERIFY (back && back->isVisible ());
    back->click ();
    QCOMPARE (sb->value (), sb->maximum ());
  }
};

// IC8TEM-Claude (7/12): la CI Windows non mostra l'uscita standard di QtTest (test «Failed» senza spiegazione):
// come test_hamlib_transceiver, il rapporto va anche in un file e viene ristampato su stderr
int main (int argc, char * argv[])
{
  int rc = -1;
  {
    QApplication app {argc, argv};
    app.setAttribute (Qt::AA_Use96Dpi, true);
    TestDisplayText tc;
    QTEST_SET_MAIN_SOURCE_PATH
    auto const report = QDir::temp ().absoluteFilePath (QStringLiteral ("nbm_test_displaytext.txt"));
    QStringList args;
    for (int i = 0; i < argc; ++i) args << QString::fromLocal8Bit (argv[i]);
    args << QStringLiteral ("-o") << report + QStringLiteral (",txt") << QStringLiteral ("-o") << QStringLiteral ("-,txt");
    rc = QTest::qExec (&tc, args);
    QFile file {report};
    if (file.open (QIODevice::ReadOnly))
      std::fprintf (stderr, "Rapporto QtTest\n%s\n", file.readAll ().constData ());
    else
      std::fprintf (stderr, "Rapporto QtTest non trovato (%s)\n", qPrintable (report));
    std::fflush (stderr);
  }
  return rc;
}

#include "test_displaytext.moc"
