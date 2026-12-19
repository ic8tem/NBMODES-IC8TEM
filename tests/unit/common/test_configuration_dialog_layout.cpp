#include <QApplication>
#include <QDialog>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFontDatabase>
#include <QFrame>
#include <QGroupBox>
#include <QLabel>
#include <QLayout>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QStyle>
#include <QStringList>
#include <QTabBar>
#include <QTabWidget>
#include <QTableView>
#include <QTest>
#include <QWheelEvent>
#include <QWindow>
#include <QScopedPointer>
#include <QtTest/qtestspontaneevent.h>

#include "models/DecodeHighlightingModel.hpp"
#include "widgets/SettingsDialogLayout.hpp"
#include "widgets/NbmWheelGuard.hpp"
#include "widgets/NbmTheme.hpp"

#include "ui_Configuration.h"

namespace
{
  struct DialogFixture
  {
    explicit DialogFixture (int font_delta = 0)
    {
      if (font_delta)
        {
          auto font = dialog.font ();
          font.setPointSize (font.pointSize () + font_delta);
          dialog.setFont (font);
        }

      ui.setupUi (&dialog);
      highlighting_model.set_font (dialog.font ());
      ui.highlighting_list_view->setModel (&highlighting_model);
      SettingsDialogLayout::install (ui);
    }

    QDialog dialog;
    Ui::configuration_dialog ui;
    DecodeHighlightingModel highlighting_model;
  };

  QList<QWidget *> scrollablePages (Ui::configuration_dialog const& ui)
  {
    return {
      ui.general_tab,
      ui.radio_tab,
      ui.audio_tab,
      ui.reporting_tab,
      ui.colors_tab,
      ui.advanced_tab,
      ui.alerts_tab,
      ui.filters_tab,
    };
  }

  QList<QWidget *> allPages (Ui::configuration_dialog const& ui)
  {
    return {
      ui.general_tab,
      ui.radio_tab,
      ui.audio_tab,
      ui.tx_macros_tab,
      ui.reporting_tab,
      ui.frequencies_tab,
      ui.colors_tab,
      ui.advanced_tab,
      ui.alerts_tab,
      ui.filters_tab,
    };
  }

  void settleLayouts ()
  {
    QCoreApplication::sendPostedEvents ();
    QApplication::processEvents ();
  }

  void showDialog (QDialog& dialog, QSize size)
  {
    dialog.ensurePolished ();
    dialog.layout ()->activate ();
    dialog.resize (size);
    dialog.show ();
    settleLayouts ();
  }

  QRect geometryIn (QWidget const * widget, QWidget const * ancestor)
  {
    return {widget->mapTo (ancestor, {}), widget->size ()};
  }

  bool isFullyInside (QWidget const * widget, QWidget const * ancestor)
  {
    return ancestor->contentsRect ().contains (geometryIn (widget, ancestor));
  }

  bool isFullyVisible (QWidget const * widget, QScrollArea const * scroll_area)
  {
    return scroll_area->viewport ()->rect ().contains (
      geometryIn (widget, scroll_area->viewport ()));
  }

  QString sizeText (QSize size)
  {
    return QString {"%1x%2"}.arg (size.width ()).arg (size.height ());
  }

  QString scrollDiagnostics (QWidget const * page, QDialog const& dialog,
                             QScrollArea const * scroll_area)
  {
    auto const * content = scroll_area->widget ();
    return QString {"%1 style=%2 font=%3/%4pt dialog=%5 viewport=%6 "
                    "content=%7 contentHint=%8 contentMinimumHint=%9 ranges=%10x%11"}
      .arg (page->objectName (), qApp->style ()->objectName (), dialog.font ().family ())
      .arg (dialog.font ().pointSizeF ())
      .arg (sizeText (dialog.size ()), sizeText (scroll_area->viewport ()->size ()),
            sizeText (content->size ()), sizeText (content->sizeHint ()),
            sizeText (content->minimumSizeHint ()))
      .arg (scroll_area->horizontalScrollBar ()->maximum ())
      .arg (scroll_area->verticalScrollBar ()->maximum ());
  }

  void sendWheelEvent (QWidget * target, QPoint angle_delta)
  {
    auto const local_position = QPointF {target->rect ().center ()};
    auto const global_position = QPointF {target->mapToGlobal (local_position.toPoint ())};
    QWheelEvent event {local_position, global_position, {}, angle_delta,
                       Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false};
    QApplication::sendEvent (target, &event);
    settleLayouts ();
  }

  // IC8TEM-Claude (10/12, voce 113): rotella «vera», come quella del mouse. Gli eventi mandati con
  // sendEvent non sono spontanei e Qt non li propaga al genitore: qui il flag spontaneo e' acceso e
  // l'evento va al figlio sotto il mouse (la riga di testo della casella).
  void sendSpontaneousWheelEvent (QWidget * field, QPoint angle_delta)
  {
    QPoint const centre = field->rect ().center ();
    QWidget * leaf = field->childAt (centre);
    if (!leaf) leaf = field;
    QPointF const local = leaf->mapFrom (field, centre);
    QPointF const global = field->mapToGlobal (centre);
    QWheelEvent event {local, global, {}, angle_delta,
                       Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false};
    QSpontaneKeyEvent::setSpontaneous (&event);
    qApp->notify (leaf, &event);
    settleLayouts ();
  }
}

