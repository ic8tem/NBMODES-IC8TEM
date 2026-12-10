// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 105, resto della voce 30): controllo degli indirizzi di rete quando
// l'operatore finisce di modificarli. Parte pura: solo la forma dell'indirizzo, niente DNS e niente
// finestre. Chi la usa scrive il messaggio accanto al campo e non blocca niente.
#ifndef NBM_ADDRESS_CHECK_HPP
#define NBM_ADDRESS_CHECK_HPP

#include <QCoreApplication>
#include <QHostAddress>
#include <QString>
#include <QStringList>

namespace nbm
{
  namespace address
  {
    // il campo: da lui dipende cosa è ammesso
    enum class Field
    {
      Udp,        // server UDP: solo il computer (indirizzo, nome o gruppo multicast); porta a parte
      Adif,       // inoltro ADIF: solo indirizzo IP (il datagramma non risolve i nomi)
      Cat,        // server CAT in rete: [computer][:porta]
      Tci,        // server TCI: [computer][:porta][#ricevitore]
      Cluster,    // DX cluster: computer[:porta]
      Kst         // chat KST: computer[:porta]
    };

    enum class Problem
    {
      None,
      BadHost,          // caratteri o forma non ammessi
      BadIpv4,          // solo cifre e punti ma non quattro numeri 0-255
      BadIpv6,
      Brackets,         // IPv6 con porta senza parentesi quadre, o parentesi non chiuse
      NoBrackets,       // parentesi quadre in un campo senza porta
      BadPort,          // porta non 1-65535
      PortHere,         // porta scritta nel campo del solo indirizzo
      NoHost,           // manca il computer
      NeedsIp,          // nome dove serve un indirizzo IP
      MulticastHere,    // gruppo multicast dove serve un computer
      MacAmbiguous,     // gruppo multicast che il programma non supporta
      Unusable,         // 0.0.0.0, ::, 255.255.255.255
      BadReceiver       // TCI: dopo # serve il numero del ricevitore
    };

    enum class Kind {Empty, Ipv4, Ipv6, Name};

    struct Result
    {
      Problem problem {Problem::None};
      Kind kind {Kind::Empty};
      bool multicast {false};
      QString host;              // senza parentesi quadre, senza porta
      quint16 port {0};          // 0 = non scritta
      bool ok () const {return Problem::None == problem;}
    };

    // 1-65535, solo cifre
    inline bool parsePort (QString const& text, quint16 * port)
    {
      if (text.isEmpty () || text.size () > 5) return false;
      for (auto const c : text) if (c < QLatin1Char ('0') || c > QLatin1Char ('9')) return false;
      auto const n = text.toUInt ();
      if (n < 1 || n > 65535) return false;
      if (port) *port = quint16 (n);
      return true;
    }

    // 224.0.0.0/4 oppure ff00::/8
    inline bool isMulticast (QHostAddress const& a)
    {
      if (QAbstractSocket::IPv4Protocol == a.protocol ()) return (a.toIPv4Address () >> 28) == 0xeu;
      if (QAbstractSocket::IPv6Protocol == a.protocol ()) return 0xff == a.toIPv6Address ()[0];
      return false;
    }

    // stessa regola di is_MAC_ambiguous_multicast_address (qt_helpers.hpp)
    inline bool isMacAmbiguous (QHostAddress const& a)
    {
      if (QAbstractSocket::IPv4Protocol != a.protocol ()) return false;
      auto const v4 = a.toIPv4Address ();
      return (v4 & 0xffffff00u) != 0xe0000000u && (v4 & 0xf07fff00u) == 0xe0000000u;
    }

