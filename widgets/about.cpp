#include "about.h"

#include <QCoreApplication>
#include <QString>

#include "revision_utils.hpp"
#include "nbm_build_info.h"

#include "ui_about.h"

CAboutDlg::CAboutDlg(QWidget *parent) :
  QDialog(parent),
  ui(new Ui::CAboutDlg)
{
  ui->setupUi(this);

  ui->labelTxt->setText ("<h2>" + QString {"NBMODES-IC8TEM v"
                                             + QCoreApplication::applicationVersion ()
                                             + " " + display_revision ()}.simplified () + "</h2>"

    "Programma per i modi digitali a banda stretta del radioamatore.<br />"
    "&copy; 2026 Costantino Cerrotta, IC8TEM &mdash; GPLv3<br /><br />"
    "Marca della build: commit " NBM_BUILD_SHORT ", ramo " NBM_BUILD_BRANCH ", " NBM_BUILD_DATE ", build " NBM_BUILD_KIND
    + QString {NBM_BUILD_CI_RUN[0] ? QStringLiteral (", CI #%1").arg (NBM_BUILD_CI_RUN) : QString {}}
    + "<br /><br />"

    "<b>Basato su WSJT-X 3.3.0-beta8</b> &mdash; versione modificata da IC8TEM dal 26/11/2026.<br />"
    "Non e' il WSJT-X ufficiale: i problemi vanno segnalati a IC8TEM, non al WSJT Development Team.<br />"
    "WSJT-X&trade; e' un marchio del WSJT Development Team.<br /><br />"
    "WSJT-X&trade; &copy; 2001-2026 by Joe Taylor, K1JT, Bill Somerville, G4WJS, <br />"
    "Steve Franke, K9AN, Nico Palermo, IV3NWV, <br />"
    "Uwe Risse, DG2YCB, Brian Moran, N9ADG, <br />"
    "Roger Rehr, W3SZ, John Nelson, G4KLA, <br />"
    "Charlie Suckling, DL3WDG, Terrell Deppe, KJ5HST,<br />"
    "and David Christle, KD0BTO; contributions from AC6SL, AE4JY,<br />"
    "DF2ET, DJ0OT, DL3WDG, EA4AC, G4KLA, IW3RAB, JA7UDE,<br />"
    "K3WYC, KA1GT, KA6MAL, KA9Q, KB1ZMX, KD6EKQ, KG4IYS, KI7MT,<br />"
    "KK1D, ND0B, PY1ZRJ, PY2SDR, VE1SKY, VK3ACF, VK4BDJ,<br />"
    "VK7MO, VR2UPU, W3DJS, W4TI, W4TV, and W9MDB.<br /><br />"
    "<b>Altri codici e idee, con i loro autori</b><br />"
    "JTDX (decoder FT8 multithread ft8var) &mdash; UA3DJY, ES1JA e team JTDX, GPLv3<br />"
    "Traduzioni dell'interfaccia (fr, pt, pt-BR, sv, tr, et, hr, lv e parte delle altre) dai traduttori di JTDX 2.2.160-rc9, GPLv3<br />"
    "<b>Decoder LDPC(174,91)</b><br />"
    "Codice LDPC e CRC-14 del protocollo FT8: Steve Franke, K9AN, e Joe Taylor, K1JT (QEX);<br />"
    "decoder BP e OSD di WSJT-X (K9AN, K1JT) e varianti JTDX (UA3DJY);<br />"
    "superldpc (passaggio LDPC in piu') &mdash; scritto da Martino Merola, IU8LMC, per Decodium 4.0 Core Shannon,<br />"
    "con assistenza di Claude (Anthropic); revisioni del 17/11/2026 e versione SSE2; integrazione e rilasci<br />"
    "di Salvatore Raccampo, 9H1SR (elisir80); tabelle verificate su ft8_lib di Karlis Goba, YL3JG (MIT).<br />"
    "Adattamento a NBMODES (scelta AVX2/SSE2, innesto nel decoder multithread, controllo AP): IC8TEM. GPLv3<br />"
    "Fase tardiva FT8/FT4: programma jt9 di Decodium 4.0 Core Shannon (commit 94c6f44) &mdash; Martino Merola, IU8LMC,<br />"
    "GPLv3, eseguito a parte nella cartella decodium (Qt6, Windows 10 o successivo); minima modifica per compilarlo: IC8TEM<br />"
    "MSHV &mdash; LZ2HV, GPLv3; MSHV-IC8TEM &mdash; IC8TEM, GPLv3<br />"
    "MadModem (algoritmo e routine DSP della correzione del drift) &mdash; Lucian-Ioan Papadopol, IZ6NNH, GPLv3;<br />"
    "grazie a IZ6NNH anche per la condivisione di idee<br />"
    "Funzioni di base e idee riprese dai port di Manoj Kumar R, VU2CPL "
    "(mshv-macos-port e jtdx-vu, GPLv3)<br />"
    "Hamlib &mdash; The Hamlib Group, LGPL 2.1 o successiva<br />"
    "ic7610ftdi (I/Q dell'IC-7610) &mdash; Christoph Berg, DF7CB, MIT<br />"
    "SDR: SDRplay, IC-7610, TCI I/Q ed ExtIO a 64 bit comandati da NBMODES-IC8TEM;<br />"
    "gli altri SDR tramite SDRangel (F4EXB, GPLv3), programma separato non incluso.<br />"
    "API SDRplay, driver FTDI D3XX e DLL ExtIO non sono inclusi: si installano dai costruttori.<br />"
    "Locatori: G7VRD; CALL3: WSJT-X Improved (DG2YCB), W7GJ, JTDX<br /><br />"
    // IC8TEM-Claude (6/12, IC8TEM: «nei ringraziamenti i beta tester ik0nht pierluigi, iz7nlj fabio, iu2slb davide»)
    "<b>Grazie ai beta tester</b><br />"
    "Pierluigi, IK0NHT &mdash; Fabio, IZ7NLJ &mdash; Davide, IU2SLB<br />"
    "e a tutti i radioamatori che provano le versioni di collaudo e mandano i loro registri.<br /><br />"
    "NBMODES-IC8TEM e WSJT-X sono distribuiti con la licenza<br />"
    "GNU General Public License versione 3 (GPL) <br /><br />"
    "<a href=" TO_STRING__ (PROJECT_HOMEPAGE) ">"
    "<img src=\":/icon_128x128.png\" /></a>"
    "<a href=\"https://www.gnu.org/licenses/gpl-3.0.txt\">"
    "<img src=\":/gpl-v3-logo.svg\" height=\"80\" /><br />"
    "https://www.gnu.org/licenses/gpl-3.0.txt</a>");
}

CAboutDlg::~CAboutDlg()
{
}
