// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 66): parte pura della finestra «Info nominativo» (come «Call Info» di WSJT-Z):
// distanza e azimut dai locatori, QSO gia' fatti col nominativo letti dal log ADIF, testo della scheda con
// in grassetto cio' che e' nuovo, lettura della risposta XML di QRZ.com. Niente rete e niente file qui:
// si prova con una QtTest su un log finto e una risposta XML finta.
#ifndef NBM_CALL_INFO_DATA_HPP
#define NBM_CALL_INFO_DATA_HPP

#include <algorithm>
#include <cmath>

#include <QByteArray>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QCoreApplication>
#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QByteArrayList>
#include <QList>
#include <QPair>
#include <QVector>
#include <QXmlStreamReader>
#include <QtMath>

#include "widgets/NbmLogBook.hpp"

namespace nbm
{
  namespace callinfo
  {
    inline QString tr (char const * s) {return QCoreApplication::translate ("nbm::CallInfo", s);}

    // centro del quadrato (4 caratteri) o del sottoquadrato (6); longitudine positiva a Est
    inline bool gridToLatLon (QString const& grid, double& lat, double& lon)
    {
      auto const g = grid.trimmed ().toUpper ();
      if (g.size () < 4) return false;
      auto const a = [&] (int i) {return g.at (i).unicode ();};
      if (a (0) < 'A' || a (0) > 'R' || a (1) < 'A' || a (1) > 'R'
          || a (2) < '0' || a (2) > '9' || a (3) < '0' || a (3) > '9') return false;
      lon = (a (0) - 'A') * 20. + (a (2) - '0') * 2. - 180.;
      lat = (a (1) - 'A') * 10. + (a (3) - '0') * 1. - 90.;
      if (g.size () >= 6 && a (4) >= 'A' && a (4) <= 'X' && a (5) >= 'A' && a (5) <= 'X')
        {
          lon += (a (4) - 'A') * (2. / 24.) + 1. / 24.;
          lat += (a (5) - 'A') * (1. / 24.) + 0.5 / 24.;
        }
      else
        {
          lon += 1.;
          lat += 0.5;
        }
      return true;
    }

    // ortodromia: distanza in km e azimut iniziale in gradi (0 = Nord, in senso orario)
    inline void distanceAzimuth (double lat1, double lon1, double lat2, double lon2, double& km, double& az)
    {
      auto const p1 = qDegreesToRadians (lat1), p2 = qDegreesToRadians (lat2);
      auto const dl = qDegreesToRadians (lon2 - lon1);
      auto const c = qBound (-1., std::sin (p1) * std::sin (p2) + std::cos (p1) * std::cos (p2) * std::cos (dl), 1.);
      km = std::acos (c) * 6371.;
      auto a = qRadiansToDegrees (std::atan2 (std::sin (dl) * std::cos (p2),
                                              std::cos (p1) * std::sin (p2) - std::sin (p1) * std::cos (p2) * std::cos (dl)));
      if (a < 0.) a += 360.;
      az = a;
    }

    // QSO gia' fatti con il nominativo (stesso nominativo, maiuscole o minuscole non contano)
    struct History
    {
      int qsos {0};
      QStringList bands;        // come nel log, senza doppioni, in ordine di comparsa
      QStringList modes;
      QString lastDate;         // AAAA-MM-GG
      QString lastBand;
      QString lastMode;
      QString name;             // NAME dell'ultimo QSO che lo ha
    };

    inline QString adifMode (QString const& rec)
    {
      auto const sub = nbm::logbook::field (rec, "SUBMODE");
      return sub.isEmpty () ? nbm::logbook::field (rec, "MODE").toUpper () : sub.toUpper ();
    }

