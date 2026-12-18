// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (6/12): finestra del manuale NBMODES (vedi NbmManualWindow.hpp).
// IC8TEM-Claude (18/12, voce 498): guida non modale con la riga di ricerca in alto, come in YA-NEC.
#include "NbmManualWindow.hpp"

#include <QAbstractItemView>
#include <QAction>
#include <QApplication>
#include <QButtonGroup>
#include <QDesktopServices>
#include <QDir>
#include <QColor>
#include <QElapsedTimer>
#include <QFile>
#include <QFileDevice>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QLocale>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QPointer>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QShortcut>
#include <QSplitter>
#include <QStringList>
#include <QTextBlock>
#include <QTextBrowser>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextEdit>
#include <QThread>
#include <QTextDocument>
#include <QTimer>
#include <QTreeWidget>
#include <QUrl>
#include <QVBoxLayout>

#include "Logger.hpp"
#include "NbmManualSearch.hpp"

#include <algorithm>
#include <functional>

namespace
{
  QString htmlResource (QString const& lang) {return QStringLiteral (":/manual/manual_%1.html").arg (lang);}
  QString wpResource (QString const& lang) {return QStringLiteral (":/manual/manual_wp-%1.html").arg (lang);}
  QString pdfResource (QString const& lang) {return QStringLiteral (":/manual/NBMODES-manuale-%1.pdf").arg (lang);}

  int const kMaxHits = 25;

  // una riga della tendina: dove sta (piccolo, grigio), titolo, pezzo di testo. Nella riga scelta i colori sono chiari
  // (sullo sfondo di selezione il grigio non si legge)
  QString rowHtml (QString const& grey, QString const& title, QString const& body, bool selected)
  {
    auto const greyColor = selected ? QStringLiteral ("#e6eef7") : QStringLiteral ("gray");
    auto const textStyle = selected ? QStringLiteral ("color:#ffffff;") : QString {};
    return QStringLiteral ("<span style=\"color:%1;font-size:small\">%2</span><br>"
                           "<span style=\"font-size:11pt;%3\"><b>%4</b></span><br>"
                           "<span style=\"font-size:small;%3\">%5</span>")
      .arg (greyColor, grey.toHtmlEscaped (), textStyle, title.toHtmlEscaped (), body);
  }
  int const kMaxMenuHits = 6;
  int const kRowHeight = 82;

  QString cleanMenuText (QString t)
  {
    t.remove (QLatin1Char {'&'});
    return t.simplified ();
  }
}

namespace nbm
{
  QString ManualWindow::manualLanguage (QString const& language)
  {
    QStringList tries;
    auto const wanted = language.isEmpty () ? QLocale {}.name () : language;   // "it_IT", "pt_BR", "de"
    tries << wanted << wanted.section ('_', 0, 0).section ('-', 0, 0) << QStringLiteral ("en") << QStringLiteral ("it");
    for (auto const& l : tries)
      if (!l.isEmpty () && QFile::exists (htmlResource (l))) return l;
    return QStringLiteral ("it");
  }

