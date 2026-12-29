// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (25/12, voce 782, IK6BFH Paolino: «chiede che la lista di chi ci ascolta in ft8 sia tabellare con distanze
// puntamento e livello di ricezione»; IC8TEM: «noi aggiungiamo che la lista sia ordinabile per le varie colonne»): tabella
// della finestra «Stazioni che mi ricevono». Ordine numerico vero, chi non ha il dato sempre in fondo (nei due versi).
// Modello e vista leggeri: le celle si scrivono solo quando si vedono, niente oggetti per riga (PC a 2 core, 1000 righe).
// Solo Qt e funzioni inline, senza Q_OBJECT: la prova tests/unit/common/test_heard_table.cpp, senza il programma.
#ifndef NBM_HEARD_TABLE_HPP
#define NBM_HEARD_TABLE_HPP

#include <QAbstractTableModel>
#include <QHash>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QScrollBar>
#include <QString>
#include <QStringList>
#include <QTreeView>
#include <QVector>
#include <algorithm>

#include "nbm_heard_list.hpp"

namespace nbm
{
  namespace heard
  {
    enum Column {ColCall, ColBand, ColMode, ColSnr, ColDistance, ColAzimuth, ColCountry, ColGrid, ColAge, ColumnCount};

    struct TableRow
    {
      Entry e;
      QString country;   // vuoto = non noto
    };

    // comuni alla finestra e al riquadro «Chi mi riceve» (voce 808)
    inline QString distanceText (int km, bool miles)
    {
      return miles ? QStringLiteral ("%1 mi").arg (int (km / 1.609344 + 0.5)) : QStringLiteral ("%1 km").arg (km);
    }
    inline QString azimuthText (int az) {return QString::number (az) + QChar {0x00b0};}

    // il dato di questa colonna manca: la riga va in fondo, qualunque sia il verso
    inline bool missing (TableRow const& r, int column)
    {
      switch (column)
        {
        case ColBand: return r.e.band.isEmpty ();
        case ColMode: return r.e.mode.isEmpty ();
        case ColSnr: return !r.e.hasSnr;
        case ColDistance: return r.e.km < 0;
        case ColAzimuth: return r.e.az < 0;
        case ColCountry: return r.country.isEmpty ();
        case ColGrid: return r.e.grid.isEmpty ();
        default: return false;
        }
    }

    // <0, 0, >0 in verso crescente, fra due righe che hanno il dato
    inline int compareCells (TableRow const& a, TableRow const& b, int column)
    {
      auto const num = [] (qint64 x, qint64 y) {return x < y ? -1 : x > y ? 1 : 0;};
      switch (column)
        {
        case ColBand: return a.e.band == b.e.band ? 0 : num (a.e.freq, b.e.freq);   // 160m, 80m … 70cm: per frequenza
        case ColMode: return a.e.mode.compare (b.e.mode);
        case ColSnr: return num (a.e.snr, b.e.snr);
        case ColDistance: return num (a.e.km, b.e.km);
        case ColAzimuth: return num (a.e.az, b.e.az);
        case ColCountry: return a.country.compare (b.country, Qt::CaseInsensitive);
        case ColGrid: return a.e.grid.compare (b.e.grid);
        case ColAge: return num (b.e.t, a.e.t);   // crescente = dalla piu' recente
        default: return a.e.call.compare (b.e.call);
        }
    }

    // a pari valore: prima la piu' recente, poi per nominativo (ordine sempre uguale da un aggiornamento all'altro)
    inline bool rowLess (TableRow const& a, TableRow const& b, int column, Qt::SortOrder order)
    {
      bool const ma = missing (a, column), mb = missing (b, column);
      if (ma != mb) return mb;
      int const c = ma ? 0 : compareCells (a, b, column);
      if (c) return order == Qt::DescendingOrder ? c > 0 : c < 0;
      if (a.e.t != b.e.t) return a.e.t > b.e.t;
      return a.e.call < b.e.call;
    }

