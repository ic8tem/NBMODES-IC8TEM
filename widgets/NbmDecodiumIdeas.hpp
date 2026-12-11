// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voci 230-237 (11/12, IC8TEM: «235 236 237 233 234 232 231 230, procedi»): idee prese da Decodium 4.0
// Core Shannon di IU8LMC (github.com/iu8lmc/Decodium-4.0-Core-Shannon, GPLv3). Dallo studio memoria/studio-decodium.md.
// Si e' presa l'idea; il codice e' scritto da zero per NBMODES (Qt5, Windows 7, PC vecchi).
//
// Qui solo la logica pura, senza finestre ne' radio, provata da tests/unit/common/test_nbm_decodium.cpp:
//  - alccal   (230) taratura automatica dell'ALC col Tune: un passo di Vol TX per lettura dell'ALC;
//  - rxclip   (231) avviso di ingresso audio saturo (il livello RX automatico riusa nbm::tciagc della voce 91);
//  - search   (233) ricerca nelle impostazioni: testo normalizzato, tutte le parole, punteggio;
//  - history  (234) righe di ALL.TXT: lettura, banda, filtro;
//  - dxcal    (235) calendario DXpedition (DXCAL di KK7DS dagli annunci NG3K, formato iCalendar);
//  - udpx     (236) destinatari UDP in piu': «indirizzo:porta», solo indirizzi numerici o localhost;
//  - weakrr73 (237) RR73 ripetuto quando il corrispondente e' debole.
#pragma once

#include <QDate>
#include <QDateTime>
#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <QVector>
#include <QtGlobal>

#include <algorithm>
#include <cmath>

namespace nbm
{
  namespace alccal
  {
    // Vol TX = attenuazione in decimi di dB (0 = pilotaggio massimo, 450 = -45 dB), come ui->outAttenuation.
    // L'ALC arriva da Hamlib in permille (0-1000); 0 = la radio non mostra ALC (sotto la soglia o non letto).
    struct Params
    {
      int targetPct {20};        // ALC voluto (%): appena visibile, sotto il 30 % che fa scattare «abbassa Vol TX» (R4)
      int tolerancePct {5};      // dentro target ± tolleranza: a posto
      int stableReadings {2};    // letture di fila dentro la fascia per dire «tarato»
      int upStepNoAlc {10};      // ALC a zero: si alza il pilotaggio di 1 dB per lettura
      int maxStep {20};          // mai piu' di 2 dB per lettura
      int minAtt {0};
      int maxAtt {450};
      int timeoutMs {25000};     // il Tune non resta acceso piu' di cosi'
      int noAlcMs {8000};        // nessuna lettura in TX entro questo tempo: la radio non manda i livelli
      int maxRaiseNoAlc {120};   // ALC sempre a zero: al massimo 12 dB di pilotaggio in piu' di quello di partenza
                                 // (0 vuol dire anche «non letto»: senza questo limite si andrebbe al massimo)
    };

    enum class Result
    {
      Running,      // continua (newAtt puo' essere cambiato)
      Done,         // ALC nella fascia per stableReadings letture
      MaxDrive,     // Vol TX al massimo ma ALC ancora sotto: alzare il guadagno USB/ACC della radio
      MinDrive,     // Vol TX al minimo ma ALC ancora sopra: abbassare il guadagno USB/ACC della radio
      Timeout,
      NoAlc,        // la radio non manda l'ALC via CAT
    };

    struct State
    {
      bool active {false};
      qint64 startMs {0};
      int readings {0};        // letture dell'ALC ricevute in TX
      int inBand {0};          // letture di fila dentro la fascia
      int lastAlcPct {-1};
      int startAtt {-1};       // Vol TX alla prima lettura
      bool seenAlc {false};    // almeno una lettura dell'ALC sopra zero
    };

    inline void start (State & s, qint64 nowMs) {s = State {}; s.active = true; s.startMs = nowMs;}

