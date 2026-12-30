// NBMODES-IC8TEM - profili completi: radio, audio e tutte le impostazioni (GPLv3)
//
// IC8TEM-Claude (22/12, voce 650, chiesta da Luca IZ5MMT, Maurizio IU1MJS e Carmelo IT9RWB (voce 437); IC8TEM: «un sistema
// di profili pesante che cambi impostazioni del programma, radio, audio, etc..»): sono le Configurazioni di WSJT-X
// (MultiSettings). Il profilo in uso sta in cima al .ini, gli altri in [MultiSettings] <nome>/...; il cambio chiude e
// riapre la finestra nello stesso programma. Qui solo decisioni pure e lettura del .ini, cosi' si provano senza la
// finestra principale (test_nbm_full_profiles, test_nbm_multi_settings).
#ifndef NBM_FULL_PROFILES_HPP__
#define NBM_FULL_PROFILES_HPP__

#include <QByteArray>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QUuid>
#include <QVariant>
#include <QVariantMap>

namespace nbm
{
  namespace fullprof
  {
    constexpr char const * kRoot = "MultiSettings";
    constexpr char const * kCurrentName = "CurrentName";
    constexpr char const * kPlaceHolder = "MultiSettingsPlaceHolder";
    // gruppo comune a tutti i profili completi: il nome contiene «MultiSettings», e per questo ne' un cambio di profilo ne'
    // una copia lo toccano (nemmeno nelle versioni vecchie), ma non e' un profilo
    constexpr char const * kShared = "NbmMultiSettingsShared";
    // QSO di questo profilo che aspettano di andare a Wavelog, QRZ o Club Log (holdQueue): una copia del profilo non li ripete
    constexpr char const * kHeld = "NBM/Held/";
    // profilo completo usato l'ultima volta: suoi sono il leggero in uso e i QSO rimasti in coda
    constexpr char const * kLastFull = "NbmMultiSettingsShared/LastFull";

    // segno, nello stato del blocco, della riga «=== profilo ===» in fondo alle righe rimesse dopo un cambio: quelle sopra sono di
    // un'altra radio. I pannelli usano i bit fino a 128
    constexpr int kProfileLine = 4096;
    inline bool isProfileLine (int blockState) {return blockState > 0 && (blockState & kProfileLine);}

    // via l'avviso «Cambio profilo» (mainwindow_profili.cpp): sta sopra a tutto e coprirebbe un messaggio d'errore
    void hideNotice ();

    // dopo un cambio con la stessa radio e lo stesso modo: la frequenza non si muove (mainwindow_profili.cpp)
    bool dialKept ();

    // «MultiSettings/CurrentName» e «MultiSettings/<nome>»
    inline QString currentKey () {return QLatin1String (kRoot) + QLatin1Char ('/') + QLatin1String (kCurrentName);}
    inline QString groupOf (QString const& name) {return QLatin1String (kRoot) + QLatin1Char ('/') + name;}

    // «&» nei nomi: per WSJT-X erano titoli di menu, quindi nel .ini sta «&&»
    inline QString shown (QString name) {return name.replace (QStringLiteral ("&&"), QStringLiteral ("&"));}
    inline QString toStore (QString typed) {return typed.trimmed ().replace (QLatin1Char ('&'), QStringLiteral ("&&"));}

    // voce 570: le versioni di prima, con la finestra «Rinomina» aperta, salvavano nel posto sbagliato: dentro [MultiSettings]
    // e' rimasto qualche gruppo del programma (NBM, Common...) che non e' un profilo. Un profilo vero ha dentro i gruppi del
    // programma, o il segnaposto di un profilo azzerato. Nel dubbio si mostra: un profilo non deve mai sparire
    inline bool realProfile (QString const& name, QStringList const& inside, bool placeHolder, QStringList const& programGroups)
    {
      if (placeHolder) return true;
      for (auto const& g : {QStringLiteral ("Configuration"), QStringLiteral ("Common"), QStringLiteral ("MainWindow")})
        if (inside.contains (g, Qt::CaseInsensitive)) return true;
      return !programGroups.contains (name, Qt::CaseInsensitive);
    }

