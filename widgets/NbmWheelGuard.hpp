#ifndef NBM_WHEEL_GUARD_HPP__
#define NBM_WHEEL_GUARD_HPP__

// IC8TEM-Claude (10/12, voce 113 = voce 32 V6): la rotella cambia caselle numeriche e tendine
// solo dopo un clic sul campo, in tutto il programma.
//
// Prima la guardia c'era solo nelle Impostazioni (SettingsDialogLayout, FieldWheelGuard). Ora un
// filtro unico sull'applicazione:
//  - quando un QAbstractSpinBox (caselle numeriche, data/ora) o una QComboBox viene preparato
//    (QEvent::Polish) toglie il bit WheelFocus dalla sua politica del fuoco: la rotella da sola non
//    gli da' piu' il fuoco (resta il clic e il Tab);
//  - una rotella su uno di questi campi SENZA fuoco non cambia il valore: l'evento viene lasciato
//    passare al genitore, che scorre (pagina, scheda, area di scorrimento).
// Con il fuoco (dopo un clic o col Tab) la rotella cambia il valore come sempre.
// Non tocca il waterfall, lo spettro, le liste, le tabelle, le etichette con la rotella (QRG,
// Vol RX/TX) ne' l'elenco aperto di una tendina: guarda solo caselle numeriche e tendine.
// Eccezioni: un campo con la proprieta' "nbmWheelWithoutClick" = true, un campo che non puo'
// prendere il fuoco (NoFocus) e i campi dentro un menu o un'altra finestra a comparsa.
//
// NBM_WHEEL_GUARD=0 lo spegne (per le foto «prima»).

class QApplication;
class QObject;
class QWidget;

namespace nbm
{
  // nome della proprieta' che esclude un campo dalla guardia
  extern char const wheelWithoutClickProperty[];

  // true se il campo e' una casella numerica o una tendina sotto guardia
  bool wheelGuardApplies (QWidget const * field);

  // il filtro (esposto per le prove; nel programma lo installa installWheelGuard)
  QObject * createWheelGuard (QObject * parent);

  // installa il filtro sull'applicazione (una volta, all'avvio, prima di creare finestre)
  void installWheelGuard (QApplication * app);
}

#endif
