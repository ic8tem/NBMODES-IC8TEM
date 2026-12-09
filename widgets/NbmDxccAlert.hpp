// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 34 / V8, parte senza rete): avviso quando in Attivita' di banda compare una stazione
// di un paese mai lavorato (ATNO) o nuovo sulla banda. La riga ha gia' il colore «DXCC nuovo» / «DXCC nuovo
// sulla banda» (classifyDecode); qui si aggiunge la notifica del desktop (icona nell'area di notifica di
// Windows) e il messaggio nella barra di stato. Spenta di serie: Impostazioni › Notifiche. Avvisi sonori mai.
// Niente Club Log online, niente Telegram, nessuna credenziale (restano in docs/COMMIT-MANCANTI.md, voce 34).
#ifndef NBM_DXCC_ALERT_HPP
#define NBM_DXCC_ALERT_HPP

#include <QString>
#include "logbook/NbmDxccStatus.hpp"

class QWidget;
class LogBook;
struct DecodeClassification;

namespace nbm
{
  // decisione per una riga decodificata: nessun avviso se le regole sono spente, se il paese e' sconosciuto
  // o gia' lavorato sulla banda, o se lo stesso paese e' stato annunciato sulla banda da meno di 10 minuti.
  // Restituisce il testo dell'avviso (vuoto = nessun avviso). nowMs < 0 = ora del PC.
  QString dxccAlertFor (DecodeClassification const&, QString const& band, LogBook const&, qint64 nowMs = -1);

  // dxccAlertFor + notifica del desktop e barra di stato della finestra (se c'e')
  void dxccDesktopAlert (DecodeClassification const&, QString const& band, LogBook const&, QWidget * window);

  // per le prove: dimentica gli avvisi gia' dati
  void dxccAlertReset ();
}

#endif
