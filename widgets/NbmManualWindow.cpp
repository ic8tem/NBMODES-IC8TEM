// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (6/12): finestra del manuale NBMODES (vedi NbmManualWindow.hpp).
// IC8TEM-Claude (18/12, voce 498): guida non modale con la riga di ricerca in alto, come in YA-NEC.
#include "NbmManualWindow.hpp"

#include <QAbstractItemView>
#include <QAbstractTextDocumentLayout>
#include <QAction>
#include <QApplication>
#include <QButtonGroup>
#include <QColor>
#include <QCoreApplication>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileDevice>
#include <QFileInfo>
#include <QFontMetrics>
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
#include <QPainter>
#include <QPointer>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollBar>
#include <QShortcut>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStringList>
#include <QStyle>
#include <QStyledItemDelegate>
#include <QTextBlock>
#include <QTextBrowser>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QThread>
#include <QTimer>
#include <QTreeWidget>
#include <QUrl>
#include <QVBoxLayout>

#include "Logger.hpp"
#include "NbmManualSearch.hpp"
#include "lib/nbm_qt_thread_stack.hpp"   // IC8TEM-Claude (22/12, voce 551)

#include <algorithm>
#include <functional>

namespace
{
  QString htmlResource (QString const& lang) {return QStringLiteral (":/manual/manual_%1.html").arg (lang);}
  QString wpResource (QString const& lang) {return QStringLiteral (":/manual/manual_wp-%1.html").arg (lang);}
  // IC8TEM-Claude (29/12, voce 826, IK0XBX): scheda dell'IC-7610 come SDR, ricavata dal manuale da build-manual.sh
  QString ic7610Resource (QString const& lang) {return QStringLiteral (":/manual/manual_ic7610-%1.html").arg (lang);}
  QString pdfResource (QString const& lang) {return QStringLiteral (":/manual/NBMODES-manuale-%1.pdf").arg (lang);}

  int const kMaxHits = 25;
  int const kMaxMenuHits = 3;
  qint64 const kMenuRefreshMs = 3000;

  QString cleanMenuText (QString t)
  {
    t = t.section (QLatin1Char {'\t'}, 0, 0);   // voce 708: dopo il tabulatore c'e' il tasto («F1»), non il nome
    t.remove (QLatin1Char {'&'});
    return t.simplified ();
  }

  // l'indice di ricerca si fa una volta sola per lingua e resta in memoria per le aperture seguenti (solo thread GUI)
  struct IndexCache
  {
    QString key;
    std::shared_ptr<nbm::manualSearch::Index> index;
    qint64 ms {0};
  };
  IndexCache & indexCache ()
  {
    static IndexCache c;
    return c;
  }

  QColor mix (QColor const& a, QColor const& b, double wa)
  {
    return QColor::fromRgbF (a.redF () * wa + b.redF () * (1. - wa), a.greenF () * wa + b.greenF () * (1. - wa),
                             a.blueF () * wa + b.blueF () * (1. - wa));
  }

  // IC8TEM-Claude (23/12, voce 708): i colori scritti nell'HTML del manuale (template-qt.html) sono per la carta bianca. Col
  // tema scuro il testo diventava chiaro ma i fondi di comandi, note e titoli di tabella restavano chiari: non si leggeva.
  // Si cambiano qui, quando il documento si carica: l'HTML resta uno solo
  class ManualBrowser final : public QTextBrowser
  {
  public:
    using QTextBrowser::QTextBrowser;

    QVariant loadResource (int type, QUrl const& name) override
    {
      auto const data = QTextBrowser::loadResource (type, name);
      if (type != QTextDocument::HtmlResource || QVariant::ByteArray != data.type ()) return data;
      ensurePolished ();
      if (palette ().color (QPalette::Base).lightness () > 127) return data;
      auto html = QString::fromUtf8 (data.toByteArray ());
      auto const end = html.indexOf (QStringLiteral ("</style>"));
      if (end < 0) return data;
      auto style = html.left (end);
      for (auto const& c : {QPair<char const *, char const *> {"#1f4e8c", "#8ab8f0"}, {"#333333", "#d8dde4"}, {"#555555", "#b4bcc6"},
                            {"#eef2f7", "#333c48"}, {"#f3f6fa", "#2a323c"}, {"#e3eaf3", "#3a4655"}, {"#f6f8fb", "#262d36"}})
        style.replace (QLatin1String {c.first}, QLatin1String {c.second});
      return style + QStringLiteral ("a { color: #8ab8f0; }\n") + html.mid (end);
    }
  };

