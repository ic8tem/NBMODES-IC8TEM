#ifndef NBM_STRIPS_HPP_
#define NBM_STRIPS_HPP_
// NBMODES-IC8TEM: barra superiore, fascia dei modi e fascia delle bande dei bozzetti (Main.dc).
// Il titolo e i pulsanti "Apri spettro" / "Apri display MS" stanno nella barra dei menu
// (headerLeft / headerRight), come nel bozzetto: un'unica barra scura con menu in mezzo.
// Le pillole dei modi usano le azioni del menu Modo; i modi non ancora disponibili
// compaiono grigi con "in arrivo". Le bande sono i pulsanti di banda di WSJT-X, spostati
// nella fascia: restano visibili solo quelle scelte in Configurazione.
#include "widgets/NbmFlowLayout.hpp"
#include <QWidget>
#include <QMap>
#include <QStringList>
#include <QList>
#include <QPair>
#include <QPointer>
#include <functional>

class QAction;
class QComboBox;
class QHBoxLayout;
class QLabel;
class QPushButton;

namespace nbm
{
  class TopBars : public QWidget
  {
    Q_OBJECT
  public:
    using ModeItem = QPair<QString, QAction *>;   // action nullptr: modo in arrivo
    explicit TopBars (QWidget * parent = nullptr);
    QWidget * headerLeft () const {return headerLeft_;}
    QWidget * headerRight () const {return headerRight_;}
    void addModeGroup (QList<QAction *> const& actions);   // un gruppo, separato dal precedente
    void addModeGroup (QList<ModeItem> const& items);
    void adoptBandButtons (QList<QList<QPushButton *>> const& groups);
    void setBandSource (QComboBox * bands);
    void setCompact (bool compact);
    void setWsprLook (bool wspr);   // bozzetto WSPR: "Mappa spot" e nota sui salti di banda
    Q_SIGNAL void openSpectrum ();
    Q_SIGNAL void openMsDisplay ();
    Q_SIGNAL void openSpotMap ();
    Q_SIGNAL void openBandSettings ();
    Q_SIGNAL void openModeSettings ();
    // pulsanti dei modi scelti dall'utente (come i Mode Switcher Buttons di MSHV): nomi da nascondere
    QStringList modeNames () const {return modeOrder_;}
    void setHiddenModes (QStringList const& hidden);
    // IC8TEM-Claude (11/12, voce 270): pillola di un modo non ancora collaudato in aria (Q65, JT65): grigia e
    // tratteggiata (proprieta' nbmLocked del tema), fumetto che lo spiega; il clic resta (porta al popup)
    void setModeLocked (QString const& name, bool locked, QString const& tip);
    void addModeHint ();
    // IC8TEM-Claude (12/12, sottoprofili per nominativo): una riga in piu' in fondo alle fasce
    void addExtraRow (QWidget * row);
    // IC8TEM-Claude (7/12, voce 17): pillola che si accende e si spegne (non un modo: non entra nei modi nascosti
    // ne' nella tendina dei modi), in un gruppo suo
    void addToggle (QString const& name, QAction * action);
    // IC8TEM-Claude (4/12): layout alternativo B, le stesse fasce Modo e Banda in colonna sul bordo
    // destro (una pillola per riga, larghezza dalla pillola più larga, niente note e separatori);
    // false = fasce in alto. width non serve più (resta per compatibilità)
    void setSide (bool side, int width = 0);
    // IC8TEM-Claude (4/12, richiesta IC8TEM: «scegliere quali modi e quali bande»): pulsanti delle bande
    // nascosti dall'operatore (nomi oggetto pbXXX). Valgono sopra la scelta HF / VHF-UHF di WSJT-X: un
    // pulsante nascosto resta nascosto anche quando il programma rimostra il suo gruppo
    void setHiddenBands (QStringList const& objectNames);
    QStringList hiddenBands () const {return hiddenBands_;}
    QList<QList<QPushButton *>> bandGroups () const {return bandGroups_;}
    // larghezze della colonna rifatte (dopo che il programma ha rimisurato le pillole delle bande)
    void refreshSideWidths () {if (side_) applySideWidths (); else if (oneRow_) syncOneRow ();}   // in alto le misura nbmFitBandPill
    // IC8TEM-Claude (16/12, voce 407): sulle finestre basse e strette Modo e Banda su una riga sola, con due tendine
    // al posto delle pillole (le pillole restano e comandano: la tendina fa il loro clic). La riga dei profili le sta accanto
    void setOneRow (bool on);
    bool oneRow () const {return oneRow_;}
    int pillsNeed () const;   // larghezza che serve perche' le due fasce di pillole stiano ognuna su una riga
    void setSelectedTest (std::function<bool (QWidget const *)> test) {selected_ = std::move (test);}   // banda corrente
    // pulsante «Stato» della barra in alto: apre e piega la colonna Stato sulle finestre piccole
    QPushButton * asideButton () const {return asideButton_;}
    Q_SIGNAL void asideToggled (bool shown);
    bool isSide () const {return side_;}   // IC8TEM-Claude (12/12, voce 390 A2): in colonna le misure le decide applySideWidths
    // IC8TEM-Claude (5/12, colonna destra): colore dei collegamenti «Scegli modi e bande» / «Modi: Vista ›»
    // dal tema (il grigio fisso #5f6b7a non si leggeva sui temi scuri); vuoto = grigio di sempre
    void setLinkColor (QString const& color);
  protected:
    bool eventFilter (QObject *, QEvent *) override;
  private:
    void rebuildBands ();
    QString bandHintText () const;
    // IC8TEM-Claude (4/12): in colonna una pillola per riga, tutte larghe come la più larga
    void applySideWidths ();
    void syncOneRow ();
    void placeExtraRow ();
    QList<QPushButton *> shownPills (FlowLayout * l) const;
    void fillCombo (QComboBox * c, QList<QPushButton *> const& pills);
    bool oneRow_ {false};
    QWidget * oneStrip_ {nullptr};
    QHBoxLayout * oneLayout_ {nullptr};
    QHBoxLayout * toggles_ {nullptr};
    QComboBox * modeCombo_ {nullptr};
    QComboBox * bandCombo_ {nullptr};
    QPushButton * asideButton_ {nullptr};
    QPointer<QWidget> extraRow_;
    std::function<bool (QWidget const *)> selected_;
    QMap<QString, QPushButton *> modePills_;
    QStringList modeOrder_;
    QWidget * headerLeft_;
    QWidget * headerRight_;
    QLabel * subtitle_;
    FlowLayout * modes_;
    QPushButton * msButton_ {nullptr};
    QLabel * bandHint_ {nullptr};
    QLabel * modeHint_ {nullptr};
    QString linkColor_ {"#5f6b7a"};   // IC8TEM-Claude (5/12, colonna destra)
    QString modeHintHtml (bool side) const;
    QList<QWidget *> separators_;
    QList<QLabel *> stripLabels_;
    bool side_ {false};
    bool wspr_ {false};
    FlowLayout * bands_;
    QPointer<QComboBox> bandSource_;
    QList<QPushButton *> bandPills_;
    QList<QList<QPushButton *>> bandGroups_;
    QStringList hiddenBands_;
    int modeGroups_ {0};
  };
}
#endif
