// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (G4 popup 13): filtri DXCC, quadrati e continenti sulle decodifiche.
// Le righe filtrate non si mostrano in Attivita' di banda ma restano in ALL.TXT; le righe
// per il mio nominativo passano sempre.
#ifndef NBM_FILTERS_HPP
#define NBM_FILTERS_HPP

#include <QRegularExpression>
#include <QSet>
#include <QString>
#include <QStringList>

namespace nbm
{
  struct DecodeFilter
  {
    bool enabled {false};
    QSet<QString> continents;   // ammessi (EU, AF...); vuoto = tutti
    // IC8TEM-Claude (6/12, JTDX-2 «nascondi il proprio continente», COMMIT-MANCANTI voce 37): come JTDX
    // nasconde le stazioni del continente del mio nominativo, che segue il nominativo se cambia
    bool hideMyContinent {false};
    QString myContinent;        // dal mio nominativo (cty.dat), es. "EU"; vuoto = sconosciuto, non nasconde
    QStringList dxccYes;        // nome o prefisso principale; vuoto = tutti
    QStringList dxccNo;
    // IC8TEM-Claude (10/12, voce 145, IC8TEM: «l'esclusione dei filtri, ad esempio DL, OK, HB9 ecc., credo che non
    // funzioni in MSK: da me le stazioni passano comunque»): un prefisso scritto dall'operatore («HB9», «9A», «OK»)
    // vale per il suo paese anche se non e' il prefisso principale di cty.dat (la Svizzera e' «HB»). Qui i nomi dei
    // paesi trovati da cty.dat per le voci che sembrano prefissi (vedi looksLikePrefix); li riempie chi carica il filtro.
    QStringList dxccYesNames;
    QStringList dxccNoNames;
    QStringList gridYes;        // 4 o 6 caratteri, * = jolly; vuoto = tutti
    QStringList gridNo;
    bool onlyNew {false};       // solo nuovi DXCC o quadrati sulla banda
    bool forDecodes {true};
    bool forCluster {true};
    bool forWaitPounce {false};
    // IC8TEM-Claude (22/12, voce 561, IK0NHT: «come mai nella finestra RX mi compaiono mw7 e pa0»; IC8TEM: «lo
    // rendiamo opzionale l'inserimento di filtri pure nella finestra della freq rx»): spento di serie, come JTDX, perche'
    // cosi' si vede chi chiama sopra la stazione DX
    bool forRxFrequency {false};

    // IC8TEM-Claude (22/12, voce 576): onlyForPounce = «solo per W&P e CQ: il primo (si vede tutto)», la chiave di
    // WSJT-X FiltersForWaitAndPounceOnly. Prima valeva solo per le parole chiave e per le scelte «Nascondi»: i paesi, i
    // quadrati e i continenti sparivano lo stesso, e la pillola «Wait and Pounce» non faceva niente
    bool hidesLines (bool onlyForPounce) const {return enabled && forDecodes && !onlyForPounce;}
    bool limitsPounce (bool onlyForPounce) const {return enabled && (forWaitPounce || onlyForPounce);}

    static QStringList parseList (QString const& text)
    {
      QStringList out;
      for (auto t : text.split (QRegularExpression {"[,;\\s]+"}, Qt::SkipEmptyParts))
        out << t.trimmed ().toUpper ();
      return out;
    }

    static bool gridMatches (QString const& pattern, QString const& grid)
    {
      if (grid.size () < 4) return false;
      auto const p = pattern.toUpper ();
      auto const g = grid.toUpper ();
      // IC8TEM-Claude (22/12, voce 550): senza jolly basta l'inizio (prima un'espressione compilata per voce e per riga)
      if (!p.contains ('*')) return g.startsWith (p);
      auto re = QRegularExpression::escape (p).replace ("\\*", ".*");
      // un quadrato a 4 caratteri vale anche per i suoi sotto-quadrati
      return QRegularExpression {"^" + re + (p.contains ('*') ? "$" : ".*$")}.match (g).hasMatch ();
    }

    // IC8TEM-Claude (22/12, voce 644): i messaggi portano 4 caratteri. «KN05AB» in «mostra solo» non trovava mai niente e
    // toglieva tutti: vale per il suo quadrato, come negli elenchi dei colori. In «nascondi» no: toglierebbe tutto KN05
    static bool gridShown (QString const& pattern, QString const& grid)
    {
      auto const square = pattern.left (4);
      return gridMatches (pattern, grid)
          || (pattern.size () > 4 && !square.contains ('*') && square.compare (grid, Qt::CaseInsensitive) == 0);
    }

    static bool dxccMatches (QStringList const& list, QString const& name, QString const& prefix)
    {
      for (auto const& e : list)
        if (!e.isEmpty () && (e.compare (name, Qt::CaseInsensitive) == 0
                              || e.compare (prefix, Qt::CaseInsensitive) == 0))
          return true;
      return false;
    }