  // riga della tendina dei risultati: dove sta (piccolo, attenuato), titolo, pezzo di testo. I colori vengono dalla
  // tavolozza della lista (che il tema sovrascrive): niente colori fissi, cosi' si legge in ogni tema. Si disegna solo
  // quello che si vede (la tendina ne mostra poche), senza un widget per riga.
  class ResultDelegate : public QStyledItemDelegate
  {
  public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint (QPainter * p, QStyleOptionViewItem const& option, QModelIndex const& index) const override
    {
      QStyleOptionViewItem opt {option};
      initStyleOption (&opt, index);
      opt.text.clear ();
      QStyle * style = opt.widget ? opt.widget->style () : QApplication::style ();
      style->drawControl (QStyle::CE_ItemViewItem, &opt, p, opt.widget);   // sfondo e selezione del tema

      bool const selected = opt.state & QStyle::State_Selected;
      QColor const fg = opt.palette.color (selected ? QPalette::HighlightedText : QPalette::Text);
      QColor const bg = opt.palette.color (selected ? QPalette::Highlight : QPalette::Base);
      QColor const dim = mix (fg, bg, selected ? 0.85 : 0.6);
      auto const grey = index.data (Qt::UserRole).toString ();
      auto const title = index.data (Qt::UserRole + 1).toString ();
      auto const body = index.data (Qt::UserRole + 2).toString ();
      QString html;
      if (!grey.isEmpty ())
        html += QStringLiteral ("<div style=\"color:%1;font-size:small\">%2</div>").arg (dim.name (), grey.toHtmlEscaped ());
      html += QStringLiteral ("<div style=\"color:%1;font-size:11pt;font-weight:bold\">%2</div>")
        .arg (fg.name (), title.toHtmlEscaped ());
      if (!body.isEmpty ())
        html += QStringLiteral ("<div style=\"color:%1;font-size:small\">%2</div>").arg (fg.name (), body);

      QTextDocument doc;
      doc.setDefaultFont (opt.font);
      doc.setDocumentMargin (0);
      doc.setHtml (html);
      QRect const r = opt.rect.adjusted (8, 4, -8, -4);
      doc.setTextWidth (r.width ());
      p->save ();
      p->translate (r.topLeft ());
      p->setClipRect (QRect {0, 0, r.width (), r.height ()});
      QAbstractTextDocumentLayout::PaintContext ctx;
      ctx.palette.setColor (QPalette::Text, fg);
      doc.documentLayout ()->draw (p, ctx);
      p->restore ();
    }

    QSize sizeHint (QStyleOptionViewItem const& option, QModelIndex const&) const override
    {
      QFontMetrics const fm {option.font};
      return QSize {10, qRound (fm.height () * 3.9) + 10};   // piccolo + titolo + due righe di testo
    }
  };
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
    , browser_ {new ManualBrowser {this}}
    , tree_ {new QTreeWidget {this}}
    , pills_ {new QButtonGroup {this}}
    , note_ {new QLabel {this}}
    , popup_ {new QFrame {this}}
    , results_ {new QListWidget {popup_}}
    , footer_ {new QLabel {popup_}}
    , typing_ {new QTimer {this}}
    , hlTimer_ {new QTimer {this}}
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
    for (auto const& l : QStringList {lang_, QStringLiteral ("en"), QStringLiteral ("it")})
      if (QFile::exists (ic7610Resource (l))) {docs_ << Doc {QStringLiteral ("IC-7610 SDR"), ic7610Resource (l)}; break;}

