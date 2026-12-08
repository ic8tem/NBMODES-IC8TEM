// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (6/12, V2 in REQUISITI: «versioni in ordine anche con rc o collaudo (rc1 < rc2 < finale,
// 1.0.3 < 1.0.4 < 1.0.10)»): confronto delle versioni tolto da NbmUpdater.cpp e messo qui, senza
// dipendenze, cosi' si prova da solo in tests/unit/common/test_nbm_version_compare.cpp.
// Il codice e' lo stesso di prima: nessun cambiamento di comportamento.
#ifndef NBM_VERSION_COMPARE_HPP
#define NBM_VERSION_COMPARE_HPP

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
    };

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
      return p;
    }

    // <0, 0, >0; il suffisso (-h5, -local...) non conta nell'ordine
    inline int compare (QString const& a, QString const& b)
    {
      auto const pa = parse (a), pb = parse (b);
      for (int i = 0; i < qMax (pa.base.size (), pb.base.size ()); ++i)
        {
          int const x = pa.base.value (i), y = pb.base.value (i);
          if (x != y) return x < y ? -1 : 1;
        }
      if (pa.hasRc != pb.hasRc) return pa.hasRc ? -1 : 1;   // la versione finale viene dopo le rc
      if (!pa.hasRc) return 0;
      if (pa.rcNum != pb.rcNum) return pa.rcNum < pb.rcNum ? -1 : 1;
      // lettere: "z" < "aa"
      if (pa.rcLetters.size () != pb.rcLetters.size ()) return pa.rcLetters.size () < pb.rcLetters.size () ? -1 : 1;
      return QString::compare (pa.rcLetters, pb.rcLetters);
    }

    inline QString suffixOf (QString const& v) {return parse (v).suffix;}

    // IC8TEM-Claude (8/12, voce 29 / V2, decisione IC8TEM: «canale sviluppo»): le release del canale
    // «sviluppo» hanno il suffisso che finisce con -dev (1.5.1-dev, 1.5.1-rc2-dev, 1.5.1-rc2-local-dev).
    inline bool isDev (QString const& v) {return suffixOf (v).endsWith ("-dev", Qt::CaseInsensitive);}

    // suffisso senza il -dev finale: "-local-dev" -> "-local", "-dev" -> ""
    inline QString channelSuffix (QString const& v)
    {
      auto s = suffixOf (v);
      if (s.endsWith ("-dev", Qt::CaseInsensitive)) s.chop (4);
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
  }
}

#endif
