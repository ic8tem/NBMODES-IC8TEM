// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (6/12, V2 in REQUISITI: «versioni in ordine anche con rc o collaudo (rc1 < rc2 < finale,
// 1.0.3 < 1.0.4 < 1.0.10)»): confronto delle versioni tolto da NbmUpdater.cpp e messo qui, senza
// dipendenze, cosi' si prova da solo in tests/unit/common/test_nbm_version_compare.cpp.
// Il codice e' lo stesso di prima: nessun cambiamento di comportamento.
#ifndef NBM_VERSION_COMPARE_HPP
#define NBM_VERSION_COMPARE_HPP

#include <QByteArray>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QRegularExpression>
#include <QString>
#include <QStringList>

namespace nbm
{
  namespace version
  {
    struct Parsed
    {
      QList<int> base;
      bool hasRc {false};
      int rcNum {0};
      QString rcLetters;
      QString suffix;
      bool dev {false};    // voce 29: suffisso che finisce con -dev o -devN
      int devNum {0};      // N di -devN (0 per -dev)
    };

    // IC8TEM-Claude (9/12, voce 29 provata): "-dev", "-dev1", "-local-dev2" (maiuscole o minuscole)
    inline QRegularExpression const& devRe ()
    {
      static QRegularExpression const re {"-dev(\\d*)$", QRegularExpression::CaseInsensitiveOption};
      return re;
    }

    // "v1.0.4-rc5d-h5" -> base {1,0,4}, rc 5, lettere "d", suffisso "-h5"
    // "1.3.32-local"   -> base {1,3,32}, suffisso "-local"
    inline Parsed parse (QString v)
    {
      Parsed p;
      v = v.trimmed ();
      if (v.startsWith ('v') || v.startsWith ('V')) v.remove (0, 1);
      int const dash = v.indexOf ('-');
      QString const base = dash < 0 ? v : v.left (dash);
      QString rest = dash < 0 ? QString {} : v.mid (dash + 1);
      for (auto const& s : base.split ('.')) p.base << s.toInt ();
      static QRegularExpression const rc {"^rc(\\d+)([a-z]*)(.*)$", QRegularExpression::CaseInsensitiveOption};
      auto const m = rc.match (rest);
      if (m.hasMatch ())
        {
          p.hasRc = true;
          p.rcNum = m.captured (1).toInt ();
          p.rcLetters = m.captured (2).toLower ();
          p.suffix = m.captured (3);
        }
      else if (!rest.isEmpty ())
        {
          p.suffix = "-" + rest;
        }
      auto const d = devRe ().match (p.suffix);
      if (d.hasMatch ())
        {
          p.dev = true;
          p.devNum = d.captured (1).toInt ();
        }
      return p;
    }

    // <0, 0, >0; il suffisso (-h5, -local...) non conta nell'ordine, tranne -dev:
    // IC8TEM-Claude (9/12, voce 29 provata): a parita' di versione e rc la -dev viene prima (1.6.0-dev1 < 1.6.0,
    // 1.6.0-rc2-dev < 1.6.0-rc2) e le -devN vanno in ordine (-dev < -dev1 < -dev2). Prima 1.6.0-dev1, -dev2 e
    // 1.6.0 erano uguali: la build di sviluppo non vedeva mai la -dev2 dopo la -dev1 della stessa versione.
    inline int compare (QString const& a, QString const& b)
    {
      auto const pa = parse (a), pb = parse (b);
      for (int i = 0; i < qMax (pa.base.size (), pb.base.size ()); ++i)
        {
          int const x = pa.base.value (i), y = pb.base.value (i);
          if (x != y) return x < y ? -1 : 1;
        }
      if (pa.hasRc != pb.hasRc) return pa.hasRc ? -1 : 1;   // la versione finale viene dopo le rc
      if (pa.hasRc)
        {
          if (pa.rcNum != pb.rcNum) return pa.rcNum < pb.rcNum ? -1 : 1;
          // lettere: "z" < "aa"
          if (pa.rcLetters.size () != pb.rcLetters.size ()) return pa.rcLetters.size () < pb.rcLetters.size () ? -1 : 1;
          int const l = QString::compare (pa.rcLetters, pb.rcLetters);
          if (l) return l < 0 ? -1 : 1;
        }
      if (pa.dev != pb.dev) return pa.dev ? -1 : 1;
      if (pa.devNum != pb.devNum) return pa.devNum < pb.devNum ? -1 : 1;
      return 0;
    }