    inline History history (QString const& call, QStringList const& records)
    {
      History h;
      auto const c = call.trimmed ().toUpper ();
      if (c.isEmpty ()) return h;
      QString last;
      for (auto const& r : records)
        {
          if (!r.contains (c, Qt::CaseInsensitive)) continue;   // voce 89: scarta subito i QSO di altri nominativi
          if (nbm::logbook::field (r, "CALL").trimmed ().toUpper () != c) continue;
          ++h.qsos;
          auto const band = nbm::logbook::field (r, "BAND").toLower ();
          auto const mode = adifMode (r);
          if (!band.isEmpty () && !h.bands.contains (band)) h.bands << band;
          if (!mode.isEmpty () && !h.modes.contains (mode)) h.modes << mode;
          auto const when = nbm::logbook::field (r, "QSO_DATE") + nbm::logbook::field (r, "TIME_ON");
          if (when >= last)
            {
              last = when;
              h.lastBand = band;
              h.lastMode = mode;
              auto const d = nbm::logbook::field (r, "QSO_DATE");
              h.lastDate = d.size () == 8 ? d.left (4) + '-' + d.mid (4, 2) + '-' + d.right (2) : d;
            }
          auto const n = nbm::logbook::field (r, "NAME").trimmed ();
          if (!n.isEmpty ()) h.name = n;
        }
      return h;
    }

    // dati della scheda (da cty.dat e dal log); i flag "nuovo" dicono cosa non e' ancora nel log
    struct Facts
    {
      QString call;
      QString grid;
      QString band;             // banda in uso: «nuovo» vale su questa banda (vuota = su tutte)
      QString entity;           // vuoto = nominativo non trovato in cty.dat
      QString prefix;
      QString continent;
      int cqZone {0};
      int ituZone {0};
      bool haveDistance {false};
      double km {0.};
      double azimuth {0.};
      bool distanceFromGrid {false};   // falso = dal centro dell'entita' (cty.dat)
      bool newCall {false};
      bool newDxcc {false};
      bool newGrid {false};
      bool newContinent {false};
      bool newCq {false};
      bool newItu {false};
      History hist;
    };

    // distanza e azimut dal mio locatore: dal suo locatore se c'e', altrimenti dal centro dell'entita'
    // di cty.dat (che ha la longitudine positiva a OVEST)
    inline void setDistance (Facts& f, QString const& myGrid, bool haveCty, double ctyLat, double ctyLonWest)
    {
      f.haveDistance = false;
      double la1, lo1, la2, lo2;
      if (!gridToLatLon (myGrid, la1, lo1)) return;
      if (gridToLatLon (f.grid, la2, lo2)) f.distanceFromGrid = true;
      else if (haveCty) {la2 = ctyLat; lo2 = -ctyLonWest; f.distanceFromGrid = false;}
      else return;
      distanceAzimuth (la1, lo1, la2, lo2, f.km, f.azimuth);
      f.haveDistance = true;
    }

    inline QString esc (QString const& s) {return s.toHtmlEscaped ();}

    // una riga «nome: valore», in grassetto se nuovo
    inline QString row (QString const& name, QString const& value, bool isNew, QString const& band = QString {})
    {
      auto v = esc (value);
      if (isNew) v = QStringLiteral ("<b>%1 (%2)</b>").arg (v, esc (band.isEmpty () ? tr ("new") : tr ("new on %1").arg (band)));
      return QStringLiteral ("<tr><td style=\"color:#5B6475;padding-right:10px\">%1</td><td>%2</td></tr>")
        .arg (esc (name), v);
    }

