// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (10/12, voce 153, IC8TEM: «ok apri sessione e compila», idea presa da AetherSDR di KK7GWY, solo l'idea):
// «pacchetto per l'assistenza». Oggi i collaudatori mandano a mano il registro verboso; Aiuto › Crea pacchetto per
// l'assistenza (oppure --support-bundle) mette in un solo .zip, con un clic:
//   - il registro verboso (attuale e gli ultimi due giorni messi a riposo), con un limite di peso;
//   - la configurazione .ini dell'istanza SENZA password, chiavi API, token, e-mail e altri segreti (filtro sul nome
//     della chiave, piu' le e-mail riconosciute nei valori);
//   - un file di testo con versione, commit, Windows, RAM, CPU, schermi, audio scelto, radio e porte;
//   - i rapporti di crash degli ultimi 7 giorni, i nostri e quelli di macOS, e un minidump (22/12, voce 518).
// Niente log ADIF, WAV, ALL.TXT ne' altri dati personali. Prima di scrivere lo zip si mostra l'elenco di cosa contiene.
// Lo zip e' quello a mano di NbmCollaudo (deflate con qCompress): si apre con Esplora risorse di Windows 7, senza
// PowerShell 5 ne' API di Windows 8. Le funzioni di filtro sono pure, per i test (test_nbm_support_bundle).
#ifndef NBM_SUPPORT_BUNDLE_HPP
#define NBM_SUPPORT_BUNDLE_HPP

#include <QByteArray>
#include <QDateTime>
#include <QList>
#include <QString>
#include <QStringList>

class QWidget;

namespace nbm
{
  namespace support
  {
    // nome della chiave (anche «Configuration\EQSLPasswd» o «NBM/Cluster/Password»): vero se il valore va tolto
    bool isSecretKey (QString const& key);
    // vero se il valore contiene un indirizzo e-mail (o «utente:password@computer» in un indirizzo)
    bool hasEmail (QByteArray const& value);
    // .ini di Qt riga per riga: i valori segreti diventano «<removed>», il resto resta identico. In removed i nomi
    // delle chiavi tolte (mai i valori), per il file di informazioni
    QByteArray redactIni (QByteArray const& ini, QStringList * removed = nullptr);
    // testo libero (registro verboso, informazioni): e-mail, «password=...», «token: ...» e la cartella dell'utente
    // di Windows (C:\Users\<nome> diventa %USERPROFILE%)
    QByteArray scrubText (QByteArray const& text, QString const& homeDir);
    // valore grezzo di una chiave nella sezione data di un .ini (senza QSettings, che senza i tipi registrati non legge
    // i @Variant); per i @Variant di un enum restituisce il nome del valore (es. PTT_method_CAT)
    QString iniValue (QByteArray const& ini, QString const& section, QString const& key);

    struct Item
    {
      QString name;        // nome nello zip
      QString path;        // file sul disco (vuoto = testo generato)
      qint64 size {0};     // peso del file sul disco
      qint64 limit {0};    // se il file e' piu' grande, si prende solo la parte finale
      bool ini {false};    // da filtrare come .ini
      bool dump {false};   // minidump: binario, non passa dal filtro del testo (voce 518)
      bool photo {false};  // foto della finestra (voce 868): dalla memoria, non dal disco
    };

    struct Inputs
    {
      QString dataDir;      // cartella dei dati dell'istanza (NBMODES-verbose.log, verbose-archive)
      QString iniPath;      // .ini dell'istanza
      QString homeDir;      // cartella dell'utente, da nascondere
      QString instance;     // nome dell'applicazione (con l'istanza)
      bool testMode {false};
      QString screens;      // descrizione degli schermi, preparata nel thread dell'interfaccia (screensText)
      // voce 518 (revisione): il minidump non si puo' filtrare: solo dove prima si mostra l'elenco (showAndCreate), mai nel
      // pacchetto che il cane da guardia prepara da solo o in quello senza finestre
      bool memoryDump {false};
      // IC8TEM-Claude (31/12, voce 868): la finestra com'era quando l'operatore ha scelto la voce (PNG). Vuota = senza foto
      QByteArray photo;
    };

    // limiti di peso (non compressi): file attuale 32 MB, ogni giorno a riposo 16 MB, al massimo 2 giorni
    qint64 constexpr kCurrentLogLimit = 32ll * 1024 * 1024;
    qint64 constexpr kArchiveLogLimit = 16ll * 1024 * 1024;
    int constexpr kArchiveDays = 2;
    // voce 518: rapporti di crash degli ultimi 7 giorni, al massimo 5 dei nostri e 5 di macOS, ognuno sotto i 4 MB
    int constexpr kCrashDays = 7;
    int constexpr kCrashReports = 5;
    qint64 constexpr kCrashFileLimit = 4ll * 1024 * 1024;

    QList<Item> plan (Inputs const&);
    QString screensText ();                     // solo nel thread dell'interfaccia
    QString systemInfo (Inputs const&, QList<Item> const&, QStringList const& removed);
    QString fileName (QDateTime const& utc);    // NBMODES-support-20261210-223005Z.zip (voce 491: «support» per tutti)
    QString defaultFolder ();                   // Desktop (o Documenti)
    // scrive lo zip; false con il motivo in error
    bool create (QString const& zipPath, Inputs const&, QList<Item> const&, QString * error);
    // elenco leggibile del contenuto (tradotto), mostrato prima di creare lo zip
    QString describe (QList<Item> const&);
    // finestra: elenco, cartella, «Crea»; poi messaggio con «Apri cartella». Vero se lo zip e' stato scritto.
    bool showAndCreate (QWidget * parent, Inputs const&, QString const& folder = {});
  }
}

#endif
