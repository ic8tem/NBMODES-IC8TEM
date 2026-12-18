// NBMODES-IC8TEM - porte UDP usate da piu' NBMODES sullo stesso PC (GPLv3)
// IC8TEM-Claude (18/12, voce 495, IC8TEM: «popup con richiesta nuove porte o ricerca altre»): due NBMODES (seconda
// istanza con -r, copia in solo ascolto della 485, configurazioni diverse) che mandano allo stesso indirizzo e alla
// stessa porta UDP (server UDP per JTAlert, GridTracker e programmi di log; ADIF verso N1MM Logger+) mescolano i loro
// dati nel programma che li riceve. All'avvio ogni NBMODES scrive le sue porte in un file comune della cartella
// temporanea (tenuto da un QLockFile finche' la copia e' aperta: quello di una copia chiusa o morta non conta) e
// guarda quelle delle altre copie aperte; se una sua porta e' gia' usata propone una porta libera, o ne lascia
// scrivere una, e la salva solo con la conferma dell'operatore.
// Funzioni pure, senza widget: le prova test_nbm_udp_ports.
#ifndef NBM_UDP_PORTS_HPP
#define NBM_UDP_PORTS_HPP

#include <QHostAddress>
#include <QList>
#include <QString>
#include <QStringList>

namespace nbm
{
  namespace udpports
  {
    enum class Role {Server, N1mm};

    struct Use
    {
      Role role {Role::Server};
      QString host;
      quint16 port {0};
    };

    // stesso destinatario: «localhost», «127.0.0.1», «::1» e vuoto sono questo PC
    inline QString normHost (QString const& host)
    {
      QString const h = host.trimmed ().toLower ();
      if (h.isEmpty () || h == QLatin1String ("localhost") || h == QLatin1String ("::1")
          || h == QLatin1String ("127.0.0.1"))
        return QStringLiteral ("127.0.0.1");
      return h;
    }

    // multicast (224.0.0.0/4, ff00::/8): fatto apposta perche' piu' programmi mandino e ascoltino sullo stesso gruppo
    // (i messaggi portano il nome del client): non e' un conflitto
    inline bool multicast (QString const& host)
    {
      QHostAddress const a {host.trimmed ()};
      return !a.isNull () && a.isMulticast ();
    }

    inline bool clash (Use const& a, Use const& b)
    {
      return a.port != 0 && a.port == b.port && !multicast (a.host) && normHost (a.host) == normHost (b.host);
    }

    // la prima copia che usa gia' lo stesso destinatario (-1 se nessuna)
    inline int firstClash (Use const& mine, QList<Use> const& others)
    {
      for (int i = 0; i < others.size (); ++i)
        if (clash (mine, others.at (i))) return i;
      return -1;
    }

    // porta libera proposta: la successiva non usata dalle altre copie verso lo stesso destinatario ne' dalle altre
    // porte di questa copia (taken); oltre 65535 si riparte da 1024. 0 se non ce n'e' (non succede)
    inline quint16 suggest (Use const& mine, QList<Use> const& others, QList<quint16> const& taken = {})
    {
      int p = mine.port;
      for (int n = 0; n < 65535; ++n)
        {
          p = p >= 65535 ? 1024 : (p < 1024 ? 1024 : p + 1);
          Use u = mine;
          u.port = quint16 (p);
          if (u.port == mine.port || taken.contains (u.port)) continue;
          if (firstClash (u, others) < 0) return u.port;
        }
      return 0;
    }

    // file di una copia: «name <nome dell'applicazione>», poi una riga per porta «server|n1mm <host> <porta>»
    inline QString serialize (QString const& appName, QList<Use> const& uses)
    {
      QString s = QStringLiteral ("name ") + appName + QLatin1Char ('\n');
      for (auto const& u : uses)
        s += QStringLiteral ("%1 %2 %3\n").arg (u.role == Role::N1mm ? QStringLiteral ("n1mm") : QStringLiteral ("server"),
                                                u.host.trimmed ().isEmpty () ? QStringLiteral ("127.0.0.1") : u.host.trimmed ())
          .arg (u.port);
      return s;
    }

    inline QList<Use> parse (QString const& text, QString * appName = nullptr)
    {
      QList<Use> out;
      for (auto const& line : text.split (QLatin1Char ('\n')))
        {
          QString const l = line.trimmed ();
          if (l.startsWith (QLatin1String ("name ")))
            {
              if (appName) *appName = l.mid (5).trimmed ();
              continue;
            }
          auto const f = l.split (QLatin1Char (' '), Qt::SkipEmptyParts);
          if (f.size () != 3) continue;
          bool ok = false;
          uint const port = f.at (2).toUInt (&ok);
          if (!ok || port == 0 || port > 65535) continue;
          Use u;
          if (f.at (0) == QLatin1String ("server")) u.role = Role::Server;
          else if (f.at (0) == QLatin1String ("n1mm")) u.role = Role::N1mm;
          else continue;
          u.host = f.at (1);
          u.port = quint16 (port);
          out << u;
        }
      return out;
    }

    // nome del file di una copia: il nome dell'applicazione (diverso per ogni istanza, -r) senza caratteri strani
    inline QString fileKey (QString const& appName)
    {
      QString k;
      for (QChar const ch : appName)
        k += (ch.unicode () < 128 && (ch.isLetterOrNumber () || ch == QLatin1Char ('-') || ch == QLatin1Char ('_')))
          ? ch : QChar {'_'};
      return k.isEmpty () ? QStringLiteral ("nbmodes") : k.left (120);
    }
  }
}

#endif
