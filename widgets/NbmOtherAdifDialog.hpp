#ifndef NBM_OTHER_ADIF_DIALOG_HPP_
#define NBM_OTHER_ADIF_DIALOG_HPP_

// NBMODES-IC8TEM (22/12, voce 560, IW1DQS): «Usa anche l'ADIF di un altro programma». Una finestra sola per la proposta
// a chi parte senza log (una volta) e per la voce di menu File › Log. La parte pura e' in logbook/NbmOtherAdif.hpp.

#include <QCoreApplication>
#include <QDialog>
#include <QList>
#include <QString>

#include <functional>

#include "logbook/NbmOtherAdif.hpp"

class QComboBox;
class QLabel;
class QPushButton;

namespace nbm
{
  class OtherAdifDialog final : public QDialog
  {
    Q_DECLARE_TR_FUNCTIONS (nbm::OtherAdifDialog)

  public:
    enum class Choice {Use, Import, Off, Nothing};
    struct Setup
    {
      bool proposal {false};                       // proposta a chi non ha ancora un log
      otheradif::State state;                      // com'e' adesso
      QList<otheradif::Candidate> found;           // log trovati sul computer
      QString ownLog;                              // log di NBMODES: non si puo' scegliere
      QString append;                              // voce 805: file in cui si aggiungono anche i QSO nuovi (vuoto = nessuno)
    };
    // chosen: chiamata una volta sola, quando la finestra si chiude
    OtherAdifDialog (Setup const&, std::function<void (Choice, QString const&)> chosen, QWidget * parent = nullptr);

    QString path () const;

  protected:
    void done (int) override;

  private:
    void addPath (QString const& label, QString const& path);
    void browse ();
    void refresh ();
    void choose (Choice);

    Setup setup_;
    std::function<void (Choice, QString const&)> chosen_;
    QComboBox * files_ {nullptr};
    QLabel * note_ {nullptr};
    QLabel * readOnly_ {nullptr};
    QLabel * append_ {nullptr};
    QPushButton * use_ {nullptr};
    QPushButton * import_ {nullptr};
    Choice choice_ {Choice::Nothing};
  };
}

#endif