    // IC8TEM-Claude (11/12, revisione 1.9.0): si puo' partire? Controllato prima del popup e DI NUOVO dopo il «Si'»
    // (il popup fa girare gli eventi: una Reply UDP puo' aver acceso Abilita TX e fatto partire la TX, che il Tune
    // avrebbe troncato). Con --test-mode mai: la configurazione di prova ha il PTT della radio vera.
    enum class CanStart {Yes, TestMode, Offline, Busy, WrongMode};

    inline CanStart canStart (bool testMode, bool radioOnline, bool txBusy, bool wrongMode)
    {
      if (testMode) return CanStart::TestMode;
      if (!radioOnline) return CanStart::Offline;
      if (txBusy) return CanStart::Busy;
      if (wrongMode) return CanStart::WrongMode;
      return CanStart::Yes;
    }

    // nessuna lettura nuova: controlla solo i tempi
    inline Result tick (State const& s, Params const& p, qint64 nowMs)
    {
      if (!s.active) return Result::Done;
      // revisione: gia' nella fascia almeno una volta (contatori della radio fermi, la seconda lettura non arriva) = fatto
      if (nowMs - s.startMs > p.timeoutMs) return s.inBand > 0 ? Result::Done : Result::Timeout;
      if (s.readings == 0 && nowMs - s.startMs > p.noAlcMs) return Result::NoAlc;
      return Result::Running;
    }

    // una lettura dell'ALC durante il Tune (alcPermille 0-1000); att = Vol TX attuale. Mette in *newAtt il valore da usare.
    inline Result step (State & s, Params const& p, int alcPermille, int att, int * newAtt, qint64 nowMs)
    {
      *newAtt = att;
      auto const t = tick (s, p, nowMs);
      if (t != Result::Running) return t;
      ++s.readings;
      int const alc = qBound (0, (alcPermille + 5) / 10, 100);
      s.lastAlcPct = alc;
      int const lo = std::min (p.minAtt, p.maxAtt);
      int const hi = std::max (p.minAtt, p.maxAtt);
      att = qBound (lo, att, hi);
      if (s.startAtt < 0) s.startAtt = att;
      if (alc > 0) s.seenAlc = true;
      int const err = alc - p.targetPct;   // positivo: ALC troppo alto, serve piu' attenuazione
      if (alc > 0 && std::abs (err) <= p.tolerancePct)
        {
          if (++s.inBand >= std::max (1, p.stableReadings)) return Result::Done;
          return Result::Running;
        }
      s.inBand = 0;
      int delta;
      if (alc == 0) delta = -std::abs (p.upStepNoAlc);                       // nessun ALC: piu' pilotaggio
      else delta = qBound (-p.maxStep, err * 2, p.maxStep);                    // 1 % di ALC = 0,2 dB
      if (delta == 0) delta = err > 0 ? 1 : -1;
      int const next = qBound (lo, att + delta, hi);
      if (!s.seenAlc && s.startAtt - next > p.maxRaiseNoAlc) return Result::NoAlc;   // nessun ALC: si smette
      if (next == att)   // fermo sul limite
        {
          // revisione: al massimo senza aver mai visto l'ALC = la radio non lo manda (si rimette Vol TX com'era,
          // mai lasciare il pilotaggio al massimo «tarato» su letture a zero)
          if (delta < 0 && !s.seenAlc) return Result::NoAlc;
          return delta < 0 ? Result::MaxDrive : Result::MinDrive;
        }
      *newAtt = next;
      return Result::Running;
    }
  }

  namespace rxclip
  {
    // campioni dell'ingresso (prima del Vol RX) a fondo scala in un periodo di sola ricezione
    struct Params
    {
      int minClipped {40};          // sotto: qualche picco isolato, niente avviso
      qint64 repeatMs {300000};     // al massimo un avviso ogni 5 minuti
    };

    struct State
    {
      qint64 lastWarnMs {-1};
    };

    inline bool clippedSample (qint16 v) {return v >= 32700 || v <= -32700;}

