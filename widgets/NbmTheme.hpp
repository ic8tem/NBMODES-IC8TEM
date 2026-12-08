#ifndef NBM_THEME_HPP_
#define NBM_THEME_HPP_
// NBMODES-IC8TEM: temi dei bozzetti (Chiaro, Notte, Nero, Pastello azzurro, Scia meteorica) e carattere Inter.
// "WSJT-X classico" lascia l'aspetto originale (con lo stile scuro opzionale di WSJT-X).
#include <QString>
#include <QStringList>
#include <QFont>

namespace nbm
{
  QStringList themeNames ();                 // il primo e' "WSJT-X classico"
  QString defaultThemeName ();               // "Chiaro"
  // IC8TEM-Claude (8/12, B3): nome tradotto da mostrare nel menu; la chiave salvata (NBM/Theme) resta quella italiana
  QString themeLabel (QString const& name);
  QString themeStyleSheet (QString const& name);   // vuoto per "WSJT-X classico"
  QString themeColor (QString const& name, QString const& var);   // es. "accent"
  // IC8TEM-Claude (5/12, tema scuro): vero per i temi NBMODES scuri (Notte, Nero, Scia meteorica),
  // falso per i temi chiari e per "WSJT-X classico"
  bool isDarkTheme (QString const& name);
  bool isSmallScreen ();   // IC8TEM-Claude (5/12): schermo sotto 1600x900 (NBM_SMALL_SCREEN=1/0 per le prove)
  void setScreenSizeMode (int mode);   // IC8TEM-Claude (5/12): 0 automatico, 1 schermo piccolo, 2 schermo normale (NBM/ScreenSize)
  bool loadInterFont ();                     // registra Inter dalle risorse; true se disponibile
  QFont defaultUiFont (QFont const& systemFont);   // Inter al 90% del carattere di sistema
  QString applyThemeTo (QString const& baseStyleSheet, QString const& name);   // base + blocco tema
}
#endif
