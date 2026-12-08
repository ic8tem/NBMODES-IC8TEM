// NBMODES-IC8TEM - MSHV in parallelo per i confronti (GPLv3)
// IC8TEM-Claude (8/12, osservazione O9, IC8TEM: «se riesci pure ad intercettare un mshv installato sul pc, puoi
// studiare il modo per farlo partire sotto la voce "Prove e confronti" -> mshv in parallelo»). Gemella di
// «JTDX in parallelo» (NbmJtdx). MSHV tiene configurazione e decodifiche nella cartella del programma e non ha
// nomi d'istanza: si copia il programma con settings/ (senza AllTxtMonthly, RxWavs, log, ExportLog, Screenshots)
// in %LOCALAPPDATA%/NBMODES-MSHV-COLLAUDO, si spengono CAT, PTT, uscita audio e invii in rete (NbmMshvConfig.hpp)
// e si avvia la copia: l'MSHV installato non viene mai toccato. Le righe RX di AllTxtMonthly della copia finiscono
// nel registro dettagliato e ogni periodo e' confrontato con NBMODES. Alla chiusura MSHV si chiude e la copia si
// cancella.
#ifndef NBM_MSHV_PARALLEL_HPP
#define NBM_MSHV_PARALLEL_HPP

#include <QHash>
#include <QObject>
#include <QSet>
#include <QString>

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

    static QString findExecutable (QSettings * settings);
    bool start (QString const& exe, QString * error);
    void stop ();
    bool running () const;

    void addNbm (QString const& period, QString const& decodedLine);   // riga decodificata di NBMODES
    void comparePeriod (QString const& period);

  Q_SIGNALS:
    void finished ();

  private:
    void poll ();
    QString copyDir () const;
    bool prepareCopy (QString const& exe, QString * exeCopy, QString * error);

    QSettings * settings_;
    QProcess * proc_ {nullptr};
    QTimer * timer_ {nullptr};
    QString allFile_;
    qint64 allPos_ {-1};
    QHash<QString, QSet<QString>> nbm_;
    QHash<QString, QSet<QString>> mshv_;
  };
}

#endif