    inline QString currentName (QSettings& s)
    {
      return s.value (currentKey ()).toString ();
    }

    // nomi (come nel .ini) di tutti i profili, quello in uso compreso, in ordine alfabetico. «s» senza gruppi aperti
    inline QStringList names (QSettings& s)
    {
      QStringList programGroups {s.childGroups ()};
      programGroups << QStringLiteral ("Common") << QStringLiteral ("MainWindow") << QStringLiteral ("NBM") << QStringLiteral ("Splash");
      QStringList r;
      auto const current = currentName (s);
      if (!current.isEmpty ()) r << current;
      s.beginGroup (QLatin1String (kRoot));
      for (auto const& name : s.childGroups ())
        {
          if (r.contains (name, Qt::CaseSensitive)) continue;
          s.beginGroup (name);
          bool const real = realProfile (name, s.childGroups (), s.contains (QLatin1String (kPlaceHolder)), programGroups);
          s.endGroup ();
          if (real) r << name;
        }
      s.endGroup ();
      r.sort (Qt::CaseInsensitive);
      return r;
    }

    // profilo chiesto all'avvio (--config) o via UDP: prima il nome esatto, poi senza badare a maiuscole, spazi e «&». «» = non c'e'
    inline QString findName (QString const& wanted, QStringList const& all)
    {
      if (all.contains (wanted)) return wanted;
      auto const w = shown (wanted).trimmed ();
      if (!w.isEmpty ())
        for (auto const& n : all) if (0 == shown (n).trimmed ().compare (w, Qt::CaseInsensitive)) return n;
      return {};
    }

    constexpr int kMaxName = 40;

    // «Casa», «Casa (2)»...: il primo che non c'e'
    inline QString freeName (QString const& wanted, QStringList const& taken)
    {
      auto name = wanted;
      for (int k = 2; taken.contains (name, Qt::CaseInsensitive); ++k) name = QStringLiteral ("%1 (%2)").arg (wanted).arg (k);
      return name;
    }

    // nome proposto per il profilo completo fatto da un leggero (voce 845): «IC8TEM/P» non puo' essere il nome di un gruppo del .ini
    inline QString nameFrom (QString const& light, QStringList const& stored)
    {
      QStringList taken;
      for (auto const& n : stored) taken << shown (n);
      auto name = light.trimmed ();
      name.replace (QLatin1Char ('/'), QLatin1Char ('-')).replace (QLatin1Char ('\\'), QLatin1Char ('-'));
      return freeName (name.left (kMaxName - 5).trimmed (), taken);
    }

    // perche' un nome scritto dall'operatore non va («» = va bene). I nomi sono gruppi del .ini, che su Windows non
    // distingue maiuscole e minuscole; reserved = chiavi di [MultiSettings] e gruppi che non sono profili
    inline QString nameProblem (QString const& typed, QStringList const& taken, QStringList const& reserved)
    {
      auto const name = typed.trimmed ();
      if (name.isEmpty ()) return QStringLiteral ("name");
      if (name.contains (QLatin1Char ('/')) || name.contains (QLatin1Char ('\\'))) return QStringLiteral ("chars");
      for (auto const& list : {taken, reserved})
        for (auto const& t : list)
          if (0 == shown (t).trimmed ().compare (name, Qt::CaseInsensitive)) return QStringLiteral ("used");
      return {};
    }

