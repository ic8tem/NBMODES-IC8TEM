// IC8TEM-Claude (18/12, voce 496 pezzo 4, IC8TEM: «Spiego cosa fare»): decoder o DLL mancanti all'avvio (antivirus),
// regole pure (widgets/NbmDecoderMissing.hpp). Dal 22/12 (voce 651) anche i messaggi di guasto con la TX accesa
// (widgets/NbmTxMessage.hpp): la TX ferma prima, e nessuno che la riaccende finche' sono aperti
#include <QtTest>
#include <QFile>

#include "widgets/NbmDecoderMissing.hpp"
#include "widgets/NbmTxMessage.hpp"

using namespace nbm::decmissing;

class TestNbmDecoderMissing : public QObject
{
  Q_OBJECT

  // il sorgente senza i commenti: un nome scritto in un commento non conta
  static QString source (char const * name)
  {
    QFile f {QStringLiteral (NBM_SOURCE_DIR "/") + QLatin1String (name)};
    if (!f.open (QIODevice::ReadOnly)) return {};
    QStringList out;
    for (auto const& line : QString::fromUtf8 (f.readAll ()).remove (QLatin1Char ('\r')).split (QLatin1Char ('\n')))
      out << (line.trimmed ().startsWith (QLatin1String ("//")) ? QString {} : line.section (QStringLiteral ("   //"), 0, 0));
    return out.join (QLatin1Char ('\n'));
  }

  // il corpo di una funzione, dalla firma alla graffa che chiude in prima colonna
  static QString body (QString const& text, QString const& signature)
  {
    int const from = text.indexOf (signature);
    int const to = from < 0 ? -1 : text.indexOf (QStringLiteral ("\n}\n"), from);
    return to < 0 ? QString {} : text.mid (from, to - from);
  }

private Q_SLOTS:
  void cause_ ()
  {
    // eseguibile in quarantena: non parte e non c'e'
    QCOMPARE (cause (true, false, 0, false), Cause::Exe);
    QCOMPARE (cause (false, true, 1, false), Cause::Exe);
    // c'e' ma Windows non lo avvia (antivirus che lo blocca)
    QCOMPARE (cause (true, false, 0, true), Cause::Blocked);
    // DLL mancante: il caricatore esce con 0xC0000135 (anche come int negativo)
    QCOMPARE (cause (false, true, int (0xC0000135u), true), Cause::Dll);
    QCOMPARE (cause (false, true, -1073741515, true), Cause::Dll);
    QCOMPARE (cause (false, true, int (0xC000007Bu), true), Cause::Dll);
    // altre uscite durante l'avvio o dopo: come prima
    QCOMPARE (cause (false, true, 3, true), Cause::None);
    QCOMPARE (cause (false, false, int (0xC0000135u), true), Cause::None);
    QCOMPARE (cause (false, false, 0, false), Cause::None);   // uscita dopo l'avvio: e' il pezzo 1
  }

  void dllMancanti ()
  {
    QStringList present {"libgcc_s_seh-1.dll", "libgfortran-5.dll", "libquadmath-0.dll", "libwinpthread-1.dll",
                         "libstdc++-6.dll", "libgomp-1.dll", "libfftw3f-3.dll", "libfftw3f_threads-3.dll"};
    auto exists = [&present] (QString const& n) {return present.contains (n);};
    QVERIFY (missingDlls (exists).isEmpty ());
    present.removeAll ("libfftw3f-3.dll");
    QCOMPARE (missingDlls (exists), QStringList {"libfftw3f-3.dll"});
    // a 32 bit c'e' libgcc_s_dw2-1.dll al posto di quella seh: non manca niente
    present << "libfftw3f-3.dll";
    present.removeAll ("libgcc_s_seh-1.dll");
    present << "libgcc_s_dw2-1.dll";
    QVERIFY (missingDlls (exists).isEmpty ());
    present.removeAll ("libgcc_s_dw2-1.dll");
    QCOMPARE (missingDlls (exists), QStringList {"libgcc_s_seh-1.dll"});
  }