    // titlePt: 15 nella finestra, piu' piccolo nel fumetto della vista compatta (voce 171)
    inline QString html (Facts const& f, int titlePt = 15)
    {
      if (f.call.isEmpty ()) return QStringLiteral ("<p style=\"color:#5B6475\">%1</p>").arg (esc (tr ("No DX call")));
      QString s = QStringLiteral ("<p style=\"font-size:%2pt\">%1</p><table>").arg (f.newCall ? "<b>" + esc (f.call) + "</b>" : esc (f.call))
        .arg (titlePt);
      if (f.newCall)
        s += QStringLiteral ("<tr><td style=\"color:#5B6475;padding-right:10px\">%1</td><td><b>%2</b></td></tr>")
          .arg (esc (tr ("Callsign")), esc (f.hist.qsos > 0 && !f.band.isEmpty () ? tr ("new on %1").arg (f.band) : tr ("never worked")));
      if (f.entity.isEmpty ())
        s += row (tr ("DXCC"), tr ("not found in cty.dat"), false);
      else
        {
          s += row (tr ("DXCC"), f.prefix.isEmpty () ? f.entity : f.entity + " (" + f.prefix + ")", f.newDxcc, f.band);
          s += row (tr ("Continent"), f.continent, f.newContinent, f.band);
          s += row (tr ("CQ zone"), QString::number (f.cqZone), f.newCq, f.band);
          s += row (tr ("ITU zone"), QString::number (f.ituZone), f.newItu, f.band);
        }
      if (!f.grid.isEmpty ()) s += row (tr ("Locator"), f.grid, f.newGrid, f.band);
      if (f.haveDistance)
        {
          auto d = QStringLiteral ("%1 km, %2°").arg (qRound (f.km)).arg (qRound (f.azimuth) % 360);
          if (!f.distanceFromGrid) d += " " + tr ("(from the DXCC centre)");
          s += row (tr ("Distance, azimuth"), d, false);
        }
      if (f.hist.qsos > 0)
        {
          s += row (tr ("QSOs in the log"), QString::number (f.hist.qsos), false);
          s += row (tr ("Last QSO"), QStringList {f.hist.lastDate, f.hist.lastBand, f.hist.lastMode}.join (' ').simplified (), false);
          if (!f.hist.bands.isEmpty ()) s += row (tr ("Bands"), f.hist.bands.join (", "), false);
          if (!f.hist.modes.isEmpty ()) s += row (tr ("Modes"), f.hist.modes.join (", "), false);
          if (!f.hist.name.isEmpty ()) s += row (tr ("Name (log)"), f.hist.name, false);
        }
      s += "</table>";
      return s;
    }

    // risposta di https://xmldata.qrz.com/xml/current/ (prima l'accesso con la chiave di sessione, poi il nominativo)
    struct Qrz
    {
      QString sessionKey;
      QString error;
      QString call;
      QString name;             // nome e cognome
      QString addr1;
      QString addr2;
      QString country;
      QString grid;
      QString email;
      QString service;          // voce 171: «QRZ.com» o «HamQTH» (da dove vengono i dati)
      bool found () const {return !call.isEmpty ();}
    };

    inline Qrz parseQrz (QByteArray const& xml)
    {
      Qrz q;
      QString fname, lname;
      QXmlStreamReader r {xml};
      bool inCallsign = false;
      while (!r.atEnd ())
        {
          auto const t = r.readNext ();
          if (t == QXmlStreamReader::StartElement)
            {
              auto const n = r.name ().toString ().toLower ();
              if (n == "callsign") {inCallsign = true; continue;}
              if (n == "key") q.sessionKey = r.readElementText ().trimmed ();
              else if (n == "error") q.error = r.readElementText ().trimmed ();
              else if (inCallsign)
                {
                  auto const v = r.readElementText ().trimmed ();
                  if (n == "call") q.call = v.toUpper ();
                  else if (n == "fname") fname = v;
                  else if (n == "name") lname = v;
                  else if (n == "addr1") q.addr1 = v;
                  else if (n == "addr2") q.addr2 = v;
                  else if (n == "country") q.country = v;
                  else if (n == "grid") q.grid = v.toUpper ();
                  else if (n == "email") q.email = v;
                }
            }
          else if (t == QXmlStreamReader::EndElement && r.name ().toString ().toLower () == "callsign")
            inCallsign = false;
        }
      q.name = (fname + ' ' + lname).simplified ();
      q.service = QStringLiteral ("QRZ.com");
      return q;
    }

    // riquadro QRZ: status = «non configurato», «ricerca…», errore; altrimenti i dati trovati
    inline QString qrzHtml (Qrz const& q, QString const& status = QString {})
    {
      if (!status.isEmpty ()) return QStringLiteral ("<p style=\"color:#5B6475\">%1</p>").arg (esc (status));
      if (!q.found ())
        return QStringLiteral ("<p style=\"color:#5B6475\">%1</p>")
          .arg (esc (q.error.isEmpty () ? tr ("Not found on %1").arg (q.service.isEmpty () ? QStringLiteral ("QRZ.com") : q.service)
                     : q.error));
      QString s = "<table>";
      if (!q.name.isEmpty ()) s += row (tr ("Name"), q.name, false);
      auto const addr = QStringList {q.addr1, q.addr2, q.country}.join (", ").replace (QRegularExpression {"(, )+"}, ", ");
      auto const a = addr.trimmed ().remove (QRegularExpression {"^, |, $"});
      if (!a.isEmpty ()) s += row (tr ("Address"), a, false);
      if (!q.grid.isEmpty ()) s += row (tr ("Locator"), q.grid, false);
      if (!q.email.isEmpty ()) s += row (tr ("E-mail"), q.email, false);
      return s + "</table>";
    }

