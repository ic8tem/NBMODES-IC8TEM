// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM: scheda «Notifiche» delle Impostazioni, fatta come la scheda Notifications di JTDX
// (richiesta IC8TEM 30/11 notte): per ogni categoria «controlla ed evidenzia», «per banda», «per modo»,
// «bip»; stile del gia' lavorato; tabella dei colori con le anteprime (riga di CQ e riga col mio
// nominativo). I colori stanno nel DecodeHighlightingModel; le scelte per banda/modo/bip in QSettings.
#ifndef NBM_NOTIFY_PAGE_HPP
#define NBM_NOTIFY_PAGE_HPP

#include <QWidget>
#include <QColor>
#include <QMap>
#include <QVariantMap>
#include "models/DecodeHighlightingModel.hpp"

class QCheckBox;
class QGridLayout;
class QLabel;
class QPushButton;
class QRadioButton;
class QSettings;

namespace nbm
{
  class NotifyPage : public QWidget
  {
    Q_OBJECT
  public:
    NotifyPage (DecodeHighlightingModel * model, QSettings * settings, bool dark, QWidget * parent = nullptr);

    void load ();          // dal modello «next» e da QSettings
    bool save ();          // nel modello «next», in QSettings e nelle regole; true se qualcosa e' cambiato

    // ordine (priorita') e categorie accese del bozzetto JTDX; i gruppi di bande e i continenti spenti
    static DecodeHighlightingModel::HighlightItems jtdxOrder (DecodeHighlightingModel::HighlightItems items, bool defaults);
    static void loadRules (QSettings * settings);   // regole per modo/bip lette all'avvio

    // IC8TEM-Claude (4/12, C13): casella RR73/73 accanto al pulsante CQ, specchio di
    // «Highlight also messages with 73 or RR73» (scheda Registro e LoTW)
    void bindRr73 (QCheckBox * target);

    // IC8TEM-Claude (7/12): colori e scelte importati dalla scheda Notifications di JTDX (pacchetto di
    // nbm::jtdxNotify::payload). Cambia solo la pagina: si salva con OK, Annulla scarta.
    void applyImport (QVariantMap const& pack);

  private:
    static void mirror (QCheckBox * mine, QCheckBox * target);   // due caselle sempre uguali, nei due sensi
    using H = DecodeHighlightingModel::Highlight;
    struct Row
    {
      H base;
      H band;
      QCheckBox * on;
      QCheckBox * perBand;
      QCheckBox * perMode;
      QCheckBox * beep;
    };
    void refreshPreview ();
    QColor colorOf (H type, bool background) const;
    void setColor (H type, bool background, QColor const&);
    void pick (H type, bool background, QString const& title);

    DecodeHighlightingModel * model_;
    QSettings * settings_;
    bool dark_;
    DecodeHighlightingModel::HighlightItems items_;
    QList<Row> rows_;
    QCheckBox * workedOn_;
    QCheckBox * strike_;
    QCheckBox * underline_;
    QCheckBox * hide_;
    QCheckBox * beepMyCall_;
    QCheckBox * beepFirst_;
    QCheckBox * showDx_ {nullptr};   // IC8TEM-Claude (7/12): JTDX «Show DX»
    QCheckBox * desktopAtno_ {nullptr};      // IC8TEM-Claude (9/12, voce 34): notifica del desktop ATNO
    QCheckBox * desktopNewBand_ {nullptr};   // ... e DXCC nuovo sulla banda
    QColor workedColor_;
    QGridLayout * table_;
    QMap<int, QPair<QLabel *, QLabel *>> swatches_;   // tipo -> (anteprima CQ, anteprima mio nominativo)
    QLabel * txSwatch_;
    QLabel * cqText_;
    QLabel * myText_;
    QPair<QLabel *, QLabel *> workedSwatch_;
    // IC8TEM-Claude (4/12, C13): voci JTDX in piu'
    QCheckBox * potential_;      // «Highlight other standard messages» = NBM/ColorEveryLine
    QCheckBox * inverse_;
    QCheckBox * markRed_;
    QCheckBox * markBlue_;
    QCheckBox * hideHint_;
    QCheckBox * markOther_;
    QCheckBox * rr73_;           // specchio di highlight_73_check_box (scheda Registro e LoTW)
    QPushButton * cqButton_;
    QLabel * otherText_;
    QMap<int, QLabel *> otherSwatches_;   // tipo -> anteprima «altro messaggio standard»
    QLabel * workedOther_;
    QColor otherStd_;
    // IC8TEM-Claude (7/12, bozzetto approvato): due serie di colori (tema chiaro / tema scuro) come JTDX
    bool liveDark_ {false};                       // tema in uso: la sua serie e' items_
    bool editDark_ {false};                       // serie che si sta modificando
    DecodeHighlightingModel::HighlightItems otherItems_;   // serie dell'altro tema
    QColor workedSet_[2];                         // [0] chiaro, [1] scuro
    QColor otherStdSet_[2];
    QRadioButton * lightSet_ {nullptr};
    QRadioButton * darkSet_ {nullptr};
    DecodeHighlightingModel::HighlightItems& editItems () {return editDark_ == liveDark_ ? items_ : otherItems_;}
    DecodeHighlightingModel::HighlightItems const& editItems () const {return editDark_ == liveDark_ ? items_ : otherItems_;}
    void switchSet (bool dark);
    void resetSet ();
    bool otherStdChosen_ {false};   // colore scelto dall'operatore (se no segue il tema)
  };
}

#endif
