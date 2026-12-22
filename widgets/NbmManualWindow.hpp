// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (6/12, IC8TEM: «il manuale ... lo compili come un file PDF visionabile dentro il programma.
// se vuoi, come fa mshv, puoi aprire una finestra diversa»): finestra separata del manuale NBMODES.
// Qt 5 non ha un lettore PDF senza QtWebEngine (troppo pesante per i PC con Windows 7 e 4 GB), quindi
// la finestra mostra lo stesso manuale in HTML (QTextBrowser) e il pulsante «Apri il PDF» apre la versione PDF col
// lettore del sistema, per stamparla o salvarla.
// HTML e PDF stanno dentro l'eseguibile (manual/nbm_manual.qrc): si trovano sempre, senza file in piu'.
// Sorgente: manual/manuale-<lingua>.md, rigenerati con manual/build-manual.sh.
//
// IC8TEM-Claude (18/12, voce 498, IC8TEM: «mi aspetto una finestra di guida, che diviene un popup che non blocchi l'uso
// del programma, nello stile uguale a come la ha ya-nec, peraltro con la ricerca dei file ... ed in alto alla finestra
// di popup metti anche la riga di ricerca»): la finestra diventa la guida come in YA-NEC:
//  - non modale: il programma resta usabile mentre e' aperta (una sola alla volta, sopra la finestra principale);
//  - in alto la riga «Cerca nel manuale (Ctrl+F)»: mentre scrivi si apre la tendina dei risultati (in grigio dove sta
//    il paragrafo, il titolo, un pezzo di testo con le parole in grassetto); Invio apre il primo paragrafo, le frecce
//    scelgono, Esc chiude; il clic su un risultato apre il documento a quel titolo con le parole evidenziate;
//  - la ricerca guarda in tutti i documenti della guida (manuale e manuale del Wait and Pounce) e nelle voci dei menu
//    (con il percorso ☰ › ...: il clic dice dove sta la voce, non la esegue); il motore e' widgets/NbmManualSearch.hpp;
//  - sotto: le pillole dei documenti, l'indice a sinistra e il testo a destra, Indietro e Apri il PDF.
// Il testo del manuale si carica nel thread della finestra (qualche centinaio di ms); l'indice di ricerca si fa in un
// thread a parte la prima volta e poi resta in memoria per le aperture seguenti.
#ifndef NBM_MANUAL_WINDOW_HPP
#define NBM_MANUAL_WINDOW_HPP

#include <QPair>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QTextEdit>
#include <QVector>
#include <QWidget>

#include <memory>

class QAction;
class QButtonGroup;
class QFrame;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QTextBrowser;
class QTimer;
class QTreeWidget;

namespace nbm
{
  namespace manualSearch {class Index;}

  class ManualWindow : public QWidget
  {
    Q_OBJECT

  public:
    // language: codice della lingua dell'interfaccia ("it_IT", "de", "" = sistema)
    explicit ManualWindow (QString const& language, QWidget * parent = nullptr);
    ~ManualWindow () override;

    // lingua del manuale da mostrare: quella chiesta se c'e', altrimenti inglese, poi italiano
    static QString manualLanguage (QString const& language);

    // porta il cursore nella riga di ricerca (Ctrl+F, e all'apertura)
    void focusSearch ();

  protected:
    bool eventFilter (QObject * watched, QEvent * event) override;
    void resizeEvent (QResizeEvent * event) override;
    void showEvent (QShowEvent * event) override;

  private:
    struct Doc
    {
      QString name;        // «Manuale», «Wait and Pounce»
      QString resource;    // :/manual/manual_it.html
    };
    struct MenuEntry
    {
      QPointer<QAction> action;
      QStringList path;    // «File», «Impostazioni…»
    };
    // cosa apre ogni riga della tendina: una voce di menu (menu >= 0) o una sezione (section >= 0)
    struct Row {int menu {-1}; int section {-1};};

    void buildIndex ();
    void indexReady (std::shared_ptr<manualSearch::Index> index, qint64 ms);
    int docOfSource () const;
    void syncDocFromSource ();
    void showDoc (int doc, QString const& anchor = QString {});
    void fillTree (int doc);
    void selectInTree (int doc, QString const& anchor);
    void runSearch ();
    void placeResults ();
    void hideResults ();
    void openResult (int row);
    int firstSectionRow () const;
    void moveSelection (int step);
    void highlightSection (QString const& anchor, QStringList const& stems, QString const& query);
    bool findWords (QStringList const& phrase, QStringList const& stems, bool backward);
    void clearHighlights ();
    void findInPage (bool backward);
    void collectMenus ();
    void updateBack ();
    void goBack ();
    void openPdf ();

    QString lang_;
    QVector<Doc> docs_;
    int currentDoc_ {-1};
    std::shared_ptr<manualSearch::Index> index_;   // fatto in un thread a parte; condiviso fra le aperture
    qint64 indexMs_ {-1};                          // -1 = non ancora pronto
    bool building_ {false};
    bool openFirstWhenReady_ {false};              // Invio premuto mentre l'indice si prepara
    bool firstShow_ {true};
    QVector<MenuEntry> menus_;
    qint64 menusCollectedAt_ {0};

    QLineEdit * search_;
    QTextBrowser * browser_;
    QTreeWidget * tree_;
    QButtonGroup * pills_;
    QPushButton * back_ {nullptr};
    QLabel * note_;
    QFrame * popup_;           // tendina dei risultati, dentro la finestra (non ruba la tastiera alla riga di ricerca)
    QListWidget * results_;
    QLabel * footer_;
    QTimer * typing_;
    QTimer * hlTimer_;
    QStringList lastStems_;
    QString lastQuery_;      // voce 708: la ricerca dell'elenco dei risultati
    QString hlQuery_;        // voce 708: la ricerca delle parole evidenziate
    QList<QTextEdit::ExtraSelection> highlights_;
    int highlightIndex_ {-1};
    QVector<Row> rows_;
    QVector<QPair<int, int>> jumpBack_;   // (documento, posizione della barra) prima di un salto da un risultato
  };
}

#endif
