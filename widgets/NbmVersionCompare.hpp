// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (6/12, V2 in REQUISITI: «versioni in ordine anche con rc o collaudo (rc1 < rc2 < finale,
// 1.0.3 < 1.0.4 < 1.0.10)»): confronto delle versioni tolto da NbmUpdater.cpp e messo qui, senza
// dipendenze, cosi' si prova da solo in tests/unit/common/test_nbm_version_compare.cpp.
// Il codice e' lo stesso di prima: nessun cambiamento di comportamento.
#ifndef NBM_VERSION_COMPARE_HPP
#define NBM_VERSION_COMPARE_HPP

#include <QByteArray>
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

    // IC8TEM-Claude (16/12, voce 454): il pacchetto va bene solo se e' della stessa architettura della build.
    // Le release 1.9.0 e 1.10.0 hanno un solo .nbmpkg, quello a 64 bit, e l'installatore a 32 bit (stessa versione,
    // stesso codice) lo avrebbe preso: su Windows a 32 bit l'eseguibile copiato non parte piu', e lo script di
    // applicazione non puo' accorgersene. Ora serve "-windows-x64-" o "-windows-x86-" nel nome; un nome senza
    // architettura, o un'architettura vuota, non si accettano mai.
    inline bool packageMatchesArch (QString const& assetName, QString const& arch)
    {
      if (arch.isEmpty () || !assetName.endsWith (QLatin1String {".nbmpkg"}, Qt::CaseInsensitive)) return false;
      return assetName.contains (QStringLiteral ("-windows-%1-").arg (arch), Qt::CaseInsensitive);
    }

    // IC8TEM-Claude (9/12, voce 29 provata senza release vere): la scelta della release dall'elenco
    // dell'API GitHub (/releases) tolta da Updater::onReleases, cosi' la prova le da' un JSON finto.
    struct Pick
    {
      QString version;     // vuoto = niente di nuovo
      QString url;
      QString digest;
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
              break;   // il primo pacchetto giusto; prima vinceva l'ultimo .nbmpkg qualsiasi
            }
        }
      return best;
    }
  }
}

#endif
