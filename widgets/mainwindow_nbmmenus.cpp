// IC8TEM-Claude (5/12, menu ad albero): riordino dei menu della barra principale.
// Ogni menu di primo livello resta corto (circa 12-15 voci); le voci correlate vanno in sottomenu
// per argomento. Si spostano solo azioni gia' create (puntatori di ui, membri, o objectName messo
// alla creazione): nessuna funzione tolta, scorciatoie, objectName, stato, gruppi esclusivi e
// abilitazioni per modo restano quelli. Un'azione che questa funzione non conosce resta dov'era.
// Gira solo nel percorso con la disposizione nuova (nbmArrangeMenus): con --test-mode senza
// NBM_TEST_GUI la barra resta quella originale, come prima.
// Prova: NBM_TEST_GUI + NBM_MENU_DUMP=<file.txt> scrive l'albero dei menu e l'elenco di tutte le
// QAction; NBM_MENU_GRAB=<cartella> salva un png per ogni menu e sottomenu; NBM_MENU_FLAT=1 salta
// il riordino (per confrontare prima/dopo con lo stesso eseguibile).
#include "mainwindow.h"
#include "NbmHostDialogs.hpp"
#include "ui_mainwindow.h"
#include "widegraph.h"
#include "Logger.hpp"
#include <QAction>
#include <QActionGroup>
#include <QDir>
#include <QDesktopServices>
#include <QStandardPaths>
#include <QUrl>
#include "NbmVerboseRest.hpp"
#include "NbmMenuTips.hpp"
#include "NbmIniCopiesDialog.hpp"   // voce 739: impostazioni dei giorni scorsi
#include <QCoreApplication>
#include <QFile>
#include <QKeyEvent>
#include <QScreen>
#include <QMenu>
#include <QMenuBar>
#include <QPixmap>
#include <QRegularExpression>
#include <QSet>
#include <QTextStream>
#include <QTimer>
#include <QToolButton>
#include <QWidgetAction>
#include <QApplication>
#include <QHelpEvent>
#include <QPainter>
#include <algorithm>
#include <initializer_list>

namespace
{
  // segnaposto del separatore nelle liste di place(); un nullptr invece e' una voce che in
  // questa build non esiste (es. Aggiornamenti nel collaudo) e si salta senza lasciare separatori
  QAction * const SEP = reinterpret_cast<QAction *> (quintptr {1});

  // toglie l'azione da ogni menu (e dalla barra) che la mostra; non tocca gli altri widget
  // (pulsanti, finestra principale per le scorciatoie)
  void detach (QAction * a)
  {
    for (auto * w : a->associatedWidgets ())
      {
        // voce 410: la tendina della profondita' del blocco di ascolto non e' un menu del programma: resta
        if (auto * m = qobject_cast<QMenu *> (w)) {if (m->objectName () != QLatin1String ("nbmListenDepthMenu")) m->removeAction (a);}
        else if (auto * mb = qobject_cast<QMenuBar *> (w)) mb->removeAction (a);
      }
  }

  // riempie 'menu' con le voci di 'order' in quell'ordine (SEP = separatore). Le voci che
  // erano in 'menu' e non sono in 'order' restano, in fondo dopo un separatore: niente si perde.
  void place (QMenu * menu, std::initializer_list<QAction *> order)
  {
    if (!menu) return;
    QSet<QAction *> wanted;
    for (auto * a : order) if (a && a != SEP) wanted.insert (a);
    QList<QAction *> rest;
    for (auto * a : menu->actions ())
      {
        menu->removeAction (a);
        if (a->isSeparator ())
          {
            if (a->parent () == menu) a->deleteLater ();   // separatore creato da addSeparator
          }
        else if (!wanted.contains (a))
          rest << a;
      }
    bool sepPending = false;
    for (auto * a : order)
      {
        if (!a) continue;
        if (a == SEP) {sepPending = !menu->actions ().isEmpty (); continue;}
        detach (a);
        if (sepPending) {menu->addSeparator (); sepPending = false;}
        menu->addAction (a);
      }
    if (!rest.isEmpty ())
      {
        menu->addSeparator ();
        for (auto * a : rest)
          {
            menu->addAction (a);
            LOG_INFO ("Menu ad albero: voce non prevista lasciata in fondo a «" << menu->title ().remove ('&')
                      << "»: " << a->text ().remove ('&'));
          }
      }
  }

  bool hasVisibleItem (QMenu * m)
  {
    for (auto * a : m->actions ()) if (!a->isSeparator () && a->isVisible ()) return true;
    return false;
  }

  // un sottomenu le cui voci sono tutte nascoste (per modo) non si mostra vuoto
  void hideWhenEmpty (QMenu * parent, QMenu * sub)
  {
    QObject::connect (parent, &QMenu::aboutToShow, sub, [sub] {sub->menuAction ()->setVisible (hasVisibleItem (sub));});
  }

  void dumpMenu (QTextStream & out, QMenu * m, int depth)
  {
    Q_EMIT m->aboutToShow ();   // come all'apertura vera: voci dinamiche e sottomenu vuoti nascosti
    for (auto * a : m->actions ())
      {
        out << QString (depth * 2, ' ');
        if (a->isSeparator ()) {out << "----\n"; continue;}
        out << (a->menu () ? "[+] " : "") << a->text ().remove ('&');
        if (!a->objectName ().isEmpty ()) out << "  #" << a->objectName ();
        if (a->menu () && !a->menu ()->objectName ().isEmpty ()) out << "  #" << a->menu ()->objectName ();
        if (!a->shortcut ().isEmpty ()) out << "  {" << a->shortcut ().toString () << "}";
        if (a->isCheckable ()) out << (a->isChecked () ? "  [x]" : "  [ ]");
        if (a->actionGroup () && a->actionGroup ()->isExclusive ()) out << "  (excl)";
        if (!a->isEnabled ()) out << "  (disabled)";
        if (!a->isVisible ()) out << "  (hidden)";
        out << '\n';
        if (a->menu ()) dumpMenu (out, a->menu (), depth + 1);
      }
  }