class TestConfigurationDialogLayout final
  : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void pagesRetainIdentityAndScrollingPolicy ();
  void languageControlHasLabelAndRemainsReachable_data ();
  void languageControlHasLabelAndRemainsReachable ();
  void windowSizeIsBoundedByAvailableGeometry ();
  void windowPositionIsBoundedByAvailableGeometry ();
  void preferredSizeCoversRuntimeScrollTabs ();
  void compactControlsKeepNaturalGeometry_data ();
  void compactControlsKeepNaturalGeometry ();
  void constrainedDialogKeepsNavigationAndActionsReachable_data ();
  void constrainedDialogKeepsNavigationAndActionsReachable ();
  void preferredDialogSizeKeepsPagesUsable_data ();
  void preferredDialogSizeKeepsPagesUsable ();
  void keyboardFocusRevealsOffscreenControls ();
  void wheelEventsScrollThePage ();
  void wheelEventsScrollThePageWithAppGuard ();
  void wheelChangesFieldsOnlyAfterClick ();
  void colorsPageOwnsVerticalScrolling ();
  void selectedTabKeepsItsWidth_data ();
  void selectedTabKeepsItsWidth ();
};

void TestConfigurationDialogLayout::languageControlHasLabelAndRemainsReachable_data ()
{
  QTest::addColumn<QSize> ("dialog_size");
  QTest::newRow ("default-size") << QSize {700, 650};
  QTest::newRow ("constrained-size") << QSize {683, 439};
}

void TestConfigurationDialogLayout::languageControlHasLabelAndRemainsReachable ()
{
  QFETCH (QSize, dialog_size);
  DialogFixture fixture;
  auto& ui = fixture.ui;
  QCOMPARE (ui.language_label->buddy (), ui.language_combo_box);
  QVERIFY (!ui.language_combo_box->accessibleName ().isEmpty ());
  QVERIFY (!ui.language_combo_box->accessibleDescription ().isEmpty ());
  ui.language_combo_box->addItem (QStringLiteral ("System default"));
  ui.configuration_tabs->setCurrentWidget (ui.general_tab);
  showDialog (fixture.dialog, dialog_size);
  auto * scroll_area = SettingsDialogLayout::pageScrollArea (ui.general_tab);
  auto const selector_width = ui.language_combo_box->sizeHint ().width ();
  auto const content_minimum_width = scroll_area->widget ()->minimumSizeHint ().width ();
  ui.language_combo_box->addItem (QString (60, QChar {'W'}));
  ui.language_combo_box->setCurrentIndex (ui.language_combo_box->count () - 1);
  settleLayouts ();
  auto const reveal_language = [&] {
    scroll_area->ensureWidgetVisible (ui.language_combo_box);
    settleLayouts ();
    return isFullyVisible (ui.language_combo_box, scroll_area);
  };
  QTRY_VERIFY2 (reveal_language (),
            qPrintable (scrollDiagnostics (ui.general_tab, fixture.dialog, scroll_area)
                        + QString {" control=%1,%2 %3x%4"}
                          .arg (geometryIn (ui.language_combo_box, scroll_area->viewport ()).x ())
                          .arg (geometryIn (ui.language_combo_box, scroll_area->viewport ()).y ())
                          .arg (ui.language_combo_box->width ()).arg (ui.language_combo_box->height ())));
  QCOMPARE (ui.language_combo_box->sizeHint ().width (), selector_width);
  QCOMPARE (scroll_area->widget ()->minimumSizeHint ().width (), content_minimum_width);
}

void TestConfigurationDialogLayout::pagesRetainIdentityAndScrollingPolicy ()
{
  DialogFixture fixture;
  auto& ui = fixture.ui;

  auto const pages = allPages (ui);
  QStringList const page_names {
    "general_tab",
    "radio_tab",
    "audio_tab",
    "tx_macros_tab",
    "reporting_tab",
    "frequencies_tab",
    "colors_tab",
    "advanced_tab",
    "alerts_tab",
    "filters_tab",
  };

  QCOMPARE (ui.configuration_tabs->count (), page_names.size ());
  for (int index = 0; index < pages.size (); ++index)
    {
      QCOMPARE (ui.configuration_tabs->widget (index), pages.at (index));
      QCOMPARE (pages.at (index)->objectName (), page_names.at (index));
      QVERIFY (!ui.configuration_tabs->tabText (index).isEmpty ());
    }

  SettingsDialogLayout::install (ui);
  for (auto * page : scrollablePages (ui))
    {
      auto * scroll_area = SettingsDialogLayout::pageScrollArea (page);
      QVERIFY (scroll_area);
      QCOMPARE (scroll_area->parentWidget (), page);
      QCOMPARE (scroll_area->objectName (), page->objectName () + "_scroll_area");
      QCOMPARE (scroll_area->focusPolicy (), Qt::NoFocus);
      QCOMPARE (scroll_area->viewport ()->focusPolicy (), Qt::NoFocus);
      QCOMPARE (scroll_area->horizontalScrollBar ()->focusPolicy (), Qt::NoFocus);
      QCOMPARE (scroll_area->verticalScrollBar ()->focusPolicy (), Qt::NoFocus);
      QCOMPARE (scroll_area->frameShape (), QFrame::NoFrame);
      QCOMPARE (scroll_area->horizontalScrollBarPolicy (), Qt::ScrollBarAsNeeded);
      QCOMPARE (scroll_area->verticalScrollBarPolicy (), Qt::ScrollBarAsNeeded);
      QVERIFY (scroll_area->widgetResizable ());
      QVERIFY (scroll_area->widget ());
      QCOMPARE (scroll_area->widget ()->focusPolicy (), Qt::NoFocus);
      QCOMPARE (page->findChildren<QScrollArea *> (QString {}, Qt::FindDirectChildrenOnly).size (), 1);
      QVERIFY (scroll_area->widget ()->findChildren<QScrollArea *>().isEmpty ());
    }

  auto * general_scroll_area = SettingsDialogLayout::pageScrollArea (ui.general_tab);
  QVERIFY (general_scroll_area->widget ()->isAncestorOf (ui.callsign_line_edit));
  QCOMPARE (ui.callsign_label->buddy (), ui.callsign_line_edit);
  auto * colors_scroll_area = SettingsDialogLayout::pageScrollArea (ui.colors_tab);
  QVERIFY (colors_scroll_area->widget ()->isAncestorOf (ui.highlighting_list_view));
  QCOMPARE (ui.highlighting_list_view->verticalScrollBarPolicy (), Qt::ScrollBarAlwaysOff);
  QCOMPARE (SettingsDialogLayout::pageScrollArea (ui.tx_macros_tab), nullptr);
  QCOMPARE (SettingsDialogLayout::pageScrollArea (ui.frequencies_tab), nullptr);
  QVERIFY (ui.configuration_tabs->tabBar ()->usesScrollButtons ());
}

