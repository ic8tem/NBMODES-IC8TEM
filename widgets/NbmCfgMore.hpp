// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 526 (IC8TEM 20/12: «ok tutti approvati, compila», proposta docs/PROPOSTA-526-IMPOSTAZIONI.md):
// impostazioni NBMODES portate nelle linguette di WSJT-X (Radio, Generale, Segnalazione, Audio, Avanzate...).
//
// CfgMore tiene i legami {controllo, chiave .ini, valore di serie}: load() all'apertura delle Impostazioni, save()
// all'OK, che scrive solo le chiavi cambiate e le restituisce. I controlli li crea CfgMore; dove metterli lo decide
// Configuration. Le stesse chiavi restano nei menu di MainWindow: le QAction hanno la proprieta' "nbmKey" (e "nbmDef",
// oppure "nbmValue" per i gruppi esclusivi a valori) e syncActions() le allinea dopo l'OK con trigger(), cosi' parte il
// loro gestore come per un clic dell'operatore. Niente timer, niente lavoro fuori dall'apertura e dall'OK.
#pragma once

#include <functional>

#include <QObject>
#include <QPair>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVector>

class QSettings;
class QCheckBox;
class QSpinBox;
class QDoubleSpinBox;
class QLineEdit;
class QComboBox;
class QWidget;
class QAction;

namespace nbm
{
  class CfgMore : public QObject
  {
    Q_OBJECT

  public:
    explicit CfgMore (QSettings * settings, QObject * parent = nullptr);

    QCheckBox * check (QString const& key, bool def, QString const& text, QString const& tip = {});
    QSpinBox * spin (QString const& key, int def, int min, int max, QString const& suffix = {}, QString const& tip = {});
    // valore salvato = valore mostrato x scale (es. NBM/SwrLimit x100)
    QDoubleSpinBox * dspin (QString const& key, double def, double min, double max, int decimals, double scale = 1.,
                            QString const& tip = {});
    QLineEdit * line (QString const& key, QString const& def, QString const& placeholder = {}, QString const& tip = {});
    // elementi: testo mostrato, valore salvato
    QComboBox * combo (QString const& key, QVariant const& def, QVector<QPair<QString, QVariant>> const& items,
                       QString const& tip = {});
    // legame libero (controlli composti, chiavi per banda...)
    void bind (QString const& key, QVariant const& def, std::function<QVariant ()> get, std::function<void (QVariant const&)> set);

    void load ();
    // dopo load (): per allineare lo stato attivo/disattivo dei controlli che dipendono da altri
    Q_SIGNAL void loaded ();
    QStringList save ();   // chiavi cambiate (vuoto = niente da fare); un valore non valido (QVariant ()) toglie la chiave

    // dopo l'OK: allinea le QAction figlie di root che hanno la proprieta' "nbmKey" fra le chiavi cambiate (keys);
    // restituisce quante ha cambiato
    static int syncActions (QObject * root, QSettings * settings, QStringList const& keys);
    // per le QAction create nei menu: una riga sola
    static void tag (QAction * action, QString const& key, QVariant const& def);
    static void tagValue (QAction * action, QString const& key, QVariant const& value);

  private:
    struct Bind
    {
      QString key;
      QVariant def;
      std::function<QVariant ()> get;
      std::function<void (QVariant const&)> set;
    };
    QSettings * settings_;
    QVector<Bind> binds_;
  };

  namespace cfgmore
  {
    // confronto tollerante: l'.ini rende "true"/"5" come testo, il controllo bool/int
    bool same (QVariant const& a, QVariant const& b);
  }
}