    // voce 145: una voce dell'elenco DXCC si cerca in cty.dat come prefisso solo se ha una cifra («HB9», «9A», «S5»)
    // o e' di una o due lettere («OK», «DL», «I»). Le parole piu' lunghe senza cifre sono nomi di paese: «SPAIN»
    // cercato come prefisso darebbe la Polonia («SP»), «USA» la Russia.
    static bool looksLikePrefix (QString const& entry)
    {
      static QRegularExpression const prefixRe {"^[A-Z0-9]{1,5}$"};
      static QRegularExpression const digit {"[0-9]"};
      auto const e = entry.toUpper ();
      if (!e.contains (prefixRe)) return false;
      return e.contains (digit) || e.size () <= 2;
    }

    // nome del paese della riga contro i nomi trovati dai prefissi
    static bool nameIn (QStringList const& names, QString const& name)
    {
      if (name.isEmpty ()) return false;
      for (auto const& n : names)
        if (n.compare (name, Qt::CaseInsensitive) == 0) return true;
      return false;
    }

    // IC8TEM-Claude (22/12, voce 600): con i continenti scelti sparivano anche le stazioni senza paese noto (marittimi
    // mobili, prefissi nuovi che cty.dat non ha ancora): AD1CCty::continent dice «UN», che non e' fra i sette. La scelta dei
    // continenti non le tocca; chi non le vuole ha «Nascondi messaggi: DXCC sconosciuto»
    static bool continentKnown (QString const& continent)
    {
      return !continent.isEmpty () && continent.compare (QLatin1String {"UN"}, Qt::CaseInsensitive) != 0;
    }

    // true = la riga si mostra. grid puo' essere vuoto (messaggio senza locatore):
    // in quel caso i filtri sui quadrati "si" non la scartano.
    // countriesOnly (voce 145, modi meteor scatter): valgono solo DXCC si'/no
    // dxccShortName (17/12, IC8TEM: «correggi anche i Filtri DXCC per Germany»): il nome abbreviato che si vede a destra
    // della riga; cty.dat dice «Fed. Rep. of Germany», lo schermo «Germany», e l operatore scrive quello che vede
    bool accept (QString const& grid, QString const& continent, QString const& dxccName,
                 QString const& dxccPrefix, bool newOnBand, bool countriesOnly = false,
                 QString const& dxccShortName = {}) const
    {
      auto const inList = [&] (QStringList const& list, QStringList const& names) {
          return dxccMatches (list, dxccName, dxccPrefix) || nameIn (names, dxccName)
              || (!dxccShortName.isEmpty () && dxccMatches (list, dxccShortName, {}));
        };
      if (!enabled) return true;
      if (!countriesOnly && continentKnown (continent))
        {
          if (hideMyContinent && continent.compare (myContinent, Qt::CaseInsensitive) == 0) return false;
          if (!continents.isEmpty () && !continents.contains (continent.toUpper ())) return false;
        }
      if (!dxccYes.isEmpty () && !inList (dxccYes, dxccYesNames)) return false;
      if (inList (dxccNo, dxccNoNames)) return false;
      if (countriesOnly) return true;
      if (!grid.isEmpty ())
        {
          if (!gridYes.isEmpty ())
            {
              bool any {false};
              for (auto const& p : gridYes) any = any || gridShown (p, grid);
              if (!any) return false;
            }
          for (auto const& p : gridNo) if (gridMatches (p, grid)) return false;
        }
      if (onlyNew && !newOnBand) return false;
      return true;
    }
  };

  // IC8TEM-Claude (8/12, osservazione O5 di IC8TEM: «il DX in corso sparisce da Attivita' di banda»)
  // Mittente e locatore come li usa il filtro: senza <>, e il locatore solo se e' davvero un locatore
  // (prima «R-10», «73», «RR73» passavano come locatori mai lavorati, quindi «novita'»).
  inline void filterSenderAndGrid (QString& call, QString& grid)
  {
    static QRegularExpression const brackets {"[<>]"};
    static QRegularExpression const gridRe {"^(?!RR73$)[A-R]{2}[0-9]{2}"};
    call.remove (brackets);
    if (call == QLatin1String ("...")) call.clear ();
    if (!grid.contains (gridRe)) grid.clear ();
  }

  // il DX in corso (casella DX Call o QSO aperto, nominativi base) e' nel messaggio: la riga passa sempre
  inline bool involvesCurrentDx (QString const& message, QStringList const& dxBaseCalls,
                                 QString (*baseOf) (QString const&))
  {
    static QRegularExpression const brackets {"[<>]"};
    for (auto word : message.split (' ', Qt::SkipEmptyParts))
      {
        word.remove (brackets);
        auto const base = baseOf (word);
        for (auto const& dx : dxBaseCalls)
          if (!dx.isEmpty () && base == dx) return true;
      }
    return false;
  }

