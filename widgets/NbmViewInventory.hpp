// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (24/12, voci 740 e 741): inventario dei comandi e delle righe di decodifica vista per vista (solo prove)
#ifndef NBM_VIEW_INVENTORY_HPP_
#define NBM_VIEW_INVENTORY_HPP_

#include <functional>
#include <QString>

class QMainWindow;

// quiet: toglie gli avvisi dal riquadro (MainWindow::nbmDropAlerts), che prenderebbero righe alle decodifiche
void nbmViewInventory (QMainWindow * win, QString const& file, std::function<void ()> const& quiet);

#endif