  void nomeSenzaEstensione ()
  {
    // il decoder si lancia come «nbmodes-decoder»: il file vero ha «.exe» su Windows
    QCOMPARE (exeFile ("C:/NBMODES/bin/nbmodes-decoder", true), QString {"C:/NBMODES/bin/nbmodes-decoder.exe"});
    QCOMPARE (exeFile ("C:/NBMODES/bin/nbmodes-decoder.exe", true), QString {"C:/NBMODES/bin/nbmodes-decoder.exe"});
    QCOMPARE (exeFile ("C:/NB.MODES/bin/nbmodes-wsprd", true), QString {"C:/NB.MODES/bin/nbmodes-wsprd.exe"});
    QCOMPARE (exeFile ("/opt/nbmodes/bin/jt9", false), QString {"/opt/nbmodes/bin/jt9"});
    QCOMPARE (exeFile ("", true), QString {});
  }

  void unaVoltaPerFile ()
  {
    // niente cicli di popup per wsprd lanciato a ogni periodo
    QStringList shown;
    QVERIFY (firstTime (shown, "C:/NBMODES/bin/nbmodes-wsprd.exe"));
    QVERIFY (!firstTime (shown, "C:/NBMODES/bin/nbmodes-wsprd.exe"));
    QVERIFY (!firstTime (shown, "c:/nbmodes/bin/NBMODES-WSPRD.EXE"));
    QVERIFY (firstTime (shown, "C:/NBMODES/bin/nbmodes-decoder.exe"));
  }

  // voce 651: l'antivirus che mette il decoder in quarantena e' un caso di Windows; sul Mac il popup non ne parla
  void testiPerSistema ()
  {
    QString const exe {"C:\\NBMODES\\bin\\nbmodes-decoder.exe"};
    auto const win = popupText (Os::Windows, exe);
    QVERIFY (win.contains (exe) && win.contains ("antivirus") && win.contains ("quarantine"));
    QVERIFY (barTip (Os::Windows).contains ("antivirus"));
    QString const jt9 {"/Applications/NBMODES-IC8TEM.app/Contents/MacOS/jt9"};
    for (auto os : {Os::Mac, Os::Linux})
      {
        auto const t = popupText (os, jt9);
        QVERIFY (t.contains (jt9));
        QVERIFY (t.contains ("nstall") && t.contains ("Your settings and your log stay."));
        QVERIFY (t.endsWith ("Until the file is back, decoding does not start."));
        for (auto word : {"antivirus", "quarantine", "Windows"})
          {
            QVERIFY2 (!t.contains (word, Qt::CaseInsensitive), word);
            QVERIFY2 (!barTip (os).contains (word, Qt::CaseInsensitive), word);
          }
      }
    QVERIFY (popupText (Os::Mac, jt9).contains (".dmg"));
    QVERIFY (!popupText (Os::Linux, jt9).contains (".dmg"));
#ifdef Q_OS_WIN
    QCOMPARE (thisOs (), Os::Windows);
#else
    QVERIFY (Os::Windows != thisOs ());
#endif
  }

  // voce 651: che cosa conta come TX accesa, e chi la puo' riaccendere
  void messaggioDiGuasto ()
  {
    using namespace nbm::txmsg;
    QVERIFY (!on (Tx {}));
    Tx enabled; enabled.enabled = true;
    Tx onAir; onAir.onAir = true;
    Tx starting; starting.starting = true;
    Tx tuner; tuner.tuner = true;
    for (auto const& t : {enabled, onAir, starting, tuner}) QVERIFY (on (t));

    int open = 0;
    QVERIFY (!refused (false, open));
    {
      Hold const first {open};
      QVERIFY (refused (false, open));
      {
        Hold const second {open};            // con il primo aperto gli eventi girano: puo' arrivarne un altro
        QCOMPARE (open, 2);
      }
      QVERIFY (refused (false, open));       // il primo e' ancora davanti a Halt TX
    }
    QVERIFY (!refused (false, open));        // dopo l'OK Abilita TX torna all'operatore
    QVERIFY (refused (true, open));          // voce 604: decoder fuori uso, fino alla chiusura
  }

