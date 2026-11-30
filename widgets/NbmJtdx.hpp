// NBMODES-IC8TEM - JTDX in parallelo per i collaudi (GPLv3)
// Avvia JTDX con un nome d'istanza proprio (--rig-name=NBMCOLLAUDO): la configurazione e' una copia di
// quella dell'utente con CAT e PTT spenti, quindi JTDX.ini originale non viene mai toccato. Le righe
// di ALL.TXT di JTDX finiscono nel registro dettagliato e ogni periodo e' confrontato con NBMODES.
// Alla chiusura JTDX viene chiuso e la cartella della copia cancellata.
#ifndef NBM_JTDX_HPP
#define NBM_JTDX_HPP

#include <QObject>
#include <QHash>
#include <QSet>
#include <QString>
#include <QStringList>

class QProcess;
class QTimer;
class QSettings;

namespace nbm
{
  class JtdxCompanion : public QObject
  {
    Q_OBJECT
  public:
    explicit JtdxCompanion (QSettings * settings, QObject * parent = nullptr);
    ~JtdxCompanion () override;

    static QString findExecutable (QSettings * settings);
    bool start (QString const& exe, QString * error);
    void stop ();
    bool running () const;

    // NBMODES: una decodifica del periodo (hhmmss) e, a fine periodo, il confronto
    void addNbm (QString const& period, QString const& message);
    void comparePeriod (QString const& period);

    static QString normalize (QString const& message);

  Q_SIGNALS:
    void finished ();

  private:
    void poll ();
    QString instanceDir () const;
    bool prepareConfig (QString * error);

    QSettings * settings_;
    QProcess * proc_ {nullptr};
    QTimer * timer_ {nullptr};
    QString allFile_;
    qint64 allPos_ {-1};
    QHash<QString, QSet<QString>> nbm_;
    QHash<QString, QSet<QString>> jtdx_;
  };
}

#endif
