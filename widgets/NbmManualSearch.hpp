// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (18/12, IC8TEM: «mi aspetto una finestra di guida, che diviene un popup che non blocchi l'uso del
// programma, nello stile uguale a come la ha ya-nec, peraltro con la ricerca dei file ... ed in alto alla finestra di
// popup metti anche la riga di ricerca»): motore della ricerca nella guida, come la «Cerca nel manuale» di YA-NEC.
//
//  - i documenti sono gli HTML del manuale (manual_<lingua>.html, manual_wp-<lingua>.html) fatti da pandoc: si leggono
//    per titoli (h1-h4 con id) e ogni titolo col suo testo, fino al titolo dopo, e' una «sezione» da trovare;
//  - le parole si confrontano senza maiuscole e senza accenti, ridotte alla radice (poche desinenze italiane e inglesi
//    e la vocale finale: «trappola», «trappole», «trappolato» si trovano a vicenda); basta l'inizio di una parola di
//    almeno 4 lettere; sinonimi radioamatoriali (ROS e SWR, cascata e waterfall, nominativo e callsign...);
//  - punteggio BM25 (S. E. Robertson, K. Sparck Jones, 1976; sistema Okapi, anni '90): una parola pesa di piu' se e'
//    rara fra le sezioni e se compare piu' volte, con un tetto per le sezioni lunghe; le parole del titolo contano il
//    triplo e le sezioni che hanno tutte le parole cercate stanno sopra;
//  - tutto in memoria, senza rete: l'indice si fa alla prima ricerca.
// Solo intestazione e senza QObject, per i test (tests/unit/common/test_nbm_manual_search.cpp).
#ifndef NBM_MANUAL_SEARCH_HPP
#define NBM_MANUAL_SEARCH_HPP

#include <QChar>
#include <QPair>
#include <QtGlobal>
#include <QHash>
#include <QRegularExpression>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVector>

#include <algorithm>
#include <cmath>

namespace nbm
{
  namespace manualSearch
  {
    // una sezione del manuale: titolo, ancora (id del titolo), percorso dei titoli sopra e testo
    struct Section
    {
      int doc {0};                // indice del documento (0 = manuale, 1 = W&P...)
      int level {1};              // livello del titolo (1-4)
      QString anchor;             // id del titolo, per scrollToAnchor
      QString title;              // «28.2 ROS: da che lato sta»
      QStringList path;           // titoli sopra: «Che cos'è NBMODES», «Requisiti di sistema»
      QStringList blocks;         // paragrafi, voci d'elenco, righe di tabella (testo semplice)
    };

    // testo semplice di un pezzo di HTML di pandoc: tag tolti (al loro posto uno spazio, cosi' le celle di una riga di
    // tabella restano separate) ed entita' tradotte. Niente QTextDocument: migliaia di paragrafi, deve restare veloce
    // sui PC vecchi
    inline QString plainText (QString const& html)
    {
      // i tag in riga (grassetto, codice, collegamenti) spariscono senza lasciare spazi, cosi' «<code>FT8</code>,» resta
      // «FT8,»; gli altri (celle, a capo, elenchi) diventano uno spazio
      static QRegularExpression const inlineRe {
        QStringLiteral ("</?(?:strong|em|code|a|span|b|i|u|sup|sub|mark|abbr)\\b[^>]*>"),
        QRegularExpression::CaseInsensitiveOption};
      static QRegularExpression const tagRe {QStringLiteral ("<[^>]*>")};
      static QRegularExpression const entRe {QStringLiteral ("&(#x[0-9A-Fa-f]+|#[0-9]+|[A-Za-z]+);")};
      auto s = html;
      s.replace (inlineRe, QString {});
      s.replace (tagRe, QStringLiteral (" "));
      if (s.contains (QLatin1Char {'&'}))
        {
          QString out;
          int pos = 0;
          auto it = entRe.globalMatch (s);
          while (it.hasNext ())
            {
              auto const m = it.next ();
              out += s.mid (pos, m.capturedStart () - pos);
              auto const e = m.captured (1);
              uint code = 0;
              if (e.startsWith (QLatin1String {"#x"})) code = e.mid (2).toUInt (nullptr, 16);
              else if (e.startsWith (QLatin1Char {'#'})) code = e.mid (1).toUInt ();
              else if (e == QLatin1String {"amp"}) code = '&';
              else if (e == QLatin1String {"lt"}) code = '<';
              else if (e == QLatin1String {"gt"}) code = '>';
              else if (e == QLatin1String {"quot"}) code = '"';
              else if (e == QLatin1String {"apos"}) code = 0x27;
              else if (e == QLatin1String {"nbsp"}) code = ' ';
              if (code) out += QString::fromUcs4 (&code, 1);
              else out += m.captured ();
              pos = m.capturedEnd ();
            }
          out += s.mid (pos);
          s = out;
        }
      s.replace (QChar {0x00A0}, QLatin1Char {' '});
      return s.simplified ();
    }