    // fine periodo: true = avvisare l'operatore
    inline bool endPeriod (State & s, Params const& p, int clipped, bool transmitted, qint64 nowMs)
    {
      if (transmitted || clipped < p.minClipped) return false;
      if (s.lastWarnMs >= 0 && nowMs - s.lastWarnMs < p.repeatMs) return false;
      s.lastWarnMs = nowMs;
      return true;
    }
  }

  namespace prio
  {
    // 232 priorita' dei processi.
    // IC8TEM-Claude (11/12, revisione 1.9.0): con 2 core o meno la decodifica FT8 a piu' thread occupa tutti i core
    // per secondi; i decoder sopra il normale lasciavano senza CPU i processi a priorita' normale (OmniRig, JTAlert):
    // PTT in ritardo o CAT in timeout. Li' i decoder restano normali e sale solo NBMODES (finestra e audio).
    enum class Level {Below, Normal, Above};

    inline Level mainProcess (bool on) {return on ? Level::Above : Level::Normal;}
    inline Level decoders (bool on, int idealThreads) {return on && idealThreads > 2 ? Level::Above : Level::Normal;}
    inline Level latePhase (bool on) {return on ? Level::Below : Level::Normal;}
  }

  namespace search
  {
    // minuscole, senza accenti, senza «&» delle scorciatoie, senza tag html e senza punteggiatura ai bordi
    inline QString normalize (QString text)
    {
      static QRegularExpression const tags {QStringLiteral ("<[^>]*>")};
      text.remove (tags);
      text.replace (QStringLiteral ("&amp;"), QStringLiteral ("&"));
      text.replace (QStringLiteral ("&&"), QStringLiteral ("\x01"));
      text.remove (QLatin1Char ('&'));
      text.replace (QChar {0x01}, QLatin1Char ('&'));
      QString out;
      out.reserve (text.size ());
      for (QChar c : text.normalized (QString::NormalizationForm_D))
        {
          if (c.category () == QChar::Mark_NonSpacing) continue;
          out += c.isLetterOrNumber () ? c.toLower () : QChar {' '};
        }
      return out.simplified ();
    }

    // punteggio: 0 = non trovato. Tutte le parole cercate devono esserci (anche a meta' parola);
    // piu' punti a chi comincia con la prima parola e alle parole intere.
    inline int score (QString const& queryNormalized, QString const& textNormalized)
    {
      auto const words = queryNormalized.split (QLatin1Char (' '), Qt::SkipEmptyParts);
      if (words.isEmpty () || textNormalized.isEmpty ()) return 0;
      int sc = 1;
      for (auto const& w : words)
        {
          int const at = textNormalized.indexOf (w);
          if (at < 0) return 0;
          bool const wordStart = at == 0 || textNormalized.at (at - 1) == QLatin1Char (' ');
          int const end = at + w.size ();
          bool const wordEnd = end == textNormalized.size () || textNormalized.at (end) == QLatin1Char (' ');
          sc += wordStart ? (wordEnd ? 6 : 4) : 1;
        }
      if (textNormalized.startsWith (words.first ())) sc += 5;
      sc += std::max (0, 3 - int (textNormalized.size () / 40));   // testi corti prima
      return sc;
    }
  }

  namespace history
  {
    struct Line
    {
      QDateTime utc;
      double mhz {0.};
      bool tx {false};
      QString mode;
      int snr {0};
      double dt {0.};
      int hz {0};
      QString message;
      bool valid {false};
    };

