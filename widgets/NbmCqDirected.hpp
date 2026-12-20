// NBMODES-IC8TEM - CQ selettivo (CQ DX, CQ NA, CQ POTA...): decisioni pure (GPLv3)
// IC8TEM-Claude (19/12, voce 529, IZ8EDJ: «nella GUI JTDX le chiamate selettive CQ NA (esempio) in ft8 non si
// abilitano ed esce popup afferente ad errore per uso del superfox. l'utente segnala che non è in modalità superfox»;
// IC8TEM: «però le chiamate selettive ft8/ft4 dobbiamo portarle in tutte le gui»).
// La tendina del CQ (ui->comboBoxCQ) in WSJT-X e' solo del Fox. NBMODES la prestava alla vista JTDX anche fuori dal
// Fox, ma:
//  - on_comboBoxCQ_activated guardava solo la casella SuperFox delle Impostazioni, che di serie e' ACCESA
//    (Configuration.cpp, value ("SuperFox", true)): chiunque scegliesse «CQ NA» si vedeva il popup «Directional calls
//    not yet supported in SuperFox mode» e la tendina tornava a «CQ»;
//  - fuori dal Fox la scelta non arrivava comunque al Tx6 (lo scriveva solo m_CQtype, cioe' il Tx6 corretto a mano).
// Ora la tendina del Fox resta del Fox (pagina Coda Fox, come WSJT-X) e il blocco SuperFox vale solo nel Fox; per il
// CQ selettivo fuori dal Fox c'e' una tendina sua (nbmCqDirCombo, widgets/mainwindow_v529.cpp) accanto a «Genera
// messaggi» e «Macro», che le viste prendono con quei pulsanti. Qui le decisioni, senza finestra, per provarle in tests/unit/common/test_nbm_cq_directed.cpp.
#ifndef NBM_CQ_DIRECTED_HPP
#define NBM_CQ_DIRECTED_HPP

#include <QRegularExpression>
#include <QString>
#include <QStringList>

namespace nbm
{
  namespace cqdir
  {
    // voci della tendina: quelle chieste da IC8TEM (DX, NA, EU, AS, AF, OC, SA, JA, POTA, SOTA, WW, TEST) piu' quelle
    // del Fox di WSJT-X (AN e le aree 0-9). Il primo e' il CQ normale
    inline QStringList choices ()
    {
      return {QStringLiteral ("CQ"), QStringLiteral ("CQ DX"), QStringLiteral ("CQ NA"), QStringLiteral ("CQ EU"),
              QStringLiteral ("CQ AS"), QStringLiteral ("CQ AF"), QStringLiteral ("CQ OC"), QStringLiteral ("CQ SA"),
              QStringLiteral ("CQ AN"), QStringLiteral ("CQ JA"), QStringLiteral ("CQ POTA"), QStringLiteral ("CQ SOTA"),
              QStringLiteral ("CQ WW"), QStringLiteral ("CQ TEST"),
              QStringLiteral ("CQ 0"), QStringLiteral ("CQ 1"), QStringLiteral ("CQ 2"), QStringLiteral ("CQ 3"),
              QStringLiteral ("CQ 4"), QStringLiteral ("CQ 5"), QStringLiteral ("CQ 6"), QStringLiteral ("CQ 7"),
              QStringLiteral ("CQ 8"), QStringLiteral ("CQ 9")};
    }

    // la parte dopo «CQ» accettata da FT8/FT4 (77 bit): 1-4 lettere o 1-3 cifre, come on_tx6_editingFinished
    inline bool validSuffix (QString const& s)
    {
      static QRegularExpression const az {QStringLiteral ("^[A-Z]{1,4}$")};
      static QRegularExpression const nn {QStringLiteral ("^[0-9]{1,3}$")};
      return az.match (s).hasMatch () || nn.match (s).hasMatch ();
    }

    // dalla voce scelta (o dal Tx6 corretto a mano) al tipo di CQ: «CQ» oppure «CQ NA». Una voce sbagliata = «CQ»
    inline QString cqType (QString const& choice)
    {
      QString const t = choice.simplified ().toUpper ();
      if (!t.startsWith (QLatin1String ("CQ "))) return QStringLiteral ("CQ");
      QString const s = t.mid (3);
      return validSuffix (s) ? QStringLiteral ("CQ ") + s : QStringLiteral ("CQ");
    }

    // il blocco «Directional calls not yet supported in SuperFox mode» vale SOLO nel Fox con SuperFox: la casella
    // SuperFox delle Impostazioni da sola (accesa di serie) non e' il modo SuperFox
    inline bool superFoxBlocks (bool foxMode, bool superFoxSetting)
    {
      return foxMode && superFoxSetting;
    }

    // dove la tendina del CQ selettivo serve: FT8 e FT4 senza attivita' speciale. Nel Fox c'e' la sua (pagina Coda
    // Fox), le gare mettono il loro «CQ TEST/FD/RU/WW» in genCQMsg, l'Hound non chiama CQ
    inline bool shown (QString const& mode, bool noSpecialActivity)
    {
      return (mode == QLatin1String ("FT8") || mode == QLatin1String ("FT4")) && noSpecialActivity;
    }

    // la tendina sparisce (altro modo, Fox, gare, Hound): il CQ messo dalla tendina si toglie, quello scritto a mano nel
    // Tx6 (diverso da quello della tendina) resta come prima
    inline bool dropChoice (QString const& chosenByCombo, QString const& current)
    {
      return !chosenByCombo.isEmpty () && chosenByCombo == current && current != QLatin1String ("CQ");
    }

    // il Tx6 come genCQMsg (FT8/FT4, senza «CQ su altra frequenza»): nominativo standard (o tipo 2) col locatore a 4
    inline QString message (QString const& cqTypeText, QString const& myCall, QString const& myGrid, bool withGrid)
    {
      QString m = cqType (cqTypeText) + QLatin1Char (' ') + myCall;
      if (withGrid && !myGrid.isEmpty ()) m += QLatin1Char (' ') + myGrid.left (4);
      return m;
    }

  }
}

#endif
