#include "NbmTheme.hpp"

#include <QApplication>
#include <QCoreApplication>
#include <QColor>
#include <QFontDatabase>
#include <QHash>
#include <QRegularExpression>
#include <QStyle>
#include <QGuiApplication>
#include <QScreen>
#include <QStandardPaths>   // voce 554: isTestModeEnabled

namespace
{
  // Colori presi dai bozzetti (Main.dc / Colori.dc), stessi nomi di variabile
  QHash<QString, QString> const& themes ()
  {
    static QHash<QString, QString> const t {
      {"Chiaro", "back:#F0F0F0;panel:#FFFFFF;card:#FFFFFF;head:#E6E8F0;border:#D5DCEA;fore:#000000;fore2:#1B2430;muted:#6D6D6D;bar:#1E293B;barborder:#2C384F;barfore:#E2E8F0;barmuted:#94A3B8;barbtn:#475569;accent:#1F6FD1;accentfore:#FFFFFF;accentsoft:#EBF5FF;pill:#FFFFFF;pillfore:#2554A0;pillborder:#D5DCEA;green:#139650;orange:#D97B00;warnbg:#FFF5DC;dcstd:#000000"},
      {"Notte", "back:#0B1220;panel:#121B2E;card:#121B2E;head:#1A2640;border:#24314F;fore:#DBE4F5;fore2:#C3CEE3;muted:#7F8DB0;bar:#060B16;barborder:#24314F;barfore:#DBE4F5;barmuted:#7F8DB0;barbtn:#2E4870;accent:#5FA8FF;accentfore:#0B1220;accentsoft:#162846;pill:#1C2842;pillfore:#DBE4F5;pillborder:#24314F;green:#3DDC84;orange:#FFB340;warnbg:#4A3A1A;dcstd:#DBE4F5"},
      {"Nero", "back:#000000;panel:#121212;card:#121212;head:#222222;border:#343434;fore:#EBEBEB;fore2:#D0D0D0;muted:#8C8C8C;bar:#0C0C0C;barborder:#343434;barfore:#EBEBEB;barmuted:#8C8C8C;barbtn:#444444;accent:#50B4FF;accentfore:#000000;accentsoft:#0E1E38;pill:#202020;pillfore:#EBEBEB;pillborder:#343434;green:#3CEB82;orange:#FFAA28;warnbg:#46340E;dcstd:#EBEBEB"},
      {"Pastello azzurro", "back:#D3E6F9;panel:#F6FAFE;card:#F0F7FD;head:#C0DBF6;border:#C7E0F8;fore:#000000;fore2:#1B2430;muted:#5E6670;bar:#1E293B;barborder:#2C384F;barfore:#E2E8F0;barmuted:#94A3B8;barbtn:#475569;accent:#1F6FD1;accentfore:#FFFFFF;accentsoft:#E9F2FC;pill:#F0F7FD;pillfore:#2554A0;pillborder:#C7E0F8;green:#139650;orange:#D97B00;warnbg:#FFF5DC;dcstd:#000000"},
      // IC8TEM-Claude (8/12, IC8TEM: «da quella schermata campiona il colore di sfondo», WSJT-Z «Call Info»; scelta «Nuovo
      // tema Malva»): fondo #D8BAD2 campionato dalla schermata, il resto come «Pastello azzurro» nelle tinte del malva
      {"Malva", "back:#D8BAD2;panel:#FBF7FA;card:#F6EEF4;head:#CBA6C4;border:#DCC5D7;fore:#000000;fore2:#2A1F28;muted:#66575F;bar:#1E293B;barborder:#2C384F;barfore:#E2E8F0;barmuted:#94A3B8;barbtn:#475569;accent:#8A3F86;accentfore:#FFFFFF;accentsoft:#F3E6F1;pill:#F6EEF4;pillfore:#6E2F6B;pillborder:#DCC5D7;green:#139650;orange:#D97B00;warnbg:#FFF5DC;dcstd:#000000"},
      {"Scia meteorica", "back:#161230;panel:#1C1740;card:#1C1740;head:#221C47;border:#3A3270;fore:#EEEBFA;fore2:#D9D4F0;muted:#B3ADD6;bar:#0E0B22;barborder:#3A3270;barfore:#EEEBFA;barmuted:#B3ADD6;barbtn:#3A3270;accent:#38BDF8;accentfore:#0E0B22;accentsoft:#0B2233;pill:#2B2160;pillfore:#EEEBFA;pillborder:#3A3270;green:#86EFAC;orange:#FB923C;warnbg:#3A2312;dcstd:#EEEBFA"},
      // IC8TEM-Claude (31/12, voce 864, IC8TEM: «un nuovo bozzetto lo potrei prendere in considerazione», poi «INIZIA 864»): alto
      // contrasto, per chi vede poco e per il sole sullo schermo. Testo pieno su fondo pieno, bordi pieni, comando acceso giallo
      // sul nero e blu scuro sul bianco. Bordi da 1 px come gli altri temi: le misure delle viste non cambiano
      {"Alto contrasto nero", "back:#000000;panel:#000000;card:#000000;head:#1A1A1A;border:#FFFFFF;fore:#FFFFFF;fore2:#FFFFFF;muted:#D0D0D0;bar:#000000;barborder:#808080;barfore:#FFFFFF;barmuted:#D0D0D0;barbtn:#6A6A6A;accent:#FFD500;accentfore:#000000;accentsoft:#332B00;pill:#000000;pillfore:#FFFFFF;pillborder:#FFFFFF;green:#5CFF8F;orange:#FFB000;warnbg:#4A3800;dcstd:#FFFFFF"},
      {"Alto contrasto bianco", "back:#FFFFFF;panel:#FFFFFF;card:#FFFFFF;head:#E6E6E6;border:#000000;fore:#000000;fore2:#000000;muted:#404040;bar:#000000;barborder:#000000;barfore:#FFFFFF;barmuted:#E0E0E0;barbtn:#595959;accent:#00308F;accentfore:#FFFFFF;accentsoft:#DCE6FF;pill:#FFFFFF;pillfore:#000000;pillborder:#000000;green:#005A1E;orange:#8A3B00;warnbg:#FFF0B0;dcstd:#000000"}
    };
    return t;
  }