    inline QString suffixOf (QString const& v) {return parse (v).suffix;}

    // IC8TEM-Claude (8/12, voce 29 / V2, decisione IC8TEM: «canale sviluppo»): le release del canale
    // «sviluppo» hanno il suffisso che finisce con -dev (1.5.1-dev, 1.5.1-rc2-dev, 1.5.1-rc2-local-dev).
    // IC8TEM-Claude (9/12): anche -devN (1.6.0-dev1), prima ignorate dal canale sviluppo
    inline bool isDev (QString const& v) {return parse (v).dev;}

    // suffisso senza il -dev finale: "-local-dev" -> "-local", "-dev2" -> ""
    inline QString channelSuffix (QString const& v)
    {
      auto s = suffixOf (v);
      auto const d = devRe ().match (s);
      if (d.hasMatch ()) s.chop (d.capturedLength (0));
      return s;
    }

    // la release `tag` (bozza / pre-release) va bene per chi ha la versione `current` sul canale `channel`?
    //  - "stabile":  solo release pubbliche, mai -dev
    //  - "collaudo": anche bozze e pre-release, mai -dev
    //  - "sviluppo": solo -dev (bozze e pre-release comprese); le build di sviluppo non vedono altro
    // Il suffisso (-h5, -local...) deve restare lo stesso, come prima; il confronto delle versioni e' a parte.
    // IC8TEM-Claude (16/12, voce 454, IC8TEM: «Strada A», «canale solo stabile, niente token»): le build normali
    // stanno sempre sul canale «stabile», qualunque cosa ci sia salvata (il vecchio di serie era «collaudo»);
    // la build di sviluppo resta su «sviluppo».
    inline QString effectiveChannel (bool developmentBuild)
    {
      return developmentBuild ? QStringLiteral ("sviluppo") : QStringLiteral ("stabile");
    }

    inline bool channelAccepts (QString const& channel, QString const& current, QString const& tag, bool draft, bool pre)
    {
      bool const dev = channel == QLatin1String {"sviluppo"};
      if (channel == QLatin1String {"stabile"} && (draft || pre)) return false;
      if (isDev (tag) != dev) return false;
      return channelSuffix (tag) == channelSuffix (current);
    }

    // IC8TEM-Claude (16/12, voce 454, IC8TEM: «commit iz7auh: dobbiamo fissare i token per aggiornamenti automatici»):
    // architettura di questa build, come la scrivono i nomi dei pacchetti ("x64" o "x86"; vuota fuori da Windows).
    inline QString buildArch ()
    {
#if defined (_WIN64)
      return QStringLiteral ("x64");
#elif defined (_WIN32)
      return QStringLiteral ("x86");
#else
      return {};
#endif
    }

    // IC8TEM-Claude (16/12, voce 454, IC8TEM: «Nome nuovo del pacchetto»): i pacchetti nuovi finiscono con .nbmpkg2.
    // Le 1.9.0 e 1.10.0 cercano «.nbmpkg» e a 32 bit avrebbero preso quello a 64 bit: con il nome nuovo non lo vedono
    // piu' (chi le ha reinstalla a mano una volta). Questo codice, a sua volta, non prende mai i .nbmpkg vecchi.
    inline QLatin1String packageSuffix () {return QLatin1String {".nbmpkg2"};}