    // lettere dei sistemi di scrittura senza spazi fra le parole (giapponese, cinese): ogni carattere e' una parola
    inline bool isCjk (QChar c)
    {
      auto const u = c.unicode ();
      return (u >= 0x3040 && u <= 0x30FF) || (u >= 0x3400 && u <= 0x4DBF) || (u >= 0x4E00 && u <= 0x9FFF)
        || (u >= 0xF900 && u <= 0xFAFF);
    }

    // minuscole, senza accenti (ma i segni dei kana e il resto del CJK restano com'e'), apostrofi come spazi
    inline QString fold (QString const& s)
    {
      QString out;
      out.reserve (s.size ());
      for (auto c : s)
        {
          if (c.unicode () < 0x80) {out += c.toLower (); continue;}
          if (c == QChar {0x2019} || c == QChar {0x2018}) {out += QLatin1Char {' '}; continue;}
          if (isCjk (c)) {out += c; continue;}
          auto const d = QString {c.toLower ()}.normalized (QString::NormalizationForm_D);
          for (auto k : d) if (k.category () != QChar::Mark_NonSpacing) out += k;
        }
      return out;
    }

    // parole (lettere e cifre); ogni carattere CJK e' una parola
    inline QStringList words (QString const& s)
    {
      static QRegularExpression const re {QStringLiteral ("[\\p{L}\\p{N}]+")};
      QStringList out;
      auto const f = fold (s);
      auto it = re.globalMatch (f);
      while (it.hasNext ())
        {
          auto const w = it.next ().captured ();
          bool cjk = false;
          for (auto c : w) if (isCjk (c)) {cjk = true; break;}
          if (!cjk) {out << w; continue;}
          QString cur;
          for (auto c : w)
            {
              if (isCjk (c)) {if (!cur.isEmpty ()) {out << cur; cur.clear ();} out << QString {c};}
              else cur += c;
            }
          if (!cur.isEmpty ()) out << cur;
        }
      return out;
    }

    // parole vuote (italiano e inglese): da sole non fanno trovare niente e non contano nella ricerca
    inline bool isStopWord (QString const& w)
    {
      static QSet<QString> const stop = [] {
        QSet<QString> s;
        for (auto const * x : {"il", "lo", "la", "le", "gli", "i", "un", "una", "uno", "di", "da", "in", "con", "su", "per",
                               "tra", "fra", "a", "e", "o", "ma", "come", "che", "non", "del", "della", "dei", "delle",
                               "al", "alla", "ai", "si", "se", "mi", "ti", "ci", "the", "an", "of", "to", "on", "for",
                               "and", "or", "is", "are", "how", "do", "what", "it", "my", "i", "dove", "cosa", "cos",
                               "quale", "quali", "dello", "degli", "nel", "nella", "nei", "nelle"})
          s << QString::fromLatin1 (x);
        return s;
      } ();
      return stop.contains (w);
    }

    // le parole di una ricerca: senza le parole vuote (se non resta altro, tutte)
    inline QStringList queryWords (QString const& q)
    {
      auto const all = words (q);
      QStringList keep;
      for (auto const& w : all) if (!isStopWord (w)) keep << w;
      return keep.isEmpty () ? all : keep;
    }

    // radice leggera (idea di M. F. Porter, «An algorithm for suffix stripping», 1980, molto ridotta): poche desinenze
    // italiane e inglesi (anche due di seguito: «settings» -> «setting» -> «sett»), poi la vocale finale; le parole
    // corte e i numeri restano come sono
    inline QString stem (QString w)
    {
      if (w.size () <= 3) return w;
      for (auto c : w) if (c.isDigit ()) return w;
      static char const * const suffixes[] = {
        "azioni", "azione", "zioni", "zione", "mente", "menti", "mento", "abili", "abile", "ibili", "ibile",
        "ando", "endo", "ante", "anti", "ente", "enti", "ati", "ate", "ato", "ata", "iti", "ite", "ito", "ita",
        "uti", "ute", "uto", "uta", "are", "ere", "ire", "ing", "ers", "ies", "ed", "er", "es", "s"};
      for (int pass = 0; pass < 2; ++pass)
        {
          bool cut = false;
          for (auto const * suf : suffixes)
            {
              auto const n = int (qstrlen (suf));
              int const minLeft = (n == 1 || n == 3 /* ing, are... */) ? 3 : 4;
              if (w.size () - n >= minLeft && w.endsWith (QLatin1String {suf})) {w.chop (n); cut = true; break;}
            }
          if (!cut) break;
        }
      if (w.size () >= 4 && QStringLiteral ("aeiou").contains (w.at (w.size () - 1))) w.chop (1);
      return w;
    }