    // «261211_123045    14.074 Rx FT8    -12  0.3 1234 CQ IC8TEM JN70» (formato di write_all); anche le vecchie
    // righe con l'ora a 4 cifre («261211_1230»). Le righe di altri formati (Echo, WSPR) non valgono.
    inline Line parse (QString const& raw)
    {
      static QRegularExpression const re {
        QStringLiteral ("^(\\d{6})_(\\d{4}|\\d{6})\\s+(\\d+\\.\\d+)\\s+(Rx|Tx)\\s+(\\S+)\\s+(-?\\d+)\\s+(-?\\d+\\.\\d+)\\s+(\\d+)\\s+(.*)$")};
      Line l;
      auto const m = re.match (raw);
      if (!m.hasMatch ()) return l;
      auto const d = QDate::fromString (QStringLiteral ("20") + m.captured (1), QStringLiteral ("yyyyMMdd"));
      auto const hm = m.captured (2);
      int const hh = hm.left (2).toInt (), mm = hm.mid (2, 2).toInt (), ss = hm.size () == 6 ? hm.mid (4, 2).toInt () : 0;
      if (!d.isValid () || hh > 23 || mm > 59 || ss > 59) return l;
      l.utc = QDateTime {d, QTime {hh, mm, ss}, Qt::UTC};
      l.mhz = m.captured (3).toDouble ();
      l.tx = m.captured (4) == QLatin1String ("Tx");
      l.mode = m.captured (5);
      l.snr = m.captured (6).toInt ();
      l.dt = m.captured (7).toDouble ();
      l.hz = m.captured (8).toInt ();
      l.message = m.captured (9).simplified ();
      l.valid = true;
      return l;
    }

    // banda (come nelle linguette: «20m», «2m», «70cm»...) da MHz; vuota se fuori dalle bande radioamatoriali note
    inline QString band (double mhz)
    {
      struct B {double lo, hi; char const * name;};
      static B const bands[] = {
        {0.1357, 0.1378, "2200m"}, {0.472, 0.479, "630m"}, {1.8, 2.0, "160m"}, {3.5, 4.0, "80m"}, {5.06, 5.45, "60m"},
        {7.0, 7.3, "40m"}, {10.1, 10.15, "30m"}, {14.0, 14.35, "20m"}, {18.068, 18.168, "17m"}, {21.0, 21.45, "15m"},
        {24.89, 24.99, "12m"}, {28.0, 29.7, "10m"}, {40.0, 45.0, "8m"}, {50.0, 54.0, "6m"}, {70.0, 71.0, "4m"},
        {144.0, 148.0, "2m"}, {222.0, 225.0, "1.25m"}, {420.0, 450.0, "70cm"}, {902.0, 928.0, "33cm"},
        {1240.0, 1300.0, "23cm"}, {2300.0, 2450.0, "13cm"}, {3300.0, 3500.0, "9cm"}, {5650.0, 5925.0, "6cm"},
        {10000.0, 10500.0, "3cm"}};
      for (auto const& b : bands)
        if (mhz >= b.lo && mhz <= b.hi) return QString::fromLatin1 (b.name);
      return {};
    }

    struct Filter
    {
      QString text;          // nominativo o parte del messaggio (vuoto = tutto), maiuscole/minuscole uguali
      QString band;          // vuoto = tutte
      QString mode;          // vuoto = tutti (confronto sull'inizio: «Q65» vale per «Q65-60A»)
      QDate from, to;        // date UTC comprese; non valide = senza limite
      bool rxOnly {false};
    };

    // prova veloce prima della lettura completa (le righe sono decine di migliaia)
    inline bool quickReject (Filter const& f, QString const& raw)
    {
      return !f.text.isEmpty () && !raw.contains (f.text, Qt::CaseInsensitive);
    }