    // IC8TEM-Claude (16/12, voce 454): il pacchetto va bene solo se e' della stessa architettura della build.
    // Le release 1.9.0 e 1.10.0 hanno un solo .nbmpkg, quello a 64 bit, e l'installatore a 32 bit (stessa versione,
    // stesso codice) lo avrebbe preso: su Windows a 32 bit l'eseguibile copiato non parte piu', e lo script di
    // applicazione non puo' accorgersene. Ora serve "-windows-x64-" o "-windows-x86-" nel nome; un nome senza
    // architettura, o un'architettura vuota, non si accettano mai.
    inline bool packageMatchesArch (QString const& assetName, QString const& arch)
    {
      if (arch.isEmpty () || !assetName.endsWith (packageSuffix (), Qt::CaseInsensitive)) return false;
      return assetName.contains (QStringLiteral ("-windows-%1-").arg (arch), Qt::CaseInsensitive);
    }

    // IC8TEM-Claude (16/12, voce 454): il campo «digest» di GitHub ("sha256:<64 cifre esadecimali>") e lo SHA-256
    // calcolato sul file. Vuoto, altro algoritmo o lunghezza sbagliata: falso (il pacchetto si scarta).
    inline bool digestMatches (QString const& digest, QByteArray const& sha256Hex)
    {
      if (!digest.startsWith (QLatin1String {"sha256:"}, Qt::CaseInsensitive)) return false;
      auto const want = digest.mid (7).trimmed ().toLatin1 ().toLower ();
      return want.size () == 64 && want == sha256Hex.toLower ();
    }

    // IC8TEM-Claude (16/12, voce 454, IC8TEM: «Con conferma»): la domanda «Installo ora?» si fa solo con un pacchetto
    // pronto e verificato, non ancora confermato ne' rifiutato in questa sessione, senza TX e senza un'altra finestra
    // di dialogo aperta, e una volta sola alla volta. Un rifiuto vale fino al prossimo avvio.
    struct AskState
    {
      bool staged {false};        // pacchetto scaricato, SHA-256 verificato e aperto
      bool confirmed {false};     // l'operatore ha detto si'
      bool refused {false};       // l'operatore ha detto «Piu' tardi» in questa sessione
      bool transmitting {false};  // PTT acceso
      bool modalOpen {false};     // un'altra finestra di dialogo modale aperta
      bool askOpen {false};       // la domanda e' gia' sullo schermo
      bool updatesOn {true};      // casella degli aggiornamenti accesa (spenta: dopo il si' non installerebbe mai)
    };

    inline bool shouldAsk (AskState const& s)
    {
      return s.staged && s.updatesOn && !s.confirmed && !s.refused && !s.transmitting && !s.modalOpen && !s.askOpen;
    }

    // IC8TEM-Claude (22/12, voce 563, IK0NHT: «è uscita la 12 ma a me nbmodes non me l'ha mai notificata»; IC8TEM:
    // «Avvio e ogni 24 ore»): il controllo automatico si fa a ogni avvio e poi, col programma acceso, quando l'ultimo
    // controllo riuscito (elenco delle release letto, anche 304, anche quello a mano) ha almeno 24 ore. Prima (17/12, voce
    // 454: «All'avvio, max 1 al giorno») all'avvio si saltava se l'ultimo aveva meno di 20 ore e a programma acceso non si
    // rifaceva piu': la 1.12.0, uscita il 20/12 alle 11:21 UTC, non si vedeva fino al giorno dopo o al riavvio.
    // Si guarda l'ora vera e non un timer di 24 ore, cosi' conta anche il tempo in sospensione.
    // Mezz'ora di margine: si guarda una volta all'ora e la data si scrive poco dopo il giro, con 24 ore esatte il
    // controllo cadeva al 25° giro. Mai riuscito, data illeggibile o nel futuro (orologio spostato indietro): si controlla.
    qint64 constexpr kCheckEveryMs = (24LL * 60 - 30) * 60 * 1000;
    inline bool checkDue (bool atStartup, QDateTime const& lastOkUtc, QDateTime const& nowUtc)
    {
      if (atStartup || !lastOkUtc.isValid () || !nowUtc.isValid ()) return true;
      qint64 const age = lastOkUtc.msecsTo (nowUtc);
      return age < 0 || age >= kCheckEveryMs;
    }

