#include "SettingsDialogLayout.hpp"

#include <QAbstractSpinBox>
#include <QApplication>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QPushButton>
#include <QDialog>
#include <QEvent>
#include <QFrame>
#include <QHeaderView>
#include <QLayout>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QScrollArea>
#include <QScrollBar>
#include <QSizePolicy>
#include <QString>
#include <QTableView>
#include <QTabBar>
#include <QTabWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <QVector>
#include <QWidget>

#include "ui_Configuration.h"
#include "widgets/NbmTheme.hpp"

namespace
{
  char const scroll_area_marker[] = "wsjtxSettingsPageScrollArea";
  char const wheel_forwarder_marker[] = "wsjtxSettingsWheelForwarder";
  char const field_wheel_guard_marker[] = "nbmSettingsFieldWheelGuard";
  char const page_marker[] = "nbmSettingsPage";   // voce 39: fondo della pagina nel foglio di stile

  // IC8TEM-Claude (9/12, voce 39 G5): margini dei bozzetti. Pagina 9/10 px dal bordo e 10 px tra i
  // riquadri; dentro i riquadri 9 px ai lati (come lo stile di sistema: Generale › Comportamento e' gia' la pagina
  // piu' larga e non deve crescere). Solo margini e spazi: nessun campo cambia posto.
  void applyCardMargins (QWidget * page, QLayout * page_layout)
  {
    if (!page || !page_layout) return;
    page_layout->setContentsMargins (9, 10, 9, 10);
    if (auto * box = qobject_cast<QBoxLayout *> (page_layout)) box->setSpacing (qMax (box->spacing (), 10));
    else if (auto * grid = qobject_cast<QGridLayout *> (page_layout)) grid->setSpacing (qMax (grid->spacing (), 10));
    for (auto * group : page->findChildren<QGroupBox *> ())
      if (auto * l = group->layout ())
        {
          auto const m = l->contentsMargins ();
          l->setContentsMargins (qMax (m.left (), 9), qMax (m.top (), 4), qMax (m.right (), 9), qMax (m.bottom (), 8));
        }
  }

  // IC8TEM-Claude (6/12, V6 in REQUISITI: «la rotella cambia caselle numeriche e tendine solo dopo un
  // clic sul campo (scorrendo la pagina non si cambia niente per sbaglio)»): su una casella numerica o
  // una tendina senza fuoco la rotella fa scorrere la pagina invece di cambiare il valore. Con il fuoco
  // (dopo un clic o col Tab) la rotella cambia il valore come sempre.
  class FieldWheelGuard final : public QObject
  {
  public:
    FieldWheelGuard (QWidget * field, QScrollArea * page)
      : QObject {field}
      , page_ {page}
    {
      field->setFocusPolicy (Qt::StrongFocus);   // la rotella da sola non da' il fuoco al campo
      field->installEventFilter (this);
    }

  protected:
    bool eventFilter (QObject * watched, QEvent * event) override
    {
      if (event->type () == QEvent::Wheel)
        {
          auto * field = qobject_cast<QWidget *> (watched);
          if (field && !field->hasFocus ())
            {
              event->ignore ();
              if (page_) QApplication::sendEvent (page_->viewport (), event);
              return true;   // il valore non cambia
            }
        }
      return QObject::eventFilter (watched, event);
    }

  private:
    QPointer<QScrollArea> page_;
  };

  class WheelEventForwarder final : public QObject
  {
  public:
    WheelEventForwarder (QWidget * source, QScrollArea * target)
      : QObject {source}
      , target_ {target}
    {
      source->installEventFilter (this);
    }

  protected:
    bool eventFilter (QObject * watched, QEvent * event) override
    {
      if (event->type () == QEvent::Wheel && target_
          && (target_->horizontalScrollBar ()->maximum ()
              > target_->horizontalScrollBar ()->minimum ()
              || target_->verticalScrollBar ()->maximum ()
                 > target_->verticalScrollBar ()->minimum ()))
        {
          event->ignore ();
          QApplication::sendEvent (target_->viewport (), event);
          return true;
        }

      return QObject::eventFilter (watched, event);
    }

  private:
    QPointer<QScrollArea> target_;
  };

  QScrollArea * findPageScrollArea (QWidget * page)
  {
    if (!page)
      {
        return nullptr;
      }

    for (auto * scroll_area : page->findChildren<QScrollArea *> (QString {}, Qt::FindDirectChildrenOnly))
      {
        if (scroll_area->property (scroll_area_marker).toBool ())
          {
            return scroll_area;
          }
      }

    return nullptr;
  }

