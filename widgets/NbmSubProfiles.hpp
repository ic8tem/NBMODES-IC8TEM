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

    // IC8TEM-Claude (22/12, voce 650, IC8TEM: «un sistema di profili leggero che cambi solo call e locatore, ed un sistema di
    // profili pesante»): l'elenco dei leggeri e' uno solo per tutti i profili completi (NbmFullProfiles.hpp). Sta nel gruppo
    // comune del .ini, che il cambio di profilo completo non tocca. In NBM/SubProfiles resta la copia, per chi torna a una
    // versione vecchia, con «Shared» = l'elenco com'era quando e' entrato in quello comune. L'attivo resta di ogni completo
    constexpr char const * kShared = "NbmMultiSettingsShared/SubProfiles";

    inline bool sharedReady (QSettings * s) {return s->contains (QString {"%1/Ready"}.arg (kShared));}

    inline QList<Profile> loadListAt (QSettings * s, QString const& group)
    {
      QList<Profile> r;
      s->beginGroup (group);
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

    inline QList<Profile> loadList (QSettings * s) {return loadListAt (s, sharedReady (s) ? kShared : kGroup);}

    inline void saveListAt (QSettings * s, QString const& group, QList<Profile> const& list)
    {
      s->beginGroup (group);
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
      s->endGroup ();
    }

    inline QString textOf (QList<Profile> const& list)
    {
      QStringList r;
      for (auto const& p : list) r << p.name + '\t' + p.call + '\t' + p.grid;
      return r.join ('\n');
    }

    // il leggero con questo nominativo e locatore: «prefer» se coincide, se no il primo; -1 = nessuno
    inline int find (QList<Profile> const& list, QString const& call, QString const& grid, int prefer = -1)
    {
      auto same = [&] (Profile const& p) {
        return 0 == p.call.trimmed ().compare (call.trimmed (), Qt::CaseInsensitive)
          && 0 == p.grid.trimmed ().compare (grid.trimmed (), Qt::CaseInsensitive);
      };
      if (prefer >= 0 && prefer < list.size () && same (list[prefer])) return prefer;
      for (int i = 0; i < list.size (); ++i) if (same (list[i])) return i;
      return -1;
    }

    inline QString freeName (QList<Profile> const& list, QString const& wanted)
    {
      auto used = [&list] (QString const& n) {
        for (auto const& p : list) if (0 == p.name.trimmed ().compare (n, Qt::CaseInsensitive)) return true;
        return false;
      };
      auto const base = wanted.trimmed ();
      auto name = base;
      for (int k = 2; used (name); ++k) name = QStringLiteral ("%1 (%2)").arg (base).arg (k);
      return name;
    }

    // IC8TEM-Claude (30/12, voce 845, DK5EW: «it says IC-9700, but the CAT settings are still set to the FTDX10»): con piu' profili
    // completi il nome della radio lo dice il completo, e del leggero si scrive il nominativo. Il nome serve solo se un altro leggero
    // ha lo stesso nominativo con un altro locatore
    inline QString label (QList<Profile> const& list, int index, int fulls)
    {
      if (index < 0 || index >= list.size ()) return {};
      auto const& p = list[index];
      auto const call = p.call.trimmed ();
      if (fulls < 2 || call.isEmpty ()) return p.name;
      for (auto const& o : list)
        if (0 == o.call.trimmed ().compare (call, Qt::CaseInsensitive)
            && 0 != o.grid.trimmed ().compare (p.grid.trimmed (), Qt::CaseInsensitive)) return p.name;
      return call;
    }

    // il leggero «index» e' diventato un profilo completo: esce dall'elenco se un altro ha lo stesso nominativo e locatore; se e' il
    // solo resta, col nominativo per nome (il profilo che si lascia lo usa ancora). Torna l'indice di quello in uso
    inline int movedToFull (QList<Profile>& list, int index)
    {
      if (index < 0 || index >= list.size ()) return index;
      auto const p = list.takeAt (index);
      int const same = find (list, p.call, p.grid);
      if (same >= 0) return same;
      list.insert (index, Profile {p.call.trimmed ().isEmpty () ? p.name : freeName (list, p.call), p.call, p.grid});
      return index;
    }

    // unisce «more» ad «all» senza togliere niente: chi c'e' gia' con lo stesso nominativo e locatore non si ripete
    inline bool merge (QList<Profile>& all, QList<Profile> const& more)
    {
      if (all.isEmpty ()) {all = more; return !more.isEmpty ();}   // il primo elenco resta com'e'
      bool added {false};
      for (auto p : more)
        {
          if (p.call.trimmed ().isEmpty () || find (all, p.call, p.grid) >= 0) continue;
          p.name = freeName (all, p.name);
          all << p;
          added = true;
        }
      return added;
    }

    // a ogni finestra nuova: gli elenchi dei profili completi non ancora entrati in quello comune (versioni vecchie) si uniscono.
    // others = nomi, come nel .ini, dei profili completi non in uso. «s» senza gruppi aperti. Vero se l'elenco e' cambiato
    inline bool shareLists (QSettings * s, QStringList const& others)
    {
      bool const ready = sharedReady (s);
      auto all = ready ? loadListAt (s, kShared) : QList<Profile> {};
      QStringList groups {QString::fromLatin1 (kGroup)};
      for (auto const& n : others) groups << QStringLiteral ("MultiSettings/%1/%2").arg (n, QString::fromLatin1 (kGroup));
      bool changed {false};
      for (auto const& g : groups)
        {
          auto const list = loadListAt (s, g);
          auto const text = textOf (list);
          // il segno vale solo se l'elenco comune c'e': un profilo copiato in un'altra istanza arriva gia' segnato
          if (list.isEmpty () || (ready && s->value (g + QStringLiteral ("/Shared")).toString () == text)) continue;
          changed |= merge (all, list);
          s->setValue (g + QStringLiteral ("/Shared"), text);
        }
      if (changed || (!ready && !all.isEmpty ()))
        {
          saveListAt (s, kShared, all);
          s->setValue (QString {"%1/Ready"}.arg (kShared), true);
          s->sync ();
        }
      return changed;
    }

    inline int loadActive (QSettings * s, int count)
    {
      auto const a = s->value (QString {"%1/Active"}.arg (kGroup), 0).toInt ();
      return a >= 0 && a < count ? a : 0;
    }

    inline void saveAll (QSettings * s, QList<Profile> const& list, int active)
    {
      saveListAt (s, kGroup, list);
      s->setValue (QString {"%1/Active"}.arg (kGroup), active);
      s->setValue (QString {"%1/Shared"}.arg (kGroup), textOf (list));
      saveListAt (s, kShared, list);
      s->setValue (QString {"%1/Ready"}.arg (kShared), true);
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