    // data dell'ultimo controllo riuscito nelle impostazioni (NBM/Update/LastCheckUtc): ISO 8601 in UTC, con la «Z»
    inline QString lastCheckText (QDateTime const& utc) {return utc.toUTC ().toString (Qt::ISODate);}
    inline QDateTime lastCheckFromText (QString const& text)
    {
      auto t = QDateTime::fromString (text.trimmed (), Qt::ISODate);
      if (t.isValid () && t.timeSpec () == Qt::LocalTime) t.setTimeSpec (Qt::UTC);   // senza «Z»: e' comunque UTC
      return t.toUTC ();
    }

    // IC8TEM-Claude (16/12, voce 454): la versione viene dal tag della release e finisce in percorsi e nello script
    // di applicazione: solo cifre, lettere, punto, trattino e trattino basso, mai «..».
    inline QString safeName (QString v)
    {
      static QRegularExpression const bad {"[^0-9A-Za-z._-]"};
      v.replace (bad, QStringLiteral ("_"));
      while (v.contains (QLatin1String {".."})) v.replace (QLatin1String {".."}, QStringLiteral ("_"));
      return v.isEmpty () ? QStringLiteral ("_") : v;
    }

    // IC8TEM-Claude (16/12, voce 454, revisione avversaria): un pacchetto scartato (SHA-256 sbagliato o rovinato) si
    // ricorda fra un avvio e l'altro insieme al suo digest: non si riscarica a ogni avvio, ma se la release viene
    // ricaricata con un file diverso (digest nuovo) si riprova.
    inline QString rejectedKey (QString const& version, QString const& digest)
    {
      return version + QLatin1Char {' '} + digest;
    }

    // IC8TEM-Claude (17/12, voce 454 seguito, verifica 451 punto 1: «Una sola copia, pulizia delle vecchie, niente
    // lavoro ripetuto all'avvio»): dopo la scompattazione si scrive accanto alla cartella <versione> un segno
    // <versione>.ready con il digest della release, il numero dei file e i byte. Agli avvii dopo, se il segno torna con
    // il digest di GitHub e con quello che c'e' nella cartella, la versione e' pronta senza rileggere ne' riscompattare
    // niente. Un file mancante (pulizia di %TEMP%, antivirus) cambia il conto: si riscarica invece di installare a meta'.
    inline QByteArray readyMarker (QString const& digest, qint64 files, qint64 bytes)
    {
      return digest.toLatin1 () + '\n' + QByteArray::number (files) + '\n' + QByteArray::number (bytes) + '\n';
    }

    inline bool readyMatches (QByteArray const& marker, QString const& digest, qint64 files, qint64 bytes)
    {
      if (digest.isEmpty () || files <= 0) return false;
      return marker == readyMarker (digest, files, bytes);
    }

    // IC8TEM-Claude (17/12, voce 454 seguito): nella cartella temporanea dell'aggiornatore restano solo il lucchetto,
    // il registro dell'ultimo script e i file della versione scelta (cartella, segno, pacchetto verificato e non
    // ancora scompattato, scaricamento interrotto da riprendere). Tutto il resto si cancella: cartelle <versione>-<PID>
    // della prima 454, pacchetti e cartelle di versioni superate.
    // Senza una versione scelta (keepSafe vuoto: elenco di GitHub senza niente di nuovo) si tengono le versioni piu'
    // recenti di current (revisione avversaria: una release in modifica per qualche minuto non deve far buttare i
    // 250 MB gia' pronti) e si cancella il resto.
    inline QLatin1String stagingLockName () {return QLatin1String {"update.lock"};}