    // IC8TEM-Claude (11/12, voce 171 = 137, voce 66: «nome/indirizzo/locatore da QRZ.com XML se c'e' l'abbonamento,
    // altrimenti HamQTH»): HamQTH e' gratuito. Accesso: https://www.hamqth.com/xml.php?u=UTENTE&p=PASSWORD ->
    // <session><session_id>…</session_id></session> (vale un'ora); ricerca: ?id=SESSIONE&callsign=…&prg=NBMODES ->
    // <search>…</search>, oppure <session><error>…</error></session> (nominativo non trovato, sessione scaduta,
    // utente o password sbagliati). Tutto qui e' puro: le prove usano solo XML finti.
    enum class Online {None, Qrz, HamQth};

    // QRZ.com ha la precedenza (abbonamento a pagamento, dati piu' completi): se e' configurato HamQTH non si interroga
    inline Online onlineSource (bool qrzReady, bool hamqthReady)
    {
      return qrzReady ? Online::Qrz : hamqthReady ? Online::HamQth : Online::None;
    }

    inline QString onlineName (Online s)
    {
      return s == Online::Qrz ? QStringLiteral ("QRZ.com") : s == Online::HamQth ? QStringLiteral ("HamQTH") : QString {};
    }

    QUrl const kHamQthUrl {QStringLiteral ("https://www.hamqth.com/xml.php")};

    // coppie «chiave=valore» con i valori codificati per intero: un «+», «&» o «=» nella password non deve
    // cambiare significato (QUrlQuery da solo lascia il «+», che il server legge come spazio)
    inline QByteArray formQuery (QList<QPair<QByteArray, QString>> const& items)
    {
      QByteArrayList parts;
      for (auto const& i : items) parts << i.first + '=' + QUrl::toPercentEncoding (i.second);
      return parts.join ('&');
    }

    // corpo della richiesta a QRZ.com: senza chiave accesso + nominativo, con la chiave solo il nominativo
    inline QByteArray qrzBody (QString const& user, QString const& pass, QString const& key, QString const& call)
    {
      if (key.isEmpty ())
        return formQuery ({{"username", user}, {"password", pass}, {"agent", QStringLiteral ("NBMODES-IC8TEM")},
                           {"callsign", call}});
      return formQuery ({{"s", key}, {"callsign", call}});
    }

    // senza sessione: accesso (u, p); con la sessione: ricerca del nominativo (id, callsign, prg)
    inline QUrl hamqthUrl (QString const& user, QString const& pass, QString const& session, QString const& call)
    {
      QUrl u {kHamQthUrl};
      u.setQuery (QString::fromLatin1 (session.isEmpty ()
                                       ? formQuery ({{"u", user}, {"p", pass}})
                                       : formQuery ({{"id", session}, {"callsign", call}, {"prg", QStringLiteral ("NBMODES")}})),
                  QUrl::StrictMode);
      return u;
    }

