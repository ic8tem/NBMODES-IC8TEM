// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 66): finestra «Info nominativo» (Vista › Info nominativo), come «Call Info» di
// WSJT-Z: DXCC, continente, zone, distanza e azimut da cty.dat e dal log (in grassetto cio' che e' nuovo),
// QSO gia' fatti col nominativo, e un riquadro QRZ.com con nome, indirizzo, locatore ed e-mail.
// QRZ usa solo credenziali gia' messe nel programma (portachiavi "NBMODES-IC8TEM/qrz-xml", utente in
// NBM/QrzXml/User, inseriti con la maschera «Accesso QRZ.com…» della finestra): se mancano il riquadro dice «non configurato» e non parte nessuna richiesta.
#ifndef NBM_CALL_INFO_HPP
#define NBM_CALL_INFO_HPP

#include <QDialog>
#include <QDateTime>
#include <QHash>
#include <QString>
#include <QStringList>

#include "widgets/NbmCallInfoData.hpp"

class LogBook;
class QSettings;
class QTextBrowser;
class QNetworkAccessManager;

namespace nbm
{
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
    // facts calcolati dall'ultima refresh (per le prove)
    callinfo::Facts const& facts () const {return facts_;}
  protected:
    void hideEvent (QHideEvent *) override;   // voce 89: libera la copia del log
  private:
    QStringList const& logRecords ();
    void lookupQrz ();
    void showQrz (callinfo::Qrz const&, QString const& status = QString {});
    LogBook const& log_;
    QSettings * settings_;
    QString call_, grid_, myGrid_, band_, mode_;
    callinfo::Facts facts_;
    QTextBrowser * local_;
    QTextBrowser * qrz_;
    // log letto dal file solo se e' cambiato, liberato a finestra chiusa (voce 89)
    callinfo::LogCache logCache_;
    // QRZ
    QNetworkAccessManager * net_ {nullptr};
    QString qrzKey_;
    QString qrzPending_;
    QHash<QString, callinfo::Qrz> qrzCache_;
  };
}

#endif