  // voce 412: ogni voce di ogni menu col fumetto che si vedrebbe. «MANCA» = voce con un nome e senza fumetto, o col
  // fumetto uguale al nome (la prova automatica fallisce). Eccezioni: nessuna riga da aggiungere qui senza motivo
  int checkTips (QTextStream& out, QMenu * m, QString const& path)
  {
    Q_EMIT m->aboutToShow ();   // come all'apertura vera: voci dinamiche
    int missing = 0;
    auto bare = [] (QString s) {s.remove ('&'); s.remove (QStringLiteral ("...")); s.remove (QChar {0x2026}); return s.trimmed ().toCaseFolded ();};
    for (auto * a : m->actions ())
      {
        if (a->isSeparator () || qobject_cast<QWidgetAction *> (a)) continue;
        QString const name = a->text ().remove ('&');
        QString const tip = nbm::menuTipText (a, m);
        bool const bad = !bare (name).isEmpty () && (tip.isEmpty () || bare (tip.section ('\n', 0, 0)) == bare (name));
        if (bad) ++missing;
        out << (bad ? "MANCA\t" : "ok\t") << path << '\t' << name << '\t' << a->objectName () << '\t'
            << QString {tip}.replace ('\n', QStringLiteral (" / ")) << '\n';
        if (a->menu ()) missing += checkTips (out, a->menu (), path + QStringLiteral (" > ") + name);
      }
    return missing;
  }

  void grabMenu (QMenu * m, QString const& dir, QString const& path)
  {
    Q_EMIT m->aboutToShow ();
    m->adjustSize ();
    m->grab ().save (QDir {dir}.filePath (path + ".png"));
    for (auto * a : m->actions ())
      if (a->menu () && a->isVisible ())
        grabMenu (a->menu (), dir, path + "_" + a->text ().remove ('&').left (24)
                  .replace (QRegularExpression {"[^A-Za-z0-9]+"}, "-"));
  }

  // voce 412, prova: ferma il puntatore su una voce e fotografa solo finestra, menu e fumetto
  void menuTipShot (QMainWindow * win, QString const& file)
  {
    auto * root = win->findChild<QMenu *> (QStringLiteral ("nbmMenuMain"));
    if (!root) return;
    win->raise ();
    win->activateWindow ();
    root->popup (win->mapToGlobal (QPoint {4, 30}));
    QList<QMenu *> open {root};
    for (auto const& name : qEnvironmentVariable ("NBM_MENU_POPUP_SUB").split (',', Qt::SkipEmptyParts))
      {
        auto * m = win->findChild<QMenu *> (name);
        if (!m) {LOG_WARN ("Fumetti, foto: menu non trovato " << name); return;}
        Q_EMIT open.last ()->aboutToShow ();
        open.last ()->setActiveAction (m->menuAction ());
        QKeyEvent key {QEvent::KeyPress, Qt::Key_Right, Qt::NoModifier};
        QCoreApplication::sendEvent (open.last (), &key);
        QCoreApplication::processEvents ();
        open << m;
      }
    QTimer::singleShot (900, win, [win, file, open] {
        auto const wanted = qEnvironmentVariable ("NBM_MENU_POPUP_TIP");
        for (auto * m : open)
          for (auto * a : m->actions ())
            if (a->objectName () == wanted || (a->menu () && a->menu ()->objectName () == wanted))
              {
                m->setActiveAction (a);
                QPoint const at = m->actionGeometry (a).center ();
                QHelpEvent help {QEvent::ToolTip, at, m->mapToGlobal (at)};
                QApplication::sendEvent (m, &help);
              }
        QTimer::singleShot (900, win, [win, file, open] {
            QList<QWidget *> shown;
            for (auto * w : QApplication::topLevelWidgets ())
              if (w->isVisible () && (qobject_cast<QMenu *> (w) || w->inherits ("QTipLabel"))) shown << w;
            std::stable_partition (shown.begin (), shown.end (), [] (QWidget * w) {return !w->inherits ("QTipLabel");});
            QRect all {win->mapToGlobal (QPoint {}), win->size ()};
            for (auto * w : shown) all |= w->geometry ();
            QPixmap shot {all.size ()};
            shot.fill (Qt::white);
            QPainter p {&shot};
            p.drawPixmap (win->mapToGlobal (QPoint {}) - all.topLeft (), win->grab ());
            for (auto * w : shown) p.drawPixmap (w->geometry ().topLeft () - all.topLeft (), w->grab ());
            p.end ();
            shot.save (file);
            LOG_INFO ("Fumetti, foto in " << file);
            for (auto it = open.crbegin (); it != open.crend (); ++it) (*it)->hide ();
          });
      });
  }
}