    // un computer senza porta e senza parentesi: IPv4, IPv6 o nome
    inline Result checkBareHost (QString const& host)
    {
      Result r;
      r.host = host;
      if (host.isEmpty ()) return r;

      if (host.contains (QLatin1Char (':')))
        {
          QHostAddress a;
          if (!a.setAddress (host) || QAbstractSocket::IPv6Protocol != a.protocol ())
            {
              r.problem = Problem::BadIpv6;
              return r;
            }
          r.kind = Kind::Ipv6;
          r.multicast = isMulticast (a);
          return r;
        }

      bool numeric {true};
      for (auto const c : host) numeric = numeric && (c.isDigit () || QLatin1Char ('.') == c);
      if (numeric)
        {
          // QHostAddress accetta anche le forme corte («192.168.1»): qui servono quattro numeri
          auto const parts = host.split (QLatin1Char ('.'));
          bool good = 4 == parts.size ();
          for (auto const& part : parts)
            good = good && !part.isEmpty () && part.size () <= 3 && part.toUInt () <= 255;
          if (!good)
            {
              r.problem = Problem::BadIpv4;
              return r;
            }
          r.kind = Kind::Ipv4;
          r.multicast = isMulticast (QHostAddress {host});
          return r;
        }

      // nome: etichette di lettere, cifre, «-» e «_» (nomi Windows) separate da punti
      r.kind = Kind::Name;
      auto name = host;
      if (name.endsWith (QLatin1Char ('.'))) name.chop (1);
      auto const labels = name.split (QLatin1Char ('.'));
      bool good = !name.isEmpty () && name.size () <= 253;
      for (auto const& label : labels)
        {
          good = good && !label.isEmpty () && label.size () <= 63
            && !label.startsWith (QLatin1Char ('-')) && !label.endsWith (QLatin1Char ('-'));
          for (auto const c : label)
            good = good && (c.isLetterOrNumber () || QLatin1Char ('-') == c || QLatin1Char ('_') == c);
        }
      // l'ultima etichetta tutta di cifre è un IPv4 sbagliato («pc.12»)
      bool digits {true};
      for (auto const c : labels.last ()) digits = digits && c.isDigit ();
      if (!good || (digits && !labels.last ().isEmpty ())) r.problem = Problem::BadHost;
      return r;
    }

    inline Result check (QString const& text, Field field)
    {
      auto s = text.trimmed ();
      Result r;
      auto fail = [&r] (Problem p) {r.problem = p; return r;};
      if (s.isEmpty ()) return r;
      if (s.contains (QLatin1Char ('/'))) return fail (Problem::BadHost);   // «http://…»

      if (Field::Udp == field || Field::Adif == field)
        {
          if (s.startsWith (QLatin1Char ('['))) return fail (Problem::NoBrackets);
          if (1 == s.count (QLatin1Char (':'))) return fail (Problem::PortHere);
          r = checkBareHost (s);
          if (!r.ok ()) return r;
          QHostAddress const a {r.host};
          if (Field::Adif == field)
            {
              if (Kind::Name == r.kind) return fail (Problem::NeedsIp);
              if (a == QHostAddress {QHostAddress::AnyIPv4} || a == QHostAddress {QHostAddress::AnyIPv6})
                return fail (Problem::Unusable);
              return r;
            }
          if (Kind::Name != r.kind
              && (a == QHostAddress {QHostAddress::AnyIPv4} || a == QHostAddress {QHostAddress::AnyIPv6}
                  || a == QHostAddress {QHostAddress::Broadcast}))
            return fail (Problem::Unusable);
          if (isMacAmbiguous (a)) return fail (Problem::MacAmbiguous);
          return r;
        }

      if (Field::Tci == field)
        {
          auto const hash = s.lastIndexOf (QLatin1Char ('#'));
          if (hash >= 0)
            {
              bool ok {false};
              auto const n = s.mid (hash + 1).trimmed ().toInt (&ok);
              if (!ok || n < 1 || n > 9) return fail (Problem::BadReceiver);
              s = s.left (hash).trimmed ();
              if (s.isEmpty ()) return r;
            }
        }

      QString host;
      QString port;
      bool havePort {false};
      bool bracketed {false};
      if (s.startsWith (QLatin1Char ('[')))
        {
          auto const close = s.indexOf (QLatin1Char (']'));
          if (close < 0) return fail (Problem::Brackets);
          bracketed = true;
          host = s.mid (1, close - 1).trimmed ();
          auto const rest = s.mid (close + 1).trimmed ();
          if (!rest.isEmpty ())
            {
              if (!rest.startsWith (QLatin1Char (':'))) return fail (Problem::Brackets);
              havePort = true;
              port = rest.mid (1).trimmed ();
            }
        }
      else if (s.count (QLatin1Char (':')) > 1)
        {
          // IPv6 scritto senza parentesi: «fe80::1:7300» non si sa dove finisce l'indirizzo
          QHostAddress six;
          return fail (six.setAddress (s) ? Problem::Brackets : Problem::BadHost);
        }
      else
        {
          auto const colon = s.indexOf (QLatin1Char (':'));
          havePort = colon >= 0;
          host = (havePort ? s.left (colon) : s).trimmed ();
          if (havePort) port = s.mid (colon + 1).trimmed ();
        }

      r = checkBareHost (host);
      if (bracketed && Kind::Ipv6 != r.kind) return fail (Problem::BadIpv6);
      if (!r.ok ()) return r;
      if (havePort && !parsePort (port, &r.port)) return fail (Problem::BadPort);
      // CAT e TCI senza computer vogliono dire «questo computer»; cluster e KST no
      if (host.isEmpty () && (Field::Cluster == field || Field::Kst == field)) return fail (Problem::NoHost);
      if (r.multicast) return fail (Problem::MulticastHere);
      QHostAddress const a {r.host};
      if (a == QHostAddress {QHostAddress::Broadcast}) return fail (Problem::Unusable);
      return r;
    }

