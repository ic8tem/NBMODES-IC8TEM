// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 409, bozzetto approvato da IC8TEM il 14/12): finestra «Dati aerei». Mostra solo lo
// scambio che Airscatter fa gia' (nessuna richiesta in piu'): elenco degli scambi, tabella di controllo (un aereo per
// riga, usato o scartato e perche'), testo ricevuto e richiesta. Segreti sempre «nascosti». Finestra chiusa = niente
// registrazione (Airscatter chiama add() solo se find() la trova). Tetto: 100 scambi, testo solo dell'ultimo (256 KB),
// 500 aerei. Qui anche l'importazione del file .feed di VHF e Superiori (Virtual Radar Server).
#ifndef NBM_AIR_DATA_WINDOW_HPP
#define NBM_AIR_DATA_WINDOW_HPP

#include <functional>
#include <QDateTime>
#include <QHash>
#include <QList>
#include <QStringList>
#include <QWidget>

#include "NbmAirData.hpp"

class QCheckBox;
class QLabel;
class QNetworkReply;
class QPlainTextEdit;
class QSettings;
class QTableWidget;
class QTabWidget;

namespace nbm
{
  struct AirExchange
  {
    QDateTime utc;
    airdata::Service service {airdata::Service::AirplanesLive};
    QString request;          // metodo e indirizzo, segreti gia' tolti
    QStringList headers;      // intestazioni inviate, Authorization «nascosta»
    QString sentBody;         // corpo inviato (solo la richiesta del token), segreti tolti
    int http {0};
    qint64 ms {0};
    qint64 bytes {0};
    QString limit;
    QString error;
    QByteArray body;          // risposta (solo per l'ultimo scambio; quella del token gia' oscurata)
  };

  namespace airdata
  {
    QString serviceName (Service);
    // scambio da una risposta finita; secrets = valori da non mostrare mai (password, client secret, token)
    AirExchange fromReply (QNetworkReply * reply, Service service, qint64 startedMs, QByteArray const& body,
                           QByteArray const& sentBody, QStringList const& secrets);

    // VHF e Superiori: credenziali nel portachiavi (servizio "NBMODES-IC8TEM/VRS"); indirizzo in NBM/AS/VrsUrl
    struct VrsAccess {QString url; QString user; QString password; bool geoAlt {true}; bool ready () const {return !url.isEmpty () && !user.isEmpty ();}};
    VrsAccess vrsAccess (QSettings * settings);
  }

  class AirDataWindow final : public QWidget
  {
    Q_OBJECT
  public:
    static int constexpr kMaxExchanges = 100;

    AirDataWindow (QSettings * settings, QWidget * parent);
    static AirDataWindow * find (QObject * parent);
    // finestra di importazione del file .feed (vero se importato); nessuna rete
    static bool importVrsFeed (QWidget * parent, QSettings * settings);

    void add (AirExchange const& x);
    // finestre trovate dal calcolo (codice ICAO -> inizio): la tabella dice «usato: finestra hh:mm:ss»
    void setWindows (QHash<QString, QDateTime> const& byHex);
    // perche' non c'e' scambio (Airscatter spento, HF, locatore mancante): chiamato ogni 5 s a finestra aperta
    void setStatusProvider (std::function<QString ()> provider);

    // per le prove
    int exchanges () const;
    QString cell (int row, int column) const;   // tabella di controllo
    QString rawText () const;
    QString requestText () const;

  protected:
    void closeEvent (QCloseEvent * event) override;
    void changeEvent (QEvent * event) override;    // voce 447 A4/A5: ripristino dalla riduzione a icona
    void showEvent (QShowEvent * event) override;

  private:
    void showTable ();
    // IC8TEM-Claude (16/12, voce 447 A4/A5): testo ricevuto e tabella preparati solo quando si vedono
    void fillRaw (bool force);
    void scheduleTable ();
    void flushTable (bool force);
    QByteArray rawBody_;
    bool rawDirty_ {false};
    bool tableDirty_ {false};
    bool tableQueued_ {false};
    QString reasonText (airdata::Row const& r) const;

    QSettings * settings_;
    QLabel * status_;
    QLabel * summary_;
    QTableWidget * list_;
    QTabWidget * tabs_;
    QTableWidget * table_;
    QPlainTextEdit * raw_;
    QPlainTextEdit * request_;
    QCheckBox * onlyUsed_;
    QCheckBox * pause_;
    airdata::Table last_;
    QHash<QString, QDateTime> windows_;
    std::function<QString ()> provider_;
  };
}

#endif
