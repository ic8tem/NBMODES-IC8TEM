// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (1/1/2027, voce 942): la password di eQSL sta nel portachiavi del sistema e non piu' in chiaro nel .ini. Un posto
// solo per l'invio automatico e per quello a mano. Nel .ini resta EQSLKeyAccount, il nome del posto (non e' un segreto), uno per
// profilo completo. Il portachiavi arriva da fuori (main.cpp), cosi' le prove non toccano quello vero. Regola di tutto il file: dal
// .ini la password si toglie solo dopo averla riletta uguale dal portachiavi; se non funziona resta dov'e'.
#ifndef NBM_EQSL_SECRET_HPP
#define NBM_EQSL_SECRET_HPP

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QPair>
#include <QSaveFile>
#include <QSet>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QUuid>
#include <functional>

namespace nbm
{
  namespace eqslsecret
  {
    using Load = std::function<QString (QString const& account)>;                          // vuoto: non c'e' o non si legge
    using Store = std::function<bool (QString const& account, QString const& secret)>;     // segreto vuoto: togli
    using Login = QPair<QString, QString>;                                                 // utente, password

    constexpr char const * kOld = "Configuration/EQSLPasswd";
    constexpr char const * kAccount = "Configuration/EQSLKeyAccount";

    inline bool isEqsl (QString const& account) {return account.startsWith (QLatin1String ("eqsl/"));}
    // app = nome dell'applicazione, che contiene l'istanza (--rig-name): un'istanza non scrive sul posto di un'altra
    inline bool ours (QString const& account, QString const& app) {return account.startsWith (QStringLiteral ("eqsl/%1/").arg (app));}

    inline bool keyIs (QString const& key, char const * name)
    {
      QLatin1String const n {name};
      return key == n || (key.endsWith (n) && key.at (key.size () - n.size () - 1) == QLatin1Char ('/'));
    }

    inline int uses (QSettings& all, QString const& account)
    {
      int n = 0;
      for (auto const& k : all.allKeys ()) if (keyIs (k, kAccount) && all.value (k).toString () == account) ++n;
      return n;
    }

    // dove scrivere una password nuova: il posto di prima se e' solo di questo profilo, se no uno nuovo. all senza gruppi aperti
    inline QString accountFor (QSettings& all, QString const& mine, QString const& app)
    {
      if (ours (mine, app) && uses (all, mine) <= 1) return mine;
      return QStringLiteral ("eqsl/%1/%2").arg (app, QUuid::createUuid ().toString (QUuid::WithoutBraces));
    }

    inline bool put (QString const& account, QString const& secret, Load const& load, Store const& store)
    {
      return load && store && store (account, secret) && load (account) == secret;
    }

    // password del profilo aperto. Dal portachiavi si legge solo quando serve: su Mac e Linux e' un processo, anche lento (voce 604)
    class Secret
    {
    public:
      void read (QSettings& s)                  // gruppo «Configuration» aperto
      {
        account_ = s.value ("EQSLKeyAccount").toString ();
        value_ = s.value ("EQSLPasswd").toString ();   // c'e' solo se il portachiavi non l'ha presa: vale questa
        inIni_ = !value_.isEmpty ();
        loaded_ = changed_ = false;
      }

      QString value (Load const& load) const
      {
        if (!known () && load)
          {
            value_ = load (account_);
            loaded_ = !value_.isEmpty ();
          }
        return value_;
      }

      // dalla casella delle Impostazioni. Casella vuota perche' il portachiavi non si e' letto: non e' un ordine di cancellare
      void set (QString const& v)
      {
        if (known () ? v == value_ : v.isEmpty ()) return;
        value_ = v;
        loaded_ = changed_ = true;
      }

