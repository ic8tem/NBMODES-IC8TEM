// -*- Mode: C++ -*-
#ifndef NBM_LISTEN_BLOCK_HPP__
#define NBM_LISTEN_BLOCK_HPP__

#include <functional>

#include <QAction>
#include <QAbstractButton>
#include <QDialog>
#include <QList>
#include <QPointer>
#include <QToolButton>
#include <QWidget>

#include "NbmListenOptions.hpp"

class QCheckBox;
class QHBoxLayout;
class QVBoxLayout;
class QGridLayout;
class QLabel;

// IC8TEM-Claude (16/12, voce 410, bozzetto approvato docs/bozzetti/Filtri-410-approvato): il blocco di otto comandi
// uguale in tutte le viste e il pannello «Altro…» con tutto il resto. Lo stato di ogni opzione resta dove stava (la
// casella o la voce di menu di sempre, con la sua impostazione salvata): qui si legge e si comanda soltanto
namespace nbm
{
  namespace listen
  {
    class Hub : public QObject
    {
      Q_OBJECT
    public:
      explicit Hub (QObject * parent = nullptr) : QObject {parent} {}
      // 'serie' = valore di serie, per contare in «Altro (n)» le scelte diverse
      void bind (Id id, QAbstractButton * holder, bool serie);
      void bind (Id id, QAction * holder, bool serie);
      // scelta non a due stati (tendina, numero): basta sapere se e' diversa da quella di serie
      void bindChoice (Id id, std::function<bool ()> differs);
      // voce 646: un altro motivo, oltre al modo, per cui adesso l'opzione non ha effetto (vuoto = ha effetto)
      void bindReason (Id id, std::function<QString ()> why);
      QString reason (Id id) const;
      // voce 567: che cosa fa l'AP adesso (senza: come un interruttore)
      void bindAp (std::function<ApUse ()> use);
      ApUse ap () const {return ap_ ? ap_ () : ApUse::Switch;}
      bool has (Id id) const;
      bool on (Id id) const;
      void set (Id id, bool on);
      QString toolTip (Id id) const;
      QString mode () const {return mode_;}
      void setMode (QString const& mode);
      int othersChanged () const;
      void refresh () {Q_EMIT changed ();}
      Q_SIGNAL void changed ();
    private:
      struct Item
      {
        QPointer<QAbstractButton> box;
        QPointer<QAction> action;
        std::function<bool ()> differs;
        std::function<QString ()> why;
        bool serie {false};
      };
      Id holder (Id id) const {return id == ApDecode ? apHolder (mode_) : id;}
      Item items_[IdCount];
      std::function<ApUse ()> ap_;
      QString mode_;
    };