  QHash<QString, QString> vars (QString const& name)
  {
    QHash<QString, QString> v;
    for (auto const& kv : themes ().value (name).split (';', Qt::SkipEmptyParts))
      {
        auto const i = kv.indexOf (':');
        if (i > 0) v.insert (kv.left (i), kv.mid (i + 1));
      }
    // IC8TEM-Claude (1/1/2027, foto della 1.19): righe alterne delle tabelle. Senza, Qt metteva il suo grigio chiaro anche nei temi
    // scuri: nell'elenco delle frequenze una riga su due era bianca su bianco
    if (!v.isEmpty ()) v.insert ("alt", QColor {v.value ("panel")}.lightness () < 128 ? v.value ("head") : QStringLiteral ("#F5F5F5"));
    return v;
  }

  char const * const kBegin = "/*NBM-THEME-BEGIN*/";
  char const * const kEnd = "/*NBM-THEME-END*/";

  // Il blocco agisce solo sulle superfici e sui controlli comuni; i pulsanti con colori di stato
  // (Abilita TX, Halt, Tune...) hanno un loro foglio di stile per widget e restano come in WSJT-X.
  // IC8TEM-Claude (23/12, voce 719): «QMainWindow > QWidget» vince su «QStatusBar», e nella vista JTDX i messaggi della barra (anche
  // «TX non partita») uscivano neri su blu scuro: la barra della finestra principale ha una regola sua
  char const * const kTemplate = R"QSS(
QMainWindow, QDialog, QWidget[nbmWindow="true"] { background-color: @back@; }
QWidget[nbmWindow="true"] { color: @fore@; }
QMainWindow#MainWindow { background-color: @barborder@; }
QMainWindow#MainWindow > QWidget#centralWidget { background-color: @back@; }
QMainWindow > QWidget, QDialog > QWidget { color: @fore@; }
QLabel, QCheckBox, QRadioButton, QGroupBox { color: @fore@; }
SignalMeter QWidget { color: @fore@; }
QGroupBox { border: 1px solid @border@; border-radius: 6px; margin-top: 8px; padding-top: 6px; }
QGroupBox::title { subcontrol-origin: margin; left: 8px; padding: 0 4px; color: @fore2@; }
QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QDateTimeEdit, QTextEdit, QPlainTextEdit, QTextBrowser, QListView, QTreeView, QTableView {
  background-color: @panel@; color: @fore@; border: 1px solid @pillborder@; border-radius: 4px;
  selection-background-color: @accent@; selection-color: @accentfore@; }
QListView, QTreeView, QTableView { alternate-background-color: @alt@; }
QLabel#save_path_display_label, QLabel#azel_path_display_label { background-color: @panel@; border: 1px solid @pillborder@; border-radius: 4px; padding: 0 4px; }
QComboBox QAbstractItemView { background-color: @panel@; color: @fore@; }
QHeaderView { background-color: @head@; }
QHeaderView::section { background-color: @head@; color: @fore2@; border: 0; border-right: 1px solid @border@; padding: 3px 6px; }
QPushButton { background-color: @pill@; color: @fore@; border: 1px solid @pillborder@; border-radius: 5px; padding: 3px 9px; }
QPushButton:hover { border-color: @accent@; }
QPushButton:disabled { color: @muted@; }
QTabWidget::pane { border: 1px solid @border@; border-radius: 6px; }
QTabBar::tab { background: @head@; color: @fore2@; padding: 5px 12px; border: 1px solid @border@; border-bottom: 0; border-top-left-radius: 5px; border-top-right-radius: 5px; }
QTabBar::tab:selected { background: @panel@; color: @fore@; }
QMenuBar { background-color: @bar@; color: @barfore@; }
QMenuBar::item { background: transparent; padding: 4px 10px; }
QMenuBar::item:selected { background: @barbtn@; }
QMenu { background-color: @panel@; color: @fore@; border: 1px solid @border@; }
QMenu::item:selected { background-color: @accent@; color: @accentfore@; }
QStatusBar { background-color: @bar@; color: @barmuted@; }
QMainWindow > QStatusBar { color: @barfore@; }
QStatusBar QLabel { color: @barfore@; }
QToolTip { background-color: @panel@; color: @fore@; border: 1px solid @border@; }
QSplitter::handle { background-color: @border@; }
QScrollBar:vertical, QScrollBar:horizontal { background: @back@; }
QScrollBar::handle { background: @pillborder@; border-radius: 4px; }
DisplayText { background-color: @panel@; color: @dcstd@; border: 1px solid @border@; border-top: 0; border-top-left-radius: 0; border-top-right-radius: 0; border-bottom-left-radius: 8px; border-bottom-right-radius: 8px; }
QWidget#nbmHeader { background-color: @bar@; border-bottom: 1px solid @barborder@; }
QWidget#nbmHeader QLabel { color: @barfore@; }
QWidget#nbmHeader QLabel#nbmSubtitle { color: @barmuted@; }
QWidget#nbmHeader QLabel#nbmTitle { font-size: 16pt; font-weight: 700; }
QWidget#nbmHeader QLabel#nbmHeaderTitleSmall { font-weight: 700; }
QLabel#lh_decodes_headings_label, QLabel#rh_decodes_headings_label { background-color: @head@; color: @fore2@; }
QWidget#nbmHeader QPushButton { background: transparent; color: @barfore@; border: 1px solid @barbtn@; border-radius: 6px; padding: 5px 12px; min-height: 22px; }
QWidget#nbmHeader QPushButton:hover { background: @barbtn@; }
/* voce 478: pillola del profilo, tendine Modo e Banda e «Stato» nella barra blu */
QWidget#nbmHeader QPushButton:checked { background: @barbtn@; }
QWidget#nbmHeader QPushButton::menu-indicator { image: none; width: 0px; }
/* IC8TEM-Claude (22/12, voce 657): "Linee e ora" basso come la tavolozza, se no cresce la riga dello Spettro dentro la vista MSHV */
QWidget#nbmHeader QPushButton#nbmSpectrumLook { padding: 1px 8px; min-height: 0px; max-height: 19px; }
QWidget#nbmHeader QComboBox { background: transparent; color: @barfore@; border: 1px solid @barbtn@; border-radius: 6px; padding: 1px 6px 1px 8px; min-height: 0px; max-height: 19px; }
QWidget#nbmHeader QComboBox:hover { background: @barbtn@; }
QWidget#nbmHeader QComboBox::drop-down { border: 0; width: 16px; }
QWidget#nbmHeader QComboBox QAbstractItemView { background: @panel@; color: @fore@; selection-background-color: @accent@; selection-color: @accentfore@; }
QWidget#nbmModeStrip, QWidget#nbmBandStrip { border-bottom: 1px solid @border@; }
QWidget#nbmModeStrip QLabel, QWidget#nbmBandStrip QLabel { color: @muted@; }
QPushButton[nbmPill="true"] { background: @pill@; color: @pillfore@; border: 1px solid @pillborder@; border-radius: 10px; padding: 3px 11px; min-height: 18px; }
QPushButton[nbmPill="true"]:checked { background: @accent@; color: @accentfore@; border: 1px solid @accent@; font-weight: 600; }
QPushButton[nbmPill="true"]:hover { border-color: @accent@; }
QPushButton[nbmSoon="true"]:disabled { background: transparent; color: @muted@; border: 1px dashed @pillborder@; }
QPushButton[nbmPill="true"][nbmLocked="true"] { background: transparent; color: @muted@; border: 1px dashed @pillborder@; }
QLabel#nbmStripHint, QLabel#nbmSpectrumHint { color: @muted@; }
QPushButton[nbmPill="true"][nbmHop="true"] { border-bottom: 3px solid #e8820c; }
QProgressBar#nbmCycleBar { background: @pill@; border: 0; border-radius: 3px; }
QWidget#nbmStationWindow QProgressBar { background: @pill@; border: 1px solid @muted@; }
QProgressBar#nbmCycleBar::chunk { background: @accent@; border-radius: 3px; }
QLabel#nbmCycleSlot { background: @pill@; border: 1px solid @pillborder@; border-radius: 5px; padding: 2px 3px; color: @fore@; font-size: 8pt; }
QLabel#nbmCycleSlot[nbmTx="true"] { background: #f0e800; color: #202000; border-color: #c8c000; }
QLabel#nbmCycleSlot[nbmNow="true"] { border: 2px solid @accent@; }
QLineEdit[nbmNext="true"] { border: 1px solid @accent@; background: @accentsoft@; }
/* voce 658 (CE3SX): Tx1 saltato si riconosce in ogni vista (nbm::tx1::show); fore2 perche' «saltato» (testo segnaposto) esce a
   meta' forza; se e' lo stesso il prossimo messaggio («Chiama con il locatore») resta il riquadro blu */
QPushButton#txb1[nbmSkipped="true"] { color: @muted@; }
QLineEdit#tx1[nbmSkipped="true"] { color: @fore2@; background: transparent; border: 1px dashed @muted@; }
QLineEdit#tx1[nbmSkipped="true"][nbmNext="true"] { border: 1px solid @accent@; background: @accentsoft@; }
QLabel#nbmBoxed { border: 1px solid @border@; border-radius: 4px; padding: 3px 8px; background: @card@; }
QPushButton#nbmHopCell { background: @card@; border: 1px solid @border@; border-radius: 0; padding: 0; color: white; min-width: 34px; }
QPushButton#nbmHopCell:checked { background: #1e6fd0; border-color: #1e6fd0; }
QMenuBar { background-color: @bar@; color: @barfore@; border-bottom: 1px solid @barborder@; }
QMenuBar::item { padding: 6px 10px; color: @barfore@; background: transparent; }
QMenuBar::item:selected { background: @barbtn@; }
QLabel[nbmSectionHead="true"] { background-color: @head@; color: @fore2@; font-weight: 600; padding: 6px 12px; }
QFrame#nbmCard { background-color: @card@; border: 1px solid @border@; border-radius: 8px; }
QFrame#nbmCard QLabel { background: transparent; }
/* IC8TEM-Claude (18/12, voce 498): tendina dei risultati della ricerca nel manuale (NbmManualWindow.cpp) */
QFrame#nbmManualResults { background-color: @panel@; border: 1px solid @border@; }
QFrame#nbmManualResults QLabel { background: transparent; color: @muted@; }
QLabel#nbmCardTitle { font-weight: 600; color: @fore@; }
/* IC8TEM-Claude (6/12): Display meteor scatter, finestra QWidget a se' con il fondo e i controlli del tema */
QWidget#nbmPingDisplay { background-color: @back@; color: @fore@; }
QWidget#nbmPingDisplay QCheckBox { spacing: 8px; min-height: 22px; }
QWidget#nbmPingDisplay QCheckBox::indicator { width: 16px; height: 16px; border: 1px solid @muted@; border-radius: 4px; background: @panel@; }
QWidget#nbmPingDisplay QCheckBox::indicator:hover { border-color: @accent@; }
QWidget#nbmPingDisplay QCheckBox::indicator:checked { background: @accent@; border-color: @accent@; image: url(:/nbm/style/check.png); }
QWidget#nbmPingDisplay QPushButton[nbmPill="true"] { min-height: 18px; padding: 3px 12px; border-radius: 11px; }
QWidget#nbmPingDisplay QPushButton:checked { background: @accent@; color: @accentfore@; border-color: @accent@; font-weight: 600; }
QLabel#nbmMuted { color: @muted@; }
QLabel#nbmSectionHead { background-color: @head@; color: @fore2@; font-weight: 600; padding: 6px 12px; border-top-left-radius: 8px; border-top-right-radius: 8px; }
QLabel#nbmBigFreq { font-family: "Courier New", "Liberation Mono", monospace; font-size: 22pt; font-weight: 700; color: @fore@; }
QLabel#nbmTrvBadge { background-color: @warnbg@; color: @orange@; border-radius: 4px; padding: 2px 7px; font-weight: 600; }
QLabel#nbmSoonNote { color: @muted@; font-style: italic; }
QWidget#nbmLegend { background-color: @bar@; border-top: 1px solid @barborder@; }
QWidget#nbmLegend QLabel { color: @barmuted@; }
/* voce 581: l'avviso breve copre la scritta che c'e' sotto; sulla barra del periodo e' trasparente */
QWidget#nbmLegend QLabel#nbmNotice { background-color: @bar@; color: @barfore@; }
QWidget#nbmCompactFoot QLabel#nbmNotice { background-color: @back@; color: @fore@; }
QProgressBar QLabel#nbmNotice { background: transparent; color: @fore@; }
/* voce 818: contatore dei QSO nello spazio vuoto della barra dei menu e della riga della compatta */
QMenuBar QLabel#nbmQsoCount { background: transparent; color: @barfore@; }
QWidget#nbmCompactFoot QLabel#nbmQsoCount { background: transparent; color: @muted@; }
/* IC8TEM-Claude (8/12, IC8TEM: «rimpicciolire i bottoni ... il bordo dei bottoni potrebbe essere piu' aderente al testo»; carattere Inter) */
/* IC8TEM-Claude (19/12, voce 530, IT9SVJ: «restringere ulteriormente i bottoni, quando si usa il carattere ms shell dig. ma in
   generale dovresti restringere i bottoni in tutte le gui»): nella finestra principale pulsanti e campi alti quanto il testo
   piu' 2 px sopra e sotto (min-height 16 px + 1+1 di margine + bordo = mai sotto 20 px, cliccabili sui PC vecchi), non piu' un
   minimo fisso di 22-24 px piu' 3-4 px di margine (32 px anche con MS Shell Dlg da 13 px); margini laterali 6 px (erano 8-14).
   Valori in px logici: a scala 125% e 150% crescono con lo schermo. Le finestre di dialogo restano come prima. */
QPushButton[nbmBig="true"] { min-height: 16px; padding: 1px 7px; border-radius: 5px; font-size: 10pt; }
QToolButton#nbmTuneMenu { min-height: 15px; min-width: 12px; padding: 0px 6px 0px 3px; border-radius: 5px; border: 1px solid @pillborder@; border-bottom: 1px solid @muted@; background: @pill@; }
QToolButton#nbmTuneMenu::menu-indicator { image: url(:/nbm/style/@chev@.png); subcontrol-position: center center; width: 10px; height: 10px; }
QPushButton#txb1, QPushButton#txb2, QPushButton#txb3, QPushButton#txb4, QPushButton#txb5, QPushButton#txb6 { min-height: 16px; padding: 1px 5px; }
QMainWindow QWidget#nbmJtdxTop QPushButton, QMainWindow QWidget#nbmJtdxFilters QPushButton { min-height: 16px; padding: 1px 6px; }
QWidget#nbmPanelHead { background-color: @head@; border: 1px solid @border@; border-bottom: 0; border-top-left-radius: 8px; border-top-right-radius: 8px; }
QWidget#nbmPanelHead QLabel { background: transparent; }
QLabel#nbmPanelTitle { color: @fore2@; font-weight: 600; }
QLabel#nbmPanelCols { color: @muted@; }
QToolButton#nbmPanelErase { color: @muted@; background: transparent; border: 1px solid @border@; border-radius: 5px; padding: 0px 8px; }
QToolButton#nbmPanelErase:hover { color: @accent@; border-color: @accent@; }
QPushButton[nbmFieldLabel="true"], QLabel[nbmFieldLabel="true"] { background: transparent; border: 0; color: @muted@; padding: 0; text-align: left; }
QWidget#nbmMoreBar { border-top: 1px solid @border@; }
QWidget#nbmMoreBar QLabel { color: @muted@; }
QFrame#nbmCmdLine { color: @border@; background: @border@; max-height: 1px; border: 0; }
QLabel#nbmErrorBanner { background-color: #FDE2E2; color: #8A0000; border: 1px solid #E05050; border-radius: 6px; padding: 6px 10px; font-weight: 600; }
QLabel#nbmSatStrip, QLabel#nbmFt4Strip { background-color: @card@; color: @fore@; border: 1px solid @accent@; border-radius: 6px; padding: 3px 10px; font-weight: 600; }
QLabel#nbmSatStrip[nbmWarn="true"] { background-color: @warnbg@; color: @orange@; border-color: @orange@; }
QPushButton[nbmBig="true"]:checked { background-color: @accent@; color: @accentfore@; border: 0; font-weight: 600; }
/* Stile YA-NEC (tema Fluent di Avalonia): campi alti e arrotondati, bordo blu quando aperti o attivi,
   caselle e tendine con i segni disegnati, schede piatte con la sottolineatura blu. Solo finestre di dialogo. */
QDialog QLineEdit, QMainWindow QLineEdit, QDialog QSpinBox, QMainWindow QSpinBox, QDialog QDoubleSpinBox, QMainWindow QDoubleSpinBox, QDialog QComboBox, QMainWindow QComboBox, QDialog QDateTimeEdit, QMainWindow QDateTimeEdit {
  min-height: 22px; padding: 2px 8px; border: 1px solid @pillborder@; border-bottom: 1px solid @muted@; border-radius: 4px; background-color: @panel@; }
QDialog QLineEdit:hover, QMainWindow QLineEdit:hover, QDialog QSpinBox:hover, QMainWindow QSpinBox:hover, QDialog QDoubleSpinBox:hover, QMainWindow QDoubleSpinBox:hover, QDialog QComboBox:hover, QMainWindow QComboBox:hover { background-color: @accentsoft@; }
QDialog QLineEdit:focus, QMainWindow QLineEdit:focus, QDialog QSpinBox:focus, QMainWindow QSpinBox:focus, QDialog QDoubleSpinBox:focus, QMainWindow QDoubleSpinBox:focus, QDialog QComboBox:focus, QMainWindow QComboBox:focus, QDialog QDateTimeEdit:focus, QMainWindow QDateTimeEdit:focus {
  border: 1px solid @pillborder@; border-bottom: 2px solid @accent@; }
QDialog QComboBox:on, QMainWindow QComboBox:on { border: 1px solid @accent@; border-bottom: 2px solid @accent@; }
QDialog QComboBox::drop-down, QMainWindow QComboBox::drop-down { subcontrol-origin: padding; subcontrol-position: center right; width: 24px; border: 0; }
QDialog QComboBox::down-arrow, QMainWindow QComboBox::down-arrow { image: url(:/nbm/style/@chev@.png); width: 10px; height: 10px; }
QDialog QComboBox QAbstractItemView, QMainWindow QComboBox QAbstractItemView { border: 1px solid @border@; border-radius: 6px; padding: 4px; outline: 0;
  selection-background-color: @accentsoft@; selection-color: @fore@; }
QDialog QComboBox QAbstractItemView::item, QMainWindow QComboBox QAbstractItemView::item { min-height: 26px; padding: 0 8px; border-radius: 4px; }
QDialog QSpinBox::up-button, QMainWindow QSpinBox::up-button, QDialog QDoubleSpinBox::up-button, QMainWindow QDoubleSpinBox::up-button, QDialog QSpinBox::down-button, QMainWindow QSpinBox::down-button, QDialog QDoubleSpinBox::down-button, QMainWindow QDoubleSpinBox::down-button { width: 18px; border: 0; }
QDialog QSpinBox::up-arrow, QMainWindow QSpinBox::up-arrow, QDialog QDoubleSpinBox::up-arrow, QMainWindow QDoubleSpinBox::up-arrow { image: url(:/nbm/style/@chev@-up.png); width: 8px; height: 8px; }
QDialog QSpinBox::down-arrow, QMainWindow QSpinBox::down-arrow, QDialog QDoubleSpinBox::down-arrow, QMainWindow QDoubleSpinBox::down-arrow { image: url(:/nbm/style/@chev@.png); width: 8px; height: 8px; }
QDialog QCheckBox, QMainWindow QCheckBox, QDialog QRadioButton, QMainWindow QRadioButton { spacing: 8px; min-height: 22px; }
QDialog QCheckBox::indicator, QMainWindow QCheckBox::indicator { width: 16px; height: 16px; border: 1px solid @muted@; border-radius: 4px; background: @panel@; }
QDialog QCheckBox::indicator:hover, QMainWindow QCheckBox::indicator:hover { border-color: @accent@; }
QDialog QCheckBox::indicator:checked, QMainWindow QCheckBox::indicator:checked { background: @accent@; border-color: @accent@; image: url(:/nbm/style/check.png); }
QDialog QCheckBox::indicator:disabled, QMainWindow QCheckBox::indicator:disabled { border-color: @pillborder@; background: transparent; }
QDialog QCheckBox::indicator:checked:disabled, QMainWindow QCheckBox::indicator:checked:disabled { border-color: @muted@; background: @muted@; image: url(:/nbm/style/check.png); }
QDialog QCheckBox:disabled, QMainWindow QCheckBox:disabled, QDialog QRadioButton:disabled, QDialog QLabel:disabled { color: @muted@; }
QDialog QRadioButton::indicator, QMainWindow QRadioButton::indicator { width: 16px; height: 16px; border: 1px solid @muted@; border-radius: 8px; background: @panel@; }
QDialog QRadioButton::indicator:checked, QMainWindow QRadioButton::indicator:checked { background: @accent@; border-color: @accent@; image: url(:/nbm/style/dot.png); }
QDialog QGroupBox { background-color: @card@; border: 1px solid @border@; border-radius: 8px; margin-top: 22px; padding: 10px 8px 8px 8px; font-weight: 600; }
QDialog QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; left: 10px; top: 2px; padding: 0 4px; color: @fore@; background: transparent; }
QDialog QScrollArea { background: transparent; border: 0; }
QDialog QAbstractScrollArea::corner { background: @back@; border: 0; }
QDialog QSizeGrip { image: none; background: transparent; width: 10px; height: 10px; }
QDialog Line, QDialog QFrame[frameShape="4"], QDialog QFrame[frameShape="5"] { color: @border@; background: transparent; border: 0; max-height: 1px; }
QDialog QScrollArea > QWidget#qt_scrollarea_viewport, QDialog QScrollArea > QWidget > QWidget, QDialog QTabWidget > QStackedWidget > QWidget { background-color: @back@; }
QDialog QGroupBox QWidget { font-weight: normal; }
QDialog QPushButton, QMainWindow QPushButton { min-height: 22px; padding: 4px 14px; border-radius: 4px; border: 1px solid @pillborder@; border-bottom: 1px solid @muted@; }
QDialog QPushButton:hover, QMainWindow QPushButton:hover { background-color: @accentsoft@; border-color: @accent@; }
QDialog QPushButton:pressed, QMainWindow QPushButton:pressed { background-color: @head@; }
QDialog QToolButton, QMainWindow QToolButton { min-height: 22px; padding: 4px 22px 4px 12px; border-radius: 4px; border: 1px solid @pillborder@; border-bottom: 1px solid @muted@; background-color: @pill@; color: @fore@; }
QDialog QToolButton:hover, QMainWindow QToolButton:hover { background-color: @accentsoft@; border-color: @accent@; }
QDialog QToolButton::menu-indicator, QMainWindow QToolButton::menu-indicator { image: url(:/nbm/style/@chev@.png); subcontrol-origin: padding; subcontrol-position: center right; right: 6px; width: 10px; height: 10px; }
QDialog QToolButton::menu-button, QMainWindow QToolButton::menu-button { border: 0; width: 18px; }
QDialog QPushButton::menu-indicator, QMainWindow QPushButton::menu-indicator { image: url(:/nbm/style/@chev@.png); subcontrol-origin: padding; subcontrol-position: center right; right: 6px; width: 10px; height: 10px; }
QDialog QPushButton:default { background-color: @accent@; color: @accentfore@; border: 1px solid @accent@; }
/* IC8TEM-Claude (22/12, voce 656, IC8TEM: «se io clicco su una pillola delle bande, essa non si spegne del tutto, e rimane
   visibile»): la pillola appena spenta ha il fuoco e il mouse sopra, e le due regole qui sopra la lasciavano blu. Spenta e'
   spenta: del fuoco e del mouse resta solo il bordo */
QDialog QPushButton[nbmPill="true"]:!checked { background-color: @pill@; color: @pillfore@; }
QDialog QPushButton[nbmPill="true"]:focus { border: 1px solid @accent@; }
/* IC8TEM-Claude (19/12, voce 530, IT9SVJ): finestra principale piu' compatta (vedi sopra, pulsanti nbmBig); i campi hanno gia'
   1 px interno sopra e sotto: minimo 18 px e niente margine verticale. Ai QToolButton Qt aggiunge 3 px DOPO il minimo:
   minimo 15 px (15 + 3 + bordo = 20). Tutti 20 px con un carattere da 13-14 px (prova test_nbm_button_height) */
QMainWindow QPushButton { min-height: 16px; padding: 1px 6px; }
QMainWindow QPushButton[nbmPill="true"] { min-height: 16px; padding: 1px 8px; }
QMainWindow QToolButton { min-height: 15px; padding: 0px 6px; }
QMainWindow QToolButton[popupMode="2"] { padding-right: 18px; }
QMainWindow QLineEdit, QMainWindow QSpinBox, QMainWindow QDoubleSpinBox, QMainWindow QComboBox, QMainWindow QDateTimeEdit { min-height: 18px; padding: 0px 6px; }
QMainWindow QCheckBox, QMainWindow QRadioButton { spacing: 6px; min-height: 16px; }
/* voce 530 (revisione): le regole qui sopra valgono per tutto cio' che discende dalla finestra principale, comprese le finestre
   di dialogo aperte da lei (Impostazioni, messaggi): li' si rimettono i valori di prima, stessa specificita' ma scritti dopo */
QDialog QPushButton { min-height: 22px; padding: 4px 14px; }
QDialog QPushButton[nbmPill="true"] { min-height: 18px; padding: 3px 11px; }
QDialog QToolButton { min-height: 22px; padding: 4px 22px 4px 12px; }
QDialog QToolButton[popupMode="2"] { padding-right: 22px; }
QDialog QLineEdit, QDialog QSpinBox, QDialog QDoubleSpinBox, QDialog QComboBox, QDialog QDateTimeEdit { min-height: 22px; padding: 2px 8px; }
QDialog QCheckBox, QDialog QRadioButton { spacing: 8px; min-height: 22px; }
QDialog QTabWidget::pane { border: 1px solid @border@; border-radius: 8px; top: -1px; background: @card@; }
QDialog QTabBar::tab { background: transparent; color: @muted@; border: 0; border-bottom: 2px solid transparent; padding: 6px 14px; margin-right: 2px; }
/* IC8TEM-Claude (16/12, voce 429, IZ0JNY «requencie»): Qt misura la scheda col carattere della barra e disegna
   la scelta in semigrassetto, piu' larga: il nome usciva dai lati ed era tagliato. La barra ha il carattere 600
   (misura giusta per tutte), le schede non scelte si disegnano normali: aspetto uguale a prima. */
QDialog QTabBar, QDialog QGroupBox QTabBar { font-weight: 600; }
QDialog QTabBar::tab:!selected { font-weight: normal; }
QDialog QTabBar::tab:hover { color: @fore@; }
/* IC8TEM-Claude (31/12, foto della 1.18): le due frecce che scorrono le linguette prendevano i 22 px di margine dei QToolButton:
   due rettangoli vuoti sopra l'ultima linguetta delle Impostazioni. Fondo pieno, freccia visibile */
QDialog QTabBar QToolButton, QMainWindow QTabBar QToolButton { min-height: 0px; max-height: 100px; padding: 0px; margin: 0px; border: 1px solid @border@; border-radius: 3px; background-color: @back@; color: @fore@; }
QDialog QTabBar::tab:selected { color: @fore@; border-bottom: 2px solid @accent@; font-weight: 600; }
QDialog QListView, QMainWindow QListView, QDialog QListWidget, QMainWindow QListWidget, QDialog QTreeView, QMainWindow QTreeView, QDialog QTableView, QMainWindow QTableView { border: 1px solid @border@; border-radius: 6px; }
QDialog QListView::item, QMainWindow QListView::item, QDialog QListWidget::item, QMainWindow QListWidget::item { min-height: 22px; padding: 1px 4px; }
/* IC8TEM-Claude (4/12, layout 1.3.13): pulsante dei menu che non entrano nella barra (finestre strette).
   Prendeva lo stile dei QToolButton della finestra (fondo bianco, 22 px di spazio a destra per la freccia)
   e restava un rettangolo bianco vuoto: ora e' trasparente sulla barra scura, con il segno chiaro. */
QMenuBar QToolButton#qt_menubar_ext_button { min-height: 0; min-width: 0; padding: 0; margin: 0; border: 0; border-radius: 3px; background: transparent; color: @barfore@; font-size: 12pt; font-weight: 700; }
QMenuBar QToolButton#qt_menubar_ext_button:hover { background: @barbtn@; }
QMenuBar QToolButton#qt_menubar_ext_button::menu-indicator { image: none; width: 0px; }
/* IC8TEM-Claude (4/12, layout 1.3.13): scheda dei comandi nella variante piu' bassa (finestre poco alte) */
/* voce 530: la normale e' gia' alta quanto il testo piu' 2 px: la bassa e' uguale */
QPushButton[nbmBig="true"][nbmLow="true"] { min-height: 16px; padding: 1px 7px; }
QToolButton#nbmTuneMenu[nbmLow="true"] { min-height: 15px; padding: 0px 6px 0px 3px; }
/* IC8TEM-Claude (12/12, voce 322): scheda stretta, margini dei pulsanti grandi piu' piccoli (tedesco a 1024x768) */
QPushButton[nbmBig="true"][nbmTight="true"] { padding: 1px 4px; }
QPushButton[nbmBig="true"][nbmLow="true"][nbmTight="true"] { padding: 1px 4px; }
/* IC8TEM-Claude (19/12, voce 535, IC8TEM: bottoni meno larghi): vista JTDX, pulsanti a coppie stretti
   come in JTDX (margini di 3 px ai lati del testo; vale anche sugli schermi piccoli: la regola ha l'identificativo) */
QMainWindow QWidget#nbmJtdxButtons QPushButton { padding-left: 3px; padding-right: 3px; }
/* IC8TEM-Claude (19/12, voce 534, IK0NHT: finestre bianche in basso a destra): la barra di avanzamento della decodifica nella barra
   di stato (vista JTDX) restava quella nativa di Windows, un rettangolo chiaro sulla barra scura. Ora nei colori della barra */
QStatusBar QProgressBar { background-color: @barbtn@; color: @barfore@; border: 1px solid @barborder@; border-radius: 3px; text-align: center; }
QStatusBar QProgressBar::chunk { background-color: @green@; border-radius: 2px; }
)QSS";

  // IC8TEM-Claude (5/12, tema scuro): regole aggiunte SOLO ai temi scuri, cosi' i temi chiari restano come
  // prima. Barre di scorrimento: col solo colore di fondo Windows disegnava ancora la pista a scacchi
  // (puntini bianchi e neri) e la maniglia chiara; qui sono disegnate per intero nei colori del tema
  // (pista del colore di fondo, maniglia piena, niente frecce).
  // IC8TEM-Claude (5/12, tema scuro): spessore @sbw@ = quello nativo delle barre (17 px a 96 dpi), non
  // 12 px: la scelta della disposizione misura la barra, e con 5 px in meno a 1511x965 i temi scuri
  // tenevano la banda a tutta altezza (scheda comandi tagliata) dove i chiari ripiegano sulla classica.
  char const * const kDarkTemplate = R"QSS(
