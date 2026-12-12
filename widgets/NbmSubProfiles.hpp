#ifndef NBM_SUB_PROFILES_HPP__
#define NBM_SUB_PROFILES_HPP__

// IC8TEM-Claude (12/12, IC8TEM: «sottoprofili ... per piu' nominativi diversi che non perdano le decodifiche fatte»,
// «la configurazione profilo di wsjtx io vorrei fosse unica sempre»): i sottoprofili stanno nello stesso .ini, in
// NBM/SubProfiles: nome, mio nominativo e locatore. Cambiare profilo cambia solo nominativo e locatore, senza
// ricreare la finestra: le decodifiche restano dove sono. Qui le regole pure (nome, nominativo, locatore).

#include <QList>
#include <QRegularExpression>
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

    // locatore: 4 o 6 caratteri (JN35, JN35ab); vuoto non va bene
    inline bool validGrid (QString const& grid)
    {
      static QRegularExpression const re {QStringLiteral ("^[A-R]{2}[0-9]{2}([A-X]{2})?$"), QRegularExpression::CaseInsensitiveOption};
      return re.match (grid.trimmed ()).hasMatch ();
    }

    inline Profile normalized (Profile p)
    {
      p.name = p.name.trimmed ();
      p.call = p.call.trimmed ().toUpper ();
      auto g = p.grid.trimmed ();
      p.grid = g.left (2).toUpper () + g.mid (2, 2) + g.mid (4).toLower ();   // JN35ab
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

    // dopo aver tolto l'indice i: quale diventa il profilo attivo (stesso posto, o l'ultimo; -1 se non resta nulla)
    inline int activeAfterRemove (int count, int removed)
    {
      if (count <= 1) return -1;
      return removed >= count - 1 ? count - 2 : removed;
    }
  }
}

#endif