  ManualWindow::ManualWindow (QString const& language, QWidget * parent)
    : QWidget {parent, Qt::Window}
    , lang_ {manualLanguage (language)}
    , index_ {std::make_shared<manualSearch::Index> ()}
    , search_ {new QLineEdit {this}}
    , browser_ {new QTextBrowser {this}}
    , tree_ {new QTreeWidget {this}}
    , pills_ {new QButtonGroup {this}}
    , note_ {new QLabel {this}}
    , popup_ {new QFrame {this}}
    , results_ {new QListWidget {popup_}}
    , footer_ {new QLabel {popup_}}
    , typing_ {new QTimer {this}}
  {
    // IC8TEM-Claude (6/12, IC8TEM: «la finestra dei ping, pure con la schermata scura, rimane a sfondo chiaro»):
    // una QWidget finestra non e' QDialog/QMainWindow, il tema la riconosce da questa proprieta'
    setProperty ("nbmWindow", true);
    setAttribute (Qt::WA_StyledBackground);
    setAttribute (Qt::WA_DeleteOnClose);
    setObjectName (QStringLiteral ("nbmManualWindow"));
    setWindowTitle (tr ("NBMODES manual"));   // come la voce del menu Aiuto; la finestra e' la guida con la ricerca
    resize (1000, 720);

    // documenti della guida: il manuale e, se c'e', il manuale del Wait and Pounce (nella lingua, poi inglese, poi italiano)
    docs_ << Doc {tr ("Manual"), htmlResource (lang_)};
    for (auto const& l : QStringList {lang_, QStringLiteral ("en"), QStringLiteral ("it")})
      if (QFile::exists (wpResource (l))) {docs_ << Doc {tr ("Wait and Pounce"), wpResource (l)}; break;}

    // --- riga in alto: ricerca (come YA-NEC), Indietro, Indice, Apri il PDF
    auto * back = new QPushButton {tr ("Back"), this};
    back_ = back;
    back->setEnabled (false);
    back->setFocusPolicy (Qt::NoFocus);
    search_->setPlaceholderText (tr ("Search the manual (Ctrl+F)…"));
    search_->setClearButtonEnabled (true);
    search_->setMinimumWidth (260);
    search_->setToolTip (tr ("Type one or more words, in any order. The results open under this line: Enter opens the first, "
                             "the arrow keys choose, Esc closes. It also finds the menu entries (☰ › …)."));
    auto * prev = new QPushButton {QStringLiteral ("▲"), this};
    prev->setToolTip (tr ("Previous place in this page where the words typed in the box appear"));
    prev->setFocusPolicy (Qt::NoFocus);
    auto * next = new QPushButton {QStringLiteral ("▼"), this};
    next->setToolTip (tr ("Next place in this page where the words typed in the box appear"));
    next->setFocusPolicy (Qt::NoFocus);
    auto * pdf = new QPushButton {tr ("Open PDF"), this};
    pdf->setToolTip (tr ("Open the same manual as a PDF file, to print it or read it with your PDF reader"));
    pdf->setFocusPolicy (Qt::NoFocus);

    auto * bar = new QHBoxLayout;
    bar->addWidget (back);
    bar->addSpacing (8);
    bar->addWidget (search_, 1);
    bar->addWidget (prev);
    bar->addWidget (next);
    bar->addSpacing (8);
    bar->addWidget (pdf);

    // --- pillole dei documenti
    auto * pillRow = new QHBoxLayout;
    for (int i = 0; i < docs_.size (); ++i)
      {
        auto * p = new QPushButton {docs_[i].name, this};
        p->setCheckable (true);
        p->setFocusPolicy (Qt::NoFocus);
        pills_->addButton (p, i);
        pillRow->addWidget (p);
      }
    pillRow->addStretch (1);
    if (docs_.size () < 2) for (auto * b : pills_->buttons ()) b->setVisible (false);

    // --- indice a sinistra, testo a destra
    tree_->setHeaderHidden (true);
    tree_->setFocusPolicy (Qt::NoFocus);
    tree_->setMinimumWidth (180);
    browser_->setOpenExternalLinks (true);   // i link http si aprono nel browser
    auto * split = new QSplitter {Qt::Horizontal, this};
    split->addWidget (tree_);
    split->addWidget (browser_);
    split->setStretchFactor (0, 0);
    split->setStretchFactor (1, 1);
    split->setSizes ({260, 740});

    auto * v = new QVBoxLayout {this};
    v->addLayout (bar);
    v->addLayout (pillRow);
    v->addWidget (split, 1);
    v->addWidget (note_);
    note_->setVisible (false);

    // --- tendina dei risultati: un riquadro dentro la finestra, cosi' la tastiera resta nella riga di ricerca
    popup_->setFrameShape (QFrame::StyledPanel);
    popup_->setAutoFillBackground (true);
    popup_->setObjectName (QStringLiteral ("nbmManualResults"));
    results_->setFocusPolicy (Qt::NoFocus);
    results_->setHorizontalScrollBarPolicy (Qt::ScrollBarAlwaysOff);
    results_->setSelectionMode (QAbstractItemView::SingleSelection);
    results_->setUniformItemSizes (true);
    footer_->setIndent (6);
    auto * pv = new QVBoxLayout {popup_};
    pv->setContentsMargins (1, 1, 1, 1);
    pv->setSpacing (0);
    pv->addWidget (results_, 1);
    pv->addWidget (footer_);
    popup_->hide ();
    popup_->raise ();

    typing_->setSingleShot (true);
    typing_->setInterval (120);

    connect (back, &QPushButton::clicked, this, [this] {goBack ();});
    connect (browser_, &QTextBrowser::backwardAvailable, this, [this] (bool) {updateBack ();});
    connect (results_, &QListWidget::currentRowChanged, this, [this] (int row) {updateSelection (row);});
    for (auto * b : pills_->buttons ())   // un clic per pillola (buttonClicked(int) e' deprecato da Qt 5.15)
      connect (b, &QAbstractButton::clicked, this, [this, id = pills_->id (b)] {showDoc (id);});
    connect (tree_, &QTreeWidget::itemClicked, this, [this] (QTreeWidgetItem * item) {
        auto const anchor = item->data (0, Qt::UserRole).toString ();
        if (!anchor.isEmpty ()) browser_->scrollToAnchor (anchor);
      });
    connect (search_, &QLineEdit::textChanged, this, [this] (QString const&) {typing_->start ();});
    connect (typing_, &QTimer::timeout, this, [this] {runSearch ();});
    connect (results_, &QListWidget::itemClicked, this, [this] (QListWidgetItem *) {openResult (results_->currentRow ());});
    connect (next, &QPushButton::clicked, this, [this] {findInPage (false);});
    connect (prev, &QPushButton::clicked, this, [this] {findInPage (true);});
    connect (pdf, &QPushButton::clicked, this, [this] {openPdf ();});
    auto * findKey = new QShortcut {QKeySequence::Find, this};
    connect (findKey, &QShortcut::activated, this, [this] {focusSearch ();});
    auto * closeKey = new QShortcut {QKeySequence {Qt::Key_Escape}, this};
    connect (closeKey, &QShortcut::activated, this, [this] {
        if (popup_->isVisible ()) hideResults (); else close ();
      });

    search_->installEventFilter (this);
    browser_->viewport ()->installEventFilter (this);
    tree_->viewport ()->installEventFilter (this);

    showDoc (0);

    // l'indice si fa subito dopo che la finestra e' comparsa (qualche decina di millisecondi); le voci dei menu si
    // raccolgono nello stesso momento
    QTimer::singleShot (0, this, [this] {buildIndex (); collectMenus ();});

    LOG_INFO ("Guida aperta: lingua " << lang_.toStdString ());
  }

