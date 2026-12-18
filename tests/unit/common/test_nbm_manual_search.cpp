// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (18/12, voce 498): ricerca nella guida (widgets/NbmManualSearch.hpp), come «Cerca nel manuale» di YA-NEC.
#include <QElapsedTimer>
#include <QFile>
#include <QtTest>

#include "widgets/NbmManualSearch.hpp"

using namespace nbm::manualSearch;

namespace
{
  QString const kHtml = QStringLiteral (
    "<html><body><a name=\"inizio\"></a><div class=\"indice\"><ul><li><a href=\"#a\">Indice ROS</a></li></ul></div>"
    "<h1 id=\"radio\"><a name=\"radio\"></a><span class=\"header-section-number\">1</span> Radio</h1>"
    "<p>Collegare la radio col CAT.</p>"
    "<h2 id=\"ros\"><a name=\"ros\"></a><span class=\"header-section-number\">1.1</span> Il ROS dell&#39;antenna</h2>"
    "<p>Il <strong>ROS</strong> diventa arancione sopra 1,5 &amp; rosso sopra 2,0.</p>"
    "<ul><li>Potenza e ROS arrivano via CAT.</li></ul>"
    "<h2 id=\"trap\"><a name=\"trap\"></a><span class=\"header-section-number\">1.2</span> Trappole</h2>"
    "<p>Il dipolo trappolato lavora su due bande.</p>"
    "<h1 id=\"spettro\"><a name=\"spettro\"></a><span class=\"header-section-number\">2</span> La cascata</h1>"
    "<table><tr><td>Inizio</td><td>frequenza audio più bassa</td></tr></table>"
    "<p>La decodifica va oltre lo spettro, almeno fino a 4000 Hz.</p>"
    "</body></html>");
}

class TestNbmManualSearch : public QObject
{
  Q_OBJECT

private slots:
  void parsesSectionsAndPaths ()
  {
    auto const s = parseHtml (kHtml, 0);
    QCOMPARE (s.size (), 4);
    QCOMPARE (s[1].anchor, QStringLiteral ("ros"));
    QCOMPARE (s[1].title, QStringLiteral ("1.1 Il ROS dell'antenna"));
    QCOMPARE (s[1].path, QStringList {QStringLiteral ("1 Radio")});
    QVERIFY (s[1].blocks.first ().contains (QStringLiteral ("1,5 & rosso")));
    QVERIFY (s[3].path.isEmpty ());
    // le celle di una riga di tabella restano separate
    QVERIFY (s[3].blocks.contains (QStringLiteral ("Inizio frequenza audio più bassa")));
  }

  void foldsAccentsAndStems ()
  {
    QCOMPARE (fold (QStringLiteral ("Più ÀÈ")), QStringLiteral ("piu ae"));
    QCOMPARE (stem (QStringLiteral ("trappola")), stem (QStringLiteral ("trappole")));
    QCOMPARE (stem (QStringLiteral ("trappolato")), stem (QStringLiteral ("trappola")));
    QCOMPARE (stem (QStringLiteral ("ft8")), QStringLiteral ("ft8"));
  }

  void findsTitleFirstAndSynonyms ()
  {
    Index idx;
    idx.add (parseHtml (kHtml, 0));
    auto hits = idx.search (QStringLiteral ("ros"));
    QVERIFY (!hits.isEmpty ());
    QCOMPARE (idx.sections ()[hits[0].section].anchor, QStringLiteral ("ros"));
    QVERIFY (hits[0].snippet.contains (QStringLiteral ("<b>ROS</b>")));
    // sinonimo inglese
    hits = idx.search (QStringLiteral ("SWR"));
    QVERIFY (!hits.isEmpty ());
    QCOMPARE (idx.sections ()[hits[0].section].anchor, QStringLiteral ("ros"));
    // radice e prefisso di 4 lettere
    hits = idx.search (QStringLiteral ("trap"));
    QVERIFY (!hits.isEmpty ());
    QCOMPARE (idx.sections ()[hits[0].section].anchor, QStringLiteral ("trap"));
    hits = idx.search (QStringLiteral ("trappolati"));
    QVERIFY (!hits.isEmpty ());
    QCOMPARE (idx.sections ()[hits[0].section].anchor, QStringLiteral ("trap"));
    // sinonimo nel titolo: «waterfall» trova «La cascata»
    hits = idx.search (QStringLiteral ("waterfall"));
    QVERIFY (!hits.isEmpty ());
    QCOMPARE (idx.sections ()[hits[0].section].anchor, QStringLiteral ("spettro"));
  }