    inline void sortRows (QVector<TableRow>& rows, int column, Qt::SortOrder order)
    {
      std::stable_sort (rows.begin (), rows.end (), [column, order] (TableRow const& a, TableRow const& b) {
          return rowLess (a, b, column, order);
        });
    }

    class TableModel final : public QAbstractTableModel
    {
    public:
      using QAbstractTableModel::QAbstractTableModel;

      static bool isNumber (int column)
      {
        return column == ColSnr || column == ColDistance || column == ColAzimuth || column == ColAge;
      }
      void setLabels (QStringList const& labels, QString const& tip) {labels_ = labels; tip_ = tip;}
      int sortColumn () const {return column_;}
      Qt::SortOrder sortOrder () const {return order_;}
      QVector<TableRow> const& rows () const {return rows_;}
      int rowOf (QString const& call) const
      {
        for (int i = 0; i < rows_.size (); ++i) if (rows_[i].e.call == call) return i;
        return -1;
      }

      // dati nuovi, gia' messi nell'ordine scelto
      void setRows (QVector<TableRow> rows, qint64 nowS, bool miles)
      {
        sortRows (rows, column_, order_);
        beginResetModel ();
        rows_ = std::move (rows);
        nowS_ = nowS;
        miles_ = miles;
        endResetModel ();
      }

      int rowCount (QModelIndex const& parent = {}) const override {return parent.isValid () ? 0 : rows_.size ();}
      int columnCount (QModelIndex const& parent = {}) const override {return parent.isValid () ? 0 : int (ColumnCount);}

      QVariant data (QModelIndex const& index, int role = Qt::DisplayRole) const override
      {
        if (!index.isValid () || index.row () >= rows_.size ()) return {};
        int const c = index.column ();
        if (role == Qt::TextAlignmentRole) return alignment (c);
        if (role != Qt::DisplayRole) return {};
        auto const& r = rows_[index.row ()];
        if (missing (r, c)) return {};
        switch (c)
          {
          case ColCall: return r.e.call;
          case ColBand: return r.e.band;
          case ColMode: return r.e.mode;
          case ColSnr: return QString::number (r.e.snr);
          case ColDistance: return distanceText (r.e.km, miles_);
          case ColAzimuth: return azimuthText (r.e.az);
          case ColCountry: return r.country;
          case ColGrid: return r.e.grid;
          case ColAge: return QString::number (minutesAgo (nowS_, r.e.t));
          }
        return {};
      }