  void ManualWindow::showEvent (QShowEvent * event)
  {
    QWidget::showEvent (event);
    // la riga di ricerca e' la prima cosa da usare: il cursore ci sta gia' (anche se la finestra era gia' aperta)
    QTimer::singleShot (0, this, [this] {focusSearch ();});
  }

  ManualWindow::~ManualWindow ()
  {
    // l'indice si fa in un thread a parte: se chiudi la guida nel primo istante si aspetta che finisca (qualche
    // decina di millisecondi, al piu' un secondo su un PC molto lento)
    if (indexThread_) {indexThread_->wait ();}
  }

  void ManualWindow::focusSearch ()
  {
    search_->setFocus (Qt::ShortcutFocusReason);
    search_->selectAll ();
  }

  // IC8TEM-Claude (18/12, voce 498, PC vecchi): leggere e indicizzare gli HTML del manuale (qualche migliaio di
  // paragrafi) si fa in un thread a parte, cosi' la finestra compare subito e non si ferma mai
  void ManualWindow::buildIndex ()
  {
    if (indexMs_ >= 0 || building_) return;
    building_ = true;
    QStringList resources;
    for (auto const& d : docs_) resources << d.resource;
    QPointer<ManualWindow> self {this};
    indexThread_ = QThread::create ([self, resources] {
        QElapsedTimer t;
        t.start ();
        auto index = std::make_shared<manualSearch::Index> ();
        for (int d = 0; d < resources.size (); ++d)
          {
            QFile f {resources[d]};
            if (!f.open (QIODevice::ReadOnly)) continue;
            index->add (manualSearch::parseHtml (QString::fromUtf8 (f.readAll ()), d));
          }
        auto const ms = t.elapsed ();
        if (self)
          QMetaObject::invokeMethod (self.data (), [self, index, ms] {if (self) self->indexReady (index, ms);},
                                     Qt::QueuedConnection);
      });
    indexThread_->setParent (this);
    indexThread_->setPriority (QThread::LowPriority);
    connect (indexThread_, &QThread::finished, indexThread_, &QObject::deleteLater);
    connect (indexThread_, &QObject::destroyed, this, [this] {indexThread_ = nullptr;});
    indexThread_->start ();
  }

