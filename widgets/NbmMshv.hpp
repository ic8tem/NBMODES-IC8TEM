// NBMODES-IC8TEM - MSHV in parallelo per i confronti (GPLv3)
// IC8TEM-Claude (8/12, osservazione O9): gemella di «JTDX in parallelo». MSHV tiene la configurazione nella sua
// cartella (settings/) e non ha un nome d'istanza: si copia l'installazione scelta (senza registri, WAV, schermate)
// in %LOCALAPPDATA%/MSHV - NBMCOLLAUDO, con CAT e PTT a None e senza i file di rete, e si avvia la copia. La cartella
// originale di MSHV non viene mai toccata. Le righe del suo AllTxtMonthly finiscono nel registro dettagliato e ogni
// periodo e' confrontato con NBMODES. Alla chiusura MSHV viene chiuso e la copia cancellata.
#ifndef NBM_MSHV_HPP
#define NBM_MSHV_HPP

#include <QHash>
#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>

class QProcess;
class QTimer;
class QSettings;

namespace nbm
{
  class MshvCompanion : public QObject
  {
    Q_OBJECT
  public:
    explicit MshvCompanion (QSettings * settings, QObject * parent = nullptr);
    ~MshvCompanion () override;

    // tutti gli MSHV trovati sul PC (quello usato l'ultima volta per primo)
    static QStringList findExecutables (QSettings * settings);
    bool start (QString const& exe, QString * error);
    void stop ();
    bool running () const;

    void addNbm (QString const& period, QString const& message);
    void comparePeriod (QString const& period);

  Q_SIGNALS:
    void finished ();

  private:
    void poll ();
    QString copyDir () const;
    bool prepareCopy (QString const& srcDir, QString * error);

    QSettings * settings_;
    QProcess * proc_ {nullptr};
    QTimer * timer_ {nullptr};
    QString allFile_;
    qint64 allPos_ {-1};
    int quietPolls_ {0};                     // voce 84: giri senza righe nuove di MSHV
    QHash<QString, QSet<QString>> nbm_;
    QHash<QString, QSet<QString>> mshv_;
  };
}

#endif
