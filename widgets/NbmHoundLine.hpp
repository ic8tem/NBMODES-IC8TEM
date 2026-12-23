#ifndef NBM_HOUND_LINE_HPP_
#define NBM_HOUND_LINE_HPP_

#include <QString>
#include <QStringList>

// IC8TEM-Claude (23/12, voce 683, IK0NHT): che cosa vuol dire per l'Hound una riga della Fox. Sono le regole di WSJT-X, tolte
// da mainwindow.cpp perche' valgano anche per la fase tardiva: l'RR73 letto solo da lei si vedeva, ma la TX continuava e il QSO
// non andava nel registro. Solo testo: si prova in tests/unit/common/test_nbm_hound_line.cpp.

namespace nbm
{
  struct HoundLine
  {
    bool forMe {false};
    bool closes {false};      // RR73 per me: ferma la TX e registra
    QString report;           // rapporto per me: si risponde con Tx3
    bool other {false};       // altro messaggio per me dalla riga normale (locatore, RRR...)
  };

  // line = riga del decoder in FT8 (testo dalla colonna 24), con «<>», «?», «a7» e «(L)»; base = nominativi senza /P e simili
  inline HoundLine houndLine (QString line, QString const& myCall, QString const& myBase, QString const& dxBase, bool haveTx3)
  {
    HoundLine r;
    bool const dual = line.contains (';');
    bool const slash = line.contains ('/');
    line.remove ('<').remove ('>');   // righe a piu' stazioni di MSHV
    auto w = line.mid (24).split (' ', Qt::SkipEmptyParts);
    auto const mine = [&] (QString const& word) {return word == myCall || word == myBase;};
    if (dual)
      {
        if (w.size () < 5) return r;
        r.closes = mine (w.at (0));
        if (mine (w.at (2)) && haveTx3) r.report = w.at (4);
        r.forMe = r.closes || !r.report.isEmpty ();
        return r;
      }
    if (slash) w.append (" +00");   // un rapporto finto
    if (w.size () < 3 || !mine (w.at (0)) || !haveTx3) return r;
    r.forMe = true;
    if (w.at (2) == QLatin1String ("RR73")) r.closes = true;
    else if (w.at (1) == dxBase && (w.at (2).startsWith ('+') || w.at (2).startsWith ('-'))) r.report = w.at (2);
    else r.other = true;
    return r;
  }

  // Una riga tardiva guida l'Hound solo se viene dalla Fox scelta. «...» = nominativo non risolto dalla fonte tardiva, solo
  // nella riga doppia: il mio nominativo c'e' per intero e in Hound si chiama una Fox sola
  inline bool houndLateSender (QString const& line, QString const& dxBase, QString const& senderBase)
  {
    if (dxBase.isEmpty ()) return false;
    return senderBase == dxBase || (line.contains (';') && senderBase == QLatin1String ("..."));
  }
}

#endif