void MainWindow::nbmMenuTree ()
{
  if (!m_nbmAccMenu) return;   // percorso senza disposizione nuova: barra originale
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariable ("NBM_MENU_FLAT") == QLatin1String ("1"))
    {
      LOG_INFO ("Menu ad albero: saltato (NBM_MENU_FLAT=1, prova)");
      nbmMenuTestHooks ();
      return;
    }
  auto act = [this] (char const * name) {return findChild<QAction *> (QLatin1String {name});};
  auto sub = [this] (char const * name) -> QAction * {
      auto * m = findChild<QMenu *> (QLatin1String {name});
      return m ? m->menuAction () : nullptr;
    };
  // sottomenu nuovo, figlio del menu che lo contiene (cosi' findChildren sul padre lo vede)
  auto newSub = [] (QMenu * parent, char const * name, QString const& title) {
      auto * m = new QMenu {title, parent};
      m->setObjectName (QLatin1String {name});   // voce 412: per il fumetto del sottomenu
      m->setToolTipsVisible (true);
      hideWhenEmpty (parent, m);
      return m;
    };

  // ---- File ----
  auto * saveAllTxt = newSub (ui->menuSave, "nbmMenuAllTxt", tr ("ALL.TXT"));
  place (saveAllTxt, {ui->actionDon_t_split_ALL_TXT, ui->actionSplit_ALL_TXT_yearly, ui->actionSplit_ALL_TXT_monthly,
                      ui->actionDisable_writing_of_ALL_TXT, SEP, ui->actionErase_ALL_TXT});
  auto * saveEvents = newSub (ui->menuSave, "nbmMenuEventLog", tr ("Event log"));
  place (saveEvents, {ui->actionDefault_event_logging, ui->actionDiagnostic_mode, ui->actionDisable_event_logging});
  place (ui->menuSave, {ui->actionNone, ui->actionSave_decoded, ui->actionSave_all, ui->actionRemove_after_30days,
                        sub ("nbmMenuKeepWav"), sub ("nbmMenuWavCap"), ui->actionDelete_all_wav_files_in_SaveDir, SEP,
                        saveAllTxt->menuAction (), saveEvents->menuAction ()});
  auto * fileLog = newSub (ui->menuFile, "nbmMenuLog", tr ("Log"));
  // voce 99: la finestra Log (come MSHV-IC8TEM) in cima a File › Log, non lasciata in fondo a File
  place (fileLog, {act ("nbmActLogWindow"), SEP, ui->actionOpen_log_directory, ui->actionOpen_ADIF_log_folder, SEP,
                   sub ("nbmMenuImportQso"), act ("nbmActOtherAdif"), sub ("nbmMenuLogUpload"), SEP,
                   ui->actionExport_Cabrillo_log, ui->actionExport_EME_Cabrillo_log, ui->reset_cabrillo_log_action, SEP,
                   ui->actionErase_wsjtx_log_adi, ui->actionErase_Tx_Log});
  auto * fileLists = newSub (ui->menuFile, "nbmMenuLists", tr ("Lists and databases"));
  place (fileLists, {act ("nbmActEditIgnore"), ui->actionErase_Ignore_List, SEP,
                     act ("nbmActCall3Now"), m_nbmCall3Auto, act ("nbmActG7vrd"), SEP,
                     ui->actionErase_WSPR_hashtable, ui->actionErase_list_of_Q65_callers});
  // IC8TEM-Claude (8/12, IC8TEM: «nel menù file metti una opzione per la formazione del log verboso»): giorni nel file
  // attuale, giorni nell'archivio, CAT in dettaglio, cartella; le scelte valgono dal prossimo avvio (NBMODES-verbose.cfg)
  auto * fileVerbose = newSub (ui->menuFile, "nbmMenuVerbose", tr ("Verbose log"));
  {
    QDir const data {QStandardPaths::writableLocation (QStandardPaths::AppLocalDataLocation)};
    auto const opt = nbm::readVerboseOptions (data);
    auto * keep = fileVerbose->addMenu (tr ("Keep in the current file"));
    keep->setObjectName (QStringLiteral ("nbmMenuVerboseKeep"));
    auto * keepGrp = new QActionGroup {keep};
    for (int d : {1, 3, 7})
      {
        auto * a = keep->addAction (d == 1 ? tr ("1 day (older lines are archived)") : tr ("%1 days").arg (d));
        a->setCheckable (true);
        a->setChecked (opt.keepDays == d);
        keepGrp->addAction (a);
        connect (a, &QAction::triggered, this, [data, d] {
            auto o = nbm::readVerboseOptions (data);
            o.keepDays = d;
            nbm::writeVerboseOptions (data, o);
            LOG_INFO ("OPZIONE log verboso: " << d << " giorni nel file attuale (dal prossimo avvio)");
          });
      }
    auto * arch = fileVerbose->addMenu (tr ("Keep in the archive"));
    arch->setObjectName (QStringLiteral ("nbmMenuVerboseArchive"));
    auto * archGrp = new QActionGroup {arch};
    for (int d : {30, 90, 0})
      {
        auto * a = arch->addAction (d ? tr ("%1 days").arg (d) : tr ("Forever"));
        a->setCheckable (true);
        a->setChecked (opt.archiveDays == d);
        archGrp->addAction (a);
        connect (a, &QAction::triggered, this, [data, d] {
            auto o = nbm::readVerboseOptions (data);
            o.archiveDays = d;
            nbm::writeVerboseOptions (data, o);
            LOG_INFO ("OPZIONE log verboso: archivio " << d << " giorni (0 = per sempre)");
          });
      }
    auto * rig = fileVerbose->addAction (tr ("Radio CAT in detail (larger log)"));
    rig->setObjectName (QStringLiteral ("nbmActVerboseCat"));
    rig->setCheckable (true);
    rig->setChecked (opt.rigDebug);
    rig->setToolTip (tr ("Writes every CAT poll of the radio: only to study a radio problem"));
    connect (rig, &QAction::toggled, this, [data] (bool on) {
        auto o = nbm::readVerboseOptions (data);
        o.rigDebug = on;
        nbm::writeVerboseOptions (data, o);
        LOG_INFO ("OPZIONE log verboso: CAT in dettaglio " << (on ? "acceso" : "spento") << " (dal prossimo avvio)");
      });
    fileVerbose->addSeparator ();
    auto * openLog = fileVerbose->addAction (tr ("Open the verbose log folder"));
    openLog->setObjectName (QStringLiteral ("nbmActVerboseFolder"));
    connect (openLog, &QAction::triggered, this, [data] {
        QDesktopServices::openUrl (QUrl::fromLocalFile (data.absolutePath ()));
      });
    auto * openArch = fileVerbose->addAction (tr ("Open the archive folder"));
    openArch->setObjectName (QStringLiteral ("nbmActVerboseArchiveFolder"));
    connect (openArch, &QAction::triggered, this, [data] {
        data.mkpath (QStringLiteral ("verbose-archive"));
        QDesktopServices::openUrl (QUrl::fromLocalFile (data.absoluteFilePath (QStringLiteral ("verbose-archive"))));
      });
    auto * note = fileVerbose->addAction (tr ("The choices apply from the next start"));
    note->setObjectName (QStringLiteral ("nbmActVerboseNote"));   // voce 412
    note->setEnabled (false);
  }
  // IC8TEM-Claude (23/12, voce 739, IC8TEM: «Sì, ultimi 7 giorni»): copie giornaliere delle impostazioni
  auto * iniDays = new QAction {tr ("Settings of the past days…"), this};
  iniDays->setObjectName (QStringLiteral ("nbmActIniCopies"));
  connect (iniDays, &QAction::triggered, this, [this] {
      nbm::IniCopiesDialog d {m_settings->fileName (), this};
      // la copia si rimette al prossimo avvio: si chiude per la strada di sempre, con le sue domande
      if (QDialog::Accepted == d.exec ()) QTimer::singleShot (0, this, [this] {close ();});
    });
  nbmFullCopyInstall ();   // voce 798
  auto const last10 = nbmLast10Actions ();   // voce 869
  place (ui->menuFile, {ui->actionOpen, ui->actionOpen_next_in_directory, ui->actionDecode_remaining_files_in_directory,
                        ui->menuSave->menuAction (), act ("nbmActSdrSource"), SEP,
                        last10[0], last10[1], last10[2], act ("nbmActDecodeHistory"), SEP,   // 1/1/2027: lo storico finiva sotto «Esci»
                        fileLog->menuAction (), fileLists->menuAction (), fileVerbose->menuAction (), SEP,
                        act ("nbmActImportSettings"), iniDays, act ("nbmActFullCopy"), act ("nbmActFullCopyRestore"), act ("nbmActGuidedReconfig"), ui->actionSettings, SEP,
                        ui->actionExit});

  // ---- Vista ----
  // voce 99: i due benchmark vanno in Strumenti › Prove e confronti (B5): tolti prima, se no place() li lasciava in
  // fondo a Vista con un separatore in piu' fino allo spostamento
  for (auto * b : {act ("nbmApBenchmarkAction"), act ("nbmActDecoderBench")}) if (b) detach (b);
  // «Disposizione finestra»: il sottomenu che c'era (tre scelte esclusive) piu' le altre voci di disposizione
  if (auto * arr = findChild<QMenu *> (QStringLiteral ("nbmMenuArrangement")))
    {
      if (m_nbmLayoutSideAct) {detach (m_nbmLayoutSideAct); arr->addSeparator (); arr->addAction (m_nbmLayoutSideAct);}
      // voce 100: schede Stato / Code e liste / Decodifica in una finestra separata
      if (m_nbmAsideWindowAct) {detach (m_nbmAsideWindowAct); arr->addAction (m_nbmAsideWindowAct);}
    }
  auto * viewQsy = newSub (ui->menuView, "nbmMenuQsy", tr ("QSY"));
  place (viewQsy, {ui->actionQSYMessage_Creator, ui->actionQSY_Monitor, ui->actionEnable_QSY_Popups});
  // IC8TEM-Claude (22/12, voce 657, CE3SX): le stesse voci del pulsante «Linee e ora» dello Spettro (non place (): le toglierebbe di la')
  auto * viewLines = newSub (ui->menuView, "nbmMenuWfLines", tr ("Waterfall lines and time"));
  viewLines->addActions (m_wideGraph->nbmLookActions ());
  auto * viewLook = newSub (ui->menuView, "nbmMenuAppearance", tr ("Appearance"));
  place (viewLook, {sub ("nbmMenuTheme"), ui->actionUse_Dark_Style, ui->actionColors, SEP,
                    sub ("nbmMenuWfDraw"), sub ("nbmMenuWorkedBefore"), act ("nbmActCountryPrefix")});   // voce 465: prefisso accanto al paese
  // IC8TEM-Claude (17/12, voce 412): Vista › «Fumetti nei menu», di serie acceso
  auto * menuTips = new QAction {QCoreApplication::translate ("NbmMenuTips", "Menu tooltips"), this};
  menuTips->setObjectName (QStringLiteral ("nbmActMenuTips"));
  menuTips->setCheckable (true);
  menuTips->setChecked (m_settings->value (QStringLiteral ("NBM/MenuTips"), true).toBool ());
  nbm::setMenuTipsEnabled (menuTips->isChecked ());
  connect (menuTips, &QAction::toggled, this, [this] (bool on) {
      nbm::setMenuTipsEnabled (on);
      m_settings->setValue (QStringLiteral ("NBM/MenuTips"), on);
    });
  // IC8TEM-Claude (8/12, IC8TEM: «la dicitura grafico veloce va sostituita con display meteor scatter»)
  ui->actionFast_Graph->setText (tr ("Meteor scatter display"));
  place (ui->menuView, {ui->actionWide_Waterfall, ui->actionFast_Graph, act ("nbmActMsDisplay2"), viewLines->menuAction (), act ("nbmActSpectrumControls"), viewQsy->menuAction (), SEP,   // voce 381: nbmActMsDisplay2
                        sub ("nbmMenuArrangement"), act ("nbmActCompact"), act ("nbmActInstanceColor"), ui->actionBand_Buttons, ui->actionVHF_UHF_Buttons,
                        act ("nbmActModeBandButtons"), act ("nbmActModeBandRows"), act ("nbmActSmallMore"), act ("nbmActTightLines"), act ("nbmActSmallHash"), act ("nbmActBandStripes"), act ("nbmActDecodeSize"), act ("nbmActMenuRow"), act ("nbmActTxCallsMe"), act ("nbmActMaCard"), SEP,   // voce 99: Chi mi chiama, prima in fondo; voce 524: scheda MA
                        viewLook->menuAction (), menuTips, ui->actionSWL_Mode});

  // ---- Decodifica ----
  detach (ui->actionHide_FT8_dupe_messages);   // voce 410: va in «Righe da mostrare»
  place (ui->menuParameters, {ui->actionUse_multithreaded_FT8_decoder, ui->menuFT8_threads->menuAction (),
                              ui->menuDecoding_cycles->menuAction (), ui->menuQSO_RX_freq_sensitivity->menuAction (),
                              ui->menuDecoder_sensitivity->menuAction (), ui->menuDecoder_start->menuAction (), SEP,
                              ui->actionFT8WidebandDXCallSearch});
  auto * decAp = newSub (ui->menuDecode, "nbmMenuAp", tr ("AP and averaging of several periods"));   // voce 567, IK0NHT: «media di cosa, boh»
  // IC8TEM-Claude (16/12, voce 410, tabella approvata da IC8TEM: NBMODES-build/memoria/voce-410-gruppi-e-menu.md): AP
  // storico e filtro a priori in «AP e media»; «Meteor scatter», «Pulizia del segnale» e «Righe da mostrare» nuovi
  // IC8TEM-Claude (22/12, voce 567, IK0NHT; bozzetto approvato docs/bozzetti/V567-568-proposta.html): due gruppi col titolo
  // (una voce spenta in grassetto, come nei Profili). Il titolo delle medie si vede solo se ne segue almeno una
  auto heading = [this] (char const * name, QString const& text) {
      auto * a = new QAction {text, this};
      a->setObjectName (QLatin1String {name});
      a->setEnabled (false);
      auto f = a->font ();
      f.setBold (true);
      a->setFont (f);
      return a;
    };
  auto * apHead = heading ("nbmActApHeading", tr ("AP (a priori)"));
  auto * avgHead = heading ("nbmActAvgHeading", tr ("Averaging of several periods"));
  place (decAp, {apHead, ui->actionEnable_AP_FT8, ui->actionEnable_AP_JT65, ui->actionEnable_AP_DXcall, act ("nbmActApFilter"), act ("nbmActApVhf"),
                 ui->actionHide_AP_info, act ("nbmActApHistory"), act ("nbmActApParams"), SEP,
                 avgHead, ui->actionInclude_averaging, ui->actionInclude_correlation, ui->actionAuto_Clear_Avg});
  connect (decAp, &QMenu::aboutToShow, avgHead, [this, avgHead] {
      avgHead->setVisible (ui->actionInclude_averaging->isVisible () || ui->actionInclude_correlation->isVisible ()
                           || ui->actionAuto_Clear_Avg->isVisible ());
    });
  auto * decMs = newSub (ui->menuDecode, "nbmMenuMs", tr ("Meteor scatter"));
  place (decMs, {act ("nbmActMskDouble"), act ("nbmActFsk441N"), act ("nbmActSwl")});
  auto * decClean = newSub (ui->menuDecode, "nbmMenuClean", tr ("Signal cleaning"));
  place (decClean, {act ("nbmActNb2"), act ("nbmActMsNb"), act ("nbmActMsZap"), act ("nbmActMsCleanFsk"), m_nbmAgcc, act ("nbmActFskNoClicks")});
  auto * decRows = newSub (ui->menuDecode, "nbmMenuRows", tr ("Lines to show"));
  place (decRows, {act ("nbmActFiltersOn"), act ("nbmActFilters"), act ("nbmActHighlight"), SEP,
                   act ("nbmActBypass"), act ("nbmActCqOnly"), SEP,
                   act ("nbmActOnlyNew"), act ("nbmActHideB4"), act ("nbmActOnlyLotw"), act ("nbmActLotwOptions"), act ("nbmActWorkedByGroup"),
                   ui->actionHide_FT8_dupe_messages, act ("nbmActHidePartialTx")});   // voce 465: TX interrotte (JTDX)
  auto * decPc = newSub (ui->menuDecode, "nbmMenuPcPower", tr ("PC power"));
  place (decPc, {act ("nbmActFt8Light"), m_nbmAdaptLoad, sub ("nbmMenuThinning")});   // voce 742: leggero o pieno
  place (ui->menuDecode, {ui->menuMode->menuAction (), SEP,
                          ui->actionQuickDecode, ui->actionMediumDecode, ui->actionDeepestDecode, SEP,
                          act ("nbmActRc9"), act ("nbmActB8Extra"), m_nbmLateAct, ui->actionReduce_false_decodes, act ("nbmActDriftRecovery"),
                          sub ("nbmMenuDriftMax"), act ("nbmActDualSdr"), act ("nbmActRigRxBw"), SEP,
                          ui->menuParameters->menuAction (), decAp->menuAction (), decMs->menuAction (), decPc->menuAction (), SEP,
                          decClean->menuAction (), decRows->menuAction (), SEP,
                          ui->actionDisable_clicks_on_waterfall, ui->actionFull_Duplex_Mode, act ("nbmActQ65Pileup"),
                          act ("nbmActQ65MultiFtol"), act ("nbmActQ65Bessel")});   // voce 716

  // ---- Accessori: «Chi mi ascolta» (PSK Reporter) va in Finestre, accanto a «WSPR: chi ti ha ricevuto» ----
  if (m_nbmWinMenu)
    if (auto * who = act ("nbmActWhoHearsMe")) {detach (who); m_nbmWinMenu->addAction (who);}
  // IC8TEM-Claude (18/12, voce 503): l'elenco delle stazioni che mi ricevono, subito sotto
  if (m_nbmWinMenu)
    if (auto * heard = act ("nbmActHeardList")) {detach (heard); m_nbmWinMenu->addAction (heard);}

  // ---- Strumenti ----
  auto * toolsTx = newSub (ui->menuTools, "nbmMenuTxPower", tr ("TX power and SWR"));
  place (toolsTx, {sub ("nbmMenuSwr"), act ("nbmActAlc"), SEP, sub ("nbmMenuTuneDuration")});   // voce 99: durata di Accorda
  auto * toolsSrv = newSub (ui->menuTools, "nbmMenuServers", tr ("Servers for other programs"));
  place (toolsSrv, {act ("nbmActRigctld"), act ("nbmActTci"), act ("nbmActTciParams")});   // voce 525 seguito
  auto * toolsPower = findChild<QMenu *> (QStringLiteral ("nbmMenuRigPower"));   // voce 413, creato da nbmRigPowerSetup
  auto * toolsCal = newSub (ui->menuTools, "nbmMenuCalibration", tr ("Calibration"));
  place (toolsCal, {ui->actionErase_reference_spectrum, ui->actionMeasure_reference_spectrum, SEP,
                    ui->actionMeasure_phase_response, ui->view_phase_response_action, SEP,
                    ui->actionFrequency_calibration, ui->actionSolve_FreqCal});
  auto * toolsTests = newSub (ui->menuTools, "nbmMenuTests", tr ("Tests and comparisons"));
  // IC8TEM-Claude (8/12, B5): i due benchmark passano da Vista a Strumenti › Prove e confronti
  place (toolsTests, {act ("nbmActAcceptance"), m_nbmJtdxAct, m_nbmMshvAct, act ("nbmActAutoTest"), SEP,
                      act ("nbmApBenchmarkAction"), act ("nbmActDecoderBench")});
  place (ui->menuTools, {act ("nbmActCrossband"), act ("nbmActRs44"), act ("nbmActHfWide"), act ("nbmActMap65Qmap"), act ("nbmActStation"), act ("nbmActRotator"), act ("nbmActMsHot"), act ("nbmActMsMacros"), SEP,
                         toolsTx->menuAction (), toolsSrv->menuAction (), toolsPower ? toolsPower->menuAction () : nullptr, toolsCal->menuAction (), toolsTests->menuAction ()});

  // ---- Aiuto ----
  auto * helpGuides = newSub (ui->menuHelp, "nbmMenuGuides", tr ("Quick start guides"));
  place (helpGuides, {ui->actionFT8_DXpedition_Mode_User_Guide, ui->actionSuperFox_User_Guide, ui->actionQSG_FST4,
                      ui->actionQSG_Q65, ui->actionQSG_X250_M3, ui->actionQuick_Start_Guide_to_WSJT_X_2_7_and_QMAP});
  auto * helpDl = newSub (ui->menuHelp, "nbmMenuDownloads", tr ("Downloads"));
  place (helpDl, {ui->download_samples_action, ui->actionDownload_EME_Ephemeris_Chart});
  place (ui->menuHelp, {act ("nbmActManual"), SEP, ui->actionOnline_User_Guide, ui->actionLocal_User_Guide, ui->actionRelease_Notes,
                        helpGuides->menuAction (), helpDl->menuAction (), SEP,
                        ui->actionKeyboard_shortcuts, ui->actionSpecial_mouse_commands,
                        ui->actionShort_list_of_add_on_prefixes_and_suffixes, SEP,
                        act ("nbmActAdaptComputer"), act ("nbmActResources"), act ("nbmActUpdates"), act ("nbmActNotices"), act ("nbmActReport"), act ("nbmActSupportBundle"), act ("nbmActStationCheck"), act ("nbmActNetsReset"), act ("nbmActSplashAgain"), SEP,
                        act ("nbmActGithub"), act ("nbmActKofi"), SEP,
                        ui->actionCopyright_Notice, ui->actionTrademark_Policy, SEP,
                        ui->actionAbout});

  // ---- Barra: Profili prima di Aiuto (l'Aiuto resta in fondo) ----
  if (auto * prof = findChild<QMenu *> (QStringLiteral ("nbmMenuProfiles")))
    {
      menuBar ()->removeAction (prof->menuAction ());
      menuBar ()->insertMenu (ui->menuHelp->menuAction (), prof);
    }
  LOG_INFO ("Menu ad albero: riordino fatto");
  nbmMenuTestHooks ();
}