  // IC8TEM-Claude (10/12, voce 114, regola ferma di IC8TEM: i messaggi per me non si nascondono MAI).
  // La riga e' per me se una sua parola, senza <> e senza prefissi/suffissi, e' il mio nominativo base: «IC8TEM/P»
  // vede anche «K1ABC IC8TEM -10» e «<IC8TEM>». Dal 22/12 (voce 616, revisione) si guardano solo parole intere: a «K1AB»
  // passavano come sue anche le righe di «K1ABC» e «OK1AB».
  inline bool addressedToMe (QString const& message, QString const& myCall,
                             QString (*baseOf) (QString const&))
  {
    auto const myBase = baseOf (myCall.trimmed ().toUpper ());
    if (myBase.isEmpty ()) return false;
    static QRegularExpression const notCall {"[^A-Z0-9/]+"};   // spazi, <>, «;», «?»
    for (auto const& word : message.toUpper ().split (notCall, Qt::SkipEmptyParts))
      if (baseOf (word) == myBase) return true;
    return false;
  }

  // IC8TEM-Claude (28/12, voce 803, DD0VF: «country filter [...] not more working for this local stns calling the DX I wkd
  // before»): dopo il QSO T77RN resta nella casella DX, e «T77RN DL4DWA R-11» passava dai paesi esclusi perche' contiene il DX.
  // Qui: il DX nella riga e' soltanto il destinatario, cioe' un altro che lo chiama. Destinatario = la prima parola, o quella
  // dopo «;» («K1ABC RR73; T77RN <DL4DWA> -10», «TU; T77RN DL4DWA 579 001»)
  inline bool onlyCallsCurrentDx (QString const& message, QStringList const& dxBaseCalls,
                                  QString (*baseOf) (QString const&))
  {
    static QRegularExpression const brackets {"[<>]"};
    auto const words = message.split (' ', Qt::SkipEmptyParts);
    if (words.size () < 2) return false;
    bool addressee {true}, found {false};
    for (auto word : words)
      {
        word.remove (brackets);
        bool const last = word.endsWith (';');
        if (last) word.chop (1);
        auto const base = baseOf (word);
        for (auto const& dx : dxBaseCalls)
          if (!dx.isEmpty () && base == dx)
            {
              if (!addressee) return false;   // parla lui: «DL4DWA T77RN RR73», «CQ T77RN JN63»
              found = true;
            }
        addressee = last;
      }
    return found;
  }

  // voce 803: il QSO col DX della casella e' in corso? Abilita TX accesa, oltre il CQ (o bersaglio della Multi Answer), e non
  // ancora registrato. Un DX rimasto nella casella dopo il QSO, o solo scelto, non e' un QSO
  struct DxQso
  {
    bool hasDx {false};
    bool txOn {false};
    bool pastCq {false};
    bool logged {false};
    bool open () const {return hasDx && txOn && pastCq && !logged;}
  };

  // voce 803 (restringe l'osservazione O5 dell'8/12, «il DX in corso sparisce da Attivita' di banda»): le righe che il DX
  // trasmette si vedono sempre; quelle di chi lo chiama passano dai filtri solo finche' il QSO e' in corso
  inline bool dxInView (QString const& message, QStringList const& dxBaseCalls,
                        QString (*baseOf) (QString const&), bool qsoOpen)
  {
    return involvesCurrentDx (message, dxBaseCalls, baseOf)
      && (qsoOpen || !onlyCallsCurrentDx (message, dxBaseCalls, baseOf));
  }

  // righe che la vista non nasconde mai: per me, e del DX secondo dxInView
  inline bool alwaysInView (QString const& message, QString const& myCall, QStringList const& dxBaseCalls,
                            QString (*baseOf) (QString const&), bool qsoOpen)
  {
    return addressedToMe (message, myCall, baseOf) || dxInView (message, dxBaseCalls, baseOf, qsoOpen);
  }

  // righe per me e tutte quelle che contengono il DX in corso: arrivano sempre a sequenza, Multi Answer e scelta di chi
  // chiamare. Per la vista vale alwaysInView (voce 803)
  inline bool alwaysShown (QString const& message, QString const& myCall, QStringList const& dxBaseCalls,
                           QString (*baseOf) (QString const&))
  {
    return addressedToMe (message, myCall, baseOf) || involvesCurrentDx (message, dxBaseCalls, baseOf);
  }