  QScrollArea * createScrollArea (QWidget * page, QWidget * content)
  {
    auto * scroll_area = new QScrollArea {page};
    scroll_area->setObjectName (page->objectName () + "_scroll_area");
    scroll_area->setProperty (scroll_area_marker, true);
    scroll_area->setFrameShape (QFrame::NoFrame);
    scroll_area->setFocusPolicy (Qt::NoFocus);
    scroll_area->setSizePolicy (QSizePolicy::Expanding, QSizePolicy::Expanding);
    scroll_area->setSizeAdjustPolicy (QAbstractScrollArea::AdjustIgnored);
    scroll_area->setHorizontalScrollBarPolicy (Qt::ScrollBarAsNeeded);
    scroll_area->setVerticalScrollBarPolicy (Qt::ScrollBarAsNeeded);
    scroll_area->setWidgetResizable (true);
    scroll_area->setWidget (content);
    scroll_area->viewport ()->setFocusPolicy (Qt::NoFocus);
    scroll_area->viewport ()->setBackgroundRole (page->backgroundRole ());
    scroll_area->viewport ()->setAutoFillBackground (true);
    scroll_area->horizontalScrollBar ()->setFocusPolicy (Qt::NoFocus);
    scroll_area->verticalScrollBar ()->setFocusPolicy (Qt::NoFocus);

    QObject::connect (qApp, &QApplication::focusChanged, scroll_area,
                      [scroll_area, content] (QWidget *, QWidget * focused) {
                        if (focused && (focused == content || content->isAncestorOf (focused)))
                          {
                            QPointer<QWidget> target {focused};
                            QTimer::singleShot (0, scroll_area, [scroll_area, content, target] {
                                if (target && (target == content || content->isAncestorOf (target)))
                                  {
                                    auto const margin = qMax (4, scroll_area->fontMetrics ().height () / 2);
                                    scroll_area->ensureWidgetVisible (target, margin, margin);
                                  }
                              });
                          }
                      });

    return scroll_area;
  }

  QWidget * createContent (QWidget * page)
  {
    auto * content = new QWidget;
    content->setObjectName (page->objectName () + "_scroll_content");
    content->setFocusPolicy (Qt::NoFocus);
    content->setSizePolicy (QSizePolicy::Expanding, QSizePolicy::Expanding);
    content->setBackgroundRole (page->backgroundRole ());
    content->setAutoFillBackground (true);
    return content;
  }

  QScrollArea * installPageScrollArea (QWidget * page)
  {
    if (!page)
      {
        return nullptr;
      }

    if (auto * scroll_area = findPageScrollArea (page))
      {
        return scroll_area;
      }

    auto * content_layout = page->layout ();
    if (!content_layout)
      {
        return nullptr;
      }

    auto * content = createContent (page);
    content->setLayout (content_layout);
    content_layout->setSizeConstraint (QLayout::SetMinAndMaxSize);

    auto * scroll_area = createScrollArea (page, content);

    auto * page_layout = new QVBoxLayout {page};
    page_layout->setContentsMargins (0, 0, 0, 0);
    page_layout->setSpacing (0);
    page_layout->addWidget (scroll_area);

    return scroll_area;
  }

  void keepOneTableRowVisible (QTableView * table)
  {
    if (!table)
      {
        return;
      }

    auto const header_height = table->horizontalHeader ()->sizeHint ().height ();
    auto const row_height = table->fontMetrics ().height () + 4;
    table->setMinimumHeight (header_height + row_height + 2 * table->frameWidth ());
  }

  void guardFieldWheels (QWidget * page)
  {
    if (!page) return;
    auto * scroll_area = findPageScrollArea (page);
    if (!scroll_area) return;   // pagina senza scorrimento (Frequenze): niente da scorrere per sbaglio
    QList<QWidget *> fields;
    for (auto * w : page->findChildren<QAbstractSpinBox *> ()) fields << w;
    for (auto * w : page->findChildren<QComboBox *> ()) fields << w;
    for (auto * field : fields)
      {
        if (field->property (field_wheel_guard_marker).toBool ()) continue;
        field->setProperty (field_wheel_guard_marker, true);
        new FieldWheelGuard {field, scroll_area};
      }
  }

  void forwardWheelEvents (QWidget * source, QScrollArea * target)
  {
    if (!source || !target || source->property (wheel_forwarder_marker).toBool ())
      {
        return;
      }

    source->setProperty (wheel_forwarder_marker, true);
    new WheelEventForwarder {source, target};
  }
}