    // perche' adesso non si cambia: la finestra si chiude e si riapre, quindi niente di quello che e' in corso deve andare
    // perso (IC8TEM: «mai in TX»). L'ordine e' quello in cui l'operatore puo' rimediare
    struct Station
    {
      bool transmitting {false};   // in aria, o PTT ancora giu' nella coda
      bool enableTx {false};
      bool tune {false};           // Tune o taratura ALC
      bool tuner {false};          // accordatore della radio
      bool multiAnswer {false};    // stazioni in corso o in coda nella Multi Answer
      bool hunt {false};
      bool callArm {false};        // Aggancio
      bool fox {false};            // Fox con Hound in corso
      bool qso {false};
      bool logWindow {false};
      bool logQueue {false};
      bool importing {false};      // importazione di QSO
      bool window {false};         // finestra o menu aperti: solo per un cambio chiesto da un altro programma
    };
    enum class Busy {No, Tx, EnableTx, Tuner, MultiAnswer, Hunt, CallArm, Fox, Qso, LogWindow, LogQueue, Importing, Window};

    inline Busy busy (Station const& s)
    {
      if (s.transmitting && !s.tune) return Busy::Tx;
      if (s.enableTx || s.tune) return Busy::EnableTx;
      if (s.tuner) return Busy::Tuner;
      if (s.hunt) return Busy::Hunt;
      if (s.multiAnswer) return Busy::MultiAnswer;
      if (s.callArm) return Busy::CallArm;
      if (s.fox) return Busy::Fox;
      if (s.qso) return Busy::Qso;
      if (s.logWindow) return Busy::LogWindow;
      if (s.logQueue) return Busy::LogQueue;
      if (s.importing) return Busy::Importing;
      if (s.window) return Busy::Window;
      return Busy::No;
    }

    // la stessa causa nel registro verboso (sempre in italiano)
    inline char const * busyLog (Busy b)
    {
      switch (b)
        {
        case Busy::No: return "";
        case Busy::Tx: return "si sta trasmettendo";
        case Busy::EnableTx: return "Abilita TX o Tune accesi";
        case Busy::Tuner: return "accordatore in corso";
        case Busy::MultiAnswer: return "Multi Answer in corso";
        case Busy::Hunt: return "Caccia accesa";
        case Busy::CallArm: return "Aggancio acceso";
        case Busy::Fox: return "Fox con QSO in corso";
        case Busy::Qso: return "QSO in corso";
        case Busy::LogWindow: return "finestra Log QSO aperta";
        case Busy::LogQueue: return "QSO da registrare";
        case Busy::Importing: return "importazione di QSO in corso";
        case Busy::Window: return "finestra aperta nel programma";
        }
      return "";
    }

    inline QString cut (QString const& s, int max)
    {
      return s.size () > max ? s.left (max - 1).trimmed () + QChar {0x2026} : s;
    }

    // testo del pulsante: con un solo profilo completo il leggero, come prima; con di piu' tutti e due, il leggero per primo
    inline QString buttonText (QString const& light, QString const& full, int fulls)
    {
      if (fulls < 2 || 0 == light.compare (full, Qt::CaseInsensitive)) return cut (light, 14);
      return cut (light, 12) + QStringLiteral (" · ") + cut (full, 12);
    }

    // quale radio e' e dove e' attaccata (gruppo Configuration). Senza CAT le porte rimaste scritte non contano e il programma non sa
    // quale radio ha davanti: e' la stessa se il suono arriva dalla stessa scheda
    inline QVariantMap rigOf (QSettings& s)
    {
      auto const rig = s.value (QStringLiteral ("Configuration/Rig")).toString ();
      QVariantMap r;
      if (rig.isEmpty () || rig == QLatin1String ("None"))
        {
          r.insert (QStringLiteral ("SoundInName"), s.value (QStringLiteral ("Configuration/SoundInName")).toString ());
          return r;
        }
      r.insert (QStringLiteral ("Rig"), rig);
      for (auto const& k : {"CATSerialPort", "CATNetworkPort", "CATTCIPort", "CATUSBPort"})
        r.insert (QLatin1String (k), s.value (QLatin1String ("Configuration/") + QLatin1String (k)).toString ());
      return r;
    }