    // sinonimi: ogni gruppo vale come una parola sola (radici gia' calcolate al primo uso)
    inline QVector<QStringList> const& synonymGroups ()
    {
      static QVector<QStringList> const groups = [] {
        static char const * const raw[][6] = {
          {"ros", "swr", "stazionarie", nullptr},
          {"guadagno", "gain", nullptr},
          {"potenza", "power", "watt", nullptr},
          {"cascata", "waterfall", nullptr},
          {"nominativo", "callsign", "nominativi", nullptr},
          {"locatore", "locator", "grid", "quadrato", nullptr},
          {"impostazioni", "settings", "configurazione", nullptr},
          {"decodifica", "decode", "decodifiche", "decoder", nullptr},
          {"trasmissione", "trasmettere", "transmit", nullptr},
          {"ricezione", "ricevere", "receive", nullptr},
          {"rotore", "rotator", "rotor", nullptr},
          {"aggiornamento", "update", "aggiornamenti", nullptr},
          {"orologio", "clock", nullptr},
          {"profilo", "profile", "sottoprofilo", nullptr},
          {"frequenza", "frequency", "qrg", nullptr},
          {"banda", "band", nullptr},
          {"modo", "mode", nullptr},
          {"radio", "rig", "transceiver", nullptr},
          {"audio", "scheda", "soundcard", nullptr},
          {"filtri", "filter", "filtro", "nascondi", nullptr},
          {"colori", "color", "colour", "colore", nullptr},
          {"meteor", "meteorscatter", nullptr},
          {"aereo", "aircraft", "aerei", "airplane", nullptr},
          {"cluster", "telnet", "spot", nullptr},
          {"tardiva", "late", "tardive", nullptr},
        };
        QVector<QStringList> out;
        for (auto const& g : raw)
          {
            QStringList s;
            for (auto const * w : g) {if (!w) break; s << stem (fold (QString::fromUtf8 (w)));}
            s.removeDuplicates ();
            out << s;
          }
        return out;
      } ();
      return groups;
    }