void TestConfigurationDialogLayout::windowSizeIsBoundedByAvailableGeometry ()
{
  QMargins const frame_margins {10, 20, 10, 20};
  QSize const available {1200, 900};

  QCOMPARE (SettingsDialogLayout::boundedWindowSize ({800, 600}, available, frame_margins),
            QSize (800, 600));
  QCOMPARE (SettingsDialogLayout::boundedWindowSize ({1400, 1000}, available, frame_margins),
            QSize (1180, 860));
  QCOMPARE (SettingsDialogLayout::boundedWindowSize ({1400, 500}, available, frame_margins),
            QSize (1180, 500));
  QCOMPARE (SettingsDialogLayout::boundedWindowSize ({100, 100}, {10, 10}, frame_margins),
            QSize (1, 1));
}

void TestConfigurationDialogLayout::compactControlsKeepNaturalGeometry_data ()
{
  QTest::addColumn<int> ("font_delta");
  QTest::newRow ("default-font") << 0;
  QTest::newRow ("larger-accessibility-font") << 4;
}

void TestConfigurationDialogLayout::compactControlsKeepNaturalGeometry ()
{
  QFETCH (int, font_delta);

  QWidget host;
  DialogFixture fixture {font_delta};
  auto& dialog = fixture.dialog;
  auto& ui = fixture.ui;
  dialog.setParent (&host, Qt::Widget);
  host.show ();
  showDialog (dialog, {640, 480});

  ui.configuration_tabs->setCurrentWidget (ui.general_tab);
  settleLayouts ();
  QVERIFY (qAbs (ui.grid_line_edit->geometry ().center ().y ()
                 - ui.use_dynamic_grid->geometry ().center ().y ()) <= 2);

  ui.configuration_tabs->setCurrentWidget (ui.advanced_tab);
  settleLayouts ();
  for (auto * label : {ui.best_sp_explanation_label, ui.best_sp_matching_explanation_label})
    {
      QVERIFY (isFullyInside (label, ui.best_sp_group_box));
      QVERIFY2 (label->height () >= label->heightForWidth (label->width ()),
                qPrintable (label->objectName () + " clips its wrapped explanation"));
    }
  for (auto const& group_and_controls : {
         qMakePair (ui.groupBox_10,
                    QList<QWidget *> {ui.cbx2ToneSpacing, ui.cbx4ToneSpacing}),
         qMakePair (ui.groupBox_7,
                    QList<QWidget *> {ui.rbLowSidelobes, ui.rbMaxSensitivity}),
       })
    {
      auto * group = group_and_controls.first;
      QCOMPARE (group->sizePolicy ().verticalPolicy (), QSizePolicy::Minimum);
      QVERIFY (group->height () >= group->sizeHint ().height ());
      for (auto * control : group_and_controls.second)
        {
          QVERIFY (isFullyInside (control, group));
        }
    }

  ui.configuration_tabs->setCurrentWidget (ui.colors_tab);
  for (int width : {420, 640, 1100})
    {
      dialog.resize (width, 480);
      settleLayouts ();
      QCOMPARE (dialog.width (), width);
      auto * up = ui.move_highlighting_up_push_button;
      auto * down = ui.move_highlighting_down_push_button;
      for (auto * button : {up, down})
        {
          QVERIFY (button->width () >= button->minimumSizeHint ().width ());
          QVERIFY2 (button->width () <= button->sizeHint ().width () + 2,
                    qPrintable (QString {"%1 dialogWidth=%2 actual=%3 hint=%4"}
                      .arg (button->objectName ()).arg (width)
                      .arg (sizeText (button->size ()), sizeText (button->sizeHint ()))));
          QVERIFY (isFullyInside (button, ui.groupBox_12));
        }
      QVERIFY (qAbs (up->geometry ().center ().y ()
                     - down->geometry ().center ().y ()) <= 2);
      QVERIFY (ui.highlighting_actions_tool_button->geometry ().right ()
               < up->geometry ().left ());
      QVERIFY (up->geometry ().right () < down->geometry ().left ());
    }
}

void TestConfigurationDialogLayout::constrainedDialogKeepsNavigationAndActionsReachable_data ()
{
  QTest::addColumn<int> ("font_delta");
  QTest::newRow ("default-font") << 0;
  QTest::newRow ("larger-accessibility-font") << 4;
}