  void ManualWindow::indexReady (std::shared_ptr<manualSearch::Index> index, qint64 ms)
  {
    index_ = std::move (index);
    indexMs_ = ms;
    building_ = false;
    LOG_INFO ("Guida: indice di " << index_->size () << " sezioni fatto in " << ms << " ms");
    fillTree (currentDoc_);
    if (!search_->text ().trimmed ().isEmpty ()) runSearch ();
  }

  void ManualWindow::collectMenus ()
  {
    menus_.clear ();
    auto * mw = qobject_cast<QMainWindow *> (parentWidget ());
    if (!mw || !mw->menuBar ()) return;
    // voci dei menu (non i comandi: la guida dice dove sono, non le esegue)
    std::function<void (QMenu *, QStringList const&)> walk = [&] (QMenu * menu, QStringList const& path) {
      for (auto * a : menu->actions ())
        {
          if (a->isSeparator ()) continue;
          auto const text = cleanMenuText (a->text ());
          if (text.isEmpty ()) continue;
          auto p = path;
          p << text;
          if (a->menu ()) walk (a->menu (), p);
          else menus_ << MenuEntry {a, p};
        }
    };
    for (auto * top : mw->menuBar ()->actions ())
      if (top->menu ()) walk (top->menu (), QStringList {cleanMenuText (top->text ())});
    LOG_INFO ("Guida: " << menus_.size () << " voci di menu per la ricerca");
  }

  void ManualWindow::showDoc (int doc, QString const& anchor)
  {
    if (doc < 0 || doc >= docs_.size ()) return;
    if (auto * b = pills_->button (doc)) b->setChecked (true);
    if (doc != currentDoc_ || browser_->source ().isEmpty ())
      {
        currentDoc_ = doc;
        browser_->setSource (QUrl {QStringLiteral ("qrc") + docs_[doc].resource});
        fillTree (doc);
      }
    if (!anchor.isEmpty ()) browser_->scrollToAnchor (anchor);
  }

  void ManualWindow::fillTree (int doc)
  {
    tree_->clear ();
    if (indexMs_ < 0) return;
    QTreeWidgetItem * top = nullptr;
    auto const& all = index_->sections ();
    for (auto const& s : all)
      {
        if (s.doc != doc || s.level > 2) continue;
        auto * item = new QTreeWidgetItem;
        item->setText (0, s.title);
        item->setToolTip (0, s.title);
        item->setData (0, Qt::UserRole, s.anchor);
        if (s.level == 1 || !top) {tree_->addTopLevelItem (item); top = item;}
        else top->addChild (item);
      }
  }

  // --- ricerca -----------------------------------------------------------------------------------------------