  // IC8TEM-Claude (22/12, voce 561): che cosa si sa di una riga che andrebbe in Frequenza RX
  struct RxFrequencyLine
  {
    bool averaged {false};             // media di piu' periodi: si vede solo in quella finestra
    bool alwaysShown {false};          // per me o del DX (alwaysInView, voce 803)
    bool freeTextInQso {false};        // testo libero con un DX in corso: «TNX 73 GL» non porta nominativi, puo' essere suo
    bool hiddenByVisibility {false};   // gia' nascosta in Attivita' di banda: gia' lavorati, LoTW, territori...
    bool hiddenByCqOnly {false};       // «CQ/73» acceso e la riga non e' ne' un CQ ne' un 73
    bool onlyForPounce {false};        // voce 576: «solo per W&P…», la finestra Filtri non nasconde righe
  };

  // La riga si nasconde anche in Frequenza RX? Solo se l'operatore lo ha scelto, e solo se un filtro la nasconde in
  // Attivita' di banda. accepts () = passa la finestra Filtri; si chiede solo se serve. Con «decodifiche» spenta la
  // finestra Filtri non tocca le decodifiche, quindi nemmeno qui.
  template<typename Accepts>
  bool hiddenInRxFrequency (DecodeFilter const& filter, RxFrequencyLine const& line, Accepts accepts)
  {
    if (!filter.forRxFrequency || line.averaged || line.alwaysShown || line.freeTextInQso) return false;
    if (line.hiddenByVisibility || line.hiddenByCqOnly) return true;
    return filter.hidesLines (line.onlyForPounce) && !accepts ();
  }

  // IC8TEM-Claude (22/12, voci 599 e 600): uno spot si toglie dall'elenco del cluster? Solo coi Filtri accesi (Bypass li spegne)
  // e la pillola «cluster». accepts () = passa paesi, quadrati e continenti. Chi non ha un paese (/MM, prefisso nuovo) non e' di
  // nessun continente: lo toglie «DXCC sconosciuti». alwaysPass () = una parola di «passa sempre», che vince su tutto
  template<typename Accepts, typename AlwaysPass>
  bool hidesClusterSpot (DecodeFilter const& filter, bool noCountry, bool hideUnknownDxcc, Accepts accepts, AlwaysPass alwaysPass)
  {
    if (!filter.enabled || !filter.forCluster) return false;
    return ((noCountry && hideUnknownDxcc) || !accepts ()) && !alwaysPass ();
  }

  // IC8TEM-Claude (22/12, voce 576): dove va una riga che non arriva insieme al suo periodo, cioe' tardiva «(L)» o a
  // priori confermata dopo. Le stesse regole delle righe normali: prima qui «solo per W&P» non valeva, e una a priori
  // confermata che chiamava me spariva del tutto se una scelta «Nascondi» la toglieva da Attivita' di banda
  enum class LineView {Everywhere, RxFrequencyOnly, Nowhere};
  struct LineFacts
  {
    bool keywordRejected {false};      // parole chiave: la riga si scarta (mai le righe alwaysShown, voce 616)
    bool hiddenByVisibility {false};   // scelte «Nascondi»: gia' lavorati, LoTW, territori...
    bool hiddenByFilters {false};      // finestra Filtri: DXCC, quadrati, continenti (mai le righe alwaysInView)
    bool onlyForPounce {false};        // «solo per W&P e CQ: il primo (si vede tutto)»
    bool alwaysShown {false};          // per me o del DX in corso
    bool mineOnlyLeft {false};         // per me, ma Frequenza RX non la scrive (mineOnlyLeft)
  };
  inline LineView lineView (LineFacts const& line)
  {
    if (line.keywordRejected) return LineView::Nowhere;
    if (line.onlyForPounce) return LineView::Everywhere;
    // voce 803: chi chiama il DX a QSO finito esce da Attivita' di banda; in Frequenza RX come le righe normali
    if (line.hiddenByFilters) return line.alwaysShown ? LineView::RxFrequencyOnly : LineView::Nowhere;
    if (!line.hiddenByVisibility || line.mineOnlyLeft) return LineView::Everywhere;
    return line.alwaysShown ? LineView::RxFrequencyOnly : LineView::Nowhere;
  }

  // IC8TEM-Claude (22/12, voce 576, revisione; regola della voce 114: i messaggi per me non si nascondono MAI): le scelte
  // «Nascondi» tolgono da Attivita' di banda anche chi chiama me, perche' lo scrive Frequenza RX. Ma quella finestra e'
  // chiusa mentre il W&P aspetta e con Best S+P armato in FT4 (rightClosed), e non prende un nominativo base fuori dalla
  // frequenza RX (routedRight falso): allora la riga resta in Attivita' di banda. In Fox le due finestre hanno altri usi
  inline bool mineOnlyLeft (bool forMe, bool routedRight, bool rightClosed, bool fox)
  {
    return forMe && !fox && (rightClosed || !routedRight);
  }
}

#endif