    inline bool accept (Filter const& f, Line const& l)
    {
      if (!l.valid) return false;
      if (f.rxOnly && l.tx) return false;
      if (!f.text.isEmpty ())
        {
          // un nominativo deve essere una parola intera del messaggio (IC8TEM non trova IC8TEMA), tolti < > e /P
          bool found = false;
          auto const needle = f.text.trimmed ().toUpper ();
          if (needle.contains (QLatin1Char (' '))) found = l.message.toUpper ().contains (needle);
          else
            for (auto w : l.message.toUpper ().split (QLatin1Char (' '), Qt::SkipEmptyParts))
              {
                w.remove (QLatin1Char ('<')).remove (QLatin1Char ('>'));
                if (w == needle || w.startsWith (needle + QLatin1Char ('/')) || w.endsWith (QLatin1Char ('/') + needle))
                  {found = true; break;}
              }
          if (!found) return false;
        }
      if (!f.band.isEmpty () && band (l.mhz) != f.band) return false;
      if (!f.mode.isEmpty () && !l.mode.startsWith (f.mode, Qt::CaseInsensitive)) return false;
      auto const d = l.utc.date ();
      if (f.from.isValid () && d < f.from) return false;
      if (f.to.isValid () && d > f.to) return false;
      return true;
    }
  }

  namespace dxcal
  {
    // IC8TEM-Claude (11/12, revisione 1.9.0): limite del file, anche DURANTE lo scaricamento (prima si guardava solo
    // alla fine, con tutto il corpo gia' in memoria: un server o un redirect sbagliato potevano riempire la RAM)
    constexpr qint64 kMaxBytes {2000000};
    inline bool tooBig (qint64 bytes) {return bytes > kMaxBytes;}

    struct Event
    {
      QString title;      // «Uganda (5X7W)»
      QString entity;     // «Uganda»
      QString call;       // «5X7W» (puo' essere vuoto o con piu' nominativi separati da / o ,)
      QDate start, end;   // date comprese (DXCAL: la fine annunciata vale tutta)
      QString description;
    };

    inline QString unescape (QString v)
    {
      v.replace (QStringLiteral ("\\n"), QStringLiteral ("\n")).replace (QStringLiteral ("\\N"), QStringLiteral ("\n"));
      v.replace (QStringLiteral ("\\,"), QStringLiteral (",")).replace (QStringLiteral ("\\;"), QStringLiteral (";"));
      v.replace (QStringLiteral ("\\\\"), QStringLiteral ("\\"));
      return v;
    }

    // iCalendar (righe piegate con spazio iniziale, CRLF); file troppo grandi o senza VCALENDAR: niente
    inline QVector<Event> parse (QString const& text)
    {
      QVector<Event> out;
      if (text.size () > 2000000 || !text.contains (QStringLiteral ("BEGIN:VCALENDAR"))
          || !text.contains (QStringLiteral ("END:VCALENDAR"))) return out;
      QString t = text;
      t.replace (QStringLiteral ("\r\n"), QStringLiteral ("\n")).replace (QLatin1Char ('\r'), QLatin1Char ('\n'));
      t.replace (QStringLiteral ("\n "), QString {}).replace (QStringLiteral ("\n\t"), QString {});
      Event e;
      bool in = false;
      static QRegularExpression const titleRe {QStringLiteral ("^(.*?)\\s*\\(([^()]*)\\)\\s*$")};
      static QRegularExpression const dateRe {QStringLiteral ("^(\\d{4})(\\d{2})(\\d{2})")};
      auto date = [] (QString const& v) {
          auto const m = dateRe.match (v.trimmed ());
          return m.hasMatch () ? QDate {m.captured (1).toInt (), m.captured (2).toInt (), m.captured (3).toInt ()} : QDate {};
        };
      for (auto const& line : t.split (QLatin1Char ('\n')))
        {
          if (line == QLatin1String ("BEGIN:VEVENT")) {e = Event {}; in = true; continue;}
          if (line == QLatin1String ("END:VEVENT"))
            {
              if (in && e.start.isValid () && e.end.isValid () && e.start <= e.end && !e.title.isEmpty ())
                {
                  auto const m = titleRe.match (e.title);
                  e.entity = m.hasMatch () ? m.captured (1).trimmed () : e.title;
                  e.call = m.hasMatch () ? m.captured (2).trimmed ().toUpper () : QString {};
                  out << e;
                }
              in = false;
              continue;
            }
          if (!in) continue;
          int const colon = line.indexOf (QLatin1Char (':'));
          if (colon < 0) continue;
          auto const key = line.left (colon).section (QLatin1Char (';'), 0, 0).toUpper ();
          auto const value = line.mid (colon + 1);
          if (key == QLatin1String ("SUMMARY")) e.title = unescape (value).trimmed ();
          else if (key == QLatin1String ("DESCRIPTION")) e.description = unescape (value).trimmed ();
          else if (key == QLatin1String ("DTSTART")) e.start = date (value);
          else if (key == QLatin1String ("DTEND")) e.end = date (value);
        }
      std::sort (out.begin (), out.end (), [] (Event const& a, Event const& b) {
          return a.start != b.start ? a.start < b.start : a.title < b.title;
        });
      return out;
    }