    // --- riga in alto: Indietro, ricerca (come YA-NEC), frecce, Apri il PDF
    back_ = new QPushButton {tr ("Back"), this};
    back_->setEnabled (false);
    back_->setFocusPolicy (Qt::NoFocus);
    search_->setPlaceholderText (tr ("Search the manual (Ctrl+F)…"));
    search_->setClearButtonEnabled (true);
    search_->setMinimumWidth (260);
    search_->setToolTip (tr ("Type one or more words, in any order. The results open under this line: Enter opens the first, "
                             "the arrow keys choose, Esc closes. It also finds the menu entries (☰ › …)."));
    auto * prev = new QPushButton {QStringLiteral ("▲"), this};
    prev->setToolTip (tr ("Previous place in this page where the words you searched appear"));
    prev->setFocusPolicy (Qt::NoFocus);
    auto * next = new QPushButton {QStringLiteral ("▼"), this};
    next->setToolTip (tr ("Next place in this page where the words you searched appear"));
    next->setFocusPolicy (Qt::NoFocus);
    auto * pdf = new QPushButton {tr ("Open PDF"), this};
    pdf->setToolTip (tr ("Open the same manual as a PDF file, to print it or read it with your PDF reader"));
    pdf->setFocusPolicy (Qt::NoFocus);

    auto * bar = new QHBoxLayout;
    bar->addWidget (back_);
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
        connect (p, &QAbstractButton::clicked, this, [this, i] {showDoc (i);});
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
    note_->setTextFormat (Qt::PlainText);
    note_->setVisible (false);

    // --- tendina dei risultati: un riquadro dentro la finestra, cosi' la tastiera resta nella riga di ricerca
    popup_->setFrameShape (QFrame::StyledPanel);
    popup_->setAutoFillBackground (true);
    popup_->setObjectName (QStringLiteral ("nbmManualResults"));   // il tema lo colora (NbmTheme.cpp)
    results_->setFocusPolicy (Qt::NoFocus);
    results_->setHorizontalScrollBarPolicy (Qt::ScrollBarAlwaysOff);
    results_->setSelectionMode (QAbstractItemView::SingleSelection);
    results_->setUniformItemSizes (true);
    results_->setItemDelegate (new ResultDelegate {results_});
    footer_->setIndent (6);
    footer_->setTextFormat (Qt::PlainText);
    auto * pv = new QVBoxLayout {popup_};
    pv->setContentsMargins (1, 1, 1, 1);
    pv->setSpacing (0);
    pv->addWidget (results_, 1);
    pv->addWidget (footer_);
    popup_->hide ();
    popup_->raise ();

    typing_->setSingleShot (true);
    typing_->setInterval (120);
    hlTimer_->setSingleShot (true);
    hlTimer_->setInterval (60000);

    connect (back_, &QPushButton::clicked, this, [this] {goBack ();});
    connect (browser_, &QTextBrowser::backwardAvailable, this, [this] (bool) {updateBack ();});
    connect (browser_, &QTextBrowser::sourceChanged, this, [this] (QUrl const&) {syncDocFromSource ();});
    connect (tree_, &QTreeWidget::itemClicked, this, [this] (QTreeWidgetItem * item) {
        auto const anchor = item->data (0, Qt::UserRole).toString ();
        if (!anchor.isEmpty ()) {hideResults (); browser_->scrollToAnchor (anchor);}
      });
    connect (search_, &QLineEdit::textChanged, this, [this] (QString const&) {typing_->start ();});
    connect (typing_, &QTimer::timeout, this, [this] {runSearch ();});
    // voce 708: dopo un minuto si toglie il giallo, ma ▲ e ▼ continuano fra le stesse parole
    connect (hlTimer_, &QTimer::timeout, this, [this] {browser_->setExtraSelections ({});});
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
    // un clic sulle barre di scorrimento non da' il fuoco alla riga di ricerca: la tendina si chiude da qui
    for (auto * sb : {browser_->verticalScrollBar (), browser_->horizontalScrollBar (), tree_->verticalScrollBar ()})
      sb->installEventFilter (this);

    showDoc (0);

    // le voci dei menu e l'indice si preparano subito dopo che la finestra e' comparsa
    QTimer::singleShot (0, this, [this] {buildIndex (); collectMenus ();});