void TestConfigurationDialogLayout::constrainedDialogKeepsNavigationAndActionsReachable ()
{
  QFETCH (int, font_delta);

  QWidget host;
  DialogFixture fixture {font_delta};
  auto& dialog = fixture.dialog;
  auto& ui = fixture.ui;
  dialog.setParent (&host, Qt::Widget);
  host.show ();
  QSize const constrained_size {640, 480};
  showDialog (dialog, constrained_size);

  QCOMPARE (dialog.size (), constrained_size);
  QVERIFY (ui.configuration_tabs->isVisibleTo (&dialog));
  QVERIFY (isFullyInside (ui.configuration_tabs, &dialog));
  QVERIFY (ui.configuration_dialog_button_box->isVisibleTo (&dialog));
  QVERIFY (isFullyInside (ui.configuration_dialog_button_box, &dialog));

  auto * ok = ui.configuration_dialog_button_box->button (QDialogButtonBox::Ok);
  auto * cancel = ui.configuration_dialog_button_box->button (QDialogButtonBox::Cancel);
  QVERIFY (ok);
  QVERIFY (cancel);
  auto const button_box_geometry = geometryIn (ui.configuration_dialog_button_box, &dialog);

  for (int index = 0; index < ui.configuration_tabs->count (); ++index)
    {
      ui.configuration_tabs->setCurrentIndex (index);
      settleLayouts ();

      QCOMPARE (ui.configuration_tabs->currentWidget (), allPages (ui).at (index));
      QVERIFY (ui.configuration_tabs->currentWidget ()->isVisibleTo (&dialog));
      QVERIFY (ui.configuration_tabs->tabBar ()->rect ().intersects (
        ui.configuration_tabs->tabBar ()->tabRect (index)));
      QVERIFY (isFullyInside (ui.configuration_dialog_button_box, &dialog));
      QCOMPARE (geometryIn (ui.configuration_dialog_button_box, &dialog), button_box_geometry);
      QVERIFY (ok->isVisibleTo (&dialog));
      QVERIFY (cancel->isVisibleTo (&dialog));
      QVERIFY (isFullyInside (ok, &dialog));
      QVERIFY (isFullyInside (cancel, &dialog));

      if (auto * scroll_area = SettingsDialogLayout::pageScrollArea (
            ui.configuration_tabs->currentWidget ()))
        {
          auto const minimum_hint = scroll_area->widget ()->minimumSizeHint ();
          auto const message = scrollDiagnostics (ui.configuration_tabs->currentWidget (),
                                                  dialog, scroll_area);
          QVERIFY2 (scroll_area->widget ()->width () >= minimum_hint.width (),
                    qPrintable (message));
          QVERIFY2 (scroll_area->widget ()->height () >= minimum_hint.height (),
                    qPrintable (message));
        }
    }

  ui.configuration_tabs->setCurrentWidget (ui.frequencies_tab);
  settleLayouts ();
  for (auto * table : {ui.frequencies_table_view, ui.stations_table_view})
    {
      QVERIFY (table->height () >= table->minimumHeight ());
      QVERIFY (table->viewport ()->height () >= table->fontMetrics ().height ());
      QVERIFY (isFullyInside (table, ui.frequencies_tab));
    }

  ui.configuration_tabs->setCurrentWidget (ui.advanced_tab);
  settleLayouts ();
  auto * advanced_scroll_area = SettingsDialogLayout::pageScrollArea (ui.advanced_tab);
  QVERIFY (advanced_scroll_area->verticalScrollBar ()->maximum () > 0);
  advanced_scroll_area->verticalScrollBar ()->setValue (
    advanced_scroll_area->verticalScrollBar ()->maximum ());
  advanced_scroll_area->horizontalScrollBar ()->setValue (
    advanced_scroll_area->horizontalScrollBar ()->maximum ());
  settleLayouts ();
  QCOMPARE (geometryIn (ui.configuration_dialog_button_box, &dialog), button_box_geometry);

  dialog.resize ({420, 480});
  settleLayouts ();
  QVERIFY (ui.configuration_tabs->tabBar ()->width ()
           < ui.configuration_tabs->tabBar ()->sizeHint ().width ());
  for (int index = 0; index < ui.configuration_tabs->count (); ++index)
    {
      ui.configuration_tabs->setCurrentIndex (index);
      settleLayouts ();
      QVERIFY (ui.configuration_tabs->tabBar ()->rect ().intersects (
        ui.configuration_tabs->tabBar ()->tabRect (index)));
      QVERIFY (isFullyInside (ui.configuration_dialog_button_box, &dialog));
    }
}

void TestConfigurationDialogLayout::preferredDialogSizeKeepsPagesUsable_data ()
{
  QTest::addColumn<int> ("font_delta");
  QTest::newRow ("default-font") << 0;
  QTest::newRow ("larger-accessibility-font") << 4;
}