QScrollBar:vertical { background: @back@; width: @sbw@px; margin: 0; border: 0; }
QScrollBar:horizontal { background: @back@; height: @sbw@px; margin: 0; border: 0; }
QScrollBar::handle:vertical { background: @barbtn@; min-height: 24px; margin: 2px; border-radius: 4px; }
QScrollBar::handle:horizontal { background: @barbtn@; min-width: 24px; margin: 2px; border-radius: 4px; }
QScrollBar::handle:hover, QScrollBar::handle:pressed { background: @muted@; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; border: 0; background: none; }
QScrollBar::up-arrow, QScrollBar::down-arrow, QScrollBar::left-arrow, QScrollBar::right-arrow { width: 0; height: 0; background: none; }
QScrollBar::add-page, QScrollBar::sub-page { background: none; }
QAbstractScrollArea::corner { background: @back@; border: 0; }
/* foto della 1.19 (1/1/2027): le frecce degli alberi (indice del manuale) erano nere sul fondo scuro */
QTreeView::branch:has-children:closed { image: url(:/nbm/style/chevron-light-right.png); }
QTreeView::branch:has-children:open { image: url(:/nbm/style/chevron-light.png); }
/* IC8TEM-Claude (19/12, voce 534, IK0NHT): sui temi scuri la barra di avanzamento della barra di stato ha il verde scuro, cosi' la
   scritta chiara (5/15) si legge anche sopra la parte piena */
