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
  // voce 715 e foto della 1.19 (1/1/2027): i collegamenti senza colore restano nel blu di serie di Qt, illeggibile sul fondo scuro.
  // Nei temi scuri prendono il colore del tema. Senza nome vale il tema in uso (quello dell'ultimo applyThemeTo)
  QString themeLinks (QString html, QString const& name = {});
  // IC8TEM-Claude (31/12, voce 864): i due temi ad alto contrasto. Il bianco e' un tema chiaro, il nero uno scuro
  bool isHighContrastTheme (QString const& name);
  bool isSmallScreen ();   // IC8TEM-Claude (5/12): schermo sotto 1600x900 (NBM_SMALL_SCREEN=1/0 per le prove)
  void setScreenSizeMode (int mode);   // IC8TEM-Claude (5/12): 0 automatico, 1 schermo piccolo, 2 schermo normale (NBM/ScreenSize)
  // IC8TEM-Claude (22/12, voce 554, IW1ACL): «MS Shell Dlg 2» (carattere di serie sugli schermi piccoli e nella vista
  // compatta) esiste solo su Windows: altrove Qt lo cambiava con quello di sistema (Noto Sans, DejaVu Sans), piu' largo e
  // piu' alto, e la scheda dei comandi toglieva posto alle decodifiche. Fuori da Windows diventa Inter (incluso nel
  // programma) nella misura che occupa lo stesso posto di Tahoma; ogni altro carattere, scelto dall'operatore, resta
  QFont portableUiFont (QFont const& font, bool windows, bool mac);   // parte pura, per le prove
  QFont portableUiFont (QFont const& font);                           // per il sistema su cui gira il programma
  bool loadInterFont ();                     // registra Inter dalle risorse; true se disponibile
  QFont defaultUiFont (QFont const& systemFont);   // Inter al 90% del carattere di sistema
  QString applyThemeTo (QString const& baseStyleSheet, QString const& name);   // base + blocco tema
}
#endif