void SettingsDialogLayout::install (Ui::configuration_dialog const& ui)
{
  for (auto * page : {
       ui.general_tab,
       ui.radio_tab,
       ui.audio_tab,
       ui.reporting_tab,
       ui.colors_tab,
       ui.advanced_tab,
       ui.alerts_tab,
       ui.filters_tab,
       })
    {
      installPageScrollArea (page);
    }

  // IC8TEM-Claude (9/12, voce 39 G5): margini delle schede e segno per il fondo della pagina
  for (int index = 0; index < ui.configuration_tabs->count (); ++index)
    {
      auto * page = ui.configuration_tabs->widget (index);
      auto * scroll_area = findPageScrollArea (page);
      auto * content = scroll_area ? scroll_area->widget () : page;
      if (!content) continue;
      content->setProperty (page_marker, true);
      page->setProperty (page_marker, true);
      applyCardMargins (content, content->layout ());
    }
  if (auto * ok = ui.configuration_dialog_button_box->button (QDialogButtonBox::Ok)) ok->setProperty ("nbmAccent", true);

  keepOneTableRowVisible (ui.frequencies_table_view);
  keepOneTableRowVisible (ui.stations_table_view);
  forwardWheelEvents (ui.highlighting_list_view->viewport (),
                      findPageScrollArea (ui.colors_tab));
  ui.configuration_tabs->tabBar ()->setUsesScrollButtons (true);
  // V6: dopo installPageScrollArea, cosi' ogni campo sa a quale pagina passare la rotella
  for (auto * page : {
       ui.general_tab,
       ui.radio_tab,
       ui.audio_tab,
       ui.reporting_tab,
       ui.frequencies_tab,
       ui.colors_tab,
       ui.advanced_tab,
       ui.alerts_tab,
       ui.filters_tab,
       })
    {
      guardFieldWheels (page);
    }
}

// IC8TEM-Claude (9/12, voce 39 G5): stile dei bozzetti approvati (Popup, Filtri unica, Display MS) con i
// colori del tema. Agisce solo dentro la finestra Impostazioni (foglio di stile della finestra, non
// dell'applicazione); i pulsanti con un loro stile (Prova CAT verde/rosso, Cloudlog) restano come sono.
QString SettingsDialogLayout::styleSheet (QString const& theme_name)
{
  if (nbm::themeStyleSheet (theme_name).isEmpty ()) return {};   // «WSJT-X classico»: aspetto originale
  QString sheet = QStringLiteral (R"QSS(
QWidget[nbmSettingsPage="true"] { background-color: @back@; }
QTabWidget#configuration_tabs::pane { border: 0; border-top: 1px solid @border@; top: -1px; }
QTabWidget#configuration_tabs > QTabBar::tab { background: @pill@; color: @pillfore@; border: 1px solid @pillborder@; border-radius: 11px; padding: 3px 11px; margin: 4px 5px 7px 0; min-height: 16px; }
QTabWidget#configuration_tabs > QTabBar::tab:selected { background: @accent@; color: @accentfore@; border-color: @accent@; }
QTabWidget#configuration_tabs > QTabBar::tab:hover:!selected { border-color: @accent@; }
QGroupBox { background-color: @card@; border: 1px solid @border@; border-radius: 8px; margin-top: 0; padding-top: 24px; font-weight: 600; color: @fore2@; }
QGroupBox::title { subcontrol-origin: padding; subcontrol-position: top left; left: 10px; top: 5px; padding: 0; color: @fore2@; }
QGroupBox QGroupBox { background-color: @panel@; border-radius: 6px; }
QGroupBox QLabel, QGroupBox QCheckBox, QGroupBox QRadioButton { background: transparent; }
QGroupBox::indicator, QCheckBox::indicator { width: 14px; height: 14px; border: 1px solid @muted@; border-radius: 3px; background: @panel@; }
QGroupBox::indicator:hover, QCheckBox::indicator:hover { border-color: @accent@; }
QGroupBox::indicator:checked, QCheckBox::indicator:checked { background: @accent@; border-color: @accent@; image: url(:/nbm/style/check.png); }
QGroupBox::indicator:disabled, QCheckBox::indicator:disabled { background: @head@; border-color: @border@; }
QLineEdit, QComboBox { min-height: 20px; }
QDialogButtonBox QPushButton { border-radius: 6px; padding: 4px 14px; min-width: 64px; }
QPushButton[nbmAccent="true"] { background: @accent@; color: @accentfore@; border: 1px solid @accent@; font-weight: 600; }
QPushButton[nbmAccent="true"]:disabled { background: @head@; color: @muted@; border-color: @border@; }
)QSS");
  for (auto const var : {"back", "panel", "card", "head", "border", "fore", "fore2", "muted",
                         "accent", "accentfore", "pill", "pillfore", "pillborder"})
    sheet.replace (QLatin1Char ('@') + QLatin1String (var) + QLatin1Char ('@'), nbm::themeColor (theme_name, var));
  return sheet;
}

bool SettingsDialogLayout::applyStyle (QDialog& dialog, Ui::configuration_dialog const&, QString const& theme_name)
{
  auto const sheet = styleSheet (theme_name);
  if (dialog.styleSheet () == sheet) return false;
  dialog.setStyleSheet (sheet);
  return true;
}

