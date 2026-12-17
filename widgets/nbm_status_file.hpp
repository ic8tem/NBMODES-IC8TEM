#ifndef NBM_STATUS_FILE_HPP
#define NBM_STATUS_FILE_HPP

// NBMODES-IC8TEM voce 134 (IC8TEM 10/12: «un file che si chiami nbmodes_status,
// così lo integro in YA-ROT»): la riga di stato che WSJT-X scrive in
// wsjtx_status.txt, ora scritta anche in nbmodes_status.txt, nella stessa
// cartella (la cartella temporanea dell'istanza).
//
// Formato, una sola riga, campi separati da «;» (come MSHV mshv_status.txt):
//   frequenza RX in MHz col punto;modo;nominativo DX;rapporto;modo TX;locatore DX
//   es. 144.174;FT8;IK0ABC;-15;FT8;JN61   (locatore assente: «n/a»)
// Voce 403 (IC8TEM 16/12: «Azimut HOT nel file di stato»): con la casella HOT accesa e un modo MS, in coda
// tre campi in piu': azimut HOT (gradi interi 0-359);lettera A o B;lato sul terreno N, E, S o W
//   es. 144.36;MSK144;IK0ABC;26;MSK144;JN61;262;A;S
// Altrimenti la riga resta di sei campi come prima: i lettori vecchi (YA-ROT 1.0.1) leggono i primi sei.
// Verifica 451, punto R5-5 (17/12): i campi HOT vanno SOLO in nbmodes_status.txt (YA-ROT 1.0.4 lo legge al posto di
// wsjtx_status.txt quando c'e'); wsjtx_status.txt resta sempre di sei campi, uguale a WSJT-X, per i lettori di terzi.
//
// Funzioni pure per provarle in test_nbm_status_file; la scrittura passa da
// QSaveFile (file temporaneo e poi rinomina) così chi legge non trova mai un
// file a metà.

#include <QByteArray>
#include <QSaveFile>
#include <QString>

namespace nbm
{
  namespace status_file
  {
    // Nomi dei due file, nella stessa cartella
    inline QString wsjtxFileName () {return QStringLiteral ("wsjtx_status.txt");}
    inline QString nbmodesFileName () {return QStringLiteral ("nbmodes_status.txt");}

    // Frequenza in MHz col punto decimale, sempre in locale C (mai la virgola
    // italiana), 12 cifre significative senza zeri in coda come WSJT-X:
    // 144174000 -> «144.174», 7074000 -> «7.074», 10368100000 -> «10368.1»
    inline QString frequencyMHz (quint64 hz)
    {
      return QString::number (hz / 1.e6, 'g', 12);
    }

    // La riga completa, con il fine riga «\n» di WSJT-X (QIODevice::Text lo
    // rende «\r\n» su Windows, come prima)
    inline QString line (quint64 rxHz, QString const& mode, QString const& hisCall,
                         int report, QString const& txMode, QString const& hisGrid,
                         QString const& hot = {})
    {
      QString const grid = hisGrid.isEmpty () ? QStringLiteral ("n/a") : hisGrid;   // Not Available
      return frequencyMHz (rxHz) + ';' + mode + ';' + hisCall + ';'
        + QString::number (report) + ';' + txMode + ';' + grid
        + (hot.isEmpty () ? QString {} : QStringLiteral (";") + hot) + '\n';
    }

    // Verifica 451, R5-5: le due righe dello stesso stato. wsjtx_status.txt sempre di sei campi come WSJT-X;
    // nbmodes_status.txt con i campi HOT in coda, se ci sono
    struct Lines
    {
      QString wsjtx;
      QString nbmodes;
    };

    inline Lines lines (quint64 rxHz, QString const& mode, QString const& hisCall,
                        int report, QString const& txMode, QString const& hisGrid, QString const& hot)
    {
      return {line (rxHz, mode, hisCall, report, txMode, hisGrid),
              line (rxHz, mode, hisCall, report, txMode, hisGrid, hot)};
    }

    // Voce 403: i tre campi HOT in coda alla riga, «262;A;S». Vuoto (nessun campo) se l'azimut non e' valido.
    inline QString hotFields (int azimuth, char letter, char side)
    {
      if (azimuth < 0 || azimuth > 359 || (letter != 'A' && letter != 'B')) return {};
      if (side != 'N' && side != 'E' && side != 'S' && side != 'W') return {};
      return QString::number (azimuth) + QLatin1Char {';'} + QLatin1Char {letter} + QLatin1Char {';'} + QLatin1Char {side};
    }

    // Scrittura atomica: QSaveFile scrive un file temporaneo accanto e poi lo
    // rinomina sul vero. Se la rinomina non riesce (su Windows un lettore che
    // tiene il file aperto senza condivisione la blocca) si scrive il file
    // direttamente, come faceva WSJT-X: meglio un file aggiornato che vecchio.
    // Ritorna false solo se anche la scrittura diretta fallisce; *error ha il motivo.
    inline bool writeAtomic (QString const& path, QString const& text, QString * error = nullptr)
    {
      QByteArray const bytes = text.toUtf8 ();
      {
        QSaveFile f {path};
        if (f.open (QIODevice::WriteOnly | QIODevice::Text)
            && f.write (bytes) == bytes.size ()
            && f.commit ())
          {
            return true;
          }
      }
      QFile f {path};
      if (f.open (QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)
          && f.write (bytes) == bytes.size ())
        {
          f.close ();
          return true;
        }
      if (error) *error = f.errorString ();
      return false;
    }
  }
}

#endif