  // i collegamenti veri, letti dai sorgenti
  void primaLaTxPoiIlMessaggio ()
  {
    auto const v496 = source ("widgets/mainwindow_v496.cpp");
    auto const popup = body (v496, "bool MainWindow::nbmDecoderMissingPopup");
    int const shown = popup.indexOf ("box.exec ()");
    QVERIFY (shown > 0);
    int const stop = popup.indexOf ("nbmMessageStopTx (");
    int const hold = popup.indexOf ("nbm::txmsg::Hold");
    QVERIFY2 (stop > 0 && stop < shown, "la TX si ferma prima di aprire il popup");
    QVERIFY2 (hold > 0 && hold < shown, "a popup aperto la TX non si riaccende");
    auto const stopTx = body (v496, "void MainWindow::nbmMessageStopTx");
    for (auto part : {"nbmCallArmHalt ()", "m_nbmHuntTxBlocked = m_nbmMaHalt = true", "nbmFaultTxHold ()", "requestTxStop (",
                      "m_config.stop_ptt_test ()", "setBestSPArmed (false)", "cancelAutomaticCQSelection ()",
                      "ui->DX_Call_Button->click ()"})   // armati a TX spenta la accenderebbero loro
      QVERIFY2 (stopTx.contains (part), part);
    // il Test PTT delle Impostazioni lo sa solo Configuration, e il messaggio copre il suo pulsante
    QVERIFY (body (v496, "void MainWindow::nbmDecoderLostStopTx").contains ("m_config.stop_ptt_test ()"));

    auto const audio = body (source ("widgets/mainwindow_show_messages.cpp"), "void MainWindow::showSoundOutError");
    int const box = audio.indexOf ("MessageBox::");
    QVERIFY (box > 0);
    int const only = audio.indexOf ("opensDialog (action)");
    QVERIFY2 (only > 0 && only < box, "se la TX continua niente finestra");
    int const gap = audio.indexOf ("QStringLiteral (\"txgap\")", only);
    QVERIFY2 (gap > only && gap < box && audio.mid (gap, 120).contains ("Kind::Once"), "l'avviso resta finche' lo si chiude");
    int const held = audio.indexOf ("nbm::txmsg::Hold");
    QVERIFY (held > 0 && held < box);
  }

  // la radio che cade con le Impostazioni aperte: il messaggio lo apre Configuration, la TX e' della finestra principale
  void laRadioCheCade ()
  {
    auto const config = source ("Configuration.cpp");
    for (auto signature : {"void Configuration::impl::handle_transceiver_failure", "bool Configuration::impl::have_rig ()"})
      {
        auto const f = body (config, signature);
        int const box = f.indexOf ("MessageBox::");
        QVERIFY2 (box > 0, signature);
        int const before = f.indexOf ("rig_fault_message (true)");
        QVERIFY2 (before > 0 && before < box, signature);
        QVERIFY2 (f.indexOf ("rig_fault_message (false)") > box, signature);
      }
    auto const window = source ("widgets/mainwindow.cpp");
    int const slot = window.indexOf ("&Configuration::rig_fault_message");
    QVERIFY (slot > 0);
    auto const handler = window.mid (slot, 260);
    QVERIFY (handler.contains ("nbmMessageStopTx (") && handler.contains ("m_nbmTxMessages += open ? 1 : -1"));
    // l'avviso della ROS alta si apre senza exec (): il pedale non rimette la portante finche' e' a video
    QVERIFY (body (source ("widgets/mainwindow_v496.cpp"), "bool MainWindow::nbmTxHeldByMessage").contains ("m_swrWarning"));
    // sottobanda WSPR dei 30 m: anche il Tune si ferma prima del messaggio, come per il Fox
    // Dalla voce 726 il controllo e' in wsprGuardBlocksTx (mainwindow_jtty.cpp) e il messaggio esce in differita: la TX e il
    // Tune si fermano nello stesso giro di guiUpdate, prima che la finestra si apra
    int const guard = window.indexOf ("if (wsprGuardBlocksTx ()) {");
    int const guardEnd = window.indexOf ("\n    }\n", guard);
    QVERIFY (guard > 0 && guardEnd > guard);
    auto const stops = window.mid (guard, guardEnd - guard);
    QVERIFY (stops.contains ("m_bTxTime=false") && stops.contains ("auto_tx_mode (false)") && stops.contains ("stop_tuning ()"));
    auto const guardBody = body (source ("widgets/mainwindow_jtty.cpp"), "bool MainWindow::wsprGuardBlocksTx (bool byOperator)");
    int const deferred = guardBody.indexOf ("QTimer::singleShot (0, this");
    QVERIFY (deferred > 0 && guardBody.indexOf ("tr (\"WSPR Guard Band\")") > deferred);
  }

