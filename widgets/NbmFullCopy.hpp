// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (28/12, voce 798, IC8TEM: «crea commit e compila» sulle idee dello studio di Signal DX, K9CJS): copia completa in un
// file, per cambiare PC: impostazioni, log e liste. «Impostazioni dei giorni scorsi» (voce 739) ha solo il .ini e resta su questo PC.
//  - il file e' uno zip normale: il log si puo' tirare fuori anche con Esplora risorse;
//  - password, chiavi e token non ci sono, e nemmeno i QSO in attesa di QRZ, Club Log, LoTW e Wavelog (partirebbero due volte);
//  - si rimette al prossimo avvio, prima di aprire impostazioni e log. Prima di toccare un file se ne tiene la copia nella cartella
//    prima-della-copia-<data>, e i QSO che ci sono solo su questo PC restano nel log.
#ifndef NBM_FULL_COPY_HPP
#define NBM_FULL_COPY_HPP

#include <QByteArray>
#include <QDateTime>
#include <QList>
#include <QMap>
#include <QPair>
#include <QString>
#include <QStringList>

namespace nbm
{
  namespace fullcopy
  {
    struct Source
    {
      QString dataDir;          // cartella dei dati dell'istanza
      QString ini;
      QString home;             // cartella dell'utente: sul PC nuovo puo' chiamarsi in un altro modo
      QStringList customLogs;   // log ADIF scelti dall'operatore fuori dalla cartella dei dati
    };

    struct Entry {QByteArray data; QString origin;};
    struct Contents
    {
      bool ok {false};
      QString error;
      QString dataDir, home;    // del PC di partenza
      QDateTime created;
      QMap<QString, Entry> files;
    };

    // file della cartella dei dati che entrano nella copia (e i soli che si possono rimettere: niente percorsi)
    bool isCopied (QString const& name);
    QStringList dataFiles (QString const& dataDir);
    QStringList waitingQueues (QString const& dataDir);   // code di invio non vuote: restano su questo PC

    QByteArray withoutSecrets (QByteArray const& ini);
    QByteArray movePaths (QByteArray const& ini, QList<QPair<QString, QString>> const& moves);
    QByteArray mergeAdif (QByteArray const& copy, QByteArray const& mine, int * added = nullptr);
    QByteArray mergeLines (QByteArray const& copy, QByteArray const& mine);

    bool create (QString const& zip, Source const&, QString * error);
    Contents read (QString const& zip);                   // controlla ogni file: rovinato = ok falso

    QString pendingPath (QString const& dataDir);
    bool request (QString const& zip, QString const& dataDir);
    bool forget (QString const& dataDir);                 // toglie quella che aspetta

    struct Result {bool asked {false}, restored {false}; QString error, keptIn; int files {0}, qsosKept {0};};
    // all'avvio, col .ini ancora chiuso e l'istanza ferma. Il .ini lo rimette poi inibackup::applyRestore
    Result applyPending (QString const& dataDir, QString const& ini, QString const& home,
                         QDateTime const& now = QDateTime::currentDateTime ());
    Result& lastResult ();                                // per l'avviso dopo l'avvio
  }
}

#endif
