// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (6/12, IC8TEM: «il manuale ... lo compili come un file PDF visionabile dentro il programma.
// se vuoi, come fa mshv, puoi aprire una finestra diversa»): finestra separata del manuale NBMODES.
// Qt 5 non ha un lettore PDF senza QtWebEngine (troppo pesante per i PC con Windows 7 e 4 GB), quindi
// la finestra mostra lo stesso manuale in HTML (QTextBrowser, indice cliccabile, ricerca, Indietro) e
// il pulsante «Apri il PDF» apre la versione PDF col lettore del sistema, per stamparla o salvarla.
// HTML e PDF stanno dentro l'eseguibile (manual/nbm_manual.qrc): si trovano sempre, senza file in piu'.
// Sorgente: manual/manuale-<lingua>.md, rigenerati con manual/build-manual.sh.
#ifndef NBM_MANUAL_WINDOW_HPP
#define NBM_MANUAL_WINDOW_HPP

#include <QString>
#include <QWidget>

class QLabel;
class QLineEdit;
class QTextBrowser;

namespace nbm
{
  class ManualWindow : public QWidget
  {
    Q_OBJECT

  public:
    // language: codice della lingua dell'interfaccia ("it_IT", "de", "" = sistema)
    explicit ManualWindow (QString const& language, QWidget * parent = nullptr);

    // lingua del manuale da mostrare: quella chiesta se c'e', altrimenti inglese, poi italiano
    static QString manualLanguage (QString const& language);

  private:
    void find (bool backward);
    void openPdf ();

    QString lang_;
    QTextBrowser * browser_;
    QLineEdit * search_;
    QLabel * note_;
  };
}

#endif