QStatusBar QProgressBar::chunk { background-color: #1E7A4A; }
)QSS";

  // IC8TEM-Claude (31/12, voce 864): solo temi ad alto contrasto. Il grigio di un comando spento e' quasi forte come il testo
  // normale: lo si riconosce dal bordo tratteggiato, che non cambia le misure
  char const * const kContrastTemplate = R"QSS(
QPushButton:disabled, QToolButton:disabled, QLineEdit:disabled, QComboBox:disabled, QAbstractSpinBox:disabled { border-style: dashed; }
QDialog QPushButton:disabled, QDialog QToolButton:disabled, QMainWindow QPushButton:disabled, QMainWindow QToolButton:disabled { border-style: dashed; }
)QSS";
}

namespace nbm
{
  QStringList themeNames ()
  {
    return {"WSJT-X classico", "Chiaro", "Notte", "Nero", "Pastello azzurro", "Malva", "Scia meteorica", "Alto contrasto nero", "Alto contrasto bianco"};
  }

  QString defaultThemeName () {return "Chiaro";}

  QString themeLabel (QString const& name)
  {
    static char const * const labels[][2] = {
      {"WSJT-X classico", QT_TRANSLATE_NOOP ("NbmTheme", "WSJT-X classic")},
      {"Chiaro", QT_TRANSLATE_NOOP ("NbmTheme", "Light")},
      {"Notte", QT_TRANSLATE_NOOP ("NbmTheme", "Night")},
      {"Nero", QT_TRANSLATE_NOOP ("NbmTheme", "Black")},
      {"Pastello azzurro", QT_TRANSLATE_NOOP ("NbmTheme", "Pastel blue")},
      {"Malva", QT_TRANSLATE_NOOP ("NbmTheme", "Mauve")},
      {"Scia meteorica", QT_TRANSLATE_NOOP ("NbmTheme", "Meteor trail")},
      {"Alto contrasto nero", QT_TRANSLATE_NOOP ("NbmTheme", "High contrast, black")},
      {"Alto contrasto bianco", QT_TRANSLATE_NOOP ("NbmTheme", "High contrast, white")},
    };
    for (auto const& l : labels)
      if (name == QLatin1String {l[0]}) return QCoreApplication::translate ("NbmTheme", l[1]);
    return name;
  }