  void ManualWindow::runSearch ()
  {
    auto const query = search_->text ().trimmed ();
    note_->setVisible (false);
    selRow_ = -1;
    results_->clear ();
    rows_.clear ();
    if (query.isEmpty ()) {hideResults (); return;}
    if (indexMs_ < 0)
      {
        // l'indice e' ancora in preparazione (un attimo): appena pronto la ricerca riparte da sola
        buildIndex ();
        footer_->setText (tr ("Preparing the search index…"));
        auto * item = new QListWidgetItem {tr ("Preparing the search index…"), results_};
        item->setFlags (Qt::NoItemFlags);
        placeResults ();
        popup_->show ();
        popup_->raise ();
        return;
      }

    QElapsedTimer t;
    t.start ();
    lastStems_ = index_->queryStems (query);

    // voci di menu: tutte le parole cercate nel percorso
    QVector<int> menuHits;
    auto const qwords = manualSearch::words (query);
    for (int i = 0; i < menus_.size () && menuHits.size () < kMaxMenuHits; ++i)
      {
        auto const path = manualSearch::fold (menus_[i].path.join (QLatin1Char {' '}));
        bool all = !qwords.isEmpty ();
        for (auto const& w : qwords) if (!path.contains (w)) {all = false; break;}
        if (all) menuHits << i;
      }

    auto const hits = index_->search (query, kMaxHits);

    auto addRow = [this] (QString const& grey, QString const& title, QString const& body, Row row) {
      auto * item = new QListWidgetItem {results_};
      item->setSizeHint (QSize {10, kRowHeight});
      item->setData (Qt::UserRole, grey);
      item->setData (Qt::UserRole + 1, title);
      item->setData (Qt::UserRole + 2, body);
      auto * l = new QLabel;
      l->setTextFormat (Qt::RichText);
      l->setWordWrap (true);
      l->setAttribute (Qt::WA_TransparentForMouseEvents);
      l->setContentsMargins (8, 4, 8, 4);
      l->setAlignment (Qt::AlignLeft | Qt::AlignTop);
      l->setText (rowHtml (grey, title, body, false));
      results_->setItemWidget (item, l);
      rows_ << row;
    };

    for (int i : menuHits)
      {
        auto const& m = menus_[i];
        auto const where = QStringLiteral ("☰ › ") + m.path.join (QStringLiteral (" › "));
        QString tip = m.action ? m.action->toolTip () : QString {};
        if (!m.action || tip == m.action->text ()) tip.clear ();
        addRow (tr ("Menu"), where, tip.toHtmlEscaped ().left (200), Row {i, -1});
      }
    for (auto const& h : hits)
      {
        auto const& s = index_->sections ()[h.section];
        QStringList grey;
        grey << docs_[s.doc].name;
        grey += s.path;
        addRow (grey.join (QStringLiteral (" › ")), s.title, h.snippet, Row {-1, h.section});
      }

    auto const ms = t.elapsed ();
    if (rows_.isEmpty ())
      {
        auto * item = new QListWidgetItem {tr ("Nothing found for “%1”. Try fewer or different words.").arg (query), results_};
        item->setFlags (Qt::NoItemFlags);
        footer_->setText (tr ("No results · %1 ms").arg (ms));
      }
    else
      {
        results_->setCurrentRow (0);
        footer_->setText (tr ("%n result(s) for “%1” · Enter opens, arrows choose, Esc closes · %2 ms", "", rows_.size ())
                          .arg (query).arg (ms));
      }
    placeResults ();
    popup_->show ();
    popup_->raise ();
  }

  void ManualWindow::placeResults ()
  {
    auto const topLeft = search_->mapTo (this, QPoint {0, search_->height () + 2});
    int const w = std::max (search_->width (), std::min (width () - topLeft.x () - 8, 720));
    int const rowsShown = std::max (1, std::min (int (results_->count ()), 5));
    int const h = rowsShown * kRowHeight + footer_->sizeHint ().height () + 8;
    popup_->setGeometry (topLeft.x (), topLeft.y (), w, std::min (h, height () - topLeft.y () - 8));
  }

  void ManualWindow::hideResults ()
  {
    popup_->hide ();
  }

  void ManualWindow::moveSelection (int step)
  {
    if (!popup_->isVisible ()) {runSearch (); return;}
    auto const n = rows_.size ();
    if (n == 0) return;
    auto const row = std::max (0, std::min (n - 1, results_->currentRow () + step));
    results_->setCurrentRow (row);
  }

  void ManualWindow::openResult (int row)
  {
    if (row < 0 || row >= rows_.size ()) return;
    auto const r = rows_[row];
    note_->setVisible (false);
    if (r.menu >= 0)
      {
        // la guida dice dove sta la voce: non la esegue (potrebbe essere «Esci», «Tune»...)
        auto const & m = menus_[r.menu];
        note_->setText (tr ("Where it is: ☰ › %1").arg (m.path.join (QStringLiteral (" › "))));
        note_->setVisible (true);
        hideResults ();
        return;
      }
    auto const& s = index_->sections ()[r.section];
    jumpBack_.append (qMakePair (currentDoc_, browser_->verticalScrollBar ()->value ()));
    if (jumpBack_.size () > 30) jumpBack_.removeFirst ();
    showDoc (s.doc, s.anchor);
    selectInTree (s.doc, s.anchor);
    updateBack ();
    hideResults ();
    // dopo che il testo e' a posto: parole cercate evidenziate nella sezione
    QTimer::singleShot (0, this, [this, anchor = s.anchor, stems = lastStems_] {highlightSection (anchor, stems);});
  }