    // risposta HamQTH nella stessa struttura di QRZ.com (sessionKey = session_id)
    inline Qrz parseHamQth (QByteArray const& xml)
    {
      Qrz q;
      q.service = QStringLiteral ("HamQTH");
      QString nick, adrName, street1, street2, zip, city, adrCountry, country, qth;
      QXmlStreamReader r {xml};
      bool inSearch = false;
      while (!r.atEnd ())
        {
          auto const t = r.readNext ();
          if (t == QXmlStreamReader::StartElement)
            {
              auto const n = r.name ().toString ().toLower ();
              if (n == "search") {inSearch = true; continue;}
              if (n == "session_id") q.sessionKey = r.readElementText ().trimmed ();
              else if (n == "error") q.error = r.readElementText ().trimmed ();
              else if (inSearch)
                {
                  auto const v = r.readElementText ().trimmed ();
                  if (n == "callsign") q.call = v.toUpper ();
                  else if (n == "nick") nick = v;
                  else if (n == "adr_name") adrName = v;
                  else if (n == "adr_street1") street1 = v;
                  else if (n == "adr_street2") street2 = v;
                  else if (n == "adr_zip") zip = v;
                  else if (n == "adr_city") city = v;
                  else if (n == "adr_country") adrCountry = v;
                  else if (n == "country") country = v;
                  else if (n == "qth") qth = v;
                  else if (n == "grid") q.grid = v.toUpper ();
                  else if (n == "email") q.email = v;
                }
            }
          else if (t == QXmlStreamReader::EndElement && r.name ().toString ().toLower () == "search")
            inSearch = false;
        }
      q.name = (adrName.isEmpty () ? nick : adrName).simplified ();
      q.addr1 = QStringList {street1, street2}.join (", ").simplified ();
      if (q.addr1.startsWith (QLatin1String (", "))) q.addr1.remove (0, 2);
      if (q.addr1.endsWith (QLatin1Char (','))) q.addr1.chop (1);
      q.addr2 = (zip + ' ' + (city.isEmpty () ? qth : city)).simplified ();
      q.country = adrCountry.isEmpty () ? country : adrCountry;
      return q;
    }

    // cosa fare con una risposta HamQTH (login = era la richiesta di accesso)
    enum class HamQthStep {Session, Found, NotFound, Expired, Failed};

    inline HamQthStep hamqthStep (bool login, Qrz const& r)
    {
      if (login) return r.sessionKey.isEmpty () ? HamQthStep::Failed : HamQthStep::Session;
      if (r.found ()) return HamQthStep::Found;
      if (r.error.contains (QLatin1String ("not found"), Qt::CaseInsensitive)) return HamQthStep::NotFound;
      // «Session does not exist or expired»: si rifa' l'accesso
      if (r.error.contains (QLatin1String ("session"), Qt::CaseInsensitive)) return HamQthStep::Expired;
      return HamQthStep::Failed;
    }

    // la sessione HamQTH vale un'ora: si rinnova prima (55 min) per non perdere una richiesta
    inline bool hamqthSessionStale (QDateTime const& since, QDateTime const& now, qint64 maxSecs = 55 * 60)
    {
      return !since.isValid () || since.secsTo (now) >= maxSecs || since.secsTo (now) < 0;
    }

    // IC8TEM-Claude (11/12, voce 171 = 136): fumetto del Nominativo DX nella vista compatta. Gli stessi dati della
    // finestra (cty.dat e log, nuovo in grassetto) con il titolo piu' piccolo; QRZ.com/HamQTH solo se gia' in memoria
    // (nessuna richiesta di rete in piu'); in fondo dove trovare il resto
    inline QString tipHtml (Facts const& f, Qrz const& online = Qrz {})
    {
      if (f.call.isEmpty ()) return {};
      QString s = QStringLiteral ("<qt>") + html (f, 11);
      if (online.found ())
        s += QStringLiteral ("<p style=\"margin-top:4px\"><b>%1</b></p>").arg (esc (online.service)) + qrzHtml (online);
      s += QStringLiteral ("<p style=\"color:#5B6475\">%1</p></qt>").arg (esc (tr ("More in View › Callsign info")));
      return s;
    }

