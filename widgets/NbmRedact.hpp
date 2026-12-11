// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 34 seguito): toglie i segreti (token, password, chiavi, e-mail) da un testo prima che
// finisca nel registro o sullo schermo. Anche nella forma codificata per gli URL (l'e-mail con %40, ecc.).
#ifndef NBM_REDACT_HPP
#define NBM_REDACT_HPP

#include <algorithm>

#include <QByteArray>
#include <QPair>
#include <QString>
#include <QStringList>
#include <QUrl>

namespace nbm
{
  // IC8TEM-Claude (revisione): dal segreto piu' lungo (una password dentro l'e-mail non lascia scoperto il resto),
  // senza distinguere maiuscole e minuscole (un server puo' rimandare l'e-mail in minuscolo), anche nella forma
  // dei moduli (spazio = «+», «~» = %7E come urlencode di PHP)
  inline QString redactSecrets (QString text, QStringList secrets)
  {
    std::sort (secrets.begin (), secrets.end (), [] (QString const& a, QString const& b) {return a.size () > b.size ();});
    for (auto const& s : secrets)
      {
        if (s.size () < 3) continue;   // un segreto di 1-2 caratteri cancellerebbe mezzo testo
        QStringList forms {s, QString::fromLatin1 (QUrl::toPercentEncoding (s)),
                           QString::fromLatin1 (QUrl::toPercentEncoding (s, {}, "~")).replace (QStringLiteral ("%20"), QStringLiteral ("+"))};
        for (auto const& form : forms) text.replace (form, QStringLiteral ("***"), Qt::CaseInsensitive);
      }
    return text;
  }

  // corpo «chiave=valore&…» con OGNI valore codificato per intero (anche + & = %): QUrlQuery di Qt 5 lascia il «+»,
  // che il server legge come spazio (una password con «+» sarebbe rifiutata)
  inline QByteArray formEncode (QList<QPair<QString, QString>> const& items)
  {
    QByteArray out;
    for (auto const& kv : items)
      {
        if (!out.isEmpty ()) out += '&';
        out += QUrl::toPercentEncoding (kv.first) + '=' + QUrl::toPercentEncoding (kv.second);
      }
    return out;
  }
}

#endif