  // le parole cercate in giallo nella sezione aperta (fino al titolo dopo, al massimo 400 blocchi)
  void ManualWindow::highlightSection (QString const& anchor, QStringList const& stems)
  {
    auto * doc = browser_->document ();
    QList<QTextEdit::ExtraSelection> sels;
    QTextBlock start;
    for (auto b = doc->begin (); b.isValid () && !start.isValid (); b = b.next ())
      for (auto it = b.begin (); !it.atEnd (); ++it)
        if (it.fragment ().isValid () && it.fragment ().charFormat ().anchorNames ().contains (anchor)) {start = b; break;}
    if (!start.isValid ()) return;
    QColor const yellow {255, 235, 59, 170};
    int blocks = 0;
    bool first = true;
    static QRegularExpression const wordRe {QStringLiteral ("[\\p{L}\\p{N}]+")};
    for (auto b = start; b.isValid () && blocks < 400; b = b.next (), ++blocks)
      {
        // un altro titolo con un'ancora: la sezione e' finita
        if (!first)
          {
            bool heading = false;
            for (auto it = b.begin (); !it.atEnd (); ++it)
              if (it.fragment ().isValid () && !it.fragment ().charFormat ().anchorNames ().isEmpty ()) {heading = true; break;}
            if (heading) break;
          }
        first = false;
        auto const text = b.text ();
        auto m = wordRe.globalMatch (text);
        while (m.hasNext ())
          {
            auto const mm = m.next ();
            if (!manualSearch::Index::wordMatches (mm.captured (), stems)) continue;
            QTextEdit::ExtraSelection sel;
            sel.cursor = QTextCursor {doc};
            sel.cursor.setPosition (b.position () + mm.capturedStart ());
            sel.cursor.setPosition (b.position () + mm.capturedEnd (), QTextCursor::KeepAnchor);
            sel.format.setBackground (yellow);
            sel.format.setForeground (Qt::black);
            sels << sel;
          }
      }
    browser_->setExtraSelections (sels);
    // le parole restano in giallo finche' non cerchi altro; si tolgono anche da sole dopo un po'
    QTimer::singleShot (60000, this, [this] {browser_->setExtraSelections ({});});
  }

  // la sezione aperta si vede anche nell'indice a sinistra
  void ManualWindow::selectInTree (int doc, QString const& anchor)
  {
    if (doc != currentDoc_) return;
    for (int i = 0; i < tree_->topLevelItemCount (); ++i)
      {
        auto * top = tree_->topLevelItem (i);
        QTreeWidgetItem * hit = top->data (0, Qt::UserRole).toString () == anchor ? top : nullptr;
        for (int j = 0; !hit && j < top->childCount (); ++j)
          if (top->child (j)->data (0, Qt::UserRole).toString () == anchor) hit = top->child (j);
        if (hit)
          {
            QSignalBlocker block {tree_};
            tree_->setCurrentItem (hit);
            if (hit->parent ()) hit->parent ()->setExpanded (true);
            tree_->scrollToItem (hit);
            return;
          }
      }
    QSignalBlocker block {tree_};
    tree_->clearSelection ();
  }

  // riga scelta: colori chiari sullo sfondo di selezione
  void ManualWindow::updateSelection (int row)
  {
    auto restyle = [this] (int r, bool selected) {
      if (r < 0 || r >= results_->count ()) return;
      auto * item = results_->item (r);
      if (auto * l = qobject_cast<QLabel *> (results_->itemWidget (item)))
        l->setText (rowHtml (item->data (Qt::UserRole).toString (), item->data (Qt::UserRole + 1).toString (),
                             item->data (Qt::UserRole + 2).toString (), selected));
    };
    if (selRow_ != row) restyle (selRow_, false);
    restyle (row, true);
    selRow_ = row;
  }

