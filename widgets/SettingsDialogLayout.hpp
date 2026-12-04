#ifndef SETTINGS_DIALOG_LAYOUT_HPP_
#define SETTINGS_DIALOG_LAYOUT_HPP_

#include <QMargins>
#include <QPoint>
#include <QRect>
#include <QSize>

class QScrollArea;
class QDialog;
class QWidget;

namespace Ui
{
  class configuration_dialog;
}

namespace SettingsDialogLayout
{
  void install (Ui::configuration_dialog const& ui);
  QScrollArea * pageScrollArea (QWidget * page);
  QSize preferredWindowSize (QDialog& dialog, Ui::configuration_dialog const& ui);
  QSize boundedWindowSize (QSize requested, QSize available, QMargins frame_margins);
  // IC8TEM-Claude (4/12, #14): angolo della cornice che tiene la finestra dentro l'area utile
  QPoint boundedWindowPosition (QRect frame, QRect available);
}

#endif