    // HTML di pandoc -> sezioni. Il sommario (<div id="TOC">) e tutto quello prima del primo titolo si saltano.
    inline QVector<Section> parseHtml (QString const& html, int doc)
    {
      QVector<Section> out;
      static QRegularExpression const headRe {
        QStringLiteral ("<h([1-4])\\b[^>]*\\bid=\"([^\"]+)\"[^>]*>(.*?)</h\\1>"),
        QRegularExpression::DotMatchesEverythingOption | QRegularExpression::CaseInsensitiveOption};
      static QRegularExpression const blockRe {
        QStringLiteral ("<(p|li|tr|pre|dt|dd)\\b[^>]*>(.*?)</\\1>"),
        QRegularExpression::DotMatchesEverythingOption | QRegularExpression::CaseInsensitiveOption};
      static QRegularExpression const numRe {QStringLiteral ("<span class=\"header-section-number\">([^<]*)</span>")};

      QStringList stack;   // titoli dei livelli 1-4
      int level = 0;
      auto it = headRe.globalMatch (html);
      int prevEnd = -1;
      QString prevTitle, prevAnchor;
      int prevLevel = 1;
      QStringList prevPath;
      auto flush = [&] (int bodyEnd) {
        if (prevEnd < 0) return;
        Section s;
        s.doc = doc;
        s.anchor = prevAnchor;
        s.level = prevLevel;
        s.title = prevTitle;
        s.path = prevPath;
        auto const body = html.mid (prevEnd, bodyEnd - prevEnd);
        // i <li> con dentro un elenco danno anche il testo dei figli: basta, il punteggio lo tiene uguale
        auto b = blockRe.globalMatch (body);
        while (b.hasNext ())
          {
            auto const t = plainText (b.next ().captured (2));
            if (!t.isEmpty ()) s.blocks << t;
          }
        // didascalie delle figure (pandoc: <div class="figcaption">)
        static QRegularExpression const capRe {QStringLiteral ("<(?:div|figcaption)\\b[^>]*figcaption[^>]*>(.*?)</(?:div|figcaption)>"),
                                               QRegularExpression::DotMatchesEverythingOption | QRegularExpression::CaseInsensitiveOption};
        auto cp = capRe.globalMatch (body);
        while (cp.hasNext ())
          {
            auto const t2 = plainText (cp.next ().captured (1));
            if (!t2.isEmpty ()) s.blocks << t2;
          }
        s.blocks.removeDuplicates ();
        out << s;
      };
      while (it.hasNext ())
        {
          auto const m = it.next ();
          auto const id = m.captured (2);
          if (id == QLatin1String {"TOC"} || id == QLatin1String {"toc-title"}) continue;
          flush (m.capturedStart ());
          level = m.captured (1).toInt ();
          auto inner = m.captured (3);
          inner.replace (numRe, QStringLiteral ("\\1 "));
          auto const title = plainText (inner);
          while (stack.size () >= level) stack.removeLast ();
          prevPath = stack;
          while (stack.size () < level - 1) stack << QString {};
          stack << title;
          prevPath.removeAll (QString {});
          prevTitle = title;
          prevAnchor = id;
          prevLevel = level;
          prevEnd = m.capturedEnd ();
        }
      // l'ultima sezione arriva fino a </body>
      auto end = html.lastIndexOf (QStringLiteral ("</body>"), -1, Qt::CaseInsensitive);
      flush (end < 0 ? html.size () : end);
      return out;
    }

    struct Hit
    {
      int section {-1};
      double score {0.};
      int matched {0};           // quante parole della ricerca ci sono
      QString snippet;           // HTML: pezzo di testo con le parole in grassetto
    };

    class Index
    {
    public:
      void add (QVector<Section> const& sections)
      {
        for (auto const& s : sections)
          {
            Doc d;
            for (auto const& w : words (s.title)) {d.title[stem (w)] += 1; d.len += 1;}
            for (auto const& b : s.blocks)
              for (auto const& w : words (b)) {d.body[stem (w)] += 1; d.len += 1;}
            QSet<QString> seen;
            for (auto k = d.title.cbegin (); k != d.title.cend (); ++k) seen << k.key ();
            for (auto k = d.body.cbegin (); k != d.body.cend (); ++k) seen << k.key ();
            for (auto const& t : seen) df_[t] += 1;
            totalLen_ += d.len;
            docs_ << d;
            sections_ << s;
          }
        vocab_ = df_.keys ();
      }

      QVector<Section> const& sections () const {return sections_;}
      int size () const {return sections_.size ();}

      // una parola cercata: radici esatte (la sua e i sinonimi) e, se la parola non e' una radice del manuale (la si sta
      // ancora scrivendo), l'inizio di parole piu' lunghe (con peso minore)
      struct Term
      {
        QStringList exact;
        QStringList prefix;
        QString stem;
        bool partial {false};
      };

      QVector<Term> terms (QString const& query) const
      {
        QVector<Term> out;
        for (auto const& w : queryWords (query))
          {
            Term t;
            t.stem = stem (w);
            t.exact << t.stem;
            for (auto const& syn : synonymGroups ()) if (syn.contains (t.stem)) t.exact += syn;
            t.exact.removeDuplicates ();
            t.partial = !df_.contains (t.stem) && t.stem.size () >= 2;
            if (t.partial)
              {
                int cap = 80;
                for (auto const& v : vocab_)
                  if (v.startsWith (t.stem) && !t.exact.contains (v)) {t.prefix << v; if (--cap == 0) break;}
              }
            out << t;
          }
        return out;
      }