  void daNessunaStrada ()
  {
    auto const slots_ = source ("widgets/mainwindow_slots.cpp");
    QVERIFY (body (slots_, "bool MainWindow::canEnableAutoTx").contains ("nbmTxHeldByMessage ()"));
    QVERIFY (body (slots_, "void MainWindow::setTuneEnabled").contains ("nbmTxHeldByMessage ()"));
    QVERIFY (body (source ("widgets/mainwindow_jtty.cpp"), "void MainWindow::enqueueJttySegments").contains ("nbmTxHeldByMessage ()"));
    // WSPR: dopo l'accordo di fine cambio banda il beacon rimette Abilita TX senza passare da canEnableAutoTx
    auto const window = source ("widgets/mainwindow.cpp");
    int const restore = window.indexOf ("case BeaconTx::ActionKind::RestoreAuto:");
    QVERIFY (restore > 0);
    QVERIFY (window.mid (restore, window.indexOf ("m_auto = true;", restore) - restore).contains ("nbmTxHeldByMessage ()"));
  }

  // seconda e terza revisione: dopo un guasto a TX accesa, se il DX ripeteva, Wait & Reply (acceso di serie) la riaccendeva da
  // solo: dopo l'OK, e senza nessun messaggio quando la radio, l'audio o il PC tornavano. Il piano lo prova test_qso_reaction
  // (automaticReplyWaitsAfterFault, udpReplyAfterFault), qui i collegamenti
  void dopoUnGuastoLaRiaccendeLOperatore ()
  {
    auto const v496 = source ("widgets/mainwindow_v496.cpp");
    auto const hold = body (v496, "void MainWindow::nbmFaultTxHold ()");
    // TX che doveva ripartire da sola fra 1,5 s, accordatore della radio in attesa, Best S+P: la radio che cade a Impostazioni
    // chiuse non passa da requestTxStop
    for (auto part : {"nbmCallArmHalt ()", "TxAgainTimer.stop ()", "m_pendingRigTune = false", "setBestSPArmed (false)",
                      "m_nbmHuntTxBlocked = m_nbmMaHalt = m_nbmFaultTxHeld = true"})
      QVERIFY2 (hold.contains (part), part);
    // solo a TX accesa: con la radio spenta all'avvio di NBMODES le risposte automatiche restano
    auto const stopTx = body (v496, "void MainWindow::nbmMessageStopTx");
    QVERIFY (stopTx.indexOf ("if (txOn)") > 0 && stopTx.indexOf ("nbmFaultTxHold ()") > stopTx.indexOf ("if (txOn)"));
    QVERIFY (stopTx.indexOf ("nbmFaultTxHold ()") < stopTx.indexOf ("else"));
    QVERIFY (body (source ("widgets/mainwindow.cpp"), "void MainWindow::handle_transceiver_failure")
             .contains ("if (nbmTxOnOrStarting ()) nbmFaultTxHold ();"));
    auto const anomalies = source ("widgets/mainwindow_anomalie.cpp");
    auto const stalled = body (anomalies, "QString MainWindow::nbmAudioStalled");
    QVERIFY (stalled.indexOf ("if (!txOn) return {};") > 0
             && stalled.indexOf ("nbmFaultTxHold ()") > stalled.indexOf ("if (!txOn) return {};"));
    for (auto name : {"void MainWindow::nbmPcSuspending ()", "void MainWindow::nbmPcResumed ("})
      QVERIFY2 (body (anomalies, name).contains ("if (txOn) nbmFaultTxHold ();"), name);
    QVERIFY (body (source ("widgets/mainwindow.cpp"), "bool MainWindow::nbmGuiWatchTxHeld ()").contains ("nbmFaultTxHold ()"));

    auto const window = source ("widgets/mainwindow.cpp");
    // la seconda delle due omonime: la prima la chiama
    auto const snapshots = window.mid (window.indexOf (QStringLiteral ("MainWindow::qsoReactionSnapshot(")) + 40);
    QVERIFY (body (snapshots, "MainWindow::qsoReactionSnapshot(").contains ("snapshot.automaticReplyHeld = m_nbmFaultTxHeld"));
    auto const hound = body (window, "void MainWindow::hound_reply");
    QVERIFY (hound.indexOf ("if (m_nbmFaultTxHeld)") > 0 && hound.indexOf ("else auto_tx_mode (true)") > hound.indexOf ("if (m_nbmFaultTxHeld)"));
    // il pulsante giallo dice che la TX puo' partire da sola
    auto const colour = body (window, "void MainWindow::check_button_color");
    QVERIFY (colour.contains ("bool const txHeld = nbmSwrTxBlocked () || m_nbmFaultTxHeld;")
             && colour.contains ("txHeld ? EnableTxWarning::NONE"));
    QVERIFY (body (source ("widgets/mainwindow_show_messages.cpp"), "void MainWindow::showSoundOutError").contains ("nbmFaultTxHold ()"));
    // e chi tace lo dice
    QVERIFY (body (window, "MainWindow::processWaitReplyCall(").contains ("if (plan.heldAfterFault) nbmFaultTxHeldNote ("));
    QVERIFY (body (window, "void MainWindow::replyToCQ (").contains ("else if (plan.heldAfterFault) nbmFaultTxHeldNote ("));
    // in tutte le viste: la barra di stato si vede solo in quella JTDX
    QVERIFY (body (v496, "void MainWindow::nbmFaultTxHeldNote (").contains ("nbmShowAlert (QStringLiteral (\"txheld\")"));
  }

