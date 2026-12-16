// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmAirData.hpp"

#include <algorithm>
#include <cmath>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QUrlQuery>
#include <QXmlStreamReader>

namespace nbm
{
  namespace airdata
  {
    namespace
    {
      // stesso primo filtro di aircraft::windows(): sotto 5000 ft o 60 nodi l'aereo non da' finestre
      void classify (Row & r)
      {
        if (r.reason != Reason::Used) return;
        if (r.altFt < 5000.0) r.reason = Reason::LowAltitude;
        else if (r.gsKt < 60.0) r.reason = Reason::Slow;
      }

      int ageFrom (double nowS, double posS)
      {
        if (!(nowS > 0.0) || !(posS > 0.0)) return -1;
        return std::max (0, int (std::lround (nowS - posS)));
      }
    }

    Table controlTable (Service service, QByteArray const& json, QDateTime const& nowUtc, bool vrsGeoAlt, int maxRows)
    {
      Table t;
      if (json.trimmed ().isEmpty ())
        {
          t.error = QStringLiteral ("empty");
          return t;
        }
      QJsonParseError pe;
      auto const doc = QJsonDocument::fromJson (json, &pe);
      if (pe.error != QJsonParseError::NoError || !doc.isObject ())
        {
          t.error = pe.error != QJsonParseError::NoError ? pe.errorString () + QStringLiteral (" @%1").arg (pe.offset)
                                                         : QStringLiteral ("not an object");
          return t;
        }
      auto const root = doc.object ();
      QList<Row> all;
      double const nowS = nowUtc.toMSecsSinceEpoch () / 1000.0;
      switch (service)
        {
        case Service::AirplanesLive:
          for (auto const& v : root.value ("ac").toArray ())
            {
              auto const o = v.toObject ();
              Row r;
              r.hex = o.value ("hex").toString ();
              r.flight = o.value ("flight").toString ().trimmed ();
              r.type = o.value ("t").toString ();
              r.hasPos = o.contains ("lat") && o.contains ("lon");
              r.lat = o.value ("lat").toDouble ();
              r.lon = o.value ("lon").toDouble ();
              auto const alt = o.value ("alt_baro");
              r.hasAlt = alt.isDouble ();
              r.altFt = alt.toDouble ();
              r.gsKt = o.value ("gs").toDouble ();
              r.trackDeg = o.value ("track").toDouble ();
              if (o.value ("seen_pos").isDouble ()) r.ageS = int (std::lround (o.value ("seen_pos").toDouble ()));
              if (!r.hasPos) r.reason = Reason::NoPosition;
              else if (!r.hasAlt) r.reason = alt.toString () == QLatin1String {"ground"} ? Reason::OnGround : Reason::NoAltitude;
              classify (r);
              all << r;
            }
          break;
        case Service::OpenSky:
          {
            double const serverS = root.value ("time").toDouble ();
            for (auto const& v : root.value ("states").toArray ())
              {
                auto const s = v.toArray ();
                Row r;
                r.hex = s.size () > 0 ? s[0].toString () : QString {};
                r.flight = s.size () > 1 ? s[1].toString ().trimmed () : QString {};
                r.hasPos = s.size () >= 11 && s[5].isDouble () && s[6].isDouble ();
                r.lon = s.size () > 5 ? s[5].toDouble () : 0.0;
                r.lat = s.size () > 6 ? s[6].toDouble () : 0.0;
                r.hasAlt = s.size () > 7 && s[7].isDouble ();
                r.altFt = r.hasAlt ? s[7].toDouble () / 0.3048 : 0.0;
                r.gsKt = s.size () > 9 ? s[9].toDouble () * 3600.0 / 1852.0 : 0.0;
                r.trackDeg = s.size () > 10 ? s[10].toDouble () : 0.0;
                if (s.size () > 3) r.ageS = ageFrom (serverS > 0 ? serverS : nowS, s[3].toDouble ());
                if (!r.hasPos) r.reason = Reason::NoPosition;
                else if (s[8].toBool ()) r.reason = Reason::OnGround;
                else if (!r.hasAlt) r.reason = Reason::NoAltitude;
                classify (r);
                all << r;
              }
          }
          break;
        case Service::Vrs:
          {
            double const serverS = root.value ("stm").toDouble () / 1000.0;
            for (auto const& v : root.value ("acList").toArray ())
              {
                auto const o = v.toObject ();
                Row r;
                r.hex = o.value ("Icao").toString ();
                r.flight = o.value ("Call").toString ().trimmed ();
                r.type = o.value ("Type").toString ();
                r.hasPos = o.value ("Lat").isDouble () && o.value ("Long").isDouble ();
                r.lat = o.value ("Lat").toDouble ();
                r.lon = o.value ("Long").toDouble ();
                auto const alt = vrsGeoAlt && o.value ("GAlt").isDouble () ? o.value ("GAlt") : o.value ("Alt");
                r.hasAlt = alt.isDouble ();
                r.altFt = alt.toDouble ();
                r.gsKt = o.value ("Spd").toDouble ();
                r.trackDeg = o.value ("Trak").toDouble ();
                if (o.value ("PosTime").isDouble ())
                  r.ageS = ageFrom (serverS > 0 ? serverS : nowS, o.value ("PosTime").toDouble () / 1000.0);
                if (!r.hasPos) r.reason = Reason::NoPosition;
                else if (o.value ("Gnd").toBool ()) r.reason = Reason::OnGround;
                else if (!r.hasAlt) r.reason = Reason::NoAltitude;
                classify (r);
                all << r;
              }
          }
          break;
        case Service::OpenSkyToken:
          break;   // risposta del token: niente aerei
        }
      t.total = all.size ();
      std::stable_sort (all.begin (), all.end (), [] (Row const& a, Row const& b) {
          return (a.reason == Reason::Used) > (b.reason == Reason::Used);
        });
      for (auto const& r : all) if (r.reason == Reason::Used) ++t.used;
      if (all.size () > maxRows) all.erase (all.begin () + std::max (0, maxRows), all.end ());
      t.rows = all;
      return t;
    }