    // IC8TEM-Claude (30/12, voce 845, DK5EW: «when I switch from Profile 2 to Profile 1, it says IC-9700, but the CAT settings are still
    // set to the FTDX10»): aveva due profili leggeri e ha impostato la seconda radio nelle Impostazioni, che valgono per tutti e due.
    // Impostazioni che sono di una radio (gruppo Configuration): le ultime si restituiscono con le altre, ma da sole non contano
    inline QStringList radioKeys ()
    {
      return {QStringLiteral ("Rig"), QStringLiteral ("CATNetworkPort"), QStringLiteral ("CATTCIPort"), QStringLiteral ("CATUSBPort"),
              QStringLiteral ("CATSerialPort"), QStringLiteral ("CATSerialRate"), QStringLiteral ("PTTMethod"), QStringLiteral ("PTTport"),
              QStringLiteral ("SoundInName"), QStringLiteral ("SoundOutName"),
              QStringLiteral ("CATTCIPort1"), QStringLiteral ("CATTCIPort2"), QStringLiteral ("CATDataBits"), QStringLiteral ("CATStopBits"),
              QStringLiteral ("CATHandshake"), QStringLiteral ("CATForceDTR"), QStringLiteral ("DTR"), QStringLiteral ("CATForceRTS"),
              QStringLiteral ("RTS"), QStringLiteral ("DataMode"), QStringLiteral ("TXAudioSource"), QStringLiteral ("Polling"),
              QStringLiteral ("SplitMode"), QStringLiteral ("TCIAudio"), QStringLiteral ("TCIAudioTX"), QStringLiteral ("AudioInputChannel"),
              QStringLiteral ("AudioOutputChannel"), QStringLiteral ("RigPower"), QStringLiteral ("RigPower_off"), QStringLiteral ("PWRandSWR"),
              QStringLiteral ("CheckSWR"), QStringLiteral ("IcomLanCivPort"), QStringLiteral ("IcomLanAudioPort"),
              QStringLiteral ("IcomLanUser"), QStringLiteral ("IcomLanAudio")};
    }
    // con la radio torna la sua frequenza (Common/DialFreq): con «Monitor returns to last used frequency» una FTDX10 avrebbe avuto 144 MHz
    constexpr char const * kRadioDial = "DialFreq";
    constexpr int kRadioTelling = 10;   // le prime: cambiarne una vuol dire un'altra radio, un'altra porta o un'altra scheda

    // valore non valido = la chiave non c'e'
    inline QVariantMap radioOf (QSettings const& s)
    {
      QVariantMap r;
      for (auto const& k : radioKeys ()) r.insert (k, s.value (QStringLiteral ("Configuration/") + k));
      return r;
    }

    // l'operatore ha cambiato radio, porta CAT, PTT o scheda audio? Una chiave prima vuota la riempie anche il programma da solo: non
    // conta, tranne la radio. Senza CAT, ne' prima ne' adesso, le porte non dicono niente
    inline bool radioChanged (QVariantMap const& before, QVariantMap const& now)
    {
      auto const text = [] (QVariantMap const& m, QString const& k) {
          auto const t = m.value (k).toString ();
          return QLatin1String ("Rig") == k && t.isEmpty () ? QStringLiteral ("None") : t;
        };
      QString const rig {QStringLiteral ("Rig")};
      if (text (before, rig) != text (now, rig)) return true;
      bool const noCat = QLatin1String ("None") == text (now, rig);
      auto const keys = radioKeys ();
      for (int i = 0; i < kRadioTelling; ++i)
        {
          if (noCat && keys[i].startsWith (QLatin1String ("CAT"))) continue;
          auto const old = text (before, keys[i]);
          if (!old.isEmpty () && old != text (now, keys[i])) return true;
        }
      return false;
    }