  // la tenuta finisce solo con un gesto dell'operatore. Wait & Call e l'aggancio armati dopo il guasto: il DX che lo chiamava
  // direttamente restava senza risposta, con il pulsante giallo. In JTTY Abilita TX non c'e'
  void laTenutaFinisceConUnGesto ()
  {
    auto const end = body (source ("widgets/mainwindow_v496.cpp"), "void MainWindow::nbmFaultTxHoldEnd ()");
    QVERIFY (end.contains ("m_nbmFaultTxHeld = false;") && end.contains ("nbmClearAlert (QStringLiteral (\"txheld\"))"));
    auto const slots_ = source ("widgets/mainwindow_slots.cpp");
    QVERIFY (body (slots_, "bool MainWindow::installAutoTxEnabled").contains ("if (checked) nbmFaultTxHoldEnd ();"));
    auto const waitCall = body (slots_, "void MainWindow::on_DX_Call_Button_clicked");
    int const armed = waitCall.indexOf ("wait_and_call = true;");
    QVERIFY (armed > 0 && waitCall.indexOf ("nbmFaultTxHoldEnd ()") > armed
             && waitCall.indexOf ("nbmFaultTxHoldEnd ()") < waitCall.indexOf ("} else {", armed));   // non quando si disarma
    auto const lock = body (source ("widgets/mainwindow_nbmcallarm.cpp"), "void MainWindow::nbmCallArmToggle ()");
    QVERIFY (lock.indexOf ("nbmFaultTxHoldEnd ()") > lock.indexOf ("else if (now)")
             && lock.indexOf ("nbmFaultTxHoldEnd ()") < lock.indexOf ("AGGANCIO: armato su"));
    auto const jtty = source ("widgets/mainwindow_jtty.cpp");
    for (auto name : {"void MainWindow::setJttyPttEnabled", "void MainWindow::commitJttyLiveEntry()"})
      {
        auto const code = body (jtty, name);
        QVERIFY2 (code.indexOf ("nbmFaultTxHoldEnd ()") > code.indexOf ("prepare_radio_mode ()"), name);
      }
    // da nessun'altra parte
    int found = 0;
    for (auto file : {"widgets/mainwindow.cpp", "widgets/mainwindow_slots.cpp", "widgets/mainwindow_v496.cpp",
                      "widgets/mainwindow_nbmcallarm.cpp", "widgets/mainwindow_jtty.cpp", "widgets/mainwindow_anomalie.cpp"})
      found += source (file).count ("nbmFaultTxHoldEnd ();") + source (file).count ("m_nbmFaultTxHeld = false;");
    QCOMPARE (found, 6);
    // passando in JTTY il riquadro «premi Abilita TX» si toglie: il pulsante li' non c'e'
    QVERIFY (body (source ("widgets/mainwindow.cpp"), "void MainWindow::WSPR_config")
             .contains ("if (jtty) nbmClearAlert (QStringLiteral (\"txheld\"));"));
  }