    QString hide (QString text, QStringList secrets, QString const& hidden)
    {
      std::sort (secrets.begin (), secrets.end (), [] (QString const& a, QString const& b) {return a.size () > b.size ();});
      for (auto const& s : secrets)
        {
          if (s.size () < 3) continue;   // un segreto di 1-2 caratteri cancellerebbe mezzo testo
          QStringList const forms {s, QString::fromLatin1 (QUrl::toPercentEncoding (s)),
                                   QString::fromLatin1 (QUrl::toPercentEncoding (s, {}, "~")).replace (QStringLiteral ("%20"), QStringLiteral ("+")),
                                   QString::fromLatin1 (s.toUtf8 ().toBase64 ())};
          for (auto const& form : forms) text.replace (form, hidden, Qt::CaseInsensitive);
        }
      return text;
    }

    QString hideJsonSecrets (QString text, QString const& hidden)
    {
      static QRegularExpression const re {
        R"re(("(?:access_token|refresh_token|id_token|client_secret|password|token)"\s*:\s*)"(?:[^"\\]|\\.)*")re",
        QRegularExpression::CaseInsensitiveOption};
      return text.replace (re, QStringLiteral ("\\1\"") + hidden + '"');
    }

    QString hideFormSecrets (QString text, QString const& hidden)
    {
      static QRegularExpression const re {R"((^|&)(client_id|client_secret|password|username|refresh_token)=[^&]*)",
                                          QRegularExpression::CaseInsensitiveOption};
      return text.replace (re, QStringLiteral ("\\1\\2=") + hidden);
    }

    QString headerLine (QByteArray const& name, QByteArray const& value, QString const& hidden)
    {
      auto const n = name.toLower ();
      bool const secret = n == "authorization" || n == "proxy-authorization" || n == "cookie" || n == "set-cookie";
      return QString::fromLatin1 (name) + QStringLiteral (": ") + (secret ? hidden : QString::fromLatin1 (value));
    }

    QString rateLimit (QList<QPair<QByteArray, QByteArray>> const& headers)
    {
      for (auto const& h : headers)
        {
          auto const n = h.first.toLower ();
          if (n.contains ("limit") && n.contains ("remaining")) return QString::fromLatin1 (h.second).trimmed ().left (20);
        }
      for (auto const& h : headers)
        if (h.first.toLower ().contains ("retry-after")) return QStringLiteral ("0 (%1 s)").arg (QString::fromLatin1 (h.second).trimmed ().left (12));
      return {};
    }

    QString displayText (QByteArray const& body, int maxBytes, bool * cut)
    {
      QJsonParseError pe;
      auto const doc = QJsonDocument::fromJson (body, &pe);
      QByteArray text = pe.error == QJsonParseError::NoError && !doc.isNull () ? doc.toJson (QJsonDocument::Indented) : body;
      bool const over = text.size () > maxBytes;
      if (cut) *cut = over;
      if (over) text.truncate (maxBytes);
      return QString::fromUtf8 (text);
    }

    VrsFeed parseVrsFeed (QByteArray const& xml)
    {
      VrsFeed f;
      QXmlStreamReader r {xml};
      bool root = false;
      while (!r.atEnd ())
        {
          if (!r.readNextStartElement ()) continue;
          auto const name = r.name ().toString ();
          if (!root)
            {
              root = true;
              if (name != QLatin1String {"VRSWebServerServerSettings"})
                {
                  f.error = QStringLiteral ("not a Virtual Radar Server feed");
                  return f;
                }
              continue;
            }
          auto const value = r.readElementText ().trimmed ();
          if (name == QLatin1String {"URL"}) f.url = value;
          else if (name == QLatin1String {"Username"}) f.user = value;
          else if (name == QLatin1String {"Password"}) f.password = value;
          else if (name == QLatin1String {"UseGeoAlt"}) f.geoAlt = value.compare (QLatin1String {"false"}, Qt::CaseInsensitive) != 0;
        }
      if (r.hasError () && f.url.isEmpty ()) f.error = r.errorString ();
      else if (!root) f.error = QStringLiteral ("empty file");
      else
        {
          QUrl const u {QString {f.url}.replace (QStringLiteral ("%LASTDV%"), QStringLiteral ("-1"))};
          if (f.url.isEmpty () || !u.isValid () || u.host ().isEmpty ()
              || (u.scheme () != QLatin1String {"http"} && u.scheme () != QLatin1String {"https"}))
            f.error = QStringLiteral ("no valid URL");
        }
      return f;
    }

    QUrl vrsRequestUrl (QString const& feedUrl, double latMin, double lonMin, double latMax, double lonMax)
    {
      QUrl u {QString {feedUrl}.replace (QStringLiteral ("%LASTDV%"), QStringLiteral ("-1"))};
      // revisione: restano gli altri parametri del file (es. «feed=2»), si tolgono solo ldv e stm
      QUrlQuery q {u};
      q.removeAllQueryItems ("ldv");
      q.removeAllQueryItems ("stm");
      for (auto const* k : {"fNBnd", "fSBnd", "fWBnd", "fEBnd"}) q.removeAllQueryItems (k);
      q.addQueryItem ("fNBnd", QString::number (latMax, 'f', 3));
      q.addQueryItem ("fSBnd", QString::number (latMin, 'f', 3));
      q.addQueryItem ("fWBnd", QString::number (lonMin, 'f', 3));
      q.addQueryItem ("fEBnd", QString::number (lonMax, 'f', 3));
      u.setQuery (q);
      u.setUserInfo ({});   // l'utente va solo nell'intestazione, mai nell'indirizzo mostrato
      return u;
    }

    QByteArray basicAuth (QString const& user, QString const& password)
    {
      return "Basic " + (user + ':' + password).toUtf8 ().toBase64 ();
    }
  }
}