  // plurali e desinenze: le due forme si trovano a vicenda (rete/reti, nota/note, rig/rigs, log/logs, settings/setting)
  void stemsPluralsTogether ()
  {
    for (auto const& p : {QPair<char const *, char const *> {"rete", "reti"}, {"nota", "note"}, {"rig", "rigs"},
                          {"log", "logs"}, {"setting", "settings"}, {"key", "keys"}, {"tune", "tuning"},
                          {"modo", "mode"}, {"banda", "band"}})
      QCOMPARE (stem (fold (QString::fromLatin1 (p.first))), stem (fold (QString::fromLatin1 (p.second))));
    QVERIFY (stem (QStringLiteral ("ros")) == QStringLiteral ("ros"));
  }

  // una parola che e' una radice del manuale non si allunga in parole diverse («setting» non trova «settori»)
  void exactStemDoesNotExpand ()
  {
    Index idx;
    idx.add (parseHtml (QStringLiteral (
      "<body><h1 id=\"a\">Impostazioni</h1><p>Le settings e il setting della radio.</p>"
      "<h1 id=\"b\">Settori</h1><p>I settori del cielo e la settimana.</p></body>"), 0));
    auto hits = idx.search (QStringLiteral ("setting"));
    QCOMPARE (hits.size (), 1);
    QCOMPARE (idx.sections ()[hits[0].section].anchor, QStringLiteral ("a"));
    // una parola incompleta si allunga: «settim» trova «settimana»
    hits = idx.search (QStringLiteral ("settim"));
    QCOMPARE (hits.size (), 1);
    QCOMPARE (idx.sections ()[hits[0].section].anchor, QStringLiteral ("b"));
    // due lettere: «se» non deve far esplodere niente
    QVERIFY (idx.search (QStringLiteral ("se")).size () <= 2);
  }

  // la sezione con TUTTE le parole sta sopra anche se un'altra ha una parola rara con punteggio piu' alto
  void allWordsBeatRareSingleWord ()
  {
    QString html = QStringLiteral ("<body>");
    html += QStringLiteral ("<h1 id=\"rara\">Zzrare zzrare zzrare</h1><p>zzrare zzrare zzrare zzrare</p>");
    html += QStringLiteral ("<h1 id=\"entrambe\">Altro</h1><p>alfa zzrare nel mezzo di un testo piuttosto lungo che parla di cose.</p>");
    for (int i = 0; i < 30; ++i) html += QStringLiteral ("<h2 id=\"x%1\">Alfa %1</h2><p>alfa alfa</p>").arg (i);
    html += QStringLiteral ("</body>");
    Index idx;
    idx.add (parseHtml (html, 0));
    auto const hits = idx.search (QStringLiteral ("alfa zzrare"));
    QVERIFY (hits.size () >= 2);
    QCOMPARE (idx.sections ()[hits[0].section].anchor, QStringLiteral ("entrambe"));
    QCOMPARE (hits[0].matched, 2);
    // la sezione di sola parola rara c'e' ma sta sotto
    bool seenRare = false;
    for (auto const& h : hits) if (idx.sections ()[h.section].anchor == QLatin1String {"rara"}) seenRare = true;
    QVERIFY (seenRare);
  }

  // parole vuote: «come cambio la frequenza» trova la sezione della frequenza prima di quelle con «come» e «la»
  void stopWordsDoNotCount ()
  {
    Index idx;
    idx.add (parseHtml (QStringLiteral (
      "<body><h1 id=\"f\">La frequenza</h1><p>Si cambia con la rotella.</p>"
      "<h1 id=\"g\">Come fare la cosa</h1><p>Come si fa la cosa che la riguarda, come la prima volta, la seconda.</p></body>"), 0));
    auto const hits = idx.search (QStringLiteral ("come cambio la frequenza"));
    QVERIFY (!hits.isEmpty ());
    QCOMPARE (idx.sections ()[hits[0].section].anchor, QStringLiteral ("f"));
    // da sola una parola vuota si cerca lo stesso
    QVERIFY (!idx.search (QStringLiteral ("la")).isEmpty ());
  }

  // giapponese e cinese: ogni carattere e' una parola, una parte di frase si trova
  void cjkSearch ()
  {
    Index idx;
    idx.add (parseHtml (QString::fromUtf8 (
      "<body><h1 id=\"a\">表示の設定</h1><p>どの表示でも同じコマンドが使えます。</p>"
      "<h1 id=\"b\">ログ</h1><p>各QSOの記録です。</p></body>"), 0));
    auto hits = idx.search (QString::fromUtf8 ("表示"));
    QVERIFY (!hits.isEmpty ());
    QCOMPARE (idx.sections ()[hits[0].section].anchor, QStringLiteral ("a"));
    hits = idx.search (QString::fromUtf8 ("コマンド"));
    QVERIFY (!hits.isEmpty ());
    // il segno dei kana non si perde: «と» e «ど» sono parole diverse
    QVERIFY (fold (QString::fromUtf8 ("ど")) == QString::fromUtf8 ("ど"));
  }

