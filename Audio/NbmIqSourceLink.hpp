// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_IQ_SOURCE_LINK_HPP
#define NBM_IQ_SOURCE_LINK_HPP
// IC8TEM-Claude (29/12, voce 813, IC8TEM: «voglio implementare quanti più sdr in map65 e qmap»): MAP65 e QMAP aperti da soli
// ricevono da un SDR senza la finestra di NBMODES. Il ricevitore lo apre un secondo processo, lo stesso nbmodes.exe avviato
// con --iq-source (Audio/NbmIqSourceServer.cpp): niente finestra, niente radio, niente trasmissione. Uno solo per i due
// programmi, perche' un SDR lo apre un programma alla volta; se la libreria del ricevitore si pianta cade lui e non MAP65.
// I campioni passano dalla rete di questo PC nel formato di Linrad, i comandi da un QLocalSocket: una riga JSON l'uno.
//   programma -> ricevitore   {"cmd":"open","config":{...}}  {"cmd":"control","id":"gain","option":3}
//   ricevitore -> programma   {"what":"running","config":{...}}  {"what":"status",...}  {"what":"controls","list":[...]}
//                             {"what":"error","text":"..."}  {"what":"warning","text":"..."}
// Senza piu' programmi collegati il ricevitore si chiude e il processo finisce.
#include <QByteArray>
#include <QCryptographicHash>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>

namespace nbm
{
  namespace iqlink
  {
    // non 50004 e 50005: li' ascoltano MAP65 e QMAP aperti da NBMODES (che aprirebbe anche il suo ricevitore) o per Linrad
    enum Port {QmapPort = 50024, Map65Port = 50025, MskmapPort = 50026};   // MSKMAP: voce 820

    // uno per ogni utente del PC, e uno a parte per le prove
    inline QString serverName (bool testMode)
    {
      auto const who = QCryptographicHash::hash (QDir::homePath ().toUtf8 (), QCryptographicHash::Sha1).toHex ().left (12);
      return QStringLiteral ("nbmodes-iq-source-") + QString::fromLatin1 (who) + (testMode ? QStringLiteral ("-test") : QString {});
    }

    inline QByteArray line (QJsonObject const& o) {return QJsonDocument {o}.toJson (QJsonDocument::Compact) + '\n';}
    inline QJsonObject parse (QByteArray const& l) {return QJsonDocument::fromJson (l).object ();}
    int constexpr LongestLine = 1 << 20;
  }
}

#endif