    // nominativi validi di un evento («5X7W», «TX5S/TX5N», «VP8/G3ABC, VP8PJ»): solo lettere, cifre e /, 3-15 caratteri
    inline QStringList calls (Event const& e)
    {
      QStringList out;
      static QRegularExpression const sep {QStringLiteral ("[\\s,;&+]+")};
      static QRegularExpression const ok {QStringLiteral ("^[A-Z0-9]+(/[A-Z0-9]+)*$")};
      // IC8TEM-Claude (11/12, Decodium 235, test dxcalParses): NG3K scrive «Bouvet (3Y0K/3Y0Z)» per due nominativi
      // alternativi; la barra divide solo se ogni parte e' un nominativo intero (>= 4 caratteri, cifra e lettera,
      // finale in lettera), cosi' VP8/G3ABC e W1AW/P restano interi.
      auto whole = [] (QString const& p) {
        if (p.size () < 4 || !p.back ().isLetter ()) return false;
        bool d = false, l = false;
        for (QChar ch : p) {d |= ch.isDigit (); l |= ch.isLetter ();}
        return d && l;
      };
      QStringList parts;
      for (auto const& t : e.call.split (sep, Qt::SkipEmptyParts))
        {
          auto const sub = t.toUpper ().split (QLatin1Char ('/'), Qt::SkipEmptyParts);
          bool all = sub.size () > 1;
          for (auto const& x : sub) all = all && whole (x);
          if (all) parts << sub; else parts << t;
        }
      for (auto c : parts)
        {
          c = c.toUpper ();
          if (c.size () < 3 || c.size () > 15 || !ok.match (c).hasMatch ()) continue;
          bool digit = false, letter = false;
          for (QChar ch : c) {digit |= ch.isDigit (); letter |= ch.isLetter ();}
          if (digit && letter && !out.contains (c)) out << c;
        }
      return out;
    }

    // eventi in corso oggi (UTC), con un giorno di anticipo (si comincia spesso prima dell'annuncio)
    inline QStringList activeCalls (QVector<Event> const& events, QDate today)
    {
      QStringList out;
      for (auto const& e : events)
        if (e.start.addDays (-1) <= today && today <= e.end)
          for (auto const& c : calls (e))
            if (!out.contains (c)) out << c;
      return out;
    }
  }

  namespace udpx
  {
    struct Destination
    {
      QString host;    // indirizzo numerico IPv4/IPv6 o «127.0.0.1» per localhost
      quint16 port {0};
      bool operator == (Destination const& o) const {return host == o.host && port == o.port;}
    };