  // il titolo «Indice» di pandoc html5 non e' una sezione; le didascalie delle figure si trovano
  void tocTitleAndCaptions ()
  {
    auto const s = parseHtml (QStringLiteral (
      "<body><nav id=\"TOC\"><h2 id=\"toc-title\">Indice</h2><ul><li>x</li></ul></nav>"
      "<h1 id=\"a\">Uno</h1><p>testo</p><div class=\"figcaption\">Schermata della finestra pronta</div></body>"), 0);
    QCOMPARE (s.size (), 1);
    QCOMPARE (s[0].anchor, QStringLiteral ("a"));
    Index idx;
    idx.add (s);
    QVERIFY (!idx.search (QStringLiteral ("pronta")).isEmpty ());
  }

  // query strane: una lettera, cifre, segni, tag HTML nel testo cercato
  void oddQueries ()
  {
    Index idx;
    idx.add (parseHtml (kHtml, 0));
    for (auto const q : {"a", "8", "4000", "!!!", "<b>ros</b>", "ft8", "  ros  "})
      (void) idx.search (QString::fromLatin1 (q));
    auto const hits = idx.search (QStringLiteral ("4000"));
    QVERIFY (!hits.isEmpty ());
    QVERIFY (hits[0].snippet.contains (QStringLiteral ("<b>4000</b>")));
  }

  void allWordsComeFirst ()
  {
    Index idx;
    idx.add (parseHtml (kHtml, 0));
    // «cat» c'è in due sezioni (radio e ROS), «ros» solo in quella del ROS: sopra la sezione che le ha tutte e due
    auto const hits = idx.search (QStringLiteral ("cat ros"));
    QVERIFY (hits.size () >= 2);
    QCOMPARE (idx.sections ()[hits[0].section].anchor, QStringLiteral ("ros"));
    QCOMPARE (hits[0].matched, 2);
  }

  void emptyAndUnknown ()
  {
    Index idx;
    QVERIFY (idx.search (QStringLiteral ("ros")).isEmpty ());
    idx.add (parseHtml (kHtml, 0));
    QVERIFY (idx.search (QString {}).isEmpty ());
    QVERIFY (idx.search (QStringLiteral ("   ")).isEmpty ());
    QVERIFY (idx.search (QStringLiteral ("zzzqqq")).isEmpty ());
    // il sommario non è una sezione: «Indice» non trova il sommario
    for (auto const& s : idx.sections ()) QVERIFY (!s.title.contains (QStringLiteral ("Indice ROS")));
  }

  void snippetIsEscaped ()
  {
    Index idx;
    idx.add (parseHtml (kHtml, 0));
    auto const hits = idx.search (QStringLiteral ("arancione"));
    QVERIFY (!hits.isEmpty ());
    QVERIFY (hits[0].snippet.contains (QStringLiteral ("&amp;")));
    QVERIFY (hits[0].snippet.contains (QStringLiteral ("<b>arancione</b>")));
  }

  // il manuale vero: indice in poco tempo e risultati giusti per le ricerche tipiche
  void realManual ()
  {
    QFile f {QStringLiteral (NBM_SOURCE_DIR "/manual/manual_it.html")};
    if (!f.open (QIODevice::ReadOnly)) QSKIP ("manual_it.html non trovato");
    auto const html = QString::fromUtf8 (f.readAll ());
    QElapsedTimer t;
    t.start ();
    Index idx;
    idx.add (parseHtml (html, 0));
    auto const buildMs = t.elapsed ();
    qInfo () << "sezioni" << idx.size () << "indice in" << buildMs << "ms";
    QVERIFY (idx.size () > 300);
    t.restart ();
    auto hits = idx.search (QStringLiteral ("orologio"));
    qInfo () << "ricerca in" << t.elapsed () << "ms";
    QVERIFY (hits.size () >= 3);
    // un titolo che contiene la parola sta fra i primi risultati
    bool found = false;
    for (int i = 0; i < std::min (5, int (hits.size ())); ++i)
      found = found || fold (idx.sections ()[hits[i].section].title).contains (QStringLiteral ("orologio"));
    QVERIFY (found);
    // sinonimo inglese: «waterfall» trova le sezioni sulla cascata
    QVERIFY (idx.search (QStringLiteral ("waterfall")).size () >= 3);
    // tutte le parole: la sezione che le ha tutte e due sta sopra
    hits = idx.search (QStringLiteral ("profilo sottoprofili"));
    QVERIFY (!hits.isEmpty ());
    QCOMPARE (hits[0].matched, 2);
    // le due parole sono sinonimi del gruppo «profilo»: la prima sezione parla di profili
    auto const& top = idx.sections ()[hits[0].section];
    QVERIFY (fold (top.title + top.blocks.join (QLatin1Char {' '})).contains (QStringLiteral ("profil")));
  }
};

QTEST_GUILESS_MAIN (TestNbmManualSearch)
#include "test_nbm_manual_search.moc"