    // Divide «computer[:porta]» per collegarsi (DX cluster, KST), anche con «[IPv6]:porta».
    // Non controlla niente: un indirizzo strano si prova lo stesso, come prima.
    inline void splitHostPort (QString const& text, quint16 defaultPort, QString * host, quint16 * port)
    {
      auto const s = text.trimmed ();
      auto const close = s.startsWith (QLatin1Char ('[')) ? s.indexOf (QLatin1Char (']')) : -1;
      QString number {QString::number (defaultPort)};
      if (close > 0)
        {
          *host = s.mid (1, close - 1);
          if (s.mid (close + 1).startsWith (QLatin1Char (':'))) number = s.mid (close + 2);
        }
      else
        {
          auto const parts = s.split (QLatin1Char (':'));
          *host = parts.value (0);
          if (parts.size () > 1) number = parts.at (1);
        }
      *port = quint16 (number.toUInt ());
    }

    // Il messaggio da mettere accanto al campo (vuoto se va bene)
    inline QString message (Problem problem)
    {
      char const * text {nullptr};
      switch (problem)
        {
        case Problem::None: break;
        case Problem::BadHost:
          text = QT_TRANSLATE_NOOP ("NbmAddressCheck", "This is not a valid computer name or IP address."); break;
        case Problem::BadIpv4:
          text = QT_TRANSLATE_NOOP ("NbmAddressCheck", "This IPv4 address is not valid: four numbers from 0 to 255 are needed, e.g. 192.168.1.10."); break;
        case Problem::BadIpv6:
          text = QT_TRANSLATE_NOOP ("NbmAddressCheck", "This IPv6 address is not valid."); break;
        case Problem::Brackets:
          text = QT_TRANSLATE_NOOP ("NbmAddressCheck", "Write an IPv6 address in square brackets: [address]:port."); break;
        case Problem::NoBrackets:
          text = QT_TRANSLATE_NOOP ("NbmAddressCheck", "Write the address without square brackets."); break;
        case Problem::BadPort:
          text = QT_TRANSLATE_NOOP ("NbmAddressCheck", "The port must be a number from 1 to 65535."); break;
        case Problem::PortHere:
          text = QT_TRANSLATE_NOOP ("NbmAddressCheck", "Write only the address here; the port has its own field."); break;
        case Problem::NoHost:
          text = QT_TRANSLATE_NOOP ("NbmAddressCheck", "The server name or address is missing."); break;
        case Problem::NeedsIp:
          text = QT_TRANSLATE_NOOP ("NbmAddressCheck", "An IP address is needed here: names do not work (this computer: 127.0.0.1)."); break;
        case Problem::MulticastHere:
          text = QT_TRANSLATE_NOOP ("NbmAddressCheck", "This is a multicast group: the address of one computer is needed here."); break;
        case Problem::MacAmbiguous:
          text = QT_TRANSLATE_NOOP ("NbmAddressCheck", "This multicast group is not supported (ambiguous Ethernet address). Choose another one, e.g. 239.255.0.1."); break;
        case Problem::Unusable:
          text = QT_TRANSLATE_NOOP ("NbmAddressCheck", "Nothing can be sent to this address."); break;
        case Problem::BadReceiver:
          text = QT_TRANSLATE_NOOP ("NbmAddressCheck", "After # write the receiver number, e.g. #2."); break;
        }
      return text ? QCoreApplication::translate ("NbmAddressCheck", text) : QString {};
    }
  }
}

#endif
