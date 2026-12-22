#ifndef PSK_REPORTER_HPP_
#define PSK_REPORTER_HPP_

#include <QObject>
#include <QDateTime>
#include <QString>
#include "Radio.hpp"
#include "pimpl_h.hpp"

class QString;
class Configuration;

class PSKReporter final
  : public QObject
{
  Q_OBJECT

public:
  struct Options
  {
    bool use_tcpip;
    QString eclipse_file_path;
    QString program_info;
    QString destination_host {"report.pskreporter.info"};
    quint16 destination_port {4739};
  };

  explicit PSKReporter (Configuration const *, QString const& program_info);
  explicit PSKReporter (Options const& options);
  ~PSKReporter ();

  void reconnect ();
  // IC8TEM-Claude (22/12, voce 522): «Riconnetti»: al prossimo spot si riprova, senza aspettare i 30-60 s dopo un errore
  void retryNow ();

  void setLocalStation (QString const& call, QString const& grid, QString const& antenna, QString const& rigInformation);

  // Returns false if accepting the spot required dropping an older pending spot (only the first time until the next send).
  bool addRemoteStation (QString const& call, QString const& grid, Radio::Frequency freq, QString const& mode, int snr, QDateTime spotTime);

  //
  // Flush any pending spots to PSK Reporter
  //
  void sendReport (bool last = false);

  //
  // True if current time falls withing a +/- window of a solar eclipse for HamSCI use
  bool eclipse_active(QDateTime now);

  Q_SIGNAL void errorOccurred (QString const& reason);
  Q_SIGNAL void networkOk ();   // IC8TEM-Claude (22/12, voce 522): invio riuscito (in UDP: accettato dalla rete del PC)

private:
  class impl;
  pimpl<impl> m_;
};

#endif