  // Indietro: prima i salti fatti da un risultato (torna dove eri, anche in un altro documento), poi i collegamenti
  void ManualWindow::updateBack ()
  {
    back_->setEnabled (!jumpBack_.isEmpty () || browser_->isBackwardAvailable ());
  }

  void ManualWindow::goBack ()
  {
    if (!jumpBack_.isEmpty ())
      {
        auto const last = jumpBack_.takeLast ();
        showDoc (last.first);
        browser_->setExtraSelections ({});
        tree_->clearSelection ();
        // il testo si impagina a pezzi: la posizione si rimette subito e ancora un attimo dopo
        auto const pos = last.second;
        browser_->verticalScrollBar ()->setValue (pos);
        QTimer::singleShot (150, this, [this, pos] {browser_->verticalScrollBar ()->setValue (pos);});
      }
    else browser_->backward ();
    updateBack ();
  }

  void ManualWindow::findInPage (bool backward)
  {
    auto const text = search_->text ().trimmed ();
    note_->setVisible (false);
    if (text.isEmpty ()) return;
    QTextDocument::FindFlags const flags = backward ? QTextDocument::FindBackward : QTextDocument::FindFlags {};
    if (browser_->find (text, flags)) return;
    // ricomincia dall'inizio (o dalla fine) del documento
    auto cursor = browser_->textCursor ();
    cursor.movePosition (backward ? QTextCursor::End : QTextCursor::Start);
    browser_->setTextCursor (cursor);
    if (browser_->find (text, flags)) return;
    note_->setText (tr ("Not found: %1").arg (text));
    note_->setVisible (true);
  }

  bool ManualWindow::eventFilter (QObject * watched, QEvent * event)
  {
    if (watched == search_ && event->type () == QEvent::KeyPress)
      {
        auto * k = static_cast<QKeyEvent *> (event);
        switch (k->key ())
          {
          case Qt::Key_Down: moveSelection (+1); return true;
          case Qt::Key_Up: moveSelection (-1); return true;
          case Qt::Key_PageDown: moveSelection (+4); return true;
          case Qt::Key_PageUp: moveSelection (-4); return true;
          case Qt::Key_Return:
          case Qt::Key_Enter:
            if (typing_->isActive ()) {typing_->stop (); runSearch ();}
            if (popup_->isVisible ()) openResult (std::max (0, results_->currentRow ()));
            return true;
          default: break;
          }
      }
    if (watched == search_ && event->type () == QEvent::FocusIn && !search_->text ().trimmed ().isEmpty ()
        && !rows_.isEmpty () && !popup_->isVisible ())
      {
        // tornando nella riga di ricerca si rivede l'ultimo elenco
        placeResults ();
        popup_->show ();
        popup_->raise ();
      }
    if ((watched == browser_->viewport () || watched == tree_->viewport ()) && event->type () == QEvent::MouseButtonPress)
      hideResults ();   // un clic sul testo chiude la tendina
    return QWidget::eventFilter (watched, event);
  }

  void ManualWindow::resizeEvent (QResizeEvent * event)
  {
    QWidget::resizeEvent (event);
    if (popup_->isVisible ()) placeResults ();
  }

  void ManualWindow::openPdf ()
  {
    note_->setVisible (false);
    auto lang = lang_;
    if (!QFile::exists (pdfResource (lang))) lang = QStringLiteral ("it");
    // copia in una cartella temporanea: il lettore PDF del sistema non legge dentro l'eseguibile
    auto const path = QDir {QDir::tempPath ()}.filePath (QStringLiteral ("NBMODES-manuale-%1.pdf").arg (lang));
    if (QFile::exists (path))
      {
        QFile::setPermissions (path, QFileDevice::ReadOwner | QFileDevice::WriteOwner);   // la copia da qrc e' in sola lettura
        QFile::remove (path);
      }
    if (!QFile::copy (pdfResource (lang), path) || !QDesktopServices::openUrl (QUrl::fromLocalFile (path)))
      {
        LOG_WARN ("Manuale: PDF non aperto (" << path.toStdString () << ")");
        note_->setText (tr ("The PDF manual could not be opened: %1").arg (QDir::toNativeSeparators (path)));
        note_->setVisible (true);
        return;
      }
    LOG_INFO ("Manuale: PDF aperto (" << path.toStdString () << ")");
  }
}