      // vero se la password e' al sicuro nel portachiavi
      bool write (QSettings& s, QString const& app, Load const& load, Store const& store)   // gruppo «Configuration» aperto
      {
        if (changed_)
          {
            QSettings all {s.fileName (), QSettings::IniFormat};
            if (value_.isEmpty ())
              {
                if (store && ours (account_, app) && uses (all, account_) <= 1) store (account_, {});
                account_.clear ();
                inIni_ = false;
              }
            else
              {
                auto const account = accountFor (all, account_, app);
                inIni_ = !put (account, value_, load, store);
                if (!inIni_) account_ = account;
              }
            changed_ = false;
          }
        if (account_.isEmpty ()) s.remove ("EQSLKeyAccount"); else s.setValue ("EQSLKeyAccount", account_);
        if (inIni_) s.setValue ("EQSLPasswd", value_); else s.remove ("EQSLPasswd");
        return !inIni_ && !account_.isEmpty ();
      }

    private:
      bool known () const {return loaded_ || inIni_ || account_.isEmpty ();}
      QString account_;
      mutable QString value_;
      mutable bool loaded_ {false};
      bool inIni_ {false};
      bool changed_ {false};
    };

    // l'invio a mano aveva un suo posto («user» e «password»), uno solo per tutti: vale se manca l'utente o se e' lo stesso
    inline Login adopt (Login const& mine, Login const& old)
    {
      if (!mine.second.isEmpty () || old.first.isEmpty () || old.second.isEmpty ()) return mine;
      if (!mine.first.isEmpty () && mine.first.compare (old.first, Qt::CaseInsensitive)) return mine;
      return {mine.first.isEmpty () ? old.first : mine.first, old.second};
    }

    // ---------------------------------------------------------------- passaggio dal .ini, all'avvio

    // nome della chiave come lo scrive QSettings: «%XX» latin1, «%UXXXX» unicode, «\» fra i gruppi
    inline QString decodeKey (QByteArray const& raw)
    {
      QString out;
      for (int i = 0; i < raw.size (); ++i)
        {
          bool ok = false;
          if (raw[i] == '%')
            {
              bool const wide = i + 1 < raw.size () && raw[i + 1] == 'U';
              auto const hex = raw.mid (i + (wide ? 2 : 1), wide ? 4 : 2);
              auto const code = hex.toUShort (&ok, 16);
              if (ok) {out += QChar {code}; i += wide ? 5 : 2;}
            }
          if (!ok) out += raw[i] == '\\' ? QLatin1Char ('/') : QLatin1Char (raw[i]);
        }
      return out;
    }

    // ogni riga «...<name>=valore» (name = kOld o kAccount): f (chiave intera, dove comincia il suo ultimo pezzo, riga) puo' cambiarla
    template<typename F> QByteArray eachLine (QByteArray const& ini, char const * name, F f)
    {
      QByteArray const leaf = QByteArray {name}.mid (QByteArray {name}.lastIndexOf ('/') + 1);
      auto lines = ini.split ('\n');
      QString section;
      for (auto& l : lines)
        {
          auto const t = l.trimmed ();
          if (t.startsWith ('[') && t.endsWith (']')) {section = decodeKey (t.mid (1, t.size () - 2)) + QLatin1Char ('/'); continue;}
          int const eq = l.indexOf ('='), at = l.lastIndexOf (leaf, eq);
          if (eq < 0 || at < 0 || l.mid (at, eq - at).trimmed () != leaf) continue;
          auto const key = section + decodeKey (l.left (eq).trimmed ());
          if (keyIs (key, name)) f (key, at, l);
        }
      return lines.join ('\n');
    }
    inline QByteArray rawValue (QByteArray const& line) {return line.mid (line.indexOf ('=') + 1).trimmed ();}

    // copie di sicurezza del .ini che NBMODES tiene accanto (NbmIniBackup.hpp, aggiornamento)
    inline QStringList copies (QString const& ini)
    {
      QFileInfo const fi {ini};
      QStringList out;
      for (auto const& n : QDir {fi.absolutePath ()}.entryList (QDir::Files | QDir::Hidden))
        for (char const * tail : {".lastgood", ".giorno-", ".prima-del-ripristino", ".da-rimettere", ".rovinato-", ".nbm-update"})
          if (n.startsWith (fi.fileName () + QLatin1String {tail})) {out << fi.absolutePath () + QLatin1Char ('/') + n; break;}
      return out;
    }