    // IC8TEM-Claude (9/12, voce 89): log ADIF letto dal file solo se e' cambiato (solo lettura). release ()
    // libera la copia quando la finestra si chiude; alla riapertura si rilegge
    // IC8TEM-Claude (12/12, voce 397 D5, IC8TEM: «Meno RAM»): prima qui c'era TUTTO il log in UTF-16 (QStringList):
    // con 50.000 QSO (ADIF di 12-20 MB) erano 25-40 MB fissi a finestra aperta, su PC da 4 GB. Ora resta solo un
    // indice compatto: per ogni QSO l'impronta (qHash) del nominativo e la posizione del record nel file, 16 byte
    // (50.000 QSO = circa 800 KB, in un solo blocco). Alla richiesta si leggono dal file solo i record di quel
    // nominativo e si passano a history (), che li filtra come prima: risultato identico.
    // Equivalenza col vecchio percorso (QFile in modo Text + fromUtf8 + logbook::parse):
    //  - il nominativo dell'indice e' field (record, "CALL").trimmed ().toUpper () calcolato sullo STESSO testo del
    //    record (stessa regex, stesse maiuscole, nessuna regola sui /P: come history ()); le collisioni di impronta
    //    portano solo record in piu', che history () scarta;
    //  - il modo Text di Qt 5 toglie tutti i '\r' prima di cercare <EOH>/<EOR>: qui si saltano allo stesso modo
    //    (anche dentro i valori: le lunghezze dei campi restano quelle di prima);
    //  - <EOH> e <EOR> senza distinzione di maiuscole, record prima del primo <EOH> scartati, record vuoti ignorati,
    //    record finale senza <EOR> ignorato: come logbook::parse;
    //  - i record di un nominativo tornano nell'ordine del file (conta per «ultimo QSO» a pari data e per il nome).
    class LogCache
    {
    public:
      // record del nominativo (piu' eventuali collisioni di impronta), nell'ordine del file
      QStringList recordsOf (QString const& path, QString const& call)
      {
        QStringList out;
        auto const c = call.trimmed ().toUpper ();
        if (c.isEmpty ()) return out;
        refreshIndex (path);
        if (entries_.isEmpty ()) return out;
        // posizioni vecchie su un file cambiato senza cambiare data e dimensione: si rifa' l'indice una volta
        if (!readRecords (c, true, out))
          {
            build ();
            out.clear ();
            readRecords (c, false, out);
          }
        return out;
      }
      History history (QString const& path, QString const& call)
      {
        return callinfo::history (call, recordsOf (path, call));
      }
      void release ()
      {
        QVector<Entry> {}.swap (entries_);
        path_.clear ();
        stamp_ = {};
        size_ = -1;
        count_ = 0;
      }
      int cached () const {return count_;}                   // record non vuoti nell'indice (0 = liberato)
      qint64 indexBytes () const {return qint64 (entries_.capacity ()) * qint64 (sizeof (Entry));}
    private:
      struct Entry
      {
        qint64 offset;          // inizio del record nel file (byte)
        quint32 length;         // byte fino al '<' di <EOR> escluso ('\r' compresi)
        uint hash;              // qHash del nominativo come lo confronta history ()
      };

      static uint keyHash (QString const& key) {return qHash (key, 0u);}

      void refreshIndex (QString const& path)
      {
        QFileInfo const fi {path};
        if (path != path_ || !fi.exists () || fi.lastModified () != stamp_ || fi.size () != size_)
          {
            path_ = path;
            stamp_ = fi.lastModified ();
            size_ = fi.size ();
            build ();
          }
      }

      // lettura a blocchi (64 KB): in memoria solo il blocco e il record corrente, mai il log intero
      void build ()
      {
        QVector<Entry> {}.swap (entries_);
        count_ = 0;
        QFile f {path_};
        // IC8TEM-Claude (12/12, voce 397 D5, revisione): file bloccato da un altro programma -> si riprova alla
        // richiesta dopo (size_ = -1), altrimenti l'indice vuoto restava finche' il log non cambiava
        if (path_.isEmpty () || !f.open (QIODevice::ReadOnly)) {size_ = -1; return;}
        QByteArray chunk;
        chunk.resize (64 * 1024);
        QByteArray cur;             // byte del record corrente, senza '\r'
        cur.reserve (2048);
        qint64 base = 0;            // posizione nel file del primo byte del blocco
        qint64 recStart = 0;
        qint64 tagStart = 0;        // posizione del '<' del possibile <EOR>/<EOH>
        int state = 0;              // 0 niente, 1 '<', 2 '<E', 3 '<EO', 4 '<EOR', 5 '<EOH'
        bool eoh = false;
        while (true)
          {
            auto const n = f.read (chunk.data (), chunk.size ());
            if (n <= 0) break;
            char const * const p = chunk.constData ();
            for (qint64 i = 0; i < n; ++i)
              {
                char const ch = p[i];
                if (ch == '\r') continue;   // come QIODevice::Text di Qt 5
                cur.append (ch);
                char const u = (ch >= 'a' && ch <= 'z') ? char (ch - 32) : ch;
                switch (state)
                  {
                  case 1: state = u == 'E' ? 2 : 0; break;
                  case 2: state = u == 'O' ? 3 : 0; break;
                  case 3: state = u == 'R' ? 4 : u == 'H' ? 5 : 0; break;
                  case 4:
                  case 5:
                    if (u == '>')
                      {
                        auto const pos = base + i;
                        if (state == 4)
                          {
                            cur.chop (5);
                            addRecord (cur, recStart, tagStart);
                            cur.truncate (0);
                            recStart = pos + 1;
                          }
                        else if (!eoh)
                          {
                            // primo <EOH>: quello che c'era prima e' l'intestazione (come logbook::parse)
                            eoh = true;
                            entries_.clear ();
                            count_ = 0;
                            cur.truncate (0);
                            recStart = pos + 1;
                          }
                        state = 0;
                        continue;
                      }
                    state = 0;
                    break;
                  default: break;
                  }
                if (state == 0 && ch == '<') {state = 1; tagStart = base + i;}
              }
            base += n;
          }
        // impronte in ordine, a parita' nell'ordine del file
        std::stable_sort (entries_.begin (), entries_.end (),
                          [] (Entry const& a, Entry const& b) {return a.hash < b.hash;});
        entries_.squeeze ();
      }