    // «127.0.0.1:2238, 192.168.1.20:2237  [::1]:2239»; righe sbagliate scartate (in *bad), al massimo maxCount.
    // Nomi di host no (niente ricerca DNS che blocchi la finestra): solo numeri o localhost.
    inline QVector<Destination> parse (QString const& text, int maxCount = 3, QStringList * bad = nullptr)
    {
      QVector<Destination> out;
      static QRegularExpression const sep {QStringLiteral ("[\\s,;]+")};
      static QRegularExpression const v4 {QStringLiteral ("^(\\d{1,3})\\.(\\d{1,3})\\.(\\d{1,3})\\.(\\d{1,3}):(\\d{1,5})$")};
      static QRegularExpression const v6 {QStringLiteral ("^\\[([0-9A-Fa-f:.]+)\\]:(\\d{1,5})$")};
      static QRegularExpression const lh {QStringLiteral ("^localhost:(\\d{1,5})$"), QRegularExpression::CaseInsensitiveOption};
      for (auto const& item : text.split (sep, Qt::SkipEmptyParts))
        {
          Destination d;
          bool good = false;
          if (auto const m = v4.match (item); m.hasMatch ())
            {
              good = true;
              for (int i = 1; i <= 4; ++i) good = good && m.captured (i).toInt () <= 255;
              d.host = QStringLiteral ("%1.%2.%3.%4").arg (m.captured (1).toInt ()).arg (m.captured (2).toInt ())
                .arg (m.captured (3).toInt ()).arg (m.captured (4).toInt ());
              d.port = quint16 (qBound (0, m.captured (5).toInt (), 65535));
              good = good && m.captured (5).toInt () >= 1 && m.captured (5).toInt () <= 65535;
              // revisione: 0.x.x.x, broadcast (.255) e multicast (224 e oltre) non sono un programma che ascolta
              int const o1 = m.captured (1).toInt (), o4 = m.captured (4).toInt ();
              good = good && o1 != 0 && o1 < 224 && o4 != 255;
            }
          else if (auto const m6 = v6.match (item); m6.hasMatch ())
            {
              d.host = m6.captured (1).toLower ();
              good = d.host.count (QLatin1Char (':')) >= 2 && m6.captured (2).toInt () >= 1 && m6.captured (2).toInt () <= 65535
                && d.host != QLatin1String ("::") && !d.host.startsWith (QLatin1String ("ff"));   // revisione: niente [::] e multicast
              d.port = quint16 (qBound (0, m6.captured (2).toInt (), 65535));
            }
          else if (auto const ml = lh.match (item); ml.hasMatch ())
            {
              d.host = QStringLiteral ("127.0.0.1");
              good = ml.captured (1).toInt () >= 1 && ml.captured (1).toInt () <= 65535;
              d.port = quint16 (qBound (0, ml.captured (1).toInt (), 65535));
            }
          if (!good) {if (bad) *bad << item; continue;}
          if (!out.contains (d) && out.size () < maxCount) out << d;
          else if (bad && !out.contains (d)) *bad << item;
        }
      return out;
    }
  }

  namespace weakrr73
  {
    // Dopo il MIO primo RR73 (o RRR) a un corrispondente che sento debole, invece di spegnere subito la TX (o di
    // tornare al CQ) si ripete l'RR73 per «extra» periodi, perche' il suo «R-xx» ripetuto puo' non arrivarmi.
    // Si smette prima appena il corrispondente manda 73/RR73 a me, chiama un altro, o l'operatore cambia QSO.
    struct Params
    {
      bool enabled {false};   // NBM/WeakRr73, spenta di serie
      int snrDb {-17};        // NBM/WeakRr73Snr: «debole» = rapporto mandato da me <= soglia
      int extra {1};          // NBM/WeakRr73Extra, 1-3
    };

    struct Context
    {
      QString mode;
      bool multiAnswer {false};
      bool specialOperation {false};   // Fox/Hound
      bool autoTx {false};
      QString hisCall;                 // base
      QString reportSent;              // «-18», «R-18», «+02»
      bool rr73 {false};               // il messaggio in aria e' il Tx4 con RR73/RRR (non un 73 semplice: revisione)
    };

    struct State
    {
      QString call;   // base del corrispondente per cui si ripete
      int left {0};   // RR73 in piu' ancora da mandare
      void reset () {call.clear (); left = 0;}
    };

    inline bool weak (QString reportSent, int snrDb)
    {
      reportSent = reportSent.trimmed ();
      if (reportSent.startsWith (QLatin1Char ('R'))) reportSent = reportSent.mid (1);
      bool ok = false;
      int const v = reportSent.toInt (&ok);
      return ok && v <= snrDb;
    }

