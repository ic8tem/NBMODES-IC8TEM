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
        bool serie {false};
      };
      Item items_[IdCount];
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
      bool twoRows () const {return form_ == TwoRows;}
      void sync ();
      Q_SIGNAL void moreRequested ();
      Q_SIGNAL void filtersMenuRequested (QPoint const& globalPos);
    protected:
      void resizeEvent (QResizeEvent *) override;
      void changeEvent (QEvent *) override;
      bool event (QEvent *) override;
    private:
      // una riga con le scritte «Segnale» e «Righe», una riga senza, due righe con le scritte
      enum Form {OneRow, OneRowBare, TwoRows};
      void arrange (Form form);
      Form fitting (int width) const;
      int rowWidth (int first, int last, QLabel * caption) const;
      int oneRowWidth (bool captions) const;
      int twoRowsWidth () const;
      void look (QToolButton *, Id, QString const& text);
      QPointer<Hub> hub_;
      QList<QPointer<QAction>> depth_;
      QHBoxLayout * top_;
      QHBoxLayout * bottom_;
      QLabel * signal_ {nullptr};
      QLabel * rows_ {nullptr};
      QToolButton * button_[8];
      Form form_ {TwoRows};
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
    };

    QString whyNot (Id id, QString const& mode);   // «In FT8 non ha effetto: vale in MSK144.»
  }
}

#endif