      // ricerca: le migliori max sezioni, in ordine
      QVector<Hit> search (QString const& query, int max = 25) const
      {
        QVector<Hit> hits;
        auto const ts = terms (query);
        if (ts.isEmpty () || sections_.isEmpty ()) return hits;
        double const avg = double (totalLen_) / sections_.size ();
        double const k1 = 1.2, b = 0.75, N = sections_.size ();
        for (int i = 0; i < docs_.size (); ++i)
          {
            auto const& d = docs_[i];
            double score = 0.;
            int matched = 0;
            for (auto const& t : ts)
              {
                double best = 0.;
                auto consider = [&] (QString const& term, double weight) {
                  auto const tf = 3. * d.title.value (term) + d.body.value (term);
                  if (tf <= 0.) return;
                  auto const n = df_.value (term);
                  auto const idf = std::log (1. + (N - n + 0.5) / (n + 0.5));
                  best = std::max (best, weight * idf * tf * (k1 + 1.) / (tf + k1 * (1. - b + b * d.len / avg)));
                };
                for (auto const& e : t.exact) consider (e, 1.0);
                for (auto const& p : t.prefix) consider (p, 0.6);
                if (best > 0.) {score += best; ++matched;}
              }
            if (matched == 0) continue;
            Hit h;
            h.section = i;
            h.score = score;
            h.matched = matched;
            hits << h;
          }
        std::sort (hits.begin (), hits.end (), [] (Hit const& a, Hit const& b2) {
            if (a.matched != b2.matched) return a.matched > b2.matched;
            return a.score > b2.score;
          });
        if (hits.size () > max) hits.resize (max);
        auto const marks = queryStems (query);
        for (auto& h : hits) h.snippet = snippet (sections_[h.section], marks);
        return hits;
      }

      // le radici che una ricerca accende, per evidenziare nel testo: quelle esatte e i sinonimi; l'inizio di parola
      // (parola ancora incompleta) e' segnato con «*» in fondo
      QStringList queryStems (QString const& query) const
      {
        QStringList out;
        for (auto const& t : terms (query))
          {
            out += t.exact;
            if (t.partial) out << t.stem + QLatin1Char {'*'};
          }
        out.removeDuplicates ();
        return out;
      }

      // una parola del testo e' una di quelle cercate?
      static bool wordMatches (QString const& word, QStringList const& stems)
      {
        auto const st = stem (fold (word));
        for (auto const& s : stems)
          {
            if (s.endsWith (QLatin1Char {'*'})) {if (st.startsWith (s.left (s.size () - 1))) return true;}
            else if (st == s) return true;
          }
        return false;
      }

    private:
      struct Doc
      {
        QHash<QString, int> title;
        QHash<QString, int> body;
        int len {0};
      };

      // il blocco con piu' parole cercate, tagliato attorno alla prima, con le parole in grassetto
      static QString snippet (Section const& s, QStringList const& flat)
      {
        int bestBlock = -1, bestCount = 0;
        for (int i = 0; i < s.blocks.size (); ++i)
          {
            int count = 0;
            for (auto const& w : words (s.blocks[i])) if (wordMatches (w, flat)) ++count;
            if (count > bestCount) {bestCount = count; bestBlock = i;}
          }
        auto const text = bestBlock < 0 ? (s.blocks.isEmpty () ? QString {} : s.blocks.first ()) : s.blocks[bestBlock];
        // posizione della prima parola trovata, per partire un po' prima
        static QRegularExpression const re {QStringLiteral ("[\\p{L}\\p{N}]+")};
        int first = -1;
        auto it = re.globalMatch (text);
        QVector<QPair<int, int>> marks;
        while (it.hasNext ())
          {
            auto const m = it.next ();
            if (wordMatches (m.captured (), flat))
              {
                if (first < 0) first = m.capturedStart ();
                marks << qMakePair (m.capturedStart (), m.capturedLength ());
              }
          }
        int const maxLen = 180;
        int start = first < 0 ? 0 : std::max (0, first - 50);
        if (start > 0)
          {
            auto const sp = text.indexOf (QLatin1Char {' '}, start);
            if (sp >= 0 && sp < first) start = sp + 1;
          }
        int const end = std::min (int (text.size ()), start + maxLen);
        QString out;
        if (start > 0) out += QStringLiteral ("…");
        int pos = start;
        for (auto const& mk : marks)
          {
            if (mk.first < start) continue;
            if (mk.first + mk.second > end) break;
            out += text.mid (pos, mk.first - pos).toHtmlEscaped ();
            out += QStringLiteral ("<b>") + text.mid (mk.first, mk.second).toHtmlEscaped () + QStringLiteral ("</b>");
            pos = mk.first + mk.second;
          }
        out += text.mid (pos, end - pos).toHtmlEscaped ();
        if (end < text.size ()) out += QStringLiteral ("…");
        return out;
      }

      QVector<Section> sections_;
      QVector<Doc> docs_;
      QHash<QString, int> df_;
      QStringList vocab_;
      qint64 totalLen_ {0};
    };
  }
}

#endif