void TestConfigurationDialogLayout::preferredDialogSizeKeepsPagesUsable ()
{
  QFETCH (int, font_delta);

  QWidget host;
  DialogFixture fixture {font_delta};
  auto& dialog = fixture.dialog;
  auto& ui = fixture.ui;
  dialog.setParent (&host, Qt::Widget);
  host.show ();
  showDialog (dialog, {827, 705});
  auto const preferred_size = SettingsDialogLayout::preferredWindowSize (dialog, ui);
  QVERIFY (preferred_size.width () >= dialog.sizeHint ().width ());
  QVERIFY (preferred_size.height () >= dialog.sizeHint ().height ());
  showDialog (dialog, preferred_size);

  int vertically_scrolling_pages = 0;
  for (auto * page : scrollablePages (ui))
    {
      ui.configuration_tabs->setCurrentWidget (page);
      settleLayouts ();
      auto * scroll_area = SettingsDialogLayout::pageScrollArea (page);
      auto const message = scrollDiagnostics (page, dialog, scroll_area);
      QVERIFY2 (scroll_area->horizontalScrollBar ()->maximum () == 0,
                qPrintable (message));
      if (scroll_area->verticalScrollBar ()->maximum () > 0)
        {
          ++vertically_scrolling_pages;
        }
    }
  QVERIFY (vertically_scrolling_pages <= 1);

  ui.configuration_tabs->setCurrentWidget (ui.general_tab);
  settleLayouts ();
  QVERIFY (ui.station_group_box->height () <= ui.station_group_box->sizeHint ().height () + 2);

  dialog.resize (preferred_size.width (), qMax (480, preferred_size.height () - 200));
  settleLayouts ();
  for (auto * page : scrollablePages (ui))
    {
      ui.configuration_tabs->setCurrentWidget (page);
      settleLayouts ();
      auto * scroll_area = SettingsDialogLayout::pageScrollArea (page);
      auto const message = scrollDiagnostics (page, dialog, scroll_area);
      QVERIFY2 (scroll_area->horizontalScrollBar ()->maximum () == 0,
                qPrintable (message));
    }
}

void TestConfigurationDialogLayout::keyboardFocusRevealsOffscreenControls ()
{
  DialogFixture fixture;
  auto& dialog = fixture.dialog;
  auto& ui = fixture.ui;
  auto const focus_diagnostics = [&] (QWidget const * target) {
    auto const name = [] (QWidget const * widget) {
      return widget ? QString {"%1:%2"}.arg (widget->metaObject ()->className (), widget->objectName ())
                    : QStringLiteral ("none");
    };
    return QString {"page=%1 activeWindow=%2 dialogActive=%3 exposed=%4 target=%5 "
                    "visible=%6 enabled=%7 focusPolicy=%8 focusProxy=%9 focusWidget=%10"}
      .arg (ui.configuration_tabs->currentWidget ()->objectName (), name (QApplication::activeWindow ()))
      .arg (dialog.isActiveWindow ())
      .arg (dialog.windowHandle () && dialog.windowHandle ()->isExposed ())
      .arg (name (target)).arg (target->isVisible ()).arg (target->isEnabled ())
      .arg (int (target->focusPolicy ())).arg (name (target->focusProxy ()), name (QApplication::focusWidget ()));
  };
  auto const prepare_focus = [&] (QWidget const * target) {
    dialog.raise ();
    dialog.activateWindow ();
    return QTest::qWaitFor ([&] {
      return dialog.isActiveWindow () && target->isVisible () && target->isEnabled ();
    }, 10000);
  };
  ui.configuration_tabs->setCurrentWidget (ui.advanced_tab);
  showDialog (dialog, {620, 360});

  auto * advanced_scroll_area = SettingsDialogLayout::pageScrollArea (ui.advanced_tab);
  auto * vertical_scroll_bar = advanced_scroll_area->verticalScrollBar ();
  QVERIFY (vertical_scroll_bar->maximum () > 0);
  vertical_scroll_bar->setValue (vertical_scroll_bar->minimum ());
  advanced_scroll_area->horizontalScrollBar ()->setValue (
    advanced_scroll_area->horizontalScrollBar ()->minimum ());
  settleLayouts ();

  QVERIFY (!isFullyVisible (ui.pbTestCloudlog, advanced_scroll_area));
  auto const button_box_geometry = geometryIn (ui.configuration_dialog_button_box, &dialog);
  QVERIFY2 (prepare_focus (ui.pbTestCloudlog), qPrintable (focus_diagnostics (ui.pbTestCloudlog)));
  ui.pbTestCloudlog->setFocus (Qt::TabFocusReason);

  QTRY_VERIFY2_WITH_TIMEOUT (QApplication::focusWidget () == ui.pbTestCloudlog,
                            qPrintable (focus_diagnostics (ui.pbTestCloudlog)), 10000);
  QTRY_VERIFY (vertical_scroll_bar->value () > vertical_scroll_bar->minimum ());
  QTRY_VERIFY (isFullyVisible (ui.pbTestCloudlog, advanced_scroll_area));
  QCOMPARE (geometryIn (ui.configuration_dialog_button_box, &dialog), button_box_geometry);

  ui.configuration_tabs->setCurrentWidget (ui.filters_tab);
  dialog.resize ({420, 480});
  settleLayouts ();
  auto * filters_scroll_area = SettingsDialogLayout::pageScrollArea (ui.filters_tab);
  auto * horizontal_scroll_bar = filters_scroll_area->horizontalScrollBar ();
  QVERIFY (horizontal_scroll_bar->maximum () > 0);
  auto * ok = ui.configuration_dialog_button_box->button (QDialogButtonBox::Ok);
  QVERIFY2 (prepare_focus (ok), qPrintable (focus_diagnostics (ok)));
  ok->setFocus (Qt::TabFocusReason);
  QTRY_VERIFY2_WITH_TIMEOUT (QApplication::focusWidget () == ok,
                            qPrintable (focus_diagnostics (ok)), 10000);
  horizontal_scroll_bar->setValue (horizontal_scroll_bar->maximum ());
  filters_scroll_area->verticalScrollBar ()->setValue (
    filters_scroll_area->verticalScrollBar ()->minimum ());
  settleLayouts ();
  auto const filters_button_box_geometry = geometryIn (
    ui.configuration_dialog_button_box, &dialog);

  auto * left_side_control = ui.Territory1;
  auto const initial_horizontal_position = horizontal_scroll_bar->value ();
  QVERIFY (!isFullyVisible (left_side_control, filters_scroll_area));
  QVERIFY2 (prepare_focus (left_side_control), qPrintable (focus_diagnostics (left_side_control)));
  left_side_control->setFocus (Qt::TabFocusReason);
  QTRY_VERIFY2_WITH_TIMEOUT (QApplication::focusWidget () == left_side_control,
                            qPrintable (focus_diagnostics (left_side_control)), 10000);
  QTRY_VERIFY (horizontal_scroll_bar->value () < initial_horizontal_position);
  QTRY_VERIFY (isFullyVisible (left_side_control, filters_scroll_area));
  QCOMPARE (geometryIn (ui.configuration_dialog_button_box, &dialog),
            filters_button_box_geometry);

  ui.configuration_tabs->setCurrentWidget (ui.colors_tab);
  settleLayouts ();
  auto * colors_scroll_area = SettingsDialogLayout::pageScrollArea (ui.colors_tab);
  QVERIFY2 (prepare_focus (ui.move_highlighting_up_push_button),
            qPrintable (focus_diagnostics (ui.move_highlighting_up_push_button)));
  ui.move_highlighting_up_push_button->setFocus (Qt::TabFocusReason);
  QTRY_VERIFY2_WITH_TIMEOUT (QApplication::focusWidget () == ui.move_highlighting_up_push_button,
                            qPrintable (focus_diagnostics (ui.move_highlighting_up_push_button)), 10000);
  QTRY_VERIFY (isFullyVisible (ui.move_highlighting_up_push_button, colors_scroll_area));
  QCOMPARE (ui.move_highlighting_up_push_button->nextInFocusChain (),
            ui.move_highlighting_down_push_button);
  QCOMPARE (ui.move_highlighting_down_push_button->previousInFocusChain (),
            ui.move_highlighting_up_push_button);
  QVERIFY2 (prepare_focus (ui.move_highlighting_down_push_button),
            qPrintable (focus_diagnostics (ui.move_highlighting_down_push_button)));
  ui.move_highlighting_down_push_button->setFocus (Qt::TabFocusReason);
  QTRY_VERIFY2_WITH_TIMEOUT (QApplication::focusWidget () == ui.move_highlighting_down_push_button,
                            qPrintable (focus_diagnostics (ui.move_highlighting_down_push_button)), 10000);
  QTRY_VERIFY (isFullyVisible (ui.move_highlighting_down_push_button, colors_scroll_area));
}