      QVariant headerData (int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override
      {
        if (orientation != Qt::Horizontal) return {};
        if (role == Qt::DisplayRole) return labels_.value (section);
        if (role == Qt::ToolTipRole) return tip_;
        // titoli dei numeri al centro: a destra la freccia dell'ordine coprirebbe l'ultima lettera
        if (role == Qt::TextAlignmentRole) return isNumber (section) ? int (Qt::AlignCenter) : alignment (section);
        // primo clic: prima i segnali piu' forti e le stazioni piu' lontane; le altre colonne partono crescenti
        if (role == Qt::InitialSortOrderRole)
          return int (section == ColSnr || section == ColDistance ? Qt::DescendingOrder : Qt::AscendingOrder);
        return {};
      }

      void sort (int column, Qt::SortOrder order = Qt::AscendingOrder) override
      {
        if (column < 0 || column >= ColumnCount) return;
        Q_EMIT layoutAboutToBeChanged ({}, QAbstractItemModel::VerticalSortHint);
        auto const from = persistentIndexList ();
        QStringList calls;
        for (auto const& i : from) calls << rows_[i.row ()].e.call;
        column_ = column;
        order_ = order;
        sortRows (rows_, column_, order_);
        if (!from.isEmpty ())   // la selezione resta sulla stessa stazione (una riga per nominativo)
          {
            QHash<QString, int> at;
            for (int i = 0; i < rows_.size (); ++i) at.insert (rows_[i].e.call, i);
            QModelIndexList to;
            for (int i = 0; i < from.size (); ++i) to << index (at.value (calls[i], -1), from[i].column ());
            changePersistentIndexList (from, to);
          }
        Q_EMIT layoutChanged ({}, QAbstractItemModel::VerticalSortHint);
      }

    private:
      static int alignment (int column)
      {
        return int ((isNumber (column) ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter);
      }

      QVector<TableRow> rows_;
      QStringList labels_;
      QString tip_;
      qint64 nowS_ {0};
      bool miles_ {false};
      int column_ {ColAge};
      Qt::SortOrder order_ {Qt::AscendingOrder};
    };

    class TableView final : public QTreeView
    {
    public:
      TableView (QStringList const& labels, QString const& headerTip, QWidget * parent = nullptr)
        : QTreeView {parent}
        , model_ {new TableModel {this}}
      {
        model_->setLabels (labels, headerTip);
        setModel (model_);
        setRootIsDecorated (false);
        setItemsExpandable (false);
        setUniformRowHeights (true);   // con mille righe misura una riga sola
        setAllColumnsShowFocus (true);
        header ()->setSectionsClickable (true);
        header ()->setStretchLastSection (false);
        header ()->setSectionResizeMode (QHeaderView::Interactive);
        defaultWidths ();
        header ()->setSortIndicator (ColAge, Qt::AscendingOrder);   // dalla piu' recente
        setSortingEnabled (true);
      }

      TableModel const& table () const {return *model_;}

      // larghezze e ordine salvati; quelli di un'altra versione, o rovinati, si ignorano
      QByteArray layoutState () const {return header ()->saveState ();}
      void restoreLayoutState (QByteArray const& state)
      {
        if (state.isEmpty ()) return;
        auto const before = header ()->saveState ();
        if (!header ()->restoreState (state) || header ()->count () != ColumnCount
            || header ()->sortIndicatorSection () < 0 || header ()->sortIndicatorSection () >= ColumnCount)
          header ()->restoreState (before);
        model_->sort (header ()->sortIndicatorSection (), header ()->sortIndicatorOrder ());
      }

      // dati nuovi: restano ordine, stazione scelta e punto della lista
      void setRows (QVector<TableRow> const& rows, qint64 nowS, bool miles)
      {
        auto const cur = currentIndex ();
        QString const call = cur.isValid () ? model_->rows ()[cur.row ()].e.call : QString {};
        bool const selected = cur.isValid () && selectionModel ()->isSelected (cur);
        int const column = cur.column ();
        int const v = verticalScrollBar ()->value (), h = horizontalScrollBar ()->value ();
        setUpdatesEnabled (false);
        model_->setRows (rows, nowS, miles);
        int const at = call.isEmpty () ? -1 : model_->rowOf (call);
        bool const wasAuto = hasAutoScroll ();
        setAutoScroll (false);
        if (at >= 0)
          selectionModel ()->setCurrentIndex (model_->index (at, column), selected
            ? QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows : QItemSelectionModel::NoUpdate);
        executeDelayedItemsLayout ();
        updateGeometries ();   // il massimo delle barre, prima di rimetterle dov'erano
        verticalScrollBar ()->setValue (v);
        horizontalScrollBar ()->setValue (h);
        setAutoScroll (wasAuto);
        setUpdatesEnabled (true);
      }

    private:
      // prima apertura: larghezze per il contenuto tipico (e per il titolo, piu' lungo in certe lingue)
      void defaultWidths ()
      {
        ensurePolished ();   // il carattere del tema, non quello di partenza
        header ()->ensurePolished ();
        QFontMetrics const fm {font ()};
        char const * const sample[ColumnCount] = {"IK0NHT/QRP", "160m", "MSK144", "-24", "19999 km", "3599", "Fed. Rep. of Germany", "JN61FV", "30"};
        for (int c = 0; c < ColumnCount; ++c)
          header ()->resizeSection (c, std::max (fm.horizontalAdvance (QLatin1String (sample[c])) + 16, header ()->sectionSizeHint (c) + (TableModel::isNumber (c) ? 28 : 8)));   // posto per la freccia dell'ordine
      }

      TableModel * model_;
    };
  }
}

#endif
