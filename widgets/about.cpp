#include "about.h"

#include <QCoreApplication>
#include <QFrame>
#include <QGuiApplication>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QString>

#include "revision_utils.hpp"
#include "nbm_build_info.h"

#include "ui_about.h"
#include "widgets/NbmTheme.hpp"

// IC8TEM-Claude (10/12, voce 155, IC8TEM: «riconoscere tutti i pezzi di altri software presi, di modo che tutto quello
// che ho prodotto sia riconoscibile»): Crediti riscritti. Ogni pezzo preso da altri ha autore, programma e licenza;
// cio' che e' di IC8TEM e' detto a parte. Elenco completo, file per file: docs/PROVENIENZA.md.
// Testi in inglese con tr (contesto CAboutDlg: la classe non ha Q_OBJECT, quindi QCoreApplication::translate) e
// traduzione italiana in translations/wsjtx_it.ts; prima erano solo in italiano. Il testo e' diventato lungo:
// ora sta in un'area che scorre, alta al massimo l'85% dello schermo (PC vecchi a 768 righe).
CAboutDlg::CAboutDlg(QWidget *parent) :
  QDialog(parent),
  ui(new Ui::CAboutDlg)
{
  ui->setupUi(this);

  // l'etichetta va dentro un'area che scorre
  auto * scroll = new QScrollArea {this};
  scroll->setWidgetResizable (true);
  scroll->setFrameShape (QFrame::NoFrame);
  scroll->setHorizontalScrollBarPolicy (Qt::ScrollBarAlwaysOff);
  ui->horizontalLayout_2->removeWidget (ui->labelTxt);
  scroll->setWidget (ui->labelTxt);
  ui->horizontalLayout_2->addWidget (scroll);
  // tutta l'altezza al testo: senza, lo spaziatore verticale del .ui se ne prendeva meta' (foto della prova 11/12)
  ui->verticalLayout->setStretch (0, 1);
  ui->verticalLayout->removeItem (ui->verticalSpacer);
  delete ui->verticalSpacer;

  QString const br {"<br />"};
  QString text = "<h2>" + QString {"NBMODES-IC8TEM v"
                                     + QCoreApplication::applicationVersion ()
                                     + " " + display_revision ()}.simplified () + "</h2>"
    + QCoreApplication::translate ("CAboutDlg", "Narrow-band digital mode program for radio amateurs.") + br
    + "&copy; 2026 Costantino Cerrotta, IC8TEM &mdash; GPLv3" + br + br
    + QCoreApplication::translate ("CAboutDlg", "Build: commit %1, branch %2, %3, build %4")
        .arg (QStringLiteral (NBM_BUILD_SHORT), QStringLiteral (NBM_BUILD_BRANCH), QStringLiteral (NBM_BUILD_DATE),
              QStringLiteral (NBM_BUILD_KIND))
    + QString {NBM_BUILD_CI_RUN[0] ? QStringLiteral (", CI #%1").arg (NBM_BUILD_CI_RUN) : QString {}}
    + br + br

    + "<b>" + QCoreApplication::translate ("CAboutDlg", "Based on WSJT-X 3.3.0-beta8") + "</b> &mdash; "
    + QCoreApplication::translate ("CAboutDlg", "version modified by IC8TEM since 26/11/2026.") + br
    + QCoreApplication::translate ("CAboutDlg", "It is not the official WSJT-X: report problems to IC8TEM, not to the WSJT Development Team.") + br
    + QCoreApplication::translate ("CAboutDlg", "WSJT-X&trade; is a trademark of the WSJT Development Team.") + br + br
    + "WSJT-X&trade; &copy; 2001-2026 by Joe Taylor, K1JT, Bill Somerville, G4WJS, <br />"
      "Steve Franke, K9AN, Nico Palermo, IV3NWV, <br />"
      "Uwe Risse, DG2YCB, Brian Moran, N9ADG, <br />"
      "Roger Rehr, W3SZ, John Nelson, G4KLA, <br />"
      "Charlie Suckling, DL3WDG, Terrell Deppe, KJ5HST,<br />"
      "and David Christle, KD0BTO; contributions from AC6SL, AE4JY,<br />"
      "DF2ET, DJ0OT, DL3WDG, EA4AC, G4KLA, IW3RAB, JA7UDE,<br />"
      "K3WYC, KA1GT, KA6MAL, KA9Q, KB1ZMX, KD6EKQ, KG4IYS, KI7MT,<br />"
      "KK1D, ND0B, PY1ZRJ, PY2SDR, VE1SKY, VK3ACF, VK4BDJ,<br />"
      "VK7MO, VR2UPU, W3DJS, W4TI, W4TV, and W9MDB." + br
    + QCoreApplication::translate ("CAboutDlg", "FT8 and FT4 protocols, with the LDPC(174,91) code, the CRC-14 and the BP+OSD decoder: Steve Franke, K9AN,"
         " Bill Somerville, G4WJS, and Joe Taylor, K1JT (QEX, July/August 2020).")
    // IC8TEM-Claude (12/12, IC8TEM: «produci medesime informazioni per tutti gli altri modi digitali»): per ogni modo chi
    // ha fatto protocollo, codice e decoder; fonti nella tabella di docs/PROVENIENZA.md (punto 1.1).
    + br + QCoreApplication::translate ("CAboutDlg", "JT65 (2003): Joe Taylor, K1JT (QEX, September/October 2005), Reed-Solomon (63,12) code; Franke-Taylor "
         "soft-decision decoder by Steve Franke, K9AN, and K1JT (QEX, May/June 2016), built on the Berlekamp-Massey "
         "decoder of Phil Karn, KA9Q.")
    + br + QCoreApplication::translate ("CAboutDlg", "JT4 (2007), WSPR (2008) and JT9 (2012): K1JT; convolutional code K=32, r=1/2 and Fano sequential decoder "
         "of Phil Karn, KA9Q; WSPR decoder (wsprd) largely by K9AN.")
    + br + QCoreApplication::translate ("CAboutDlg", "Q65 (2021, after QRA64 of 2016): K1JT, G4WJS, K9AN and Nico Palermo, IV3NWV; Q-ary repeat-accumulate "
         "(QRA) codes and their decoder by IV3NWV.")
    + br + QCoreApplication::translate ("CAboutDlg", "FST4 and FST4W (2020): K9AN, G4WJS and K1JT; LDPC (240,101) and (240,74) codes and BP+OSD decoder by "
         "K9AN.")
    + br + QCoreApplication::translate ("CAboutDlg", "MSK144 (2016): K9AN and K1JT (QEX, September/October 2017); LDPC (128,90) code by K9AN, LDPC (32,16) code of "
         "the short messages (MSK40) by K9AN and K1JT, belief-propagation decoder by K9AN.")
    + br + QCoreApplication::translate ("CAboutDlg", "SuperFox (2024): K1JT and K9AN; Q-ary polar code (127,50) and its decoder by Nico Palermo, IV3NWV.")
    + br + QCoreApplication::translate ("CAboutDlg", "Echo (measurement of your own lunar echoes): K1JT (QEX, September/October 2016); extended in WSJT-X 2.6 "
         "by KA1GT, DL3WDG and K1JT.")
    + br + QCoreApplication::translate ("CAboutDlg", "Meteor scatter: FSK441 (2001), JT6M (2003), JTMS and ISCAT (2010) by K1JT (WSJT), without FEC; FSK315 "
         "(2015), FSK441 at 315 baud for 10 m, by ND0B; MSKMS: first version of MSK144 (LDPC (128,80) code of K9AN "
         "and K1JT) with meteor-scatter reports in dB, from MSHV. Decoders of these modes rewritten in C++ by "
         "Hrisimir Hristov, LZ2HV (MSHV).")
    + br + QCoreApplication::translate ("CAboutDlg", "PI4 (beacons): Bo Hansen, OZ2M (Next Generation Beacons), sync vector by Klaus, DJ5HG; convolutional code "
         "of JT4 with the Fano decoder of KA9Q; decoder rewritten in C++ by LZ2HV (MSHV).")
    + br + QCoreApplication::translate ("CAboutDlg", "FT2 (2026): Martino Merola, IU8LMC (ARI Caserta), with the LDPC(174,91) code of FT8/FT4; decoder "
         "rewritten in C++ by LZ2HV (MSHV).")
    + br + br

    // pezzi presi da altri programmi: autore, programma, licenza, cosa ha fatto IC8TEM
    + "<b>" + QCoreApplication::translate ("CAboutDlg", "Code and ideas from other programs, with their authors and licences") + "</b>" + br
    + QCoreApplication::translate ("CAboutDlg", "JTDX &mdash; UA3DJY, ES1JA and the JTDX team, GPLv3: multithreaded FT8 decoder (ft8var),"
         " colours, filters and auto-sequencing rules.") + br
    + QCoreApplication::translate ("CAboutDlg", "Interface translations (fr, pt, pt-BR, sv, tr, et, hr, lv and part of the others) by the JTDX 2.2.160-rc9"
         " translators, GPLv3.") + br
    + QCoreApplication::translate ("CAboutDlg", "MSHV &mdash; Hrisimir Hristov, LZ2HV, GPLv3 (folder mshv/): meteor scatter modes JTMS, FSK441, FSK315, ISCAT,"
         " JT6M, MS display, noise blanker, FT8/FT4 decoder for the SDR channels, Multi Answer idea and limits.") + br
    + QCoreApplication::translate ("CAboutDlg", "MSHV-IC8TEM &mdash; IC8TEM, GPLv3.") + br
    // IC8TEM-Claude (23/12, voce 757): superldpc e il jt9 della fase tardiva non ci sono piu'; restano le idee (voci 230-237)
    + QCoreApplication::translate ("CAboutDlg", "Decodium 4.0 Core Shannon &mdash; Martino Merola, IU8LMC, and Salvatore Raccampo, 9H1SR, GPLv3:"
         " ideas, rewritten for NBMODES.") + br
    + QCoreApplication::translate ("CAboutDlg", "MadModem &mdash; Lucian-Ioan Papadopol, IZ6NNH, GPLv3: algorithm and DSP routines of the FT8/FT4 drift"
         " recovery; thanks to IZ6NNH also for sharing ideas.") + br
    + QCoreApplication::translate ("CAboutDlg", "WSJT-Z &mdash; SQ9FVE and contributors, GPLv3: ideas of the W&amp;P+ Hunt (Pounce, priority queue, Auto CQ,"
         " Auto Answer, Auto Call Next), rewritten for NBMODES.") + br
    // IC8TEM-Claude (17/12, IC8TEM: «w&p preso da idee di wsjt-z e f5ukw»)
    + QCoreApplication::translate ("CAboutDlg", "W&amp;P+ Hunt: ideas also from") + " F5UKW." + br
    + QCoreApplication::translate ("CAboutDlg", "Ports by Manoj Kumar R, VU2CPL (mshv-macos-port and jtdx-vu, GPLv3): basic functions and ideas.") + br
    + QCoreApplication::translate ("CAboutDlg", "ic7610ftdi (IC-7610 I/Q) &mdash; Christoph Berg, DF7CB, MIT: protocol.") + br
    + QCoreApplication::translate ("CAboutDlg", "Icom network protocol as documented by wfview (W6EL, M0VSE and contributors, GPLv3) and kappanhang"
         " (HA2NON, MIT); no code copied.") + br
    + QCoreApplication::translate ("CAboutDlg", "MSK144 noise tools (MSHV-IC8TEM): linear prediction blanker ported from alt_noise_blanking() of the UHSDR"
         " firmware by Michael Wild, DL2FW (GPLv3); impulse blanker after NB2 of WDSP (Warren Pratt, NR0V, GPLv2 or later).")
    + br
    + QCoreApplication::translate ("CAboutDlg", "Signal filters (Signal row), code written for NBMODES: NB2 follows the NB2 noise blanker of WDSP"
         " (Warren Pratt, NR0V, GPLv2 or later), with the \"with and without\" second pass from MSHV-IC8TEM (IC8TEM, on MSHV by LZ2HV)"
         " and the optional linear prediction repair as in the UHSDR blanker (Michael Wild, DL2FW, GPLv3); ZAP follows the ZAP of the old WSJT"
         " (Joe Taylor, K1JT, and the WSJT Development Group).") + br
    + QCoreApplication::translate ("CAboutDlg", "Ideas rewritten without copying code: SDR noise blanker in the spirit of Linrad (Leif Asbrink, SM5BSZ); FSK441 weak-ping summing from"
         " FSK441-PLUS (GW4WND, MIT); Club Log sending rules from Club Log Universal Listener (IK2JUB, MIT).") + br
    + QCoreApplication::translate ("CAboutDlg", "Ideas from JTSkimmer (Alex Shovkoplyas, VE3NEA, GPLv3) rewritten in C++ without copying code: pause of the SDR decodes during TX, ppm correction, blanker threshold, colours and alerts of the wide band, DX cluster/UDP outputs, I/Q output for QMAP/MAP65.") + br + br

    + "<b>" + QCoreApplication::translate ("CAboutDlg", "Libraries, data and services") + "</b>" + br
    + QCoreApplication::translate ("CAboutDlg", "Qt &mdash; The Qt Company, LGPLv3; Hamlib &mdash; The Hamlib Group, LGPL 2.1 or later;"
         " FFTW &mdash; M. Frigo and S. G. Johnson, GPLv2 or later; Boost &mdash; Boost Software License 1.0;"
         " QCustomPlot &mdash; Emanuel Eichhammer, GPLv3; QDarkStyleSheet &mdash; Colin Duquesnoy, MIT (images CC BY 4.0);"
         " Inter fonts &mdash; The Inter Project Authors (Rasmus Andersson), SIL Open Font License 1.1; Qt translations (qtbase), LGPLv3.") + br
    + QCoreApplication::translate ("CAboutDlg", "SDR: SDRplay, IC-7610, TCI I/Q and ExtIO (32 or 64-bit DLLs) controlled by NBMODES-IC8TEM; the other SDRs through"
         " SDRangel (F4EXB, GPLv3), a separate program not included. SDRplay API, FTDI D3XX driver and ExtIO DLLs"
         " are not included: they are installed from their makers.") + br
    + QCoreApplication::translate ("CAboutDlg", "Data: cty.dat &mdash; AD1C; CALL3.TXT &mdash; WSJT-X Improved (DG2YCB), W7GJ, JTDX; ALLCALL7.TXT and"
         " state_data.bin &mdash; JTDX; grid locators &mdash; G7VRD;"
         " LoTW users &mdash; ARRL.") + br
    + QCoreApplication::translate ("CAboutDlg", "Online services (used, not included): PSKReporter (N1DQ), Club Log, QRZ.com, HamQTH, DX Summit, DM4X cluster"
         " and other DX clusters, ON4KST chat, LoTW (ARRL), eQSL, aircraft data from adsb.fi and OpenSky.")
    + " <a href=\"https://adsb.fi/\">https://adsb.fi</a>" + br + br   // 24/12: citazione col collegamento, chiesta da adsb.fi

    // cio' che e' di IC8TEM
    + "<b>" + QCoreApplication::translate ("CAboutDlg", "Work of IC8TEM") + "</b>" + br
    + QCoreApplication::translate ("CAboutDlg", "Everything else is by IC8TEM (code written with the help of Claude, Anthropic): among others Multi Answer"
         " with simultaneous slots, late phase, W&amp;P+ Hunt, views and layouts, filters, TCI, themes, SDR reception,"
         " FT8 Activity, automatic Hound, call arming. In the source, IC8TEM's parts are marked NBMODES-IC8TEM or"
         " IC8TEM; the file-by-file list is in docs/PROVENIENZA.md.") + br + br

    // IC8TEM-Claude (6/12, IC8TEM: «nei ringraziamenti i beta tester ik0nht pierluigi, iz7nlj fabio, iu2slb davide»)
    // IC8TEM-Claude (12/12, IC8TEM: «tutti i nominativi radioamatoriali che cito in queste sessioni vanno iscritti come tester,
    // e ringraziare. in modo speciale ik0nht ik7fpv iw2dni iz7nlj»; «il call dk5ewq va corretto in dk5ew»): elenco raccolto
    // dai messaggi di IC8TEM e dai documenti, con verifica (esclusi autori, nominativi di esempio e stazioni sentite in aria)
    // IC8TEM-Claude (voce 417, 14-15/12): IK0CHU, IK3BNO, IK5AEQ, IZ0BTV, IK3JLT; elenco con ruoli e voci in docs/COLLABORATORI.md
    // IC8TEM-Claude (16/12, IC8TEM: «aggiorna l'elenco dei ringraziamenti»): IZ7AUH (voce 431), IT9RWB (voce 437)
    // IC8TEM-Claude (16/12, voce 448, IC8TEM: «poi va nei ringraziamenti»): Maurizio, IU1MJS (QRG senza CAT)
    // IC8TEM-Claude (16/12, voce 450, IC8TEM: «ricerca»): IV3DXW, proposta di combinare più ricevitori (studio)
    // IC8TEM-Claude (16/12, voce 449): Paolo, IW1ACL (tendina delle schede audio su Linux Mint)
    // IC8TEM-Claude (16/12, voce 455, IC8TEM: «a prescindere da possibili errori, inserisci nei ringraziamenti anche fabrizio
    // iz1dnq»): Fabrizio, IZ1DNQ (TX nella sotto-banda CW con HRD e «Fake It»)
    // IC8TEM-Claude (17/12, IC8TEM: «IK0LYL GAETANO, IU6PPX CRISTIAN, IW2DNI JOHAN», «iu2slb davide», «lui è pierluigi, ex iu0dhv»):
    // nomi aggiunti ai nominativi già presenti; Gaetano, IK0LYL nuovo (voci 479 e 481); poi «carmelo it9rwb, claudio iu8ryq,
    // gianni iu8mhg, emiliano ik3bno, mauro ik0chu, simona iu5hiu (anche per i programmi su linux), erwin dk5ew, davide iw1dqs,
    // tamata iu1tkt (poi «iu1tkt tamara»), giuseppe it9ftp, luca ik5aeq, simone iz0btv, francesco iz7auh, angelo ik3jlt»: Gianni, IU8MHG nuovo
    // IC8TEM-Claude (19/12, IC8TEM: «la richiesta delle impostazioni sul server tci è richiesta da stefano ik2jug, che va nei
    // ringraziamenti», «non dimenticare nei ringraziamenti anche salvo it9svj»): Stefano, IK2JUG (voce 525); Salvo, IT9SVJ (voce 527, ALC); Oreste, IZ8EDJ (voce 529)
    // IC8TEM-Claude (20/12, voce 544, IC8TEM: «iz5mmt i2sva richiesta inserimento jtty», poi «Sì, riaccendilo»): IZ5MMT e
    // I2SVA (nomi non ancora noti: solo il nominativo)
    // IC8TEM-Claude (20/12, voce 545): Rick, DV6YDG (chiusura su Mac Apple Silicon, pila dei thread, rapporto di crash)
    // IC8TEM-Claude (22/12, voce 650, IC8TEM: «la reintroduzione dei profili per impostazioni radio e audio le attribuisci a
    // Luca IZ5MMT e Maurizio IU1MJS, che scriverai nei ringraziamenti»): di IZ5MMT ora si sa il nome, Luca; IU1MJS c'era gia' (voce 448)
    // IC8TEM-Claude (22/12, voce 556): Carlo, IZ1KGY (Test CAT lento) e Massimo, I5MZY (riflessione sugli aerei, MSK144 su un PC con Q8200 e Windows 7)
    // IC8TEM-Claude (22/12, voci 655-658, IC8TEM: «il commit dei bottoni lo assegni a CE3SX»): Felipe, CE3SX (pulsante Pulisci DX, pillole delle
    // bande, cascata, Tx1 saltato)
    // IC8TEM-Claude (25/12, voce 782, IC8TEM: «ringraziamenti a ik6bfh paolino»): Paolino, IK6BFH (tabella di chi ci riceve)
    // IC8TEM-Claude (28/12, voci 793-794): IK4ICZ (modo accanto alla banda nella vista JTDX, Ricercati in grassetto e in Frequenza RX)
    // IC8TEM-Claude (28/12, voce 803): Steffen, DD0VF (filtro dei paesi e stazioni che chiamano il DX appena lavorato)
    // IC8TEM-Claude (30/12, voce 848): Mario, IC8AIK (scala della cascata in alto)
    // IC8TEM-Claude (28/12, voce 804, IC8TEM: «attribuisci a IZ8ESX Davide»): Davide, IZ8ESX (Caccia W&P+ su stati USA e quadrati)
    // IC8TEM-Claude (29/12, voce 826, IC8TEM: «RINGRAZIAMENTI A IK0XBX FRANCESCO»): capitolo e scheda sull'IC-7610 come SDR
    + "<b>" + QCoreApplication::translate ("CAboutDlg", "Thanks to the beta testers") + "</b>" + br
    + QCoreApplication::translate ("CAboutDlg", "Special thanks to:") + " "
    + "Pierluigi, IK0NHT (ex IU0DHV) &mdash; Giuseppe, IK7FPV &mdash; Johan, IW2DNI &mdash; Fabio, IZ7NLJ" + br
    + QCoreApplication::translate ("CAboutDlg", "Testers:") + " "
    + "Davide, IU2SLB &middot; Erwin, DK5EW &middot; Davide, IW1DQS &middot; Tamara, IU1TKT &middot; Ivan, IZ0JNY &middot; Cristian, IU6PPX &middot; Giuseppe, IT9FTP &middot; "
      "Luigi, IZ8DSX &middot; Simona, IU5HIU &middot; Giacobbe, IC8FAX &middot; Claudio, IU8RYQ &middot; Mario, IU1DOF &middot; Mauro, IK0CHU &middot; "
      "Emiliano, IK3BNO &middot; Luca, IK5AEQ &middot; Simone, IZ0BTV &middot; Angelo, IK3JLT &middot; Francesco, IZ7AUH &middot; Carmelo, IT9RWB &middot; Maurizio, IU1MJS &middot; Claudio, IV3DXW &middot; Paolo, IW1ACL &middot; Fabrizio, IZ1DNQ &middot; Gaetano, IK0LYL &middot; Gianni, IU8MHG &middot; Stefano, IK2JUG &middot; Salvo, IT9SVJ &middot; Oreste, IZ8EDJ &middot; Luca, IZ5MMT &middot; I2SVA &middot; Rick, DV6YDG &middot; Carlo, IZ1KGY &middot; Massimo, I5MZY &middot; Felipe, CE3SX &middot; Paolino, IK6BFH &middot; IK4ICZ &middot; Steffen, DD0VF &middot; Davide, IZ8ESX &middot; Francesco, IK0XBX &middot; Andrea, IW0QOX &middot; Mario, IC8AIK" + br
    // IC8TEM-Claude (16/12, voce 443): PA1HD, idee del suo WSJT-X per il QO-100 (rifatte da capo, nessuna riga copiata)
    + QCoreApplication::translate ("CAboutDlg", "Ideas for QO-100 (RX frequency in the log, TX frequency in the Log QSO window):") + " PA1HD" + br
    // IC8TEM-Claude (29/12, voce 818): stessa scritta del titolo della finestra, gia' tradotta
    + QCoreApplication::translate ("nbm::qsocount::Window", "QSO and grid counter") + ": PA1HD" + br
    // IC8TEM-Claude (17/12, IC8TEM: «multi answer slot è una idea uguale a quella di hristo lz2hv, scrivilo nei ringraziamenti e sul manuale»)
    + QCoreApplication::translate ("CAboutDlg", "Multi Answer with simultaneous slots: the same idea as") + " Hristo, LZ2HV (MSHV)" + br
    + QCoreApplication::translate ("CAboutDlg", "and to all the radio amateurs who try the test versions and send their logs.") + br + br
    + QCoreApplication::translate ("CAboutDlg", "NBMODES-IC8TEM and WSJT-X are distributed under the") + br
    + QCoreApplication::translate ("CAboutDlg", "GNU General Public License version 3 (GPL)") + br + br
    + "<a href=" TO_STRING__ (PROJECT_HOMEPAGE) ">"
      "<img src=\":/icon_128x128.png\" /></a>"
      "<a href=\"https://www.gnu.org/licenses/gpl-3.0.txt\">"
      "<img src=\":/gpl-v3-logo.svg\" height=\"80\" /><br />"
      "https://www.gnu.org/licenses/gpl-3.0.txt</a>";
  ui->labelTxt->setText (nbm::themeLinks (text));

  // larghezza fissa con a capo automatico (le righe dei Crediti sono lunghe: senza a capo la finestra sarebbe larga
  // migliaia di pixel); altezza quella del testo, ma al massimo l'85% dello schermo
  int const textW = 640;
  ui->labelTxt->setWordWrap (true);
  ui->labelTxt->setFixedWidth (textW);
  scroll->setMinimumWidth (textW + scroll->verticalScrollBar ()->sizeHint ().width () + 8);
  int maxH = 700;
  if (auto const * scr = parent && parent->screen () ? parent->screen () : QGuiApplication::primaryScreen ())
    maxH = int (scr->availableGeometry ().height () * 0.85);
  int const wantH = ui->labelTxt->heightForWidth (textW) + 90;
  resize (sizeHint ().width (), qMin (wantH, maxH));
}

CAboutDlg::~CAboutDlg()
{
}
