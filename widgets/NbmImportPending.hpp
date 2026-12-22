// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (10/12, voce 122): valori importati da un altro programma che si applicano al prossimo avvio.
// Perche' non subito: molte chiavi (Common, MainWindow, WideGraph, buona parte di Configuration) sono tenute
// in memoria da NBMODES e riscritte alla chiusura o con OK nelle Impostazioni: scritte con il programma
// aperto verrebbero sovrascritte. Si mettono da parte in <dati>\nbm-import-in-attesa.ini e main.cpp le copia
// nell'ini di NBMODES appena preso il blocco d'istanza, prima che qualcuno le legga; il file viene poi
// rinominato (.applicato-<data>); solo se il nome non si puo' cambiare viene tolto, per non applicarlo due volte.
// Anche la lettura grezza dell'ini di JTDX sta qui: si copiano solo le righe richieste, cosi' QSettings non
// decodifica mai i tipi @Variant di JTDX che NBMODES non conosce.
#ifndef NBM_IMPORT_PENDING_HPP
#define NBM_IMPORT_PENDING_HPP

#include <QByteArray>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMap>
#include <QRegularExpression>
#include <QSet>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QVariant>
#include <QVariantMap>

namespace nbm
{
  namespace importPending
  {
    inline QString fileName () {return QStringLiteral ("nbm-import-in-attesa.ini");}

    inline QString path (QString const& dataDir) {return QDir {dataDir}.absoluteFilePath (fileName ());}

    // IC8TEM-Claude (17/12, voce 465): chiavi speciali dei valori in attesa. «NBM/IgnoreList+» non va nelle
    // impostazioni: aggiunge nominativi al file ignore.list. Le chiavi di commaTextKeys con il «+» aggiungono a un
    // testo separato da virgole invece che a un elenco.
    inline QString ignoreListKey () {return QStringLiteral ("NBM/IgnoreList");}
    inline QStringList commaTextKeys () {return {QStringLiteral ("NBM/Filter/DxccNo")};}

    // "[WSPR%20Band%20Hopping]" + "RRR\\RR73" -> "WSPR Band Hopping/RRR/RR73" (come le vede QSettings)
    inline QString settingsKey (QByteArray section, QByteArray const& key)
    {
      if (section.startsWith ('[')) section = section.mid (1);
      if (section.endsWith (']')) section.chop (1);
      auto const s = QUrl::fromPercentEncoding (section);
      auto k = QString::fromLatin1 (key.trimmed ());
      k.replace ('\\', '/');
      return s.isEmpty () || s == QLatin1String ("General") ? k : s + '/' + k;
    }

    // copia in outPath solo le righe delle chiavi "wanted" (forma QSettings); allKeys riceve tutte le chiavi del file
    inline bool filterRaw (QString const& iniPath, QSet<QString> const& wanted, QString const& outPath,
                           QStringList * allKeys = nullptr, QString * err = nullptr)
    {
      QFile in {iniPath};
      if (!in.open (QIODevice::ReadOnly))
        {
          // voce 645, revisione: testi gia' tradotti della finestra di importazione
          if (err) *err = QCoreApplication::translate ("nbm::SettingsImportDialog", "Could not read %1").arg (QDir::toNativeSeparators (iniPath));
          return false;
        }
      QMap<QByteArray, QByteArray> bySection;   // sezione -> righe
      QList<QByteArray> order;
      QByteArray section;
      while (!in.atEnd ())
        {
          auto const t = in.readLine ().trimmed ();
          if (t.startsWith ('['))
            {
              section = t;
              continue;
            }
          auto const eq = t.indexOf ('=');
          if (eq <= 0 || t.startsWith (';') || t.startsWith ('#')) continue;
          auto const k = settingsKey (section, t.left (eq));
          if (allKeys) *allKeys << k;
          if (!wanted.contains (k)) continue;
          if (!bySection.contains (section)) order << section;
          bySection[section] += t + '\n';
        }
      QByteArray out;
      for (auto const& s : order) out += (s.isEmpty () ? QByteArray {"[General]"} : s) + '\n' + bySection[s];
      QFile o {outPath};
      if (!o.open (QIODevice::WriteOnly | QIODevice::Truncate) || o.write (out) != out.size ())
        {
          if (err) *err = QCoreApplication::translate ("nbm::SettingsImportDialog", "Could not write %1").arg (QDir::toNativeSeparators (outPath));
          return false;
        }
      return true;
    }