void TestConfigurationDialogLayout::wheelEventsScrollThePage ()
{
  DialogFixture fixture;
  auto& dialog = fixture.dialog;
  auto& ui = fixture.ui;
  ui.configuration_tabs->setCurrentWidget (ui.advanced_tab);
  showDialog (dialog, {620, 360});

  auto * scroll_area = SettingsDialogLayout::pageScrollArea (ui.advanced_tab);
  auto * scroll_bar = scroll_area->verticalScrollBar ();
  QVERIFY (scroll_bar->maximum () > 0);
  auto const button_box_geometry = geometryIn (ui.configuration_dialog_button_box, &dialog);

  scroll_bar->setValue (scroll_bar->minimum ());
  sendWheelEvent (scroll_area->viewport (), {0, -120});
  QVERIFY (scroll_bar->value () > scroll_bar->minimum ());
  QCOMPARE (geometryIn (ui.configuration_dialog_button_box, &dialog), button_box_geometry);

}

// IC8TEM-Claude (10/12, voce 113): con il filtro unico del programma (NbmWheelGuard sull'applicazione,
// come in main.cpp) una rotella vera sopra una casella senza fuoco fa scorrere la pagina e non cambia
// il valore; dopo il clic la rotella cambia il valore e la pagina resta ferma. La vecchia guardia
// delle Impostazioni (FieldWheelGuard) resta installata: le due non si pestano i piedi.
void TestConfigurationDialogLayout::wheelEventsScrollThePageWithAppGuard ()
{
  QScopedPointer<QObject> guard {nbm::createWheelGuard (nullptr)};
  qApp->installEventFilter (guard.data ());

  DialogFixture fixture;
  auto& dialog = fixture.dialog;
  auto& ui = fixture.ui;
  ui.configuration_tabs->setCurrentWidget (ui.advanced_tab);
  showDialog (dialog, {620, 360});

  auto * scroll_area = SettingsDialogLayout::pageScrollArea (ui.advanced_tab);
  auto * scroll_bar = scroll_area->verticalScrollBar ();
  QVERIFY (scroll_bar->maximum () > 0);
  auto const button_box_geometry = geometryIn (ui.configuration_dialog_button_box, &dialog);

  auto * spin = ui.sbNtrials;
  QVERIFY (nbm::wheelGuardApplies (spin));
  QVERIFY (!(spin->focusPolicy () & (Qt::WheelFocus & ~Qt::StrongFocus)));   // la rotella da sola non da' il fuoco
  spin->setRange (0, 1000);
  spin->setValue (500);
  scroll_area->ensureWidgetVisible (spin);
  settleLayouts ();
  auto const scroll_before = scroll_bar->value ();
  // verso dove la pagina puo' ancora scorrere
  QPoint const delta {0, scroll_before < scroll_bar->maximum () ? -120 : 120};

  QApplication::setActiveWindow (&dialog);
  ui.configuration_dialog_button_box->setFocus ();
  QVERIFY (!spin->hasFocus ());
  sendSpontaneousWheelEvent (spin, delta);
  QCOMPARE (spin->value (), 500);                         // niente cambiato per sbaglio
  QVERIFY (scroll_bar->value () != scroll_before);        // la pagina e' scorsa
  QVERIFY (!spin->hasFocus ());                           // e la rotella non ha dato il fuoco
  QCOMPARE (geometryIn (ui.configuration_dialog_button_box, &dialog), button_box_geometry);

  scroll_area->ensureWidgetVisible (spin);
  settleLayouts ();
  spin->setFocus (Qt::MouseFocusReason);                  // il clic
  QTRY_VERIFY (spin->hasFocus ());
  auto const scroll_focused = scroll_bar->value ();
  sendSpontaneousWheelEvent (spin, {0, -120});
  QVERIFY (spin->value () != 500);                        // con il fuoco la rotella cambia il valore
  QCOMPARE (scroll_bar->value (), scroll_focused);        // e la pagina resta ferma
}

