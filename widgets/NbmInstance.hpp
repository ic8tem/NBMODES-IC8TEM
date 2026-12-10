// NBMODES-IC8TEM - istanze e vista compatta (GPLv3)
// IC8TEM-Claude (6/12, IC8TEM: «finestra minimale», bozzetto Istanze-compatte-proposta): nome dell'istanza
// avviata con -r (nbmodes.exe -r "IC-9700") e colore dell'istanza. Funzioni pure, senza widget: le prova
// test_nbm_instance.
#ifndef NBM_INSTANCE_HPP
#define NBM_INSTANCE_HPP

#include <QColor>
#include <QImage>
#include <QPainter>
#include <QPen>
#include <QString>

namespace nbm
{
  namespace instance
  {
    // main.cpp mette «<nome programma> - <nome>» quando c'e' -r; senza -r il nome e' vuoto
    inline QString nameFromAppName (QString const& appName)
    {
      int const at = appName.indexOf (QStringLiteral (" - "));
      return at < 0 ? QString {} : appName.mid (at + 3).trimmed ();
    }

    // colore dell'istanza: quello scelto (NBM/Instance/Color, se valido), altrimenti uno di otto colori ben
    // distinti scelto dal nome (sempre lo stesso per lo stesso nome); l'istanza senza nome e' blu
    inline QColor color (QString const& name, QString const& chosen = {})
    {
      QColor const c {chosen};
      if (!chosen.isEmpty () && c.isValid ()) return c;
      static char const * const palette[] = {"#1a73e8", "#d93025", "#139650", "#e37400",
                                             "#8e24aa", "#00897b", "#c2185b", "#5d4037"};
      if (name.isEmpty ()) return QColor {palette[0]};
      // FNV-1a, non qHash: deve dare lo stesso colore a ogni avvio (qHash cambia seme da un avvio all'altro).
      // Con otto colori due nomi possono coincidere: Vista › Colore dell'istanza… sceglie a mano.
      quint32 h = 2166136261u;
      for (QChar const ch : name.toUpper ())
        {
          h ^= ch.unicode ();
          h *= 16777619u;
        }
      return QColor {palette[1 + h % 7]};
    }

    // IC8TEM-Claude (10/12, voce 118): segno dell'istanza in tutte le viste (striscia di 3 px sullo Spettro, icona
    // della barra delle applicazioni). Solo le istanze con nome: quella senza nome resta com'e' sempre stata, quindi
    // nessun colore (QColor non valido = niente striscia e icona di sempre).
    inline QColor markColor (QString const& name, QString const& chosen = {})
    {
      return name.isEmpty () ? QColor {} : color (name, chosen);
    }

    // icona di sempre con un quadratino del colore dell'istanza in basso a destra (bordo bianco), 64x64:
    // si vede anche nelle icone piccole della barra di Windows 7 (16x16: il quadratino resta di 7 px)
    inline QImage markedIcon (QImage const& base, QColor const& c)
    {
      QImage img {64, 64, QImage::Format_ARGB32_Premultiplied};
      img.fill (Qt::transparent);
      QPainter p {&img};
      p.setRenderHint (QPainter::Antialiasing);
      p.setRenderHint (QPainter::SmoothPixmapTransform);
      if (!base.isNull ()) p.drawImage (QRect {0, 0, 64, 64}, base);
      p.setPen (QPen {Qt::white, 3});
      p.setBrush (c.isValid () ? c : QColor {0x1F, 0x6F, 0xD1});
      p.drawRoundedRect (QRectF {34.5, 34.5, 27, 27}, 5, 5);
      return img;
    }

    // identificativo per la barra delle applicazioni (AppUserModelID, Windows 7 e successivi): ogni istanza con nome
    // ha il suo gruppo, cosi' il pulsante mostra la sua icona colorata invece di finire nel gruppo comune con
    // l'icona del programma. Vuoto per l'istanza senza nome (gruppo di sempre). Al massimo 128 caratteri, senza spazi.
    inline QString taskbarId (QString const& name)
    {
      if (name.isEmpty ()) return {};
      QString id = QStringLiteral ("IC8TEM.NBMODES.");
      for (QChar const ch : name.toUpper ())
        id += (ch.unicode () < 128 && (ch.isLetterOrNumber () || ch == QLatin1Char {'-'})) ? ch : QChar {'_'};
      return id.left (128);
    }
  }
}

#endif