void MainWindow::nbmMenuTestHooks ()
{
  if (!qEnvironmentVariableIsSet ("NBM_TEST_GUI")) return;
  auto const dump = qEnvironmentVariable ("NBM_MENU_DUMP");
  auto const grabDir = qEnvironmentVariable ("NBM_MENU_GRAB");
  auto const popup = qEnvironmentVariable ("NBM_MENU_POPUP");   // png: ☰ › Automatismi aperti davvero sullo schermo
  // voce 412 (prova test_wsjtx_menu_tips): scrive i fumetti di tutti i menu ed esce, con errore se ne manca uno
  auto const tips = qEnvironmentVariable ("NBM_MENU_TIPS_CHECK");
  if (!tips.isEmpty ())
    {
      QTimer::singleShot (8000, this, [this, tips] {
          QFile f {tips};
          if (!f.open (QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {QCoreApplication::exit (2); return;}
          QTextStream out {&f};
          out.setCodec ("UTF-8");
          int missing = 0, menus = 0;
          for (auto * top : menuBar ()->actions ())
            if (top->menu ()) {++menus; missing += checkTips (out, top->menu (), top->text ().remove ('&'));}
          out << "voci senza fumetto: " << missing << '\n';
          out.flush ();
          f.close ();
          QCoreApplication::exit (missing || !menus ? 1 : 0);
        });
    }
  // IC8TEM-Claude (31/12, foto della 1.18): NBM_ACTION_GRAB=<objectName della voce>|<file.png> apre la finestra di una voce di
  // menu e la fotografa, poi la chiude: per le finestre senza una prova a vista propria (MAP65/QMAP, LiveCQ, profili, chiavi)
  auto const act = qEnvironmentVariable ("NBM_ACTION_GRAB").split (QLatin1Char ('|'));
  if (act.size () == 2)
    {
      // 1/1/2027: <prima voce>+<seconda voce>: la seconda sta nella finestra aperta dalla prima (registro › QSO non inviati)
      if (act[0].contains (QLatin1Char ('+')))
        QTimer::singleShot (7000, this, [this, act] {
            if (auto * a = findChild<QAction *> (act[0].section (QLatin1Char ('+'), 0, 0))) a->trigger ();
          });
      QTimer::singleShot (9500, this, [this, act] {
          auto const before = QApplication::topLevelWidgets ();
          QTimer::singleShot (1500, qApp, [this, act, before] {
              for (auto * w : QApplication::topLevelWidgets ())
                if (w != this && w != m_wideGraph.data () && w->isVisible () && w->isWindow () && w->windowType () != Qt::ToolTip && !before.contains (w))
                  {
                    bool const ok = w->grab ().save (act[1]);
                    LOG_INFO ("Prova NBM_ACTION_GRAB: " << act[0] << " " << w->width () << "x" << w->height () << " (minimo "
                              << w->minimumSizeHint ().width () << ")" << (ok ? "" : " (errore)"));
                    if (auto * d = qobject_cast<QDialog *> (w)) d->reject ();
                    return;
                  }
              LOG_INFO ("Prova NBM_ACTION_GRAB: " << act[0] << ": nessuna finestra nuova");
            });
          QString const name = act[0].section (QLatin1Char ('+'), -1);
          QAction * a = findChild<QAction *> (name);
          for (auto * w : QApplication::topLevelWidgets ()) if (!a) a = w->findChild<QAction *> (name);   // finestra senza padre
          if (a) a->trigger ();
          else LOG_INFO ("Prova NBM_ACTION_GRAB: voce non trovata " << act[0]);
        });
    }
  // IC8TEM-Claude (1/1/2027, foto della 1.19): NBM_BOX_DEMO=<esci|attesa|decoder|limite|corretto>|<file.png> mostra un riquadro che in
  // prova non si apre da solo (voci 935, 929 e 927) e lo fotografa; «limite» e' un avviso nella finestra principale
  auto const box = qEnvironmentVariable ("NBM_BOX_DEMO").split (QLatin1Char ('|'));
  if (box.size () == 2)
    QTimer::singleShot (9500, this, [this, box] {
        QTimer::singleShot (1500, this, [this, box] {
            QWidget * w = box[0] == "limite" ? this : nullptr;
            for (auto * t : QApplication::topLevelWidgets ())
              if (!w && t->isVisible () && (t->objectName () == "nbmConfirmExit" || t->objectName () == "nbmDecoderDownBox" || t->objectName () == "nbmFixBox" || t == m_nbmExitAtEndWindow)) w = t;
            LOG_INFO ("Prova NBM_BOX_DEMO: " << box[0] << (w && w->grab ().save (box[1]) ? " fotografato" : ": niente da fotografare"));
            if (auto * d = w == this ? nullptr : qobject_cast<QDialog *> (w)) d->reject ();
          });
        QStringList const calls {QStringLiteral ("DL5EAG"), QStringLiteral ("IK0XYZ/P")};
        if (box[0] == "esci")
          {
            nbm::ExitQuestion q;
            q.state = [calls] {return nbm::ExitState {calls, true, true, true};};
            q.haltTx = [] {};
            nbm::confirmExit (this, q);
          }
        else if (box[0] == "attesa")
          {
            m_nbmExitAtEndWindow = nbm::exitPendingWindow (this, calls, QStringLiteral ("14:35"), [] {});
            m_nbmExitAtEndWindow->show ();
          }
        else if (box[0] == "decoder") nbmDecoderDownBox (QStringLiteral ("nbmodes-decoder: exit code 0xC0000005"));
        else if (box[0] == "limite") nbmAwayStop (15);
        else if (box[0] == "corretto")   // voce 940
          nbmQsosCorrected ({qMakePair (QStringLiteral ("<CALL:6>DL5EAG <QSO_DATE:8>20270101 <TIME_ON:6>041500 <BAND:3>20m <MODE:3>FT8 <EOR>"),
                                        QStringLiteral ("<CALL:6>DL5EAH <QSO_DATE:8>20270101 <TIME_ON:6>041500 <BAND:3>20m <MODE:3>FT8 <EOR>"))}, false);
      });
  if (dump.isEmpty () && grabDir.isEmpty () && popup.isEmpty ()) return;
  // a fine avvio: alcune voci (modo, configurazione) cambiano visibilita' dopo il costruttore
  QTimer::singleShot (8000, this, [this, dump, grabDir, popup] {
      if (!dump.isEmpty ())
        {
          QFile f {dump};
          if (f.open (QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
            {
              QTextStream out {&f};
              out.setCodec ("UTF-8");
              for (auto * top : menuBar ()->actions ())
                {
                  out << "== " << top->text ().remove ('&') << (top->isVisible () ? "" : "  (hidden)") << '\n';
                  if (top->menu ())
                    {
                      // l'aboutToShow aggiorna le voci dinamiche e la visibilita' dei sottomenu
                      Q_EMIT top->menu ()->aboutToShow ();
                      dumpMenu (out, top->menu (), 1);
                    }
                }
              // tutte le QAction della finestra (per il confronto prima/dopo)
              out << "\n== ALL ACTIONS\n";
              QStringList all;
              for (auto * a : findChildren<QAction *> ())
                {
                  if (a->isSeparator ()) continue;
                  QStringList where;
                  for (auto * w : a->associatedWidgets ())
                    if (w == this) where << QStringLiteral ("<finestra>");   // voce 400: scorciatoia che scatta ovunque
                    else if (qobject_cast<QMenu *> (w) || qobject_cast<QMenuBar *> (w))
                      where << (qobject_cast<QMenu *> (w) ? static_cast<QMenu *> (w)->title ().remove ('&') : QStringLiteral ("<barra>"));
                  all << QString {"%1 | %2 | %3 | chk=%4%5 | en=%6 vis=%7 | in: %8"}
                    .arg (a->objectName (), a->text ().remove ('&'), a->shortcut ().toString ())
                    .arg (a->isCheckable () ? (a->isChecked () ? "1" : "0") : "-")
                    .arg (a->actionGroup () && a->actionGroup ()->isExclusive () ? " excl" : "")
                    .arg (a->isEnabled () ? 1 : 0).arg (a->isVisible () ? 1 : 0)
                    .arg (where.join (", "));
                }
              all.sort ();
              for (auto const& l : all) out << l << '\n';
            }
        }
      if (!grabDir.isEmpty ())
        {
          QDir {}.mkpath (grabDir);
          int i = 0;
          for (auto * top : menuBar ()->actions ())
            if (top->menu ())
              {
                Q_EMIT top->menu ()->aboutToShow ();
                grabMenu (top->menu (), grabDir, QString {"%1-%2"}.arg (i++)
                          .arg (top->text ().remove ('&').replace (QRegularExpression {"[^A-Za-z0-9]+"}, "-")));
              }
        }
      LOG_INFO ("Menu ad albero: prova scritta (" << dump << " " << grabDir << ")");
      if (popup.isEmpty ()) return;
      // apertura vera (voce 400): ☰ dal pulsante della fascia (compatta, MSHV) o dalla barra, poi il sottomenu
      // NBM_MENU_POPUP_SUB (di serie Automatismi) con la freccia a destra; foto dello schermo con finestra e menu
      auto * root = findChild<QMenu *> (QStringLiteral ("nbmMenuMain"));
      if (!root) return;
      // voce 412: NBM_MENU_POPUP_TIP=<objectName> ferma il puntatore su una voce (sottomenu in catena in
      // NBM_MENU_POPUP_SUB, separati da virgole) e fotografa solo finestra, menu e fumetto, mai il resto dello schermo
      if (qEnvironmentVariableIsSet ("NBM_MENU_POPUP_TIP")) {menuTipShot (this, popup); return;}
      auto const wanted = qEnvironmentVariable ("NBM_MENU_POPUP_SUB", QStringLiteral ("nbmMenuAutomation"));
      auto * sub = findChild<QMenu *> (wanted);
      raise ();
      activateWindow ();
      auto * ham = findChild<QToolButton *> (QStringLiteral ("nbmHamburger"));
      if (ham && ham->isVisible ()) root->popup (ham->mapToGlobal (QPoint {0, ham->height ()}));
      else menuBar ()->setActiveAction (root->menuAction ());
      QTimer::singleShot (800, this, [this, popup, root, sub] {
          if (sub)
            {
              root->setActiveAction (sub->menuAction ());
              QKeyEvent key {QEvent::KeyPress, Qt::Key_Right, Qt::NoModifier};
              QCoreApplication::sendEvent (root, &key);
            }
          QTimer::singleShot (800, this, [this, popup, root, sub] {
              QRect r {mapToGlobal (QPoint {}), size ()};
              for (auto * m : {root, sub}) if (m && m->isVisible ()) r |= m->geometry ();
              if (auto * scr = screen ())
                scr->grabWindow (0, r.x () - scr->geometry ().x (), r.y () - scr->geometry ().y (),
                                 r.width (), r.height ()).save (popup);
              LOG_INFO ("Menu ad albero: foto del menu aperto in " << popup);
              if (sub) sub->hide ();
              root->hide ();
            });
        });
    });
}