// IC8TEM-Claude (6/12, V6): senza fuoco la rotella sopra una casella numerica o una tendina fa
// scorrere la pagina e non cambia il valore; dopo il clic (fuoco) lo cambia come sempre.
void TestConfigurationDialogLayout::wheelChangesFieldsOnlyAfterClick ()
{
  DialogFixture fixture;
  auto& dialog = fixture.dialog;
  auto& ui = fixture.ui;
  ui.configuration_tabs->setCurrentWidget (ui.advanced_tab);
  showDialog (dialog, {620, 360});

  auto * scroll_area = SettingsDialogLayout::pageScrollArea (ui.advanced_tab);
  auto * scroll_bar = scroll_area->verticalScrollBar ();
  QVERIFY (scroll_bar->maximum () > 0);
  auto * spin = ui.sbNtrials;
  QCOMPARE (spin->focusPolicy (), Qt::StrongFocus);
  spin->setRange (0, 1000);
  spin->setValue (500);
  scroll_area->ensureWidgetVisible (spin);
  settleLayouts ();
  auto const scroll_before = scroll_bar->value ();

  ui.configuration_dialog_button_box->setFocus ();
  QVERIFY (!spin->hasFocus ());
  sendWheelEvent (spin, {0, -120});
  QCOMPARE (spin->value (), 500);                        // niente cambiato per sbaglio
  QVERIFY (scroll_bar->value () != scroll_before || scroll_bar->value () == scroll_bar->maximum ());

  QApplication::setActiveWindow (&dialog);
  spin->setFocus (Qt::MouseFocusReason);
  QTRY_VERIFY (spin->hasFocus ());
  sendWheelEvent (spin, {0, -120});
  QVERIFY (spin->value () != 500);                       // con il fuoco la rotella cambia il valore
}

void TestConfigurationDialogLayout::colorsPageOwnsVerticalScrolling ()
{
  DialogFixture fixture;
  auto& dialog = fixture.dialog;
  auto& ui = fixture.ui;
  ui.configuration_tabs->setCurrentWidget (ui.colors_tab);
  showDialog (dialog, {620, 360});

  auto * page_scroll_area = SettingsDialogLayout::pageScrollArea (ui.colors_tab);
  auto * page_scroll_bar = page_scroll_area->verticalScrollBar ();
  QCOMPARE (ui.highlighting_list_view->model ()->rowCount (), 26);   // NBMODES: + nuovo prefisso, nuovo nel gruppo (DXCC, quadrato, nominativo), ricercato, DXpedition, incerta, stato, stato e prefisso per banda
  QCOMPARE (ui.highlighting_list_view->verticalScrollBarPolicy (), Qt::ScrollBarAlwaysOff);
  QCOMPARE (ui.highlighting_list_view->verticalScrollBar ()->maximum (), 0);
  QVERIFY (page_scroll_bar->maximum () > 0);

  page_scroll_bar->setValue (page_scroll_bar->minimum ());
  sendWheelEvent (ui.highlighting_list_view->viewport (), {0, -120});
  QVERIFY (page_scroll_bar->value () > page_scroll_bar->minimum ());
  QCOMPARE (ui.highlighting_list_view->verticalScrollBar ()->value (), 0);
}


// IC8TEM-Claude (4/12, #14): la posizione ricordata non deve portare la finestra fuori dallo
// schermo utile (1366x768 con barra delle applicazioni e 1920x1080 al 150% = circa 960x520)
void TestConfigurationDialogLayout::windowPositionIsBoundedByAvailableGeometry ()
{
  QRect const laptop {0, 0, 1366, 728};
  QRect const scaled {0, 0, 960, 520};

  // dentro: non si muove
  QCOMPARE (SettingsDialogLayout::boundedWindowPosition ({100, 50, 800, 600}, laptop), QPoint (100, 50));
  // oltre il bordo destro/basso: rientra
  QCOMPARE (SettingsDialogLayout::boundedWindowPosition ({900, 400, 800, 600}, laptop), QPoint (566, 128));
  // posizione negativa: rientra in alto a sinistra
  QCOMPARE (SettingsDialogLayout::boundedWindowPosition ({-50, -30, 800, 500}, scaled), QPoint (0, 0));
  // salvata su un secondo monitor che non c'e' piu'
  QCOMPARE (SettingsDialogLayout::boundedWindowPosition ({2100, 300, 900, 500}, scaled), QPoint (60, 20));
  // piu' grande dello schermo: vince l'angolo in alto a sinistra
  QCOMPARE (SettingsDialogLayout::boundedWindowPosition ({300, 300, 1100, 700}, scaled), QPoint (0, 0));
  // schermo utile non all'origine (barra delle applicazioni in alto o a sinistra)
  QCOMPARE (SettingsDialogLayout::boundedWindowPosition ({0, 0, 400, 300}, QRect {40, 30, 960, 520}),
            QPoint (40, 30));
}