    // la radio di prima torna al profilo che si lascia. Chiudendosi il programma riscrive le impostazioni di adesso: quelle di prima
    // aspettano nel gruppo comune (anche se riparte da solo) e la finestra nuova le rimette nel profilo lasciato
    constexpr char const * kRadioBack = "NbmMultiSettingsShared/RadioBack";
    inline void holdRadio (QSettings& s, QString const& profile, QVariantMap const& radio)
    {
      QString const group {QLatin1String (kRadioBack)};
      s.remove (group);
      if (profile.isEmpty () || radio.isEmpty ()) return;
      s.setValue (group + QStringLiteral ("/Profile"), profile);
      for (auto i = radio.constBegin (); i != radio.constEnd (); ++i) s.setValue (group + QStringLiteral ("/Keys/") + i.key (), i.value ());
    }

    // nome del profilo a cui e' tornata la sua radio; «» = nessuno. Mai quello in uso: vuol dire che il cambio non e' avvenuto
    inline QString returnRadio (QSettings& s)
    {
      QString const group {QLatin1String (kRadioBack)};
      auto const profile = s.value (group + QStringLiteral ("/Profile")).toString ();
      if (profile.isEmpty ()) return {};
      bool const there = profile != currentName (s) && names (s).contains (profile);
      if (there)
        for (auto const& k : radioKeys ())
          {
            auto const from = group + QStringLiteral ("/Keys/") + k;
            if (!s.contains (from)) continue;
            auto const value = s.value (from);
            auto const to = groupOf (profile) + QStringLiteral ("/Configuration/") + k;
            if (value.isValid ()) s.setValue (to, value); else s.remove (to);
          }
      auto const dial = s.value (group + QStringLiteral ("/Keys/") + QLatin1String (kRadioDial));
      if (there && dial.toULongLong () > 0) s.setValue (groupOf (profile) + QStringLiteral ("/Common/DialFreq"), dial);
      s.remove (group);
      s.sync ();
      return there ? profile : QString {};
    }

    // la frequenza di adesso resta solo se la radio e il modo sono gli stessi (14,074 MHz non ha senso sulla radio dei 2 m ne' in
    // MSK144): se no succede come all'avvio del programma. FreqCal ricomincia sempre dal primo dei suoi campioni
    inline bool keepDial (QVariantMap const& rigBefore, QString const& modeBefore, QVariantMap const& rigNow, QString const& modeNow
                          , QVariant const& dial)
    {
      return dial.toULongLong () > 0 && !modeBefore.isEmpty () && modeBefore == modeNow && modeNow != QLatin1String ("FreqCal")
        && rigBefore == rigNow;
    }

    // QSO ancora da mandare a Wavelog, QRZ o Club Log: partono con indirizzo, chiave e nominativo del profilo in uso. Se nel profilo
    // nuovo sono altri, quelli in coda aspettano nelle impostazioni del loro (chiave «key») e tornano nel file quando si riapre
    inline void holdQueue (QSettings& s, QString const& key, QString const& path)
    {
      QFile f {path};
      if (!f.open (QIODevice::ReadOnly)) return;
      auto const text = f.readAll ();
      f.close ();
      if (text.trimmed ().isEmpty ()) return;
      s.setValue (key, s.value (key).toByteArray () + text);
      s.sync ();
      if (QSettings::NoError == s.status ()) f.remove ();   // prima al sicuro di la', poi si toglie di qua
    }

    // vero se una di queste chiavi ha un valore diverso in due profili (gruppo con «/» in fondo; «» = quello in uso)
    inline bool differ (QSettings& s, QString const& one, QString const& other, QStringList const& keys)
    {
      for (auto const& k : keys) if (s.value (one + k).toString () != s.value (other + k).toString ()) return true;
      return false;
    }

    inline void releaseQueue (QSettings& s, QString const& key, QString const& path)
    {
      auto const text = s.value (key).toByteArray ();
      if (text.isEmpty ()) return;
      QFile f {path};
      if (!f.open (QIODevice::Append) || text.size () != f.write (text) || !f.flush ()) return;   // restano nelle impostazioni
      f.close ();
      s.remove (key);
      s.sync ();
    }