    inline bool applies (Params const& p, Context const& c)
    {
      return p.enabled && c.autoTx && c.rr73 && !c.multiAnswer && !c.specialOperation && !c.hisCall.isEmpty ()
        && (c.mode == QLatin1String ("FT8") || c.mode == QLatin1String ("FT4") || c.mode == QLatin1String ("FT2"))
        && weak (c.reportSent, p.snrDb);
    }

    // a ogni TX di un 73/RR73 (all'inizio della TX). firstSignoff = primo RR73 di questo QSO.
    // true = NON chiudere adesso (TX accesa, si ripete l'RR73); false = chiusura normale.
    inline bool holdOnSignoff (State & s, Params const& p, Context const& c, bool firstSignoff)
    {
      if (firstSignoff)
        {
          s.reset ();
          if (!applies (p, c)) return false;
          s.call = c.hisCall;
          s.left = qBound (1, p.extra, 3);
          return true;   // il primo RR73 e' gia' in aria: TX accesa per i successivi
        }
      if (s.left <= 0 || !c.autoTx || s.call != c.hisCall || !applies (p, c)) {s.reset (); return false;}
      if (--s.left <= 0) {s.reset (); return false;}   // questo era l'ultimo RR73 in piu': si chiude
      return true;
    }

    // una riga decodificata mentre si ripete: true = smettere subito (il corrispondente ha chiuso o chiama un altro)
    inline bool stopOnDecode (State const& s, QString const& myBaseCall, QStringList const& words)
    {
      if (s.left <= 0 || s.call.isEmpty () || words.size () < 2) return false;
      auto strip = [] (QString w) {
          w.remove (QLatin1Char ('<')).remove (QLatin1Char ('>'));
          auto const parts = w.split (QLatin1Char ('/'));
          QString best;
          for (auto const& x : parts) if (x.size () > best.size ()) best = x;
          return best;
        };
      auto const to = strip (words.at (0));
      if (to == QLatin1String ("CQ") || to == QLatin1String ("QRZ"))   // «CQ IC8TEM JN70», «CQ DX IC8TEM JN70»: ha chiuso
        {
          for (int i = 1; i < words.size (); ++i) if (strip (words.at (i)) == s.call) return true;
          return false;
        }
      if (strip (words.at (1)) != s.call) return false;
      if (to != myBaseCall) return true;   // chiama un altro: ha chiuso
      for (int i = 2; i < words.size (); ++i)
        if (words.at (i) == QLatin1String ("73") || words.at (i) == QLatin1String ("RR73")) return true;
      return false;   // R-xx ripetuto: si continua (la sequenza normale risponde RR73)
    }

    // il corrispondente ha chiuso (stopOnDecode vero) con Abilita TX acceso: cosa fare dopo aver spento Abilita TX.
    // IC8TEM-Claude (11/12, revisione 1.9.0): il 73 del debole arriva spesso alla passata finale o dalla fase tardiva,
    // con l'RR73 in piu' gia' in aria; prima a TX in aria restavano Tx4 e ROGERS (Caccia ferma «QSO in corso», e alla
    // riaccensione di nuovo RR73). Il ritorno al CQ (Tx6, CALLING) vale SEMPRE; l'onda in aria non si riavvia mai
    // (la TX finisce il suo periodo con l'RR73, come alla partenza dell'RR73 normale).
    struct AfterStop
    {
      bool backToCq {false};    // m_ntx = 6, txrb6, m_QSOProgress = CALLING
      bool restartTx {false};   // m_restart: sempre falso
    };

    inline AfterStop afterPartnerClosed (bool autoTx, bool ftAutoSeq, bool transmitting)
    {
      Q_UNUSED (transmitting);   // a TX in aria come a TX ferma
      AfterStop a;
      a.backToCq = autoTx && ftAutoSeq;
      return a;
    }
  }
}
