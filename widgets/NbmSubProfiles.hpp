#ifndef NBM_SUB_PROFILES_HPP__
#define NBM_SUB_PROFILES_HPP__

// IC8TEM-Claude (12/12, IC8TEM: «sottoprofili ... per piu' nominativi diversi che non perdano le decodifiche fatte»,
// «la configurazione profilo di wsjtx io vorrei fosse unica sempre»): i sottoprofili stanno nello stesso .ini, in
// NBM/SubProfiles: nome, mio nominativo e locatore. Cambiare profilo cambia solo nominativo e locatore, senza
// ricreare la finestra: le decodifiche restano dove sono. Qui le regole pure (nome, nominativo, locatore).

#include <QList>
#include <QRegularExpression>
#include <QSettings>
#include <QString>
#include <QStringList>

namespace nbm
{
  namespace subprof
  {
    struct Profile
    {
      QString name;
      QString call;
      QString grid;
      bool operator== (Profile const& o) const {return name == o.name && call == o.call && grid == o.grid;}
    };

    // nominativo: lettere, cifre e «/», almeno una cifra e una lettera, da 3 a 12 caratteri
    inline bool validCall (QString const& call)
    {
      static QRegularExpression const re {QStringLiteral ("^[A-Z0-9]+(/[A-Z0-9]+)*$")};
      auto const c = call.trimmed ().toUpper ();
      if (c.size () < 3 || c.size () > 12 || !re.match (c).hasMatch ()) return false;
      bool digit {false}, letter {false};
      for (auto ch : c) {digit |= ch.isDigit (); letter |= ch.isLetter ();}
      return digit && letter;
    }

    // locatore: 4, 6, 8 o 10 caratteri come le Impostazioni (JN35, JN35ab, JN35ab12, JN35ab12cd); vuoto non va bene
    inline bool validGrid (QString const& grid)
    {
      static QRegularExpression const re {QStringLiteral ("^[A-R]{2}[0-9]{2}([A-X]{2}([0-9]{2}([A-X]{2})?)?)?$"), QRegularExpression::CaseInsensitiveOption};
      return re.match (grid.trimmed ()).hasMatch ();
    }

    inline Profile normalized (Profile p)
    {
      p.name = p.name.trimmed ();
      p.call = p.call.trimmed ().toUpper ();
      auto g = p.grid.trimmed ();
      p.grid = g.left (2).toUpper () + g.mid (2, 2) + g.mid (4, 2).toLower () + g.mid (6, 2) + g.mid (8).toLower ();   // JN35ab12cd
      return p;
    }

    // messaggio d'errore (vuoto = va bene); ignore = indice del profilo che si sta modificando (-1 se nuovo)
    inline QString problem (Profile const& p, QList<Profile> const& all, int ignore = -1)
    {
      if (p.name.trimmed ().isEmpty ()) return QStringLiteral ("name");
      for (int i = 0; i < all.size (); ++i)
        if (i != ignore && all[i].name.compare (p.name.trimmed (), Qt::CaseInsensitive) == 0) return QStringLiteral ("name-used");
      if (!validCall (p.call)) return QStringLiteral ("call");
      if (!validGrid (p.grid)) return QStringLiteral ("grid");
      return {};
    }

    // salvataggio nel .ini: gruppo NBM/SubProfiles, elenco «List» e indice del profilo attivo «Active»
    constexpr char const * kGroup = "NBM/SubProfiles";

    inline QList<Profile> loadList (QSettings * s)
    {
      QList<Profile> r;
      s->beginGroup (kGroup);
      int const n = s->beginReadArray ("List");
      for (int i = 0; i < n; ++i)
        {
          s->setArrayIndex (i);
          r << Profile {s->value ("Name").toString (), s->value ("Call").toString (), s->value ("Grid").toString ()};
        }
      s->endArray ();
      s->endGroup ();
      return r;
    }

    inline int loadActive (QSettings * s, int count)
    {
      auto const a = s->value (QString {"%1/Active"}.arg (kGroup), 0).toInt ();
      return a >= 0 && a < count ? a : 0;
    }

    inline void saveAll (QSettings * s, QList<Profile> const& list, int active)
    {
      s->beginGroup (kGroup);
      s->remove ("List");
      s->beginWriteArray ("List", list.size ());
      for (int i = 0; i < list.size (); ++i)
        {
          s->setArrayIndex (i);
          s->setValue ("Name", list[i].name);
          s->setValue ("Call", list[i].call);
          s->setValue ("Grid", list[i].grid);
        }
      s->endArray ();
      s->setValue ("Active", active);
      s->endGroup ();
      s->sync ();
    }

    // dopo aver tolto l'indice i: quale diventa il profilo attivo (stesso posto, o l'ultimo; -1 se non resta nulla)
    inline int activeAfterRemove (int count, int removed)
    {
      if (count <= 1) return -1;
      return removed >= count - 1 ? count - 2 : removed;
    }
  }
}

#endif