QScrollArea * SettingsDialogLayout::pageScrollArea (QWidget * page)
{
  return findPageScrollArea (page);
}

QSize SettingsDialogLayout::preferredWindowSize (QDialog& dialog,
                                                 Ui::configuration_dialog const& ui)
{
  dialog.ensurePolished ();
  dialog.layout ()->activate ();
  auto required_size = dialog.sizeHint ();
  auto * selected_page = ui.configuration_tabs->currentWidget ();
  struct PageGeometry
  {
    QScrollArea * scrollArea;
    QSize chromeSize;
  };
  QVector<PageGeometry> page_geometries;

  // IC8TEM-Claude (4/12, #14): tutte le schede scorrevoli, anche quelle aggiunte da codice
  // (Notifiche: la scheda e' essa stessa una QScrollArea). Prima contavano solo le 8 del .ui
  // e la scheda Notifiche, la piu' larga, restava con la barra orizzontale anche con schermo libero.
  // Tx Macros e Frequencies (senza area scorrevole) restano escluse come prima.
  for (int index = 0; index < ui.configuration_tabs->count (); ++index)
    {
      auto * page = ui.configuration_tabs->widget (index);
      auto * scroll_area = findPageScrollArea (page);
      if (!scroll_area)
        {
          scroll_area = qobject_cast<QScrollArea *> (page);
        }
      if (!scroll_area || !scroll_area->widget ())
        {
          continue;
        }
      ui.configuration_tabs->setCurrentWidget (page);
      dialog.layout ()->activate ();
      auto const chrome_size = dialog.size () - scroll_area->viewport ()->size ();
      // IC8TEM-Claude (4/12, #14): conta anche la minimumSize esplicita (pagine senza layout proprio)
      auto const page_size = scroll_area->widget ()->minimumSizeHint ()
        .expandedTo (scroll_area->widget ()->minimumSize ()) + chrome_size;
      required_size.setWidth (qMax (required_size.width (),
                                    page_size.width ()
                                    + scroll_area->verticalScrollBar ()->sizeHint ().width ()));
      page_geometries.push_back ({scroll_area, chrome_size});
    }

  int tallest_page = 0;
  int next_tallest_page = 0;
  for (auto const& page : page_geometries)
    {
      auto * content = page.scrollArea->widget ();
      auto const minimum_size = content->minimumSizeHint ().expandedTo (content->minimumSize ());
      auto const content_width = qMax (minimum_size.width (), required_size.width ()
        - page.chromeSize.width () - page.scrollArea->verticalScrollBar ()->sizeHint ().width ());
      auto const page_height = qMax (minimum_size.height (), content->hasHeightForWidth ()
        ? content->heightForWidth (content_width) : minimum_size.height ()) + page.chromeSize.height ();
      if (page_height > tallest_page)
        {
          next_tallest_page = tallest_page;
          tallest_page = page_height;
        }
      else
        {
          next_tallest_page = qMax (next_tallest_page, page_height);
        }
    }

  ui.configuration_tabs->setCurrentWidget (selected_page);
  // The tallest page can scroll without making every other tab waste that height.
  required_size.setHeight (qMax (required_size.height (), next_tallest_page));
  return required_size;
}

QSize SettingsDialogLayout::boundedWindowSize (QSize requested, QSize available,
                                               QMargins frame_margins)
{
  available.rwidth () -= frame_margins.left () + frame_margins.right ();
  available.rheight () -= frame_margins.top () + frame_margins.bottom ();
  available.setWidth (qMax (1, available.width ()));
  available.setHeight (qMax (1, available.height ()));
  return requested.boundedTo (available);
}

// IC8TEM-Claude (4/12, #14): tiene TUTTA la finestra (cornice compresa) dentro l'area utile
// dello schermo. Prima si limitava solo la dimensione: con una posizione salvata vicino al bordo
// basso/destro (o su un secondo monitor piu' grande) la finestra finiva sotto la barra delle
// applicazioni e OK/Annulla non si vedevano. Prima sposta a sinistra/in alto per far rientrare
// i bordi destro/basso, poi a destra/in basso: se la finestra e' piu' grande dello schermo
// vince l'angolo in alto a sinistra (barra del titolo e schede sempre raggiungibili).
QPoint SettingsDialogLayout::boundedWindowPosition (QRect frame, QRect available)
{
  auto position = frame.topLeft ();
  if (!available.isValid ())
    {
      return position;
    }
  if (position.x () + frame.width () > available.x () + available.width ())
    {
      position.setX (available.x () + available.width () - frame.width ());
    }
  if (position.y () + frame.height () > available.y () + available.height ())
    {
      position.setY (available.y () + available.height () - frame.height ());
    }
  position.setX (qMax (position.x (), available.x ()));
  position.setY (qMax (position.y (), available.y ()));
  return position;
}