      void addRecord (QByteArray const& bytes, qint64 start, qint64 end)
      {
        auto const rec = QString::fromUtf8 (bytes).trimmed ();
        if (rec.isEmpty ()) return;
        ++count_;
        auto const key = nbm::logbook::field (rec, QStringLiteral ("CALL")).trimmed ().toUpper ();
        if (key.isEmpty () || end - start > qint64 (0xFFFFFFFFu)) return;
        entries_.append (Entry {start, quint32 (end - start), keyHash (key)});
      }

      // verify: il record deve finire ancora con <EOR> (falso = indice vecchio, da rifare)
      bool readRecords (QString const& key, bool verify, QStringList& out) const
      {
        auto const h = keyHash (key);
        auto it = std::lower_bound (entries_.cbegin (), entries_.cend (), h,
                                    [] (Entry const& e, uint v) {return e.hash < v;});
        if (it == entries_.cend () || it->hash != h) return true;
        QFile f {path_};
        if (!f.open (QIODevice::ReadOnly)) return !verify;
        for (; it != entries_.cend () && it->hash == h; ++it)
          {
            if (!f.seek (it->offset)) return !verify;
            auto raw = f.read (qint64 (it->length) + 5);
            if (verify && (raw.size () != qint64 (it->length) + 5
                           || raw.right (5).toUpper () != QByteArrayLiteral ("<EOR>"))) return false;
            raw.truncate (int (qMin<qint64> (raw.size (), it->length)));
            raw.replace ("\r", "");
            auto const rec = QString::fromUtf8 (raw).trimmed ();
            if (!rec.isEmpty ()) out << rec;
          }
        return true;
      }

      QString path_;
      QDateTime stamp_;
      qint64 size_ {-1};
      int count_ {0};
      QVector<Entry> entries_;
    };
    // maschera «Accesso QRZ.com»: cosa fare al Salva. Password vuota = si tiene quella gia' nel portachiavi
    // (se l'utente non cambia); utente vuoto = si toglie l'accesso; cambio utente = si toglie la vecchia voce.
    struct QrzSave
    {
      QString user;          // da scrivere in NBM/QrzXml/User (vuoto = togliere la chiave)
      bool storePass {false};  // salvare la password nuova per «user»
      QString removeUser;    // voce del portachiavi da togliere (vuoto = nessuna)
    };

    inline QrzSave qrzSavePlan (QString const& oldUser, QString const& newUser, QString const& newPass)
    {
      QrzSave p;
      auto const o = oldUser.trimmed ();
      p.user = newUser.trimmed ();
      if (p.user.isEmpty ())
        {
          p.removeUser = o;
          return p;
        }
      p.storePass = !newPass.isEmpty ();
      if (!o.isEmpty () && o.compare (p.user, Qt::CaseInsensitive) != 0) p.removeUser = o;
      return p;
    }
  }
}

#endif