    struct Moved {int moved {0}; int kept {0}; int copies {0};};

    // tutti i profili completi del .ini. Nelle copie di sicurezza la stessa password diventa il nome del posto, cosi' un ripristino la
    // ritrova; una password diversa (vecchia) li' resta, perche' e' l'unico posto che la conosce, e scade con la copia
    inline Moved migrate (QSettings& s, QString const& app, Load const& load, Store const& store)
    {
      Moved r;
      QStringList olds, accounts;
      for (auto const& k : s.allKeys ()) {if (keyIs (k, kOld)) olds << k; else if (keyIs (k, kAccount)) accounts << k;}
      // profilo copiato dall'istanza principale (--config con --rig-name): un posto suo, senza dipendere dall'altra
      for (auto const& k : accounts)
        {
          auto const from = s.value (k).toString ();
          if (!isEqsl (from) || ours (from, app)) continue;
          auto const secret = load ? load (from) : QString {};
          auto const own = accountFor (s, from, app);
          if (!secret.isEmpty () && put (own, secret, load, store)) s.setValue (k, own);
        }
      auto const text = [&s] {QFile f {s.fileName ()}; return f.open (QIODevice::ReadOnly) ? f.readAll () : QByteArray {};};
      QHash<QString, QString> bySecret;
      QSet<QString> done;
      QByteArray before;
      for (auto const& k : olds)
        {
          auto const secret = s.value (k).toString ();
          if (secret.isEmpty ()) {s.remove (k); continue;}
          if (r.kept) {++r.kept; continue;}      // il portachiavi non va: si riprova al prossimo avvio, senza aspettarlo ancora
          if (before.isEmpty ()) before = text ();
          auto const accountKey = k.left (k.size () - int (qstrlen (kOld))) + QLatin1String {kAccount};
          auto account = bySecret.value (secret);
          if (account.isEmpty ())
            {
              account = accountFor (s, s.value (accountKey).toString (), app);
              if (!put (account, secret, load, store)) {++r.kept; continue;}
              bySecret.insert (secret, account);
            }
          s.setValue (accountKey, account);
          s.remove (k);
          done << accountKey;
          ++r.moved;
        }
      if (!r.moved) return r;
      s.sync ();
      if (s.status () != QSettings::NoError) return r;   // sul disco la password c'e' ancora: si rifa' al prossimo avvio
      // valori come li ha scritti QSettings: password di prima -> nome del posto
      QHash<QString, QByteArray> places;
      QHash<QByteArray, QByteArray> byRaw;
      eachLine (text (), kAccount, [&] (QString const& key, int, QByteArray& l) {if (done.contains (key)) places.insert (key, rawValue (l));});
      eachLine (before, kOld, [&] (QString const& key, int, QByteArray& l) {
          auto const place = places.value (key.left (key.size () - int (qstrlen (kOld))) + QLatin1String {kAccount});
          if (!place.isEmpty ()) byRaw.insert (rawValue (l), place);
        });
      for (auto const& path : copies (s.fileName ()))
        {
          QFile f {path};
          if (!f.open (QIODevice::ReadOnly)) continue;
          auto const old = f.readAll ();
          f.close ();
          auto const now = eachLine (old, kOld, [&] (QString const&, int at, QByteArray& l) {
              auto const place = byRaw.value (rawValue (l));
              if (!place.isEmpty ()) l = l.left (at) + "EQSLKeyAccount=" + place + (l.endsWith ('\r') ? "\r" : "");
            });
          if (now == old) continue;
          QSaveFile out {path};
          if (out.open (QIODevice::WriteOnly) && out.write (now) == now.size () && out.commit ()) ++r.copies;
        }
      return r;
    }
  }
}

#endif
