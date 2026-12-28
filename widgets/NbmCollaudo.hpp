#ifndef NBM_COLLAUDO_HPP
#define NBM_COLLAUDO_HPP

// IC8TEM-Claude (4/12): finestra «Collaudo» della build di collaudo mirato (Multi Answer + MAP).
// Una checklist di passi da provare in aria: per ognuno ✓ / ✗ e una nota, salvati nelle impostazioni
// (sopravvivono al riavvio) e scritti anche nel registro dettagliato, cosi' l'ora del passo si ritrova
// accanto alle righe MULTI ANSWER. Il pulsante «Prepara zip per Claude» mette in un solo file i
// risultati, il registro dettagliato completo e ALL.TXT completo. Niente viene inviato da solo.

#include <QWidget>
#include <QString>
#include <QByteArray>
#include <QList>
#include <QPair>
#include <functional>

class QSettings;
class QFile;
class QLabel;
class QToolButton;
class QLineEdit;
class QPlainTextEdit;

namespace nbm
{
  // zip minimale (deflate tramite qCompress, niente librerie in piu'): funziona anche su Windows 7,
  // dove PowerShell 2.0 non ha Compress-Archive. Un file alla volta, per non tenere tutto in RAM.
  class ZipWriter
  {
  public:
    explicit ZipWriter (QString const& path);
    ~ZipWriter ();
    bool isOpen () const;
    // store: senza compressione (voce 798: l'indice della copia completa, che si legge per primo)
    bool add (QString const& name, QByteArray const& data, bool store = false);
    bool close ();

  private:
    struct Entry {QByteArray name; quint32 crc; quint32 csize; quint32 usize; quint32 offset; quint16 method; quint16 time; quint16 date;};
    QFile * file_;
    QList<Entry> entries_;
    bool ok_;
  };

  class CollaudoWindow : public QWidget
  {
  public:
    // stationInfo: testo con versione, nominativo, radio, modo, frequenza, stato Multi Answer
    CollaudoWindow (QSettings * settings, std::function<QString ()> stationInfo,
                    QString const& dataDir, QString const& allTxtDir, QWidget * parent = nullptr);

  private:
    struct Step
    {
      QToolButton * ok;
      QToolButton * ko;
      QLineEdit * note;
      QLabel * when;
    };
    void load ();
    void record (int index);
    void reset ();
    void makeZip ();
    QString resultsText () const;
    void updateSummary ();

    QSettings * settings_;
    std::function<QString ()> stationInfo_;
    QString dataDir_;
    QString allTxtDir_;
    QList<Step> steps_;
    QPlainTextEdit * general_;
    QLabel * summary_;
    QString lastZipDir_;
  };
}

#endif