    // aggiunge (o sostituisce) valori in attesa; ritorna false se il file non si puo' scrivere
    inline bool add (QString const& file, QVariantMap const& values)
    {
      QSettings p {file, QSettings::IniFormat};
      for (auto i = values.constBegin (); i != values.constEnd (); ++i) p.setValue (i.key (), i.value ());
      p.sync ();
      return p.status () == QSettings::NoError;
    }

    inline QVariantMap read (QString const& file)
    {
      QVariantMap out;
      if (!QFile::exists (file)) return out;
      QSettings p {file, QSettings::IniFormat};
      for (auto const& k : p.allKeys ()) out[k] = p.value (k);
      return out;
    }

    // all'avvio: copia i valori in attesa nell'ini di NBMODES e rinomina il file; ritorna le chiavi applicate
    inline QStringList apply (QSettings * target, QString const& file, QString const& stamp = QDateTime::currentDateTime ().toString ("yyyyMMdd-HHmmss"))
    {
      QStringList done;
      if (!target || !QFile::exists (file)) return done;
      auto const values = read (file);
      for (auto i = values.constBegin (); i != values.constEnd (); ++i)
        {
          // IC8TEM-Claude (17/12, voce 465): una chiave che finisce con «+» aggiunge voci all'elenco che c'e' al
          // riavvio (senza doppioni), invece di sostituirlo: cosi' le voci dei Ricercati tolte o aggiunte fra
          // l'importazione e il riavvio (finestra, log di un QSO) non si perdono
          // IC8TEM-Claude (17/12, voce 465, IC8TEM: filtro nominativi di JTDX -> «Nascondere, come JTDX»): l'elenco
          // ignorati e' il file ignore.list nella cartella dei dati (la stessa di questo file), un «NOMINATIVO,» per riga
          if (i.key () == ignoreListKey () + '+')
            {
              QFile f {QFileInfo {file}.dir ().absoluteFilePath (QStringLiteral ("ignore.list"))};
              QString text;
              if (f.open (QIODevice::ReadOnly | QIODevice::Text)) text = QString::fromUtf8 (f.readAll ());
              f.close ();
              QStringList have;
              for (auto const& e : text.split (QRegularExpression {"[,;\\s]+"}, Qt::SkipEmptyParts)) have << e.toUpper ();
              QByteArray add;
              for (auto e : i.value ().toStringList ())
                {
                  e = e.trimmed ().toUpper ();
                  if (e.isEmpty () || e.contains (',') || have.contains (e)) continue;
                  have << e;
                  add += e.toUtf8 () + ",\n";
                }
              bool ok = true;
              if (!add.isEmpty ())
                {
                  if (!text.isEmpty () && !text.endsWith ('\n')) add.prepend ('\n');
                  ok = f.open (QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text) && f.write (add) == add.size ();
                  f.close ();
                }
              // revisione 465: chi chiama scrive «done» nel registro; un ignore.list non scritto si vede li'
              done << (ok ? QStringLiteral ("ignore.list") : QStringLiteral ("ignore.list NON SCRITTO"));
              continue;
            }
          if (i.key ().endsWith ('+') && commaTextKeys ().contains (i.key ().chopped (1)))
            {
              // voce 465: Filtri › DXCC no e' testo con le virgole («Italy, OH, SP»), non un elenco
              auto const key = i.key ().chopped (1);
              auto list = target->value (key).toString ().split (QRegularExpression {"[,;\\s]+"}, Qt::SkipEmptyParts);
              for (auto const& e : i.value ().toStringList ())
                if (!e.trimmed ().isEmpty () && !list.contains (e.trimmed (), Qt::CaseInsensitive)) list << e.trimmed ();
              target->setValue (key, list.join (QStringLiteral (", ")));
              done << key;
              continue;
            }
          if (i.key ().endsWith ('+'))
            {
              auto const key = i.key ().chopped (1);
              auto list = target->value (key).toStringList ();
              for (auto const& e : i.value ().toStringList ())
                if (!e.trimmed ().isEmpty () && !list.contains (e, Qt::CaseInsensitive)) list << e;
              target->setValue (key, list);
              done << key;
              continue;
            }
          target->setValue (i.key (), i.value ());
          done << i.key ();
        }
      target->sync ();
      auto const renamed = file + ".applicato-" + stamp;
      if (!QFile::rename (file, renamed)) QFile::remove (file);   // mai applicare due volte
      return done;
    }
  }
}

#endif
