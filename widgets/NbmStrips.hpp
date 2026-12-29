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
class QMenu;
class QMenuBar;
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
    void refreshSideWidths () {if (side_) applySideWidths (); if (oneRow_ || wantCombos_) syncOneRow ();}   // in alto le misura nbmFitBandPill
    // IC8TEM-Claude (16/12, voce 407): sulle finestre basse e strette Modo e Banda su una riga sola, con due tendine
    // al posto delle pillole (le pillole restano e comandano: la tendina fa il loro clic). La riga dei profili le sta accanto
    void setOneRow (bool on);
    bool oneRow () const {return oneRow_;}
    // IC8TEM-Claude (17/12, voce 478): le righe Modo e Banda si possono nascondere (Vista e Impostazioni): la barra intera si
    // toglie dalla finestra. Con le righe nascoste la barra blu in alto ha le tendine Modo e Banda (setHeaderWants)
    void setRowsShown (bool shown);
    bool rowsShown () const {return rowsShown_;}
    void setVisible (bool visible) override;   // con le righe nascoste resta nascosta, comunque la tratti la disposizione
    // voce 478: la barra blu (barra dei menu con titolo e pulsanti agli angoli). La pillola del profilo (la riempie la
    // finestra) sta subito dopo il titolo, a sinistra, prima di ☰ Menu (IC8TEM 17/12); le tendine Modo e Banda e «Stato»
    // nell'angolo destro, prima di Fox/Hound. Cedono per primi il sottotitolo e poi la pillola (NbmHeaderFit.hpp); le tendine mai
    void attachMenuBar (QMenuBar * bar);
    QWidget * profileSlot () const {return profileSlot_;}
    void refitHeader () {scheduleHeaderFit ();}
    void setHeaderWants (bool profile, bool combos);   // la vista chiede la pillola; la vista usa le righe (quindi le tendine se nascoste)
    void setMenuRow (QMenu * root, bool wanted);   // voce 568: le voci di «☰» in orizzontale nella barra blu, se ci stanno
    bool profileInHeader () const {return profileInHeader_;}
    bool headerFitted () const {return headerFitted_;}   // la barra blu e' stata misurata almeno una volta
    // voce 801: il pulsante Fox/Hound dell'angolo destro, che si accorcia se manca posto. width dice quanto e' largo intero e
    // corto, apply lo cambia
    void setDxpedButton (QWidget * button, std::function<int (bool)> width, std::function<void (bool)> apply);
    int headerFirstButtonIndex () const;   // dove inserire Fox/Hound nell'angolo destro: dopo le tendine
    Q_SIGNAL void profileHeaderChanged (bool inHeader);
    int pillsNeed () const;   // larghezza che serve perche' le due fasce di pillole stiano ognuna su una riga
    void setSelectedTest (std::function<bool (QWidget const *)> test) {selected_ = std::move (test);}   // banda corrente
    void setBandNow (std::function<QString ()> name) {bandNow_ = std::move (name);}   // voce 656: banda in uso, per la tendina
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
    QComboBox * makeCombo (QWidget * parent, char const * name, FlowLayout * pills);
    void applyRowsVisibility ();
    bool bandRowUsed () const;               // voce 554: c'e' almeno un pulsante di banda da mostrare
    void checkBandRow ();                    // ... e se cambia si rifanno riga, «Stato» e tendine
    void placeAsideButton ();
    void fitHeader ();
    void scheduleHeaderFit ();
    QList<QPushButton *> shownPills (FlowLayout * l) const;
    bool fillCombo (QComboBox * c, QList<QPushButton *> const& pills);   // vero se le voci sono cambiate
    bool oneRow_ {false};
    QWidget * oneStrip_ {nullptr};
    QHBoxLayout * oneLayout_ {nullptr};
    QHBoxLayout * toggles_ {nullptr};
    QComboBox * modeCombo_ {nullptr};
    QComboBox * bandCombo_ {nullptr};
    QLabel * bandComboLabel_ {nullptr};
    QPushButton * asideButton_ {nullptr};
    enum class AsideAt {Bands, OneRow, Header, Modes};
    AsideAt asideAt_ {AsideAt::Bands};
    bool rowsShown_ {true};
    bool bandRow_ {false};                   // ultimo valore di bandRowUsed ()
    bool bandCheckPending_ {false};
    bool visibleWanted_ {true};
    bool subtitleFit_ {true};
    int cornerKey_ {-1};
    bool wantProfile_ {false};
    bool wantCombos_ {false};
    bool profileInHeader_ {false};
    bool headerFitted_ {false};
    bool fitPending_ {false};
    QPointer<QMenuBar> bar_;
    QPointer<QMenu> menuRoot_;
    bool wantMenuRow_ {false};
    bool menuRow_ {false};
    QLabel * title_ {nullptr};
    QWidget * headerExtra_ {nullptr};          // nell'angolo destro: tendine Modo e Banda, «Stato» (nascosto se vuoto)
    QHBoxLayout * extraLayout_ {nullptr};
    QWidget * profileSlot_ {nullptr};
    QLabel * hdrModeLabel_ {nullptr};
    QLabel * hdrBandLabel_ {nullptr};
    QComboBox * hdrMode_ {nullptr};
    QComboBox * hdrBand_ {nullptr};
    std::function<bool (QWidget const *)> selected_;
    std::function<QString ()> bandNow_;
    QPointer<QWidget> dxpedButton_;            // voce 801
    std::function<int (bool)> dxpedWidth_;
    std::function<void (bool)> dxpedApply_;
    bool dxpedShort_ {false};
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
