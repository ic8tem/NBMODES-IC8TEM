// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 66): finestra «Info nominativo» (Vista › Info nominativo), come «Call Info» di
// WSJT-Z: DXCC, continente, zone, distanza e azimut da cty.dat e dal log (in grassetto cio' che e' nuovo),
// QSO gia' fatti col nominativo, e un riquadro QRZ.com con nome, indirizzo, locatore ed e-mail.
// QRZ usa solo credenziali gia' messe nel programma (portachiavi "NBMODES-IC8TEM/qrz-xml", utente in
// NBM/QrzXml/User, inseriti con la maschera «Accesso QRZ.com…» della finestra): se mancano il riquadro dice «non configurato» e non parte nessuna richiesta.
// IC8TEM-Claude (11/12, voce 171 = 136 + 137): HamQTH quando QRZ.com non e' configurato (portachiavi
// "NBMODES-IC8TEM/hamqth", utente in NBM/HamQth/User, maschera «Accesso HamQTH…»); la rete sta in
// NbmCallInfoOnline. CallInfoTip: fumetto con gli stessi dati sul Nominativo DX della vista compatta.
#ifndef NBM_CALL_INFO_HPP
#define NBM_CALL_INFO_HPP

#include <functional>

#include <QDialog>
#include <QDateTime>
#include <QHash>
#include <QString>
#include <QStringList>

#include "widgets/NbmCallInfoData.hpp"

class LogBook;
class QSettings;
class QTextBrowser;
class QLabel;
class QTimer;
class QLineEdit;
class QNetworkAccessManager;

namespace nbm
{
  namespace callinfo {class OnlineClient;}

  class CallInfo final : public QDialog
  {
    Q_OBJECT
  public:
    CallInfo (LogBook const& log, QSettings * settings, QWidget * parent = nullptr);
    // stazione DX, mio locatore, banda ADIF (es. "40m") e modo in uso
    void setStation (QString const& call, QString const& grid, QString const& myGrid,
                     QString const& band, QString const& mode);
    void refresh ();
    // maschera «Accesso QRZ.com»: utente in NBM/QrzXml/User, password nel portachiavi del sistema
    void editQrzAccess ();
    // voce 171: maschera «Accesso HamQTH» (NBM/HamQth/User, portachiavi NBMODES-IC8TEM/hamqth)
    void editHamQthAccess ();
    // facts calcolati dall'ultima refresh (per le prove)
    callinfo::Facts const& facts () const {return facts_;}
    // voce 171: dati QRZ.com/HamQTH gia' in memoria (per il fumetto: nessuna richiesta)
    bool cachedOnline (QString const& call, callinfo::Qrz * out) const;
    // prove: gestore di rete finto
    callinfo::OnlineClient * online () const {return online_;}
    // copia del log della finestra, solo se e' aperta (il fumetto la riusa: niente seconda copia)
    callinfo::LogCache * openLogCache () {return isVisible () ? &logCache_ : nullptr;}
    // dati da cty.dat e dal log (la finestra e il fumetto della compatta)
    static callinfo::Facts factsFor (LogBook const&, callinfo::LogCache&, QString const& call, QString const& grid,
                                     QString const& myGrid, QString const& band, QString const& mode);
  protected:
    void hideEvent (QHideEvent *) override;   // voce 89: libera la copia del log
  private:
    void lookupQrz ();
    void showQrz (callinfo::Qrz const&, QString const& status = QString {});
    void editAccess (callinfo::Online which);
    void showOnlineHead ();
    LogBook const& log_;
    QSettings * settings_;
    QString call_, grid_, myGrid_, band_, mode_;
    callinfo::Facts facts_;
    QTextBrowser * local_;
    QTextBrowser * qrz_;
    QLabel * onlineHead_;
    // log letto dal file solo se e' cambiato, liberato a finestra chiusa (voce 89)
    // IC8TEM-Claude (12/12, voce 397 D5, IC8TEM: «Meno RAM»): ora e' un indice (16 byte per QSO), non il log intero
    callinfo::LogCache logCache_;
    // QRZ.com / HamQTH (voce 171)
    callinfo::OnlineClient * online_;
  };

  // IC8TEM-Claude (11/12, voce 171 = 136, voce 66: «fumetto nella vista compatta»): passando col mouse sul
  // Nominativo DX della compatta compare un fumetto con i dati della finestra, senza aprirla. Calcolo pigro: solo
  // quando Qt chiede il fumetto; il log si legge al primo fumetto e si libera 60 s dopo l'ultimo (PC vecchi);
  // l'ultimo testo si riusa se nominativo, locatore, banda, modo e log non sono cambiati. Nessuna rete in piu'.
  class CallInfoTip final : public QObject
  {
  public:
    struct Station
    {
      bool on {false};    // falso = si lascia il fumetto normale del campo (viste normale, MSHV, JTDX)
      QString call, grid, myGrid, band, mode;
    };
    using StationFn = std::function<Station ()>;
    using OnlineFn = std::function<bool (QString const& call, callinfo::Qrz * out)>;
    using CacheFn = std::function<callinfo::LogCache * ()>;
    CallInfoTip (LogBook const&, QWidget * field, StationFn station, OnlineFn online, QObject * parent,
                 CacheFn shared = {});
    QString text ();          // testo del fumetto adesso (vuoto = niente fumetto nostro)
    int computed () const {return computed_;}   // prove: quante volte e' stato rifatto il calcolo
    int cachedRecords () const {return cache_.cached ();}   // voce 397 D5: QSO nell'indice (0 = liberato)
    void releaseNow ();       // prove: come allo scadere dei 60 s
  protected:
    bool eventFilter (QObject *, QEvent *) override;
  private:
    LogBook const& log_;
    QWidget * field_;
    StationFn station_;
    OnlineFn online_;
    CacheFn shared_;
    callinfo::LogCache cache_;
    QTimer * release_;
    QString lastKey_;
    QString lastHtml_;
    int computed_ {0};
  };
}

#endif
