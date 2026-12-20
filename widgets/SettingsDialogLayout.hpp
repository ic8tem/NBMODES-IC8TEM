#ifndef SETTINGS_DIALOG_LAYOUT_HPP_
#define SETTINGS_DIALOG_LAYOUT_HPP_

#include <QMargins>
#include <QPoint>
#include <QRect>
#include <QSize>
#include <QString>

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
  // IC8TEM-Claude (20/12, voce 525 seguito): un'etichetta dentro una pagina e' comparsa o sparita: la pagina ricalcola
  // subito la sua altezza (niente se il widget non e' in una pagina delle Impostazioni, es. la finestrina del menu)
  void refreshPageHeight (QWidget * inside);
  QSize preferredWindowSize (QDialog& dialog, Ui::configuration_dialog const& ui);
  QSize boundedWindowSize (QSize requested, QSize available, QMargins frame_margins);
  // IC8TEM-Claude (4/12, #14): angolo della cornice che tiene la finestra dentro l'area utile
  QPoint boundedWindowPosition (QRect frame, QRect available);
  // IC8TEM-Claude (9/12, voce 39 G5): stile dei bozzetti (docs/bozzetti/Impostazioni-proposta.html) per il tema
  // NBMODES scelto: linguette a pillola, riquadri come schede, OK col colore d'accento. Vuoto per «WSJT-X classico»
  QString styleSheet (QString const& theme_name);
  // applica styleSheet() alla finestra; true se il foglio di stile e' cambiato (le misure vanno rifatte)
  bool applyStyle (QDialog& dialog, Ui::configuration_dialog const& ui, QString const& theme_name);
}

#endif