    LOG_INFO ("Guida aperta: lingua " << lang_.toStdString ());
  }

  ManualWindow::~ManualWindow () = default;

  void ManualWindow::focusSearch ()
  {
    search_->setFocus (Qt::ShortcutFocusReason);
    search_->selectAll ();
  }

  void ManualWindow::showEvent (QShowEvent * event)
  {
    QWidget::showEvent (event);
    // la riga di ricerca e' la prima cosa da usare: il cursore ci sta gia' all'apertura (non a ogni ripristino della
    // finestra, che toglierebbe la selezione dal testo)
    if (firstShow_)
      {
        firstShow_ = false;
        QTimer::singleShot (0, this, [this] {focusSearch ();});
      }
  }

  // --- indice e voci di menu ---------------------------------------------------------------------------------

  // IC8TEM-Claude (18/12, voce 498, PC vecchi): leggere e indicizzare gli HTML del manuale (qualche migliaio di
  // paragrafi) si fa in un thread a parte, una volta sola per lingua: la ricerca non ferma mai la finestra.
  // Il thread non tocca la finestra: restituisce l'indice al thread dell'interfaccia e, se la finestra e' stata
  // chiusa nel frattempo, l'indice resta nella memoria comune per la prossima apertura.
  void ManualWindow::buildIndex ()
  {
    if (indexMs_ >= 0 || building_) return;
    QString key = lang_;
    for (auto const& d : docs_) key += QLatin1Char {'|'} + d.resource;
    auto & cache = indexCache ();
    if (cache.index && cache.key == key)
      {
        indexReady (cache.index, cache.ms);
        return;
      }
    building_ = true;
    QStringList resources;
    for (auto const& d : docs_) resources << d.resource;
    QPointer<ManualWindow> self {this};
    auto * thread = QThread::create ([self, resources, key] {
        QElapsedTimer t;
        t.start ();
        auto index = std::make_shared<manualSearch::Index> ();
        bool whole = true;
        // IC8TEM-Claude (22/12, voce 551): un'eccezione che esce da un QThread (memoria finita) chiude il programma; cosi'
        // la Guida si apre senza l'indice, e la prossima apertura ci riprova
        try
          {
            for (int d = 0; d < resources.size (); ++d)
              {
                QFile f {resources[d]};
                if (!f.open (QIODevice::ReadOnly)) continue;
                index->add (manualSearch::parseHtml (QString::fromUtf8 (f.readAll ()), d));
              }
          }
        catch (...)
          {
            whole = false;
            index = std::make_shared<manualSearch::Index> ();
            LOG_WARN ("Guida: indice non fatto, memoria non sufficiente");
          }
        auto const ms = t.elapsed ();
        // il passaggio di consegne gira nel thread dell'interfaccia: li' il QPointer e' al sicuro dalla cancellazione
        QMetaObject::invokeMethod (QCoreApplication::instance (), [self, index, ms, key, whole] {
            if (whole)
              {
                auto & c = indexCache ();
                c.key = key;
                c.index = index;
                c.ms = ms;
              }
            if (self) self->indexReady (index, ms);
          }, Qt::QueuedConnection);
      });
    connect (thread, &QThread::finished, thread, &QObject::deleteLater);
    nbm::applySafeStack (thread);   // voce 551: 16 MB anche sul Mac (512 KB di serie), su Windows invariata
    thread->start ();
  }

  void ManualWindow::indexReady (std::shared_ptr<manualSearch::Index> index, qint64 ms)
  {
    index_ = std::move (index);
    indexMs_ = ms;
    building_ = false;
    LOG_INFO ("Guida: indice di " << index_->size () << " sezioni pronto (" << ms << " ms)");
    fillTree (currentDoc_);
    if (!search_->text ().trimmed ().isEmpty ()) runSearch ();
    if (openFirstWhenReady_)
      {
        openFirstWhenReady_ = false;
        auto const row = firstSectionRow ();
        if (row >= 0) openResult (row);
      }
  }

  void ManualWindow::collectMenus ()
  {
    menus_.clear ();
    menusCollectedAt_ = QDateTime::currentMSecsSinceEpoch ();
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
          // voce 708: il manuale sta in Aiuto e in fondo a ☰: un risultato solo
          else if (std::none_of (menus_.cbegin (), menus_.cend (), [a] (MenuEntry const& m) {return m.action == a;})) menus_ << MenuEntry {a, p};
        }
    };
    // voce 568: con le voci in orizzontale gli stessi menu stanno anche nella barra: si contano una volta, da ☰
    auto * const root = mw->findChild<QMenu *> (QStringLiteral ("nbmMenuMain"));
    for (auto * top : mw->menuBar ()->actions ())
      {
        if (!top->menu () || (root && top->menu () != root)) continue;
        auto const text = cleanMenuText (top->text ());
        // dalla 1.11.0 la barra ha una sola voce «☰ Menu»: il percorso parte da ☰, senza ripeterla
        QStringList base;
        if (!text.contains (QChar {0x2630})) base << text;
        walk (top->menu (), base);
      }
    LOG_INFO ("Guida: " << menus_.size () << " voci di menu per la ricerca");
  }

  // --- documenti e indice a sinistra -------------------------------------------------------------------------

  int ManualWindow::docOfSource () const
  {
    auto const name = browser_->source ().fileName ();
    for (int i = 0; i < docs_.size (); ++i)
      if (QFileInfo {docs_[i].resource}.fileName () == name) return i;
    return -1;
  }

  // un collegamento dentro il manuale puo' portare all'altro documento (per esempio al manuale del Wait and Pounce):
  // pillola, indice e documento "corrente" li seguono
  void ManualWindow::syncDocFromSource ()
  {
    auto const d = docOfSource ();
    if (d < 0 || d == currentDoc_) return;
    currentDoc_ = d;
    if (auto * b = pills_->button (d)) b->setChecked (true);
    clearHighlights ();
    fillTree (d);
    hideResults ();
  }

  void ManualWindow::showDoc (int doc, QString const& anchor)
  {
    if (doc < 0 || doc >= docs_.size ()) return;
    hideResults ();
    if (auto * b = pills_->button (doc)) b->setChecked (true);
    if (docOfSource () != doc)
      {
        currentDoc_ = doc;
        clearHighlights ();
        browser_->setSource (QUrl {QStringLiteral ("qrc") + docs_[doc].resource});
        fillTree (doc);
      }
    if (!anchor.isEmpty ()) browser_->scrollToAnchor (anchor);
  }

  void ManualWindow::fillTree (int doc)
  {
    tree_->clear ();
    if (indexMs_ < 0 || doc < 0) return;
    QTreeWidgetItem * top = nullptr;
    for (auto const& s : index_->sections ())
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

  // la sezione aperta si vede anche nell'indice a sinistra
  void ManualWindow::selectInTree (int doc, QString const& anchor)
  {
    if (doc != currentDoc_) return;
    QSignalBlocker block {tree_};
    for (int i = 0; i < tree_->topLevelItemCount (); ++i)
      {
        auto * top = tree_->topLevelItem (i);
        QTreeWidgetItem * hit = top->data (0, Qt::UserRole).toString () == anchor ? top : nullptr;
        for (int j = 0; !hit && j < top->childCount (); ++j)
          if (top->child (j)->data (0, Qt::UserRole).toString () == anchor) hit = top->child (j);
        if (hit)
          {
            tree_->setCurrentItem (hit);
            if (hit->parent ()) hit->parent ()->setExpanded (true);
            tree_->scrollToItem (hit);
            return;
          }
      }
    tree_->clearSelection ();
  }

  // --- ricerca -----------------------------------------------------------------------------------------------

  void ManualWindow::runSearch ()
  {
    auto const query = search_->text ().trimmed ();
    note_->setVisible (false);
    results_->clear ();
    rows_.clear ();
    if (query.isEmpty ()) {hideResults (); return;}
    if (indexMs_ < 0)
      {
        // l'indice e' ancora in preparazione (un attimo): appena pronto la ricerca riparte da sola
        buildIndex ();
        auto * item = new QListWidgetItem {results_};
        item->setData (Qt::UserRole + 1, tr ("Preparing the search index…"));
        item->setFlags (Qt::NoItemFlags);
        footer_->setText (tr ("Preparing the search index…"));
        placeResults ();
        popup_->show ();
        popup_->raise ();
        return;
      }
    // le voci di menu si riempiono anche all'apertura dei menu (per esempio Automatismi): si rileggono ogni tanto
    if (QDateTime::currentMSecsSinceEpoch () - menusCollectedAt_ > kMenuRefreshMs) collectMenus ();

    QElapsedTimer t;
    t.start ();
    lastStems_ = index_->queryStems (query);
    lastQuery_ = query;

    // voci di menu: tutte le parole cercate nel percorso (parole di almeno due lettere)
    QVector<int> menuHits;
    auto const qwords = manualSearch::queryWords (query);
    for (int i = 0; i < menus_.size () && menuHits.size () < kMaxMenuHits; ++i)
      {
        auto const path = manualSearch::fold (menus_[i].path.join (QLatin1Char {' '}));
        bool all = !qwords.isEmpty ();
        for (auto const& w : qwords) if (w.size () < 2 || !path.contains (w)) {all = false; break;}
        if (all) menuHits << i;
      }

    auto const hits = index_->search (query, kMaxHits);

    auto addRow = [this] (QString const& grey, QString const& title, QString const& body, Row row) {
      auto * item = new QListWidgetItem {results_};
      item->setData (Qt::UserRole, grey);
      item->setData (Qt::UserRole + 1, title);
      item->setData (Qt::UserRole + 2, body);
      rows_ << row;
    };

    for (int i : menuHits)
      {
        auto const& m = menus_[i];
        auto const where = QStringLiteral ("☰ › ") + m.path.join (QStringLiteral (" › "));
        QString tip = m.action ? cleanMenuText (m.action->toolTip ()) : QString {};
        if (!m.action || tip == m.path.last ()) tip.clear ();
        addRow (tr ("Menu"), where, tip.left (200).toHtmlEscaped (), Row {i, -1});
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
        auto * item = new QListWidgetItem {results_};
        item->setData (Qt::UserRole + 1, tr ("Nothing found for “%1”. Try fewer or different words.").arg (query));
        item->setFlags (Qt::NoItemFlags);
        footer_->setText (tr ("No results · %1 ms").arg (ms));
      }
    else
      {
        // Invio apre il primo paragrafo; le voci di menu, sopra, si raggiungono con la freccia su
        auto const first = firstSectionRow ();
        results_->setCurrentRow (first >= 0 ? first : 0);
        footer_->setText (tr ("%n result(s) for “%1” · Enter opens, arrows choose, Esc closes · %2 ms", "", rows_.size ())
                          .arg (query).arg (ms));
      }
    placeResults ();
    popup_->show ();
    popup_->raise ();
  }

  int ManualWindow::firstSectionRow () const
  {
    for (int i = 0; i < rows_.size (); ++i) if (rows_[i].section >= 0) return i;
    return rows_.isEmpty () ? -1 : 0;
  }

  void ManualWindow::placeResults ()
  {
    auto const topLeft = search_->mapTo (this, QPoint {0, search_->height () + 2});
    int const w = std::max (search_->width (), std::min (width () - topLeft.x () - 8, 720));
    int const rowH = results_->count () > 0 ? std::max (1, results_->sizeHintForRow (0)) : 40;
    int const rowsShown = std::max (1, std::min (int (results_->count ()), 5));
    int const h = rowsShown * rowH + footer_->sizeHint ().height () + 8;
    popup_->setGeometry (topLeft.x (), topLeft.y (), w, std::min (h, std::max (80, height () - topLeft.y () - 8)));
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
    results_->setCurrentRow (std::max (0, std::min (n - 1, results_->currentRow () + step)));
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
    auto const s = index_->sections ()[r.section];   // copia: il documento puo' cambiare sotto
    jumpBack_.append (qMakePair (currentDoc_, browser_->verticalScrollBar ()->value ()));
    if (jumpBack_.size () > 30) jumpBack_.removeFirst ();
    showDoc (s.doc, s.anchor);
    selectInTree (s.doc, s.anchor);
    updateBack ();
    // dopo che il testo e' a posto: parole cercate evidenziate nella sezione
    QTimer::singleShot (0, this, [this, anchor = s.anchor, stems = lastStems_, query = lastQuery_] {highlightSection (anchor, stems, query);});
  }

  // le parole cercate in giallo nella sezione aperta (fino al titolo dopo, al massimo 400 blocchi)
  void ManualWindow::highlightSection (QString const& anchor, QStringList const& stems, QString const& query)
  {
    clearHighlights ();
    hlQuery_ = query;
    // voce 708: se la frase c'e' com'e' scritta («Alt+C», «14.074», una riga del PDF) si accende lei, non ogni «c» o «14»
    auto const phrase = manualSearch::phraseWords (query);
    QList<QTextEdit::ExtraSelection> phrases;
    auto * doc = browser_->document ();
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
        auto select = [&] (int from, int length) {
            QTextEdit::ExtraSelection sel;
            sel.cursor = QTextCursor {doc};
            sel.cursor.setPosition (b.position () + from);
            sel.cursor.setPosition (b.position () + from + length, QTextCursor::KeepAnchor);
            sel.format.setBackground (yellow);
            sel.format.setForeground (Qt::black);
            return sel;
          };
        for (auto const& span : manualSearch::phraseSpans (text, phrase)) phrases << select (span.first, span.second);
        auto m = wordRe.globalMatch (text);
        while (m.hasNext ())
          {
            auto const mm = m.next ();
            // giapponese e cinese: una parola del testo e' lunga, la ricerca e' a carattere
            auto const cap = mm.captured ();
            bool hit = manualSearch::Index::wordMatches (cap, stems);
            if (!hit)
              for (auto c : cap)
                if (manualSearch::isCjk (c) && manualSearch::Index::wordMatches (QString {c}, stems)) {hit = true; break;}
            if (!hit) continue;
            highlights_ << select (mm.capturedStart (), mm.capturedLength ());
          }
      }
    if (!phrases.isEmpty ()) highlights_ = phrases;
    browser_->setExtraSelections (highlights_);
    highlightIndex_ = -1;
    // voce 708: in una sezione lunga la parola puo' stare sotto il bordo: si scende fino a vederla
    if (!highlights_.isEmpty ())
      {
        auto const r = browser_->cursorRect (highlights_.first ().cursor);
        int const seen = browser_->viewport ()->height ();
        if (r.bottom () > seen)
          browser_->verticalScrollBar ()->setValue (browser_->verticalScrollBar ()->value () + r.top () - seen / 3);
      }
    // le parole restano in giallo finche' non apri altro; si tolgono da sole dopo un minuto
    hlTimer_->start ();
  }

  void ManualWindow::clearHighlights ()
  {
    hlTimer_->stop ();
    highlights_.clear ();
    hlQuery_.clear ();
    highlightIndex_ = -1;
    browser_->setExtraSelections ({});
  }

  // IC8TEM-Claude (23/12, voce 708): dal cursore in avanti (o indietro), poi dall'altro capo del documento: la frase com'e'
  // scritta, o senza frase una qualsiasi delle parole. Si guarda un paragrafo alla volta e ci si ferma al primo buono
  bool ManualWindow::findWords (QStringList const& phrase, QStringList const& stems, bool backward)
  {
    auto * doc = browser_->document ();
    auto const cursor = browser_->textCursor ();
    int const from = backward ? cursor.selectionStart () : cursor.selectionEnd ();
    auto const start = doc->findBlock (from);
    auto b = start;
    for (int seen = 0; b.isValid () && seen <= doc->blockCount (); ++seen)
      {
        auto spans = manualSearch::phraseSpans (b.text (), phrase);
        if (phrase.isEmpty ())
          for (auto const& t : manualSearch::tokens (b.text ()))
            if (manualSearch::Index::wordMatches (t.word, stems)) spans << qMakePair (t.pos, t.length);
        if (backward) std::reverse (spans.begin (), spans.end ());
        for (auto const& s : spans)
          {
            int const pos = b.position () + s.first;
            // nel paragrafo di partenza, la prima volta, solo quello che sta oltre il cursore
            if (seen == 0 && (backward ? pos + s.second > from : pos < from)) continue;
            QTextCursor c {doc};
            c.setPosition (pos);
            c.setPosition (pos + s.second, QTextCursor::KeepAnchor);
            browser_->setTextCursor (c);
            browser_->ensureCursorVisible ();
            return true;
          }
        b = backward ? b.previous () : b.next ();
        if (!b.isValid ()) b = backward ? doc->lastBlock () : doc->begin ();
      }
    return false;
  }

  // ▲ e ▼: fra le parole evidenziate della pagina (quelle della ricerca, con radici e sinonimi). Voce 708: se nella riga
  // c'e' gia' un'altra ricerca, o niente e' evidenziato, le parole della riga in tutta la pagina, con le stesse regole
  // dell'elenco (accenti, apostrofi, maiuscole, frase o parole sparse)
  void ManualWindow::findInPage (bool backward)
  {
    note_->setVisible (false);
    hideResults ();   // voce 708: la tendina copriva la parola trovata
    auto const text = search_->text ().trimmed ();
    if (!highlights_.isEmpty () && (text.isEmpty () || text == hlQuery_))
      {
        auto const n = highlights_.size ();
        highlightIndex_ = backward ? (highlightIndex_ <= 0 ? n - 1 : highlightIndex_ - 1) : (highlightIndex_ + 1) % n;
        browser_->setTextCursor (highlights_[highlightIndex_].cursor);
        browser_->ensureCursorVisible ();
        return;
      }
    if (text.isEmpty ()) return;
    if (!highlights_.isEmpty ()) clearHighlights ();
    auto const phrase = manualSearch::phraseWords (text);
    // l'indice dice se la frase c'e'. Fra due celle di una tabella c'e' solo per lui: allora le parole, una alla volta
    if (index_->hasPhrase (currentDoc_, phrase) && findWords (phrase, {}, backward)) return;
    if (findWords ({}, index_->queryStems (text), backward)) return;
    note_->setText (tr ("Not found: %1").arg (text));
    note_->setVisible (true);
  }

  // --- Indietro ---------------------------------------------------------------------------------------------

  // Indietro: prima i salti fatti da un risultato (torna dove eri, anche in un altro documento), poi i collegamenti
  void ManualWindow::updateBack ()
  {
    back_->setEnabled (!jumpBack_.isEmpty () || browser_->isBackwardAvailable ());
  }

  void ManualWindow::goBack ()
  {
    hideResults ();
    if (!jumpBack_.isEmpty ())
      {
        auto const last = jumpBack_.takeLast ();
        showDoc (last.first);
        clearHighlights ();
        tree_->clearSelection ();
        // il testo si impagina a pezzi: la posizione si rimette subito e ancora un attimo dopo
        auto const pos = last.second;
        browser_->verticalScrollBar ()->setValue (pos);
        QTimer::singleShot (150, this, [this, pos] {browser_->verticalScrollBar ()->setValue (pos);});
      }
    else browser_->backward ();
    updateBack ();
  }

  // --- tastiera e mouse -------------------------------------------------------------------------------------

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
            if (search_->text ().trimmed ().isEmpty ()) return true;
            if (typing_->isActive ()) {typing_->stop (); runSearch ();}
            if (indexMs_ < 0) {openFirstWhenReady_ = true; return true;}   // si apre appena l'indice e' pronto
            if (!popup_->isVisible ()) {runSearch (); return true;}         // dopo Esc: si rivede l'elenco
            openResult (std::max (0, results_->currentRow ()));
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
    if (watched == search_ && event->type () == QEvent::FocusOut) hideResults ();
    if (event->type () == QEvent::MouseButtonPress
        && (watched == browser_->viewport () || watched == tree_->viewport () || qobject_cast<QScrollBar *> (watched)))
      hideResults ();   // un clic sul testo, sull'indice o su una barra di scorrimento chiude la tendina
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
    // voce 708: dalla pillola «Wait and Pounce» si apre il suo PDF (manual_wp-it.html -> NBMODES-manuale-wp-it.pdf)
    if (currentDoc_ > 0) lang = QFileInfo {docs_[currentDoc_].resource}.completeBaseName ().mid (7);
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
