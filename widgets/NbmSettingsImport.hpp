// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (4/12, import impostazioni): importazione delle impostazioni da WSJT-X, JTDX e MSHV.
// Dove stanno i file (ripreso da YA-GT, UdpDoctor.cs: WsjtLike, MshvFiles, InstallRoots):
//  - WSJT-X / JTDX: %LOCALAPPDATA%\<app>\<app>*.ini, %LOCALAPPDATA%\<app> - <rig>\<app>*.ini (le copie
//    avviate con --rig-name, anche da N1MM), %LOCALAPPDATA%\<app>*.ini, ~/.config/<app>*.ini
//  - MSHV: accanto al programma, <cartella MSHV*>\settings\ms_settings (o un livello sotto), cercando
//    in Program Files, nelle radici dei dischi fissi, nella cartella utente, Desktop e Download.
// Regole: i file degli altri programmi si aprono solo in lettura, mai modificati, spostati o cancellati.
// Prima si copiano in <dati NBMODES>\import-impostazioni-<data>\ e si legge la copia; prima di
// cambiare qualcosa si copia anche l'ini di NBMODES. Niente viene importato in silenzio: l'operatore
// vede l'elenco (valore attuale -> valore importato), sceglie, e i valori finiscono gia' compilati
// nelle Impostazioni, dove si salvano solo con OK.
#ifndef NBM_SETTINGS_IMPORT_HPP
#define NBM_SETTINGS_IMPORT_HPP

#include <functional>

#include <QCoreApplication>
#include <QList>
#include <QString>
#include <QStringList>
#include <QVariantMap>
#include <QRegularExpression>

class Configuration;
class MultiSettings;
class QSettings;
class QWidget;

namespace nbm
{
  // IC8TEM-Claude (17/12, voce 465, sessione generale: «deve accettare 4, 6 e 8 caratteri»): JTDX salva anche il
  // locatore esteso a 8 (JN70CN83), che la casella di NBMODES accetta; prima l'import lo segnava «non valido»
  inline bool importGridOk (QString const& grid)
  {
    static QRegularExpression const re {"^[A-R]{2}[0-9]{2}([A-X]{2}([0-9]{2})?)?$", QRegularExpression::CaseInsensitiveOption};
    return re.match (grid).hasMatch ();
  }

  // IC8TEM-Claude (23/12, voce 688): il fumetto di un elenco lungo (le chiavi di JTDX senza equivalente sono piu' di cento)
  // usciva dallo schermo. Si vedono le prime 30 righe e quante ne restano; l'elenco intero va nel registro
  inline QString shortDetail (QString const& detail)
  {
    constexpr int lines = 30;
    auto const all = detail.split (QLatin1Char ('\n'));
    if (all.size () <= lines) return detail;
    return QStringList {all.mid (0, lines)}.join (QLatin1Char ('\n')) + QStringLiteral ("\n… (+%1)").arg (all.size () - lines);
  }

  struct SettingsImportSource
  {
    QString program;   // "WSJT-X", "JTDX", "MSHV"
    QString label;     // "WSJT-X (ForEW1)"
    QString path;      // file .ini, oppure la cartella di MSHV
    bool mshv {false};
  };

  class SettingsImportDialog
  {
    Q_DECLARE_TR_FUNCTIONS (nbm::SettingsImportDialog)

  public:
    // configBases: cartelle con le impostazioni (vuoto = %LOCALAPPDATA% e ~/.config);
    // installRoots: dove cercare le cartelle MSHV* (vuoto = Program Files, dischi fissi, home...)
    static QList<SettingsImportSource> findSources (QStringList const& configBases = {},
                                                    QStringList const& installRoots = {});
    // "WSJT-X, JTDX (817), MSHV"
    static QString foundText (QList<SettingsImportSource> const&);

    // Copia di lettura "ripulita": solo [Configuration] e solo le chiavi richieste (gli altri tipi
    // @Variant di WSJT-X/JTDX non vengono mai decodificati). Ritorna il percorso del file scritto.
    static QString writeParseCopy (QString const& iniCopy, QStringList const& keys, QString * err = nullptr);

    // Dialogo completo: scelta del programma, anteprima, copie di sicurezza, prefill delle
    // Impostazioni. Ritorna true se ci sono valori da confermare nelle Impostazioni.
    // firstRun: il testo finale rimanda al pulsante "Open settings" del popup di benvenuto.
    // profiles e saveNow (IC8TEM-Claude, 31/12, voce 882): con WSJT-X c'e' anche «Configurazioni come profili…», che fa un
    // profilo completo per ogni configurazione scelta; saveNow salva il programma com'e' adesso, prima della copia
    static bool run (QWidget * parent, Configuration & config, QSettings * settings, bool firstRun = false,
                     MultiSettings * profiles = nullptr, std::function<void ()> const& saveNow = {});
  };
}

#endif