  // wsprd (voce 928, test_nbm_wsprd_fault) e lo script della stazione non passano dai messaggi che chiudono NBMODES
  void iProcessiDiWspr ()
  {
    auto const text = source ("widgets/mainwindow.cpp");
    QVERIFY (!text.isEmpty ());
    QVERIFY2 (!text.contains ("subProcessFailed (&p1"), "wsprd: un suo guasto non chiude NBMODES");
    QVERIFY2 (!text.contains ("subProcessError (&p1"), "wsprd: un suo guasto non chiude NBMODES");
    QVERIFY2 (!text.contains ("subProcessFailed (&p3"), "user_hardware: nessuna finestra davanti a Halt TX");
    QVERIFY2 (!text.contains ("subProcessError (&p3"), "user_hardware: un suo guasto non chiude NBMODES");
    // dopo l'OK NBMODES si chiude: ora lo dice il messaggio, come quelli del decoder
    auto const messages = source ("widgets/mainwindow_show_messages.cpp");
    for (auto name : {"bool MainWindow::subProcessFailed (QString", "void MainWindow::subProcessError (QString"})
      QVERIFY2 (body (messages, name).contains ("tr (\"NBMODES will now close.\")"), name);
  }

  // IC8TEM-Claude (1/1/2027, voce 929): decoder che non riparte dopo le riprove: NBMODES resta aperto, con la TX ferma
  void decoderFermoNbmodesAperto ()
  {
    auto const v496 = source ("widgets/mainwindow_v496.cpp");
    auto const failed = body (v496, "bool MainWindow::nbmDecoderReplacementFailed");
    for (auto part : {"Kind::StopFailed == failure.kind", "Kind::StateUnavailable == failure.kind", "nbmDecoderStaysDown (failure, !popup);"})
      QVERIFY2 (failed.contains (part), part);
    auto const down = body (v496, "void MainWindow::nbmDecoderStaysDown");
    // «Sì, fermala subito»: la TX si ferma al primo tentativo fallito, prima di contare le riprove
    int const stop = failed.indexOf ("if (nbm::decrestart::txBlocked (true, m_mode)) nbmMessageStopTx (");
    int const flag = failed.indexOf ("m_nbmDecoderDown = true;");
    QVERIFY (failed.indexOf ("if (!m_nbmDecoderDown)") > 0 && stop > failed.indexOf ("if (!m_nbmDecoderDown)"));
    QVERIFY (stop < flag && flag < failed.indexOf ("startRetryDelayMs ("));
    QCOMPARE (v496.count ("m_nbmDecoderDown = true;"), 1);
    // un decoder mai pronto e WSPR che tiene la decodifica: resta «Riprova»
    QVERIFY (body (v496, "void MainWindow::nbmDecoderExitRestart").contains ("m_nbmDecExitPending = false;"));
    // ripartito: si dice che la TX e' rimasta spenta, ma solo se era accesa
    auto const ready = body (v496, "void MainWindow::nbmV496Setup");
    QVERIFY (ready.indexOf ("wasDown = m_nbmDecoderDown;") > 0
             && ready.indexOf ("wasDown = m_nbmDecoderDown;") < ready.indexOf ("m_nbmDecoderDown = false;"));
    QVERIFY (ready.contains ("if (wasDown && m_nbmFaultTxHeld)"));
    QVERIFY (!down.contains ("close ()") && !down.contains ("m_valid"));
    // niente finestra che blocca log e radio
    auto const box = body (v496, "void MainWindow::nbmDecoderDownBox");
    QVERIFY (box.contains ("Qt::NonModal") && !box.contains ("exec ()") && box.contains ("nbmDecoderRetry ()"));
    // la TX resta ferma da ogni strada finche' il decoder non e' pronto
    QVERIFY (body (v496, "bool MainWindow::nbmTxHeldByMessage").contains ("m_nbmDecoderDown"));
    // tranne in MSK144, che decodifica dentro NBMODES («Sì, in MSK144 resta»); uscendone la TX si ferma
    QVERIFY (body (v496, "bool MainWindow::nbmTxHeldByMessage").contains ("txBlocked (m_nbmDecoderDown, m_mode)"));
    auto const change = body (source ("widgets/mainwindow_modes.cpp"), "bool MainWindow::configureMode (QString");
    int const before = change.indexOf ("txAllowed = !nbm::decrestart::txBlocked");
    int const setup = change.indexOf ("configureModeSetup (mode)");
    QVERIFY (before > 0 && before < setup && setup < change.indexOf ("nbmMessageStopTx ("));
    QCOMPARE (v496.count ("m_nbmDecoderDown = false;"), 1);
    QVERIFY (body (v496, "void MainWindow::nbmV496Setup").contains ("m_nbmDecoderDown = false;"));
    // «Riprova» anche nel riquadro rosso, che in questo caso non si chiude
    QVERIFY (source ("widgets/mainwindow_nbmlayout.cpp").contains ("nbmDecoderRetryOffered ()) html += link (\"decoderretry\""));
  }

  // voce 651: i testi della finestra d'avvio dicono il nome di questo programma
  void iTestiDellAvvio ()
  {
    auto const text = source ("main.cpp");
    QVERIFY (!text.isEmpty ());
    QVERIFY (!text.contains ("pre-release version of WSJT-X"));
    int at = -1;
    int found = 0;
    while ((at = text.indexOf (QRegularExpression {"translate \\(\"main\", \"[^\"]*WSJT-X"}, at + 1)) >= 0)
      {
        ++found;
        auto const before = text.mid (qMax (0, at - 40), qMin (40, at));
        QVERIFY2 (before.contains ("our_name ("), qPrintable (text.mid (at, 80)));
      }
    QCOMPARE (found, 2);
  }
};

QTEST_GUILESS_MAIN (TestNbmDecoderMissing)

#include "test_nbm_decoder_missing.moc"