    class Block : public QWidget
    {
      Q_OBJECT
    public:
      // 'depth' = le tre voci di profondita' (Veloce, Normale, Profondo); 'captions' = scritte «Segnale» e «Righe»
      Block (Hub * hub, QList<QAction *> const& depth, bool captions, QWidget * parent = nullptr);
      QSize sizeHint () const override;
      QSize minimumSizeHint () const override;
      // IC8TEM-Claude (19/12, voce 536, IK0NHT: «le opzioni di ascolto si possono anche allungare verso il basso»): con
      // setWrap (true) il blocco, se stretto, va a capo e cresce in altezza (due pulsanti per riga, poi le scritte
      // sopra, poi un pulsante per riga) invece di chiedere larghezza alla colonna che lo ospita. Di serie spento:
      // fuori dalla colonna Stato (MSHV, JTDX, compatta) il blocco resta com'era, al massimo su due righe
      void setWrap (bool on);
      bool hasHeightForWidth () const override {return wrap_;}
      int heightForWidth (int width) const override;
      bool twoRows () const {return form_ == TwoRows || form_ == TwoRowsBare;}
      int lines () const {return linesOf (form_);}   // righe di pulsanti e scritte della forma di adesso
      int unwrappedWidth () const {return formWidth (TwoRowsBare);}   // larghezza a cui sta su due righe, senza andare a capo
      // IC8TEM-Claude (22/12, voce 562): posto stretto (riquadro Comandi della vista 1024): su due righe senza le scritte
      // «Segnale» e «Righe»; se non basta va a capo come con setWrap. captionedWidth: quanto serve con le scritte
      void setTight (bool on);
      int captionedWidth () const;
      void sync ();
      Q_SIGNAL void moreRequested ();
      Q_SIGNAL void filtersMenuRequested (QPoint const& globalPos);
      Q_SIGNAL void apMenuRequested (QPoint const& globalPos);   // voce 567
    protected:
      void resizeEvent (QResizeEvent *) override;
      void changeEvent (QEvent *) override;
      bool event (QEvent *) override;
    private:
      // una riga con le scritte «Segnale» e «Righe», una riga senza, una riga senza e coi margini stretti (voce 567: nella vista
      // normale a 1024 «AP» portava il blocco su due righe), due righe con le scritte, due righe senza (voce 567: con
      // «AP» il blocco non chiede piu' larghezza di prima); a capo (setWrap):
      // due pulsanti per riga con le scritte a sinistra, con le scritte sopra, un pulsante per riga
      enum Form {OneRow, OneRowBare, OneRowTight, TwoRows, TwoRowsBare, WrapPairs, WrapPairsAbove, WrapSingle};
      void arrange (Form form);
      Form fitting (int width) const;
      int formWidth (Form form) const;
      int linesOf (Form form) const;
      int formHeight (Form form) const;
      int buttonWidth (int button, bool narrow) const;
      int rowWidth (int first, int last, QLabel * caption, bool narrow) const;
      int oneRowWidth (bool captions, bool narrow) const;
      void setNarrow (bool on);
      int twoRowsWidth () const;
      int captionWidth () const;
      int widestPair (bool narrow) const;
      void look (QToolButton *, Id, QString const& text);
      QPointer<Hub> hub_;
      QList<QPointer<QAction>> depth_;
      QWidget * inner_;                // il layout sta qui: il blocco senza layout proprio puo' dire altezza per larghezza
      QVBoxLayout * lines_;
      QHBoxLayout * line_[11];
      QLabel * signal_ {nullptr};
      QLabel * rows_ {nullptr};
      QToolButton * button_[9];
      Form form_ {TwoRowsBare};
      bool wrap_ {false};
      bool narrow_ {false};            // voce 567: margini stretti adesso (setTight o OneRowTight)
      bool bare_ {false};              // due righe senza le scritte (setTight)
      quint32 hints_ {0};               // misure delle scritte all'ultimo sync (per updateGeometry)
    };

    struct Row
    {
      Group group;
      Id id;
      QString text;
      QString note;              // dove vale («FT8, FT4»), a destra della riga
      QString tip;
      bool check;                // casella a due stati (lo stato e' nel Hub)
      QWidget * extra {nullptr}; // tendina o numero della riga
      std::function<void ()> syncExtra {};
    };

    class Panel : public QDialog
    {
      Q_OBJECT
    public:
      // 'footers' = pulsanti in fondo alla terza colonna (finestra Filtri, Locatori e DXCC)
      Panel (Hub * hub, QList<Row> const& rows, QList<QAbstractButton *> const& footers, QWidget * parent = nullptr);
      void sync ();
      void fitTo (int width);   // voce 819: tre colonne, o due se in 'width' px non ci stanno
      int columns () const {return columns_;}
    protected:
      void showEvent (QShowEvent * e) override;
    private:
      struct Line
      {
        Row row;
        QCheckBox * box;
        QLabel * name;
        QLabel * note;
      };
      QPointer<Hub> hub_;
      QList<Line> lines_;
      QGridLayout * grid_ {nullptr};
      QList<QWidget *> parts_;   // i tre gruppi
      int columns_ {0};
    };

    QString whyNot (Id id, QString const& mode);   // «In FT8 non ha effetto: vale in MSK144.»
    QString whyAp (ApUse use, QString const& mode);   // voce 567: perche' «AP» non si comanda (vuoto = si comanda)
  }
}

#endif
