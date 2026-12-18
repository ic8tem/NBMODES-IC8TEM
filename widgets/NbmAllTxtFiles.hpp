// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_ALL_TXT_FILES_HPP_
#define NBM_ALL_TXT_FILES_HPP_
// IC8TEM-Claude (18/12, voce 497, IC8TEM: «Un file al mese»): con «ALL.TXT unico» (menu File › Salva › ALL.TXT) il file
// cresceva per anni (centinaia di MB: ricerche lente, finestre di collaudo che lo rileggono). Ora a inizio mese, in UTC,
// il file vecchio diventa ALL-AAAA-MM.TXT (il mese della sua ultima riga) e si riparte da un ALL.TXT vuoto. Non si
// cancella niente. Le divisioni gia' esistenti per anno («2026-ALL.TXT») e per mese («2026-12-ALL.TXT», di serie in
// NBMODES) restano come sono: hanno gia' un file per periodo.
// Rinomina sicura:
//  - due NBMODES con la stessa cartella dei dati: la rinomina si fa sotto un QLockFile (ALL.TXT.lock) e si ricontrolla
//    la data del file sotto il lucchetto, cosi' il secondo trova gia' l'ALL.TXT nuovo e non lo rinomina;
//  - un file con lo stesso nome gia' presente non si sovrascrive mai: ALL-AAAA-MM-2.TXT ... -9;
//  - se Windows rifiuta (ALL.TXT aperto da un altro programma) si scrive ancora in ALL.TXT e si riprova al minuto dopo;
//  - a cavallo della mezzanotte di fine mese la prima riga del mese nuovo fa la rinomina, prima di aprire il file.
// Chi legge la storia (Storico delle decodifiche, collaudo in aria) usa historyFiles: tutti i file, in ordine di tempo.
// Funzioni senza finestra, provate da tests/unit/common/test_nbm_alltxt_files.cpp.
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QLockFile>
#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <algorithm>

namespace nbm
{
  namespace alltxt
  {
    inline QString monthlyName (int year, int month, int copy = 1)
    {
      auto n = QStringLiteral ("ALL-%1-%2").arg (year, 4, 10, QLatin1Char ('0')).arg (month, 2, 10, QLatin1Char ('0'));
      if (copy > 1) n += QStringLiteral ("-%1").arg (copy);
      return n + QStringLiteral (".TXT");
    }

    // ALL.TXT scritto l'ultima volta in un mese (UTC) precedente a quello di adesso
    inline bool needsRotation (QDateTime const& lastWriteUtc, QDateTime const& nowUtc)
    {
      if (!lastWriteUtc.isValid () || !nowUtc.isValid ()) return false;
      auto const a = lastWriteUtc.toUTC ().date ();
      auto const b = nowUtc.toUTC ().date ();
      return a.year () * 12 + a.month () < b.year () * 12 + b.month ();
    }

    // nome libero per il mese del file: ALL-AAAA-MM.TXT, se c'e' gia' ALL-AAAA-MM-2.TXT ... -9; vuoto se tutti presi
    inline QString rotationTarget (QDir const& dir, QDate const& month)
    {
      for (int copy = 1; copy <= 9; ++copy)
        {
          auto const n = monthlyName (month.year (), month.month (), copy);
          if (!dir.exists (n)) return n;
        }
      return {};
    }

    // chiave di ordinamento nel tempo dei file della storia; vuota = non e' un file di ALL.TXT
    //   ALL-2026-11.TXT, ALL-2026-11-2.TXT (rinomina mensile), 2026-ALL.TXT (per anno), 2026-12-ALL.TXT (per mese),
    //   ALL.TXT (il file in uso, per ultimo)
    inline QString historyKey (QString const& name)
    {
      static QRegularExpression const rotated {QStringLiteral ("^ALL-(\\d{4})-(\\d{2})(-\\d)?\\.TXT$"),
                                               QRegularExpression::CaseInsensitiveOption};
      static QRegularExpression const split {QStringLiteral ("^(\\d{4}(-\\d{2})?)-ALL\\.TXT$"),
                                             QRegularExpression::CaseInsensitiveOption};
      auto m = rotated.match (name);
      if (m.hasMatch ()) return m.captured (1) + QLatin1Char ('-') + m.captured (2) + m.captured (3);
      m = split.match (name);
      if (m.hasMatch ()) return m.captured (1);
      if (name.compare (QStringLiteral ("ALL.TXT"), Qt::CaseInsensitive) == 0) return QStringLiteral ("~");   // per ultimo
      return {};
    }

    // tutti i file della storia di ALL.TXT nella cartella, dal piu' vecchio al piu' nuovo (percorsi completi)
    inline QStringList historyFiles (QDir const& dir)
    {
      QList<QPair<QString, QString>> keyed;
      for (auto const& n : dir.entryList ({QStringLiteral ("*.TXT")}, QDir::Files))
        {
          auto const k = historyKey (n);
          if (!k.isEmpty ()) keyed << qMakePair (k, n);
        }
      std::sort (keyed.begin (), keyed.end ());
      QStringList out;
      for (auto const& p : keyed) out << dir.absoluteFilePath (p.second);
      return out;
    }

    struct Rotation
    {
      enum class Result {NotNeeded, Done, Busy, Failed} result {Result::NotNeeded};
      QString target;   // nome dato al file vecchio
      QString error;
    };

    // a inizio mese: ALL.TXT -> ALL-AAAA-MM.TXT. Il chiamante chiude prima il suo ALL.TXT aperto.
    inline Rotation rotate (QDir const& dir, QDateTime const& nowUtc)
    {
      Rotation r;
      auto const path = dir.absoluteFilePath (QStringLiteral ("ALL.TXT"));
      QFileInfo first {path};
      if (!first.exists () || !needsRotation (first.lastModified ().toUTC (), nowUtc)) return r;
      QLockFile lock {dir.absoluteFilePath (QStringLiteral ("ALL.TXT.lock"))};
      lock.setStaleLockTime (60000);
      if (!lock.tryLock (2000))
        {
          r.result = Rotation::Result::Busy;
          r.error = QStringLiteral ("lucchetto ALL.TXT.lock occupato");
          return r;
        }
      // sotto il lucchetto si guarda di nuovo: un altro NBMODES puo' averlo appena fatto (e ricominciato ALL.TXT)
      QFileInfo fi {path};
      fi.refresh ();
      if (!fi.exists () || !needsRotation (fi.lastModified ().toUTC (), nowUtc)) return r;
      auto const target = rotationTarget (dir, fi.lastModified ().toUTC ().date ());
      if (target.isEmpty ())
        {
          r.result = Rotation::Result::Failed;
          r.error = QStringLiteral ("nomi ALL-AAAA-MM.TXT tutti presi");
          return r;
        }
      // QDir::rename e non QFile::rename: quella, se Windows rifiuta, copia tutto il file (centinaia di MB nel thread
      // della finestra) e poi prova a cancellarlo. Qui solo la rinomina; il nome di arrivo non esiste (non sovrascrive)
      if (!QDir {dir}.rename (QStringLiteral ("ALL.TXT"), target))
        {
          r.result = Rotation::Result::Busy;   // di solito aperto da un altro programma: si riprova
          r.error = QStringLiteral ("rinomina rifiutata (file aperto da un altro programma?)");
          return r;
        }
      r.result = Rotation::Result::Done;
      r.target = target;
      return r;
    }
  }
}
#endif