    // posto del portachiavi per un segreto di questo profilo («key» = dove sta scritto quale), prima di metterne uno nuovo: se un
    // altro profilo usa lo stesso posto se ne prende un altro, se no il segreto di quel profilo andrebbe perso
    inline QString ownSecretAccount (QSettings& s, QString const& key, QString const& common)
    {
      auto const mine = s.value (key, common).toString ();
      auto const current = currentName (s);
      for (auto const& n : names (s))
        if (n != current && s.value (groupOf (n) + QLatin1Char ('/') + key, common).toString () == mine)
          return common + QLatin1Char ('/') + QUuid::createUuid ().toString (QUuid::WithoutBraces);
      return mine;
    }

    // --config=<nome> insieme a --rig-name=<istanza>: se quell'istanza non ha il profilo ma l'istanza principale si', se ne fa una
    // copia nel suo .ini (nuovo: il profilo diventa quello in uso; gia' pieno: si aggiunge agli altri). Il .ini della principale
    // si legge soltanto. Vero se ha copiato
    inline bool borrow (QString const& baseIni, QString const& ini, QString const& wanted)
    {
      if (wanted.trimmed ().isEmpty () || ini.isEmpty () || !QFileInfo::exists (baseIni)
          || QFileInfo {baseIni} == QFileInfo {ini}) return false;
      QSettings to {ini, QSettings::IniFormat};
      if (!findName (wanted, names (to)).isEmpty ()) return false;
      QSettings from {baseIni, QSettings::IniFormat};
      auto const name = findName (wanted, names (from));
      if (name.isEmpty ()) return false;
      QVariantMap all;
      bool const inUse = name == currentName (from);
      if (!inUse) from.beginGroup (groupOf (name));
      for (auto const& k : from.allKeys ())
        if (!k.contains (QLatin1String (kRoot)) && !k.startsWith (QLatin1String (kHeld))) all.insert (k, from.value (k));
      if (!inUse) from.endGroup ();
      if (all.isEmpty ()) return false;
      // istanza nuova: al massimo c'e' il nome di serie, che MultiSettings scrive appena apre il file
      to.beginGroup (QLatin1String (kRoot));
      bool fresh = to.childGroups ().isEmpty ();
      to.endGroup ();
      for (auto const& k : to.allKeys ()) fresh = fresh && k.contains (QLatin1String (kRoot));
      if (fresh)
        {
          to.setValue (currentKey (), name);
          auto const language = QLatin1String (kRoot) + QStringLiteral ("/UiLanguage");   // la stessa, se la principale ne ha una scelta
          if (from.contains (language) && !to.contains (language)) to.setValue (language, from.value (language));
        }
      else to.beginGroup (groupOf (name));
      for (auto i = all.constBegin (); i != all.constEnd (); ++i) to.setValue (i.key (), i.value ());
      if (!fresh) to.endGroup ();
      to.sync ();
      return QSettings::NoError == to.status ();
    }

    // argomenti per far ripartire il programma da solo (aggiornamento, radio bloccata) con la stessa istanza e lo stesso profilo:
    // chi ha aperto con --config e poi ha cambiato profilo ritrova quello in uso (vale l'ultimo); la seconda istanza aperta dalla
    // finestra non ha --rig-name e senza ripartirebbe la principale. always: --config anche se all'avvio non c'era
    inline QStringList restartArguments (QStringList args, QString const& instance, QString const& profile, bool always)
    {
      args.removeAll (QStringLiteral ("--force-setup"));
      bool config {always}, rig {instance.isEmpty () || args.contains (QStringLiteral ("--test-mode"))};
      for (auto const& a : args)
        {
          config |= a.startsWith (QLatin1String ("--c")) || a.startsWith (QLatin1String ("-c"));
          rig |= a.startsWith (QLatin1String ("--r")) || a.startsWith (QLatin1String ("-r"));
        }
      if (!rig) args << QStringLiteral ("--rig-name=") + instance;
      if (config && !profile.isEmpty ()) args << QStringLiteral ("--config=") + profile;
      return args;
    }
  }
}

#endif