  QString themeColor (QString const& name, QString const& var)
  {
    return vars (name).value (var);
  }

  bool isDarkTheme (QString const& name)
  {
    if (!themes ().contains (name)) return false;
    return QColor {vars (name).value ("back")}.lightness () < 128;
  }

  QString themeLinks (QString html, QString const& name)
  {
    auto const theme = name.isEmpty () && qApp ? qApp->property ("nbmTheme").toString () : name;
    if (isDarkTheme (theme))
      html.replace (QStringLiteral ("<a href="), QStringLiteral ("<a style=\"color:%1\" href=").arg (themeColor (theme, "accent")));
    return html;
  }

  bool isHighContrastTheme (QString const& name)
  {
    return name.startsWith (QLatin1String {"Alto contrasto"}) && themes ().contains (name);
  }

  // IC8TEM-Claude (5/12, schermi piccoli): sotto 1600x900 pulsanti piu' piccoli del 25% (NBM_SMALL_SCREEN=1/0 per le prove)
  static char const * const kSmallTemplate = R"QSS(
QMainWindow QPushButton, QDialog QPushButton { min-height: 0px; max-height: 17px; padding: 0px 7px; font-size: 8pt; }
QMainWindow QToolButton, QDialog QToolButton { min-height: 0px; max-height: 17px; padding: 0px 16px 0px 7px; font-size: 8pt; }
QMainWindow QPushButton[nbmPill="true"] { padding: 1px 7px; min-height: 0px; max-height: 16px; padding-top: 0px; padding-bottom: 0px; }
QDialog QPushButton[nbmPill="true"] { padding: 0px 8px; min-height: 16px; max-height: 18px; border-radius: 8px; font-size: 8pt; }
QDialog QPushButton[nbmPill="true"]:checked { padding: 0px 8px; }
QMainWindow QPushButton[nbmBig="true"], QMainWindow QToolButton#nbmTuneMenu { min-height: 0px; max-height: 20px; padding: 0px 8px; font-size: 8pt; }
QMainWindow QPushButton[nbmBig="true"][nbmLow="true"], QMainWindow QToolButton#nbmTuneMenu[nbmLow="true"] { max-height: 17px; padding: 0px 7px; }
/* IC8TEM-Claude (12/12, voce 322, revisione): scheda stretta anche sugli schermi piccoli, senza margine verticale */
QMainWindow QPushButton[nbmBig="true"][nbmTight="true"], QMainWindow QPushButton[nbmBig="true"][nbmLow="true"][nbmTight="true"] { padding: 0px 4px; }
QMainWindow QLineEdit, QDialog QLineEdit, QMainWindow QComboBox, QDialog QComboBox, QMainWindow QAbstractSpinBox, QDialog QAbstractSpinBox { min-height: 0px; max-height: 18px; padding-top: 0px; padding-bottom: 0px; font-size: 8pt; }
/* voce 407: nella scheda stretta la risposta al CQ sta sotto Auto Seq: senza un minimo la riga la riduceva a un filo */
QMainWindow QComboBox#respondComboBox { min-height: 16px; }
/* IC8TEM-Claude (22/12, voce 554): lo stesso per Nominativo DX, Locatore, Tx1-Tx6 e le caselle dei numeri: con poca altezza la
   scheda li schiacciava a circa 10 px e il testo era tagliato a meta' */
QWidget#nbmQsoInfoRow QLineEdit, QWidget#modeParameterForm QAbstractSpinBox { min-height: 15px; }
QMainWindow QCheckBox, QDialog QCheckBox, QMainWindow QRadioButton, QDialog QRadioButton { min-height: 0px; font-size: 8pt; }
QWidget#nbmHeader QPushButton { padding: 1px 8px; max-height: 19px; }
QMainWindow QWidget#nbmJtdxTop QPushButton, QMainWindow QWidget#nbmJtdxFilters QPushButton { min-height: 0px; max-height: 17px; padding: 0px 7px; }
/* voce 530 (revisione): sugli schermi piccoli Tx n e pulsanti con il menu come prima (le regole della voce 530 sono piu' specifiche) */
QPushButton#txb1, QPushButton#txb2, QPushButton#txb3, QPushButton#txb4, QPushButton#txb5, QPushButton#txb6 { min-height: 0px; }
QMainWindow QToolButton[popupMode="2"] { padding-right: 16px; }
)QSS";
  // IC8TEM-Claude (6/12, compilazione 1.4.0): isSmallScreen e setScreenSizeMode stanno in widgets/NbmScreen.cpp,
  // dentro libwsjt_qt: le usa anche Configuration.cpp, e test_astro (che linka solo libwsjt_qt) non trovava il simbolo

  QString themeStyleSheet (QString const& name)
  {
    if (!themes ().contains (name)) return {};
    auto v = vars (name);
    // tendine e frecce: segno scuro sui temi chiari, chiaro sui temi scuri
    bool const dark = QColor {v.value ("back")}.lightness () < 128;
    v.insert ("chev", dark ? "chevron-light" : "chevron");
    if (dark)
      {
        // IC8TEM-Claude (5/12, tema scuro): spessore delle barre nativo (senza widget il foglio di stile
        // non si applica e risponde lo stile di base), cosi' tutti i temi misurano gli stessi spazi
        int sb = 0;
        if (qobject_cast<QApplication *> (QCoreApplication::instance ()))
          sb = QApplication::style ()->pixelMetric (QStyle::PM_ScrollBarExtent);
        v.insert ("sbw", QString::number (sb > 0 ? sb : 17));
      }
    QString qss = QString::fromLatin1 (kTemplate);
    if (dark) qss += QString::fromLatin1 (kDarkTemplate);   // IC8TEM-Claude (5/12, tema scuro): solo temi scuri
    if (isHighContrastTheme (name)) qss += QString::fromLatin1 (kContrastTemplate);   // voce 864
    if (isSmallScreen ()) qss += QString::fromLatin1 (kSmallTemplate);   // IC8TEM-Claude (5/12, schermi piccoli)
    static QRegularExpression const re {"@([a-z0-9]+)@"};
    QString out;
    int last = 0;
    auto it = re.globalMatch (qss);
    while (it.hasNext ())
      {
        auto const m = it.next ();
        out += qss.mid (last, m.capturedStart () - last);
        out += v.value (m.captured (1), "#808080");
        last = m.capturedEnd ();
      }
    out += qss.mid (last);
    return out;
  }

  QString applyThemeTo (QString const& baseStyleSheet, QString const& name)
  {
    QString base = baseStyleSheet;
    auto const b = base.indexOf (kBegin);
    if (b >= 0)
      {
        auto const e = base.indexOf (kEnd, b);
        base.remove (b, (e < 0 ? base.size () : e + int (qstrlen (kEnd))) - b);
      }
    if (qApp) qApp->setProperty ("nbmTheme", name);   // per themeLinks
    auto const qss = themeStyleSheet (name);
    if (qss.isEmpty ()) return base;
    return base + '\n' + kBegin + qss + kEnd;
  }

  bool loadInterFont ()
  {
    static int const loaded = [] {
      int n = 0;
      // IC8TEM-Claude (12/12, voce 390 D3, IC8TEM: «C1 C2 C3 C4 D1 D3»): Qt tiene in memoria una copia di ogni
      // carattere aggiunto (circa 520 KB l'uno). Inter-Medium (peso 500) non lo chiede nessuno: fogli di stile e
      // codice usano solo 400, 600, 700 e bold. Resta nelle risorse ma non si carica piu'.
      for (auto const* f : {":/nbm/fonts/Inter-Regular.ttf",
                            ":/nbm/fonts/Inter-SemiBold.ttf", ":/nbm/fonts/Inter-Bold.ttf"})
        if (QFontDatabase::addApplicationFont (f) >= 0) ++n;
      return n;
    } ();
    return loaded > 0;
  }

  QFont portableUiFont (QFont const& font, bool windows, bool mac)
  {
    if (windows || !font.family ().startsWith (QLatin1String {"MS Shell Dlg"}, Qt::CaseInsensitive)) return font;
    QFont f = font;
    f.setFamily (QStringLiteral ("Inter"));
    // Inter e' piu' largo di Tahoma a parita' di punti: 9,5 invece di 10 e 7,5 invece di 8 occupano lo stesso posto.
    // Sul Mac un punto e' un pixel (72 dpi, non 96): il testo e' gia' piccolo, la misura resta quella scelta
    if (!mac && f.pointSizeF () > 7.) f.setPointSizeF (f.pointSizeF () - .5);
    return f;
  }

  QFont portableUiFont (QFont const& font)
  {
#if defined (Q_OS_WIN)
    // sul PC di sviluppo, solo nelle prove, si guarda la disposizione con le misure degli altri sistemi (NbmUiMetrics.hpp)
    auto const like = QStandardPaths::isTestModeEnabled () ? qgetenv ("NBM_UI_LIKE") : QByteArray {};
    bool const windows = like != "linux" && like != "mac";
    bool const mac = like == "mac";
#elif defined (Q_OS_MAC)
    bool const windows = false, mac = true;
#else
    bool const windows = false, mac = false;
#endif
    auto const f = portableUiFont (font, windows, mac);
    return f == font || loadInterFont () ? f : font;
  }

  QFont defaultUiFont (QFont const& systemFont)
  {
    QFont f = systemFont;
    if (loadInterFont ())
      {
        f.setFamily ("Inter");
        f.setPointSizeF (9.75);   // 13 px a 96 dpi, come YA-NEC
      }
    return f;
  }
}
