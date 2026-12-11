// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_TXLOG_INDEX_HPP
#define NBM_TXLOG_INDEX_HPP
// IC8TEM-Claude (11/12, voce 180 = T1 #21, piano T1 secondo giro): «lavorato oggi/ieri» per Nascondi/Evidenzia/Ignora
// e Best S+P. Prima ogni riga decodificata costruiva una o due QRegularExpression nuove (data,hh:mm:ss,NOMINATIVO,)
// e le cercava in tutto wsjtx.log: con le opzioni accese e un log grande, centinaia di ms per periodo. Ora le coppie
// data+nominativo si ricavano una volta per ogni versione del testo del log e la ricerca e' in un QSet.
// Stesso risultato della regex: tre campi di fila separati da virgola, il primo che FINISCE con la data (la regex non
// era ancorata), il secondo esattamente hh:mm:ss con cifre, il terzo uguale al nominativo e seguito da una virgola.
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVector>
#include <QStringRef>

namespace nbm
{
  // chiavi "aaaa-mm-gg,NOMINATIVO" di un testo come wsjtx.log (funzione pura, per le prove)
  inline QSet<QString> txLogKeys (QString const& text)
  {
    QSet<QString> keys;
    auto const isTime = [] (QStringRef const& t) {
      if (t.size () != 8 || t.at (2) != ':' || t.at (5) != ':') return false;
      for (int i : {0, 1, 3, 4, 6, 7}) if (t.at (i) < '0' || t.at (i) > '9') return false;
      return true;
    };
    for (auto const& line : text.splitRef ('\n'))
      {
        auto const f = line.split (',');
        // il terzo campo deve essere seguito da una virgola: l'ultimo campo della riga non conta
        for (int i = 0; i + 3 < f.size (); ++i)
          if (f[i].size () >= 10 && isTime (f[i + 1]))
            keys.insert (f[i].right (10).toString () + ',' + f[i + 2].toString ());
      }
    return keys;
  }

  // Indice ricostruito solo quando il testo cambia. Tiene una copia condivisa del testo: finche' la tiene, la memoria
  // del testo vecchio non puo' essere riusata, quindi isSharedWith dice con certezza se e' ancora lo stesso testo.
  class TxLogIndex
  {
  public:
    bool workedOn (QString const& text, QString const& date, QString const& call)
    {
      if (!text_.isSharedWith (text) || !built_)
        {
          text_ = text;
          keys_ = txLogKeys (text);
          built_ = true;
        }
      return keys_.contains (date + ',' + call);
    }
  private:
    QString text_;
    QSet<QString> keys_;
    bool built_ {false};
  };

  // un indice comune per il thread della GUI (tutte le chiamate arrivano da li')
  inline bool txLogWorkedOn (QString const& text, QString const& date, QString const& call)
  {
    static TxLogIndex index;
    return index.workedOn (text, date, call);
  }
}
#endif
