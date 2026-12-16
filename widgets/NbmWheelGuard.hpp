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
// Non tocca il waterfall, lo spettro, le liste, le tabelle, le etichette con la rotella (QRG;
// per Vol RX/TX vedi sotto, voce 446) ne' l'elenco aperto di una tendina: guarda solo caselle numeriche e tendine.
// Eccezioni: un campo con la proprieta' "nbmWheelWithoutClick" = true, un campo che non puo'
// prendere il fuoco (NoFocus) e i campi dentro un menu o un'altra finestra a comparsa.
//
// IC8TEM-Claude (16/12, voce 446, IC8TEM: «si nota che in ft8 c'è un progressivo abbassamento del volume di
// ricezione»): la rotella passata sopra Vol RX, l'AGC software o Vol TX (cursore o valore in dB accanto) cambiava il
// volume senza clic e senza una riga nel registro. Nel registro di IC8TEM Vol RX e' sceso cosi' a scatti di 3 dB
// (07/12 13:58:31 -9 -> -15, 08/12 07:07:58 -15 -> -18, 11/12 22:52:47 9 -> -4) senza nessuna riga «Volume RX».
// Ora la rotella cambia un cursore segnato con guardVolumeWheel solo dopo un clic sinistro sul cursore o sul suo
// valore, e per 30 s (rinnovati da ogni scatto o tasto); un clic altrove la blocca di nuovo. Non si usa il fuoco
// come per le caselle: il clic sul valore non deve togliere il fuoco a chi scrive in DX Call, e un cursore che
// resta col fuoco per ore tornerebbe a cambiare con la rotella passata per caso. Il filtro annota anche
// COME l'operatore ha toccato un volume (rotella, cursore, tastiera, valore scritto): volumeChangeCause () lo
// dice a chi scrive il registro (widgets/mainwindow_v446.cpp).
//
// NBM_WHEEL_GUARD=0 spegne la guardia (per le foto «prima»); le cause dei cambi di volume restano.

class QApplication;
class QObject;
class QSlider;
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

  // voce 446: il filtro senza guardia (NBM_WHEEL_GUARD=0): annota solo le cause dei cambi di volume
  QObject * createWheelGuard (QObject * parent, bool block);

  // voce 446: cursore di un volume (Vol RX, AGC software, Vol TX e le loro copie) e, se c'e', l'etichetta del suo
  // valore in dB: la rotella li cambia solo dopo un clic. Si puo' chiamare piu' volte sugli stessi oggetti.
  void guardVolumeWheel (QSlider * slider, QWidget * valueLabel = nullptr);

  // voce 446: perche' sta cambiando un volume, adesso: «rotella», «cursore» (clic o trascinamento), «tastiera»,
  // «valore scritto» (doppio clic sul valore e Invio), «casella» (casella AGC del riquadro comandi), la causa messa
  // da VolumeCauseScope, altrimenti «programma»
  // (automatico, cambio di banda o di modo, profilo, altra finestra)
  char const * volumeChangeCause ();

  // voce 446: causa esplicita per i cambi fatti dal programma (es. Vol RX automatico), finche' l'oggetto vive
  class VolumeCauseScope final
  {
  public:
    explicit VolumeCauseScope (char const * cause);
    ~VolumeCauseScope ();
    VolumeCauseScope (VolumeCauseScope const&) = delete;
    VolumeCauseScope& operator = (VolumeCauseScope const&) = delete;
  private:
    char const * prev_;
  };
}

#endif