    // versione da un nome della cartella temporanea ("1.11.0", "1.11.0.ready", "1.11.0.nbmpkg2.part", "1.11.0-4321");
    // vuota se il nome non viene dall'aggiornatore
    inline QString stagingVersionOf (QString name)
    {
      for (auto const& suf : {QStringLiteral (".nbmpkg2.part"), QStringLiteral (".nbmpkg2"), QStringLiteral (".ready")})
        if (name.endsWith (suf, Qt::CaseInsensitive)) {name.chop (suf.size ()); break;}
      static QRegularExpression const pid {"-[0-9]+$"};
      name.remove (pid);
      static QRegularExpression const ver {"^[0-9]+\\.[0-9]+[0-9A-Za-z._-]*$"};
      return ver.match (name).hasMatch () ? name : QString {};
    }

    inline bool keepInStaging (QString const& name, QString const& keepSafe, QString const& current = {})
    {
      auto const is = [&name] (QString const& n) {return name.compare (n, Qt::CaseInsensitive) == 0;};
      if (is (stagingLockName ()) || is (QStringLiteral ("apply.log"))) return true;
      if (keepSafe.isEmpty ())
        {
          if (current.isEmpty () || name.contains (QRegularExpression {"-[0-9]+$"})) return false;
          auto const v = stagingVersionOf (name);
          return !v.isEmpty () && compare (v, current) > 0;
        }
      return is (keepSafe) || is (keepSafe + QLatin1String {".ready"}) || is (keepSafe + packageSuffix ())
          || is (keepSafe + packageSuffix () + QLatin1String {".part"});
    }

    // IC8TEM-Claude (16/12, voce 454): argomento per la riga di comando di Windows dentro virgolette: le virgolette si
    // tolgono (come prima) e le barre rovesciate finali si raddoppiano, altrimenti «\"» chiuderebbe male l'argomento
    // (revisione avversaria del 16/12: «--log-dir=C:\x\» rovinava il riavvio).
    inline QString quoteArg (QString a)
    {
      a.remove (QLatin1Char {'"'});
      int n = 0;
      while (n < a.size () && a.at (a.size () - 1 - n) == QLatin1Char {'\\'}) ++n;
      return QLatin1Char {'"'} + a + QString (n, QLatin1Char {'\\'}) + QLatin1Char {'"'};
    }

    // IC8TEM-Claude (9/12, voce 29 provata senza release vere): la scelta della release dall'elenco
    // dell'API GitHub (/releases) tolta da Updater::onReleases, cosi' la prova le da' un JSON finto.
    struct Pick
    {
      QString version;     // vuoto = niente di nuovo
      QString url;
      QString digest;
      qint64 size {0};     // voce 454 seguito: dimensione dell'allegato secondo GitHub (0 = non nota)
      int drafts {0};
    };

    // arch: buildArch () nel programma; voce 454: solo il pacchetto di quella architettura
    inline Pick pickRelease (QByteArray const& json, QString const& channel, QString const& current,
                             QString const& arch, QStringList const& failed = {})
    {
      Pick best;
      for (auto const& v : QJsonDocument::fromJson (json).array ())
        {
          auto const r = v.toObject ();
          bool const draft = r["draft"].toBool ();
          bool const pre = r["prerelease"].toBool ();
          if (draft) ++best.drafts;
          QString version = r["tag_name"].toString ();
          if (version.startsWith ('v')) version.remove (0, 1);
          if (version.isEmpty () || !channelAccepts (channel, current, version, draft, pre) || failed.contains (version)) continue;
          if (compare (version, current) <= 0) continue;
          if (!best.version.isEmpty () && compare (version, best.version) <= 0) continue;
          for (auto const& a : r["assets"].toArray ())
            {
              auto const asset = a.toObject ();
              if (!packageMatchesArch (asset["name"].toString (), arch)) continue;
              best.version = version;
              best.url = asset["url"].toString ();
              best.digest = asset["digest"].toString ();
              best.size = asset["size"].toVariant ().toLongLong ();
              break;   // il primo pacchetto giusto; prima vinceva l'ultimo .nbmpkg qualsiasi
            }
        }
      return best;
    }
  }
}

#endif
