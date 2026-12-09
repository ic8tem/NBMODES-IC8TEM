#ifndef NBM_TOOLTIP_WRAP_HPP__
#define NBM_TOOLTIP_WRAP_HPP__

// IC8TEM-Claude (9/12, voce 88): fumetti (tooltip) su piu' righe in tutto il programma.
//
// Un fumetto di testo semplice piu' largo di circa 480 px restava su un rigo solo (fino a
// mezzo schermo) ed era illeggibile. Invece di toccare i testi uno per uno (e i .ts di 30
// lingue), un filtro sull'applicazione guarda l'etichetta che Qt usa per TUTTI i fumetti
// (QTipLabel, "qtooltip_label") quando compare o cambia testo: se il testo e' semplice e
// troppo largo lo rimette come testo ricco che va a capo, rispettando gli a-capo presenti;
// i fumetti gia' in HTML restano come sono, con al piu' la stessa larghezza massima.
// Copre widget, azioni, menu, liste/tabelle e QToolTip::showText.
//
// NBM_TIP_WRAP=0 lo spegne (per le foto «prima»).

#include <QString>

class QFontMetrics;
class QLabel;
class QApplication;

namespace nbm
{
  int const toolTipMaxWidth {480};   // px logici

  enum class ToolTipWrap {Unchanged, WrapPlain, CapHtml};

  // decide cosa fare del testo di un fumetto; per WrapPlain mette in *wrapped il testo ricco
  ToolTipWrap toolTipWrapDecision (QString const& text, QFontMetrics const& fm,
                                   int maxWidth = toolTipMaxWidth, QString * wrapped = nullptr);

  // il testo semplice reso ricco: escape, a-capo e spazi conservati (white-space:pre-wrap)
  QString toolTipRichText (QString const& plain);

  // applica la decisione a un'etichetta (il fumetto di Qt, o una QLabel nelle prove);
  // true se l'ha cambiata (testo o dimensione)
  bool applyToolTipWrap (QLabel * label, int maxWidth = toolTipMaxWidth);

  // installa il filtro sull'applicazione (una volta, all'avvio) e, con NBM_TEST_GUI e
  // NBM_TIP_SHOTS=<cartella>, l'aggancio di prova che fotografa fumetti aperti
  void installToolTipWrap (QApplication * app);
}

#endif