// IC8TEM-Claude (4/12, #14): una scheda aggiunta da codice che e' essa stessa una QScrollArea
// (come Notifiche) conta per la larghezza preferita; Tx Macros e Frequencies restano escluse
void TestConfigurationDialogLayout::preferredSizeCoversRuntimeScrollTabs ()
{
  QWidget host;
  DialogFixture fixture;
  auto& dialog = fixture.dialog;
  auto& ui = fixture.ui;
  dialog.setParent (&host, Qt::Widget);
  host.show ();
  showDialog (dialog, {827, 705});
  auto * const selected_page = ui.configuration_tabs->currentWidget ();
  auto const without_runtime_tab = SettingsDialogLayout::preferredWindowSize (dialog, ui);

  auto * scroll = new QScrollArea;
  scroll->setWidgetResizable (true);
  scroll->setFrameShape (QFrame::NoFrame);
  scroll->setSizeAdjustPolicy (QAbstractScrollArea::AdjustIgnored);
  auto * wide = new QWidget;
  wide->setMinimumSize (without_runtime_tab.width () + 300, 50);
  scroll->setWidget (wide);
  ui.configuration_tabs->insertTab (ui.configuration_tabs->indexOf (ui.colors_tab), scroll,
                                    QStringLiteral ("Runtime"));
  settleLayouts ();

  auto const with_runtime_tab = SettingsDialogLayout::preferredWindowSize (dialog, ui);
  QVERIFY2 (with_runtime_tab.width () >= wide->minimumWidth (),
            qPrintable (sizeText (with_runtime_tab)));
  QCOMPARE (ui.configuration_tabs->currentWidget (), selected_page);
  QCOMPARE (SettingsDialogLayout::pageScrollArea (ui.tx_macros_tab), nullptr);
  QCOMPARE (SettingsDialogLayout::pageScrollArea (ui.frequencies_tab), nullptr);
}

// Voce 429 (IZ0JNY, «requencie»): la scheda scelta e' in semigrassetto; cambiando scheda il suo nome deve
// entrare per intero fra i margini.
void TestConfigurationDialogLayout::selectedTabKeepsItsWidth_data ()
{
  QTest::addColumn<QString> ("family");
  QTest::addColumn<bool> ("pills");
  for (auto const * family : {"Inter", "Tahoma"})
    {
      QTest::newRow (qPrintable (QString {"%1, stile del tema"}.arg (family))) << QString {family} << false;
      QTest::newRow (qPrintable (QString {"%1, pillole"}.arg (family))) << QString {family} << true;
    }
}

void TestConfigurationDialogLayout::selectedTabKeepsItsWidth ()
{
  QFETCH (QString, family);
  QFETCH (bool, pills);
  for (auto const * file : {"Inter-Regular.ttf", "Inter-SemiBold.ttf"})
    QVERIFY (QFontDatabase::addApplicationFont (QStringLiteral (NBM_FONTS_DIR "/") + file) >= 0);
  auto const old_font = qApp->font ();
  auto const old_sheet = qApp->styleSheet ();
  struct Restore
  {
    QFont font; QString sheet;
    ~Restore () {qApp->setStyleSheet (sheet); qApp->setFont (font);}
  } const restore {old_font, old_sheet};
  QFont font {family};
  font.setPointSizeF (9.75);
  qApp->setFont (font);
  qApp->setStyleSheet (nbm::themeStyleSheet (QStringLiteral ("Chiaro")));

  QDialog dialog;
  Ui::configuration_dialog ui;
  ui.setupUi (&dialog);
  SettingsDialogLayout::install (ui);
  if (pills) SettingsDialogLayout::applyStyle (dialog, ui, QStringLiteral ("Chiaro"));
  showDialog (dialog, {1200, 700});

  auto * const bar = ui.configuration_tabs->tabBar ();
  for (int index = 0; index < bar->count (); ++index)
    {
      ui.configuration_tabs->setCurrentIndex (index);
      settleLayouts ();
      // margini interni, bordo e margine esterno della scheda (stile del tema, oppure pillole)
      int const chrome = pills ? 11 + 11 + 2 + 5 : 14 + 14 + 2;
      auto selected_font = bar->font ();
      // voce 461 (secondo giro): il peso col quale si disegna la scheda scelta e' quello del foglio di stile
      // («font-weight: 600»), che Qt 5 converte in 600 / 8 = 75 = QFont::Bold. Con DemiBold (63) Tahoma su Windows
      // usciva in semigrassetto sintetico, 2 pixel piu' largo di come si disegna davvero: falso allarme
      selected_font.setWeight (qMin (600 / 8, 99));
      auto const needed = QFontMetrics {selected_font}.size (Qt::TextShowMnemonic, bar->tabText (index)).width ();
      auto const available = bar->tabRect (index).width () - chrome;
      QVERIFY2 (needed <= available,
                qPrintable (QString {"%1: serve %2, c'e' %3"}.arg (bar->tabText (index)).arg (needed).arg (available)));
    }
}

QTEST_MAIN (TestConfigurationDialogLayout)

#include "test_configuration_dialog_layout.moc"
