#include "NbmRfPowerControl.hpp"

#include <QBoxLayout>
#include <QCoreApplication>
#include <QLabel>
#include <QObject>
#include <QSignalBlocker>
#include <QSlider>
#include <QTimer>

#include <memory>

#include "Configuration.hpp"
#include "Logger.hpp"
#include "Transceiver/NbmRfPowerLevel.hpp"   // voce 504: scritta se la radio non accetta la potenza via CAT
#include "widgets/NbmVolumeWatch.hpp"   // IC8TEM-Claude (16/12, voce 446): rotella solo dopo un clic, causa nel registro

namespace
{
  QString tr_ (char const * text) { return QCoreApplication::translate ("nbm::RfPowerControl", text); }
}

QWidget * nbm::addRfPowerControl (QBoxLayout * row, QWidget * parent, Configuration * config)
{
  auto * box = new QWidget {parent};
  box->setObjectName ("nbmRfPower");
  auto * lay = new QHBoxLayout {box};
  lay->setContentsMargins (0, 0, 0, 0);
  lay->setSpacing (8);
  auto * label = new QLabel {tr_ ("Power"), box};
  label->setObjectName ("nbmMuted");
  auto * slider = new QSlider {Qt::Horizontal, box};
  slider->setObjectName ("nbmRfPowerSlider");
  slider->setRange (0, 100);
  slider->setSingleStep (1);
  slider->setPageStep (10);
  slider->setMinimumWidth (70);
  auto * value = new QLabel {QStringLiteral ("--"), box};
  value->setMinimumWidth (value->fontMetrics ().horizontalAdvance (QStringLiteral ("100%")) + 4);
  auto const tip = tr_ ("Radio RF power via CAT. NBMODES changes it only when you move this slider.");
  for (QWidget * w : {static_cast<QWidget *> (label), static_cast<QWidget *> (slider), static_cast<QWidget *> (value)})
    w->setToolTip (tip);
  slider->setAccessibleName (tr_ ("Radio RF power"));
  lay->addWidget (label);
  lay->addWidget (slider);
  lay->addWidget (value);
  // IC8TEM-Claude (18/12, voce 504, IU8MHG: col suo FT-847 il cursore Potenza non c'era e non si capiva perche'):
  // radio collegata via CAT che non accetta la potenza (Hamlib senza RIG_LEVEL_RFPOWER) = scritta breve al posto
  // del cursore. Nessun comando alla radio da qui.
  auto * fixed = new QLabel {tr_ ("Power: set on the radio"), box};
  fixed->setObjectName ("nbmMuted");
  fixed->setToolTip (tr_ ("This radio does not accept the RF power via CAT: set it on the radio. "
                          "With \"Read and display PWR and SWR\" ticked in Settings > Radio, NBMODES shows "
                          "the output power while transmitting, if the radio sends it."));
  fixed->hide ();
  lay->addWidget (fixed);
  auto const showView = [box, label, slider, value, fixed] (nbm::rfpower::View view) {
      bool const asSlider = nbm::rfpower::View::Slider == view;
      label->setVisible (asSlider);
      slider->setVisible (asSlider);
      value->setVisible (asSlider);
      fixed->setVisible (nbm::rfpower::View::FixedNote == view);
      box->setVisible (nbm::rfpower::View::Hidden != view);
    };
  box->hide ();   // finche' la radio non dice di offrirla
  row->addWidget (box);

  // IC8TEM-Claude (16/12, voce 446, IC8TEM: "Si', correggi"; dalla sessione generale: "cambiare la potenza via CAT
  // senza volerlo e' peggio del volume"): come Vol RX e Vol TX, la rotella passata sopra il cursore cambiava la
  // potenza della radio senza clic. Ora la rotella vale solo dopo un clic sinistro sul cursore o sulle sue scritte
  // ("Potenza", "NN%"), per 30 s (widgets/NbmWheelGuard.cpp), e la riga del registro dice da quanto a quanto e
  // perche' (prima: "l'operatore chiede N%" anche per la rotella passata per caso).
  nbm::guardVolumeWheel (slider, label);
  nbm::guardVolumeWheel (slider, value);
  auto const log = std::make_shared<nbm::RfPowerLog> ();

  // un solo comando alla radio quando il cursore si ferma (trascinamento, rotella o tasti)
  auto * send = new QTimer {box};
  send->setSingleShot (true);
  send->setInterval (300);
  QObject::connect (send, &QTimer::timeout, box, [slider, config, log] {
      LOG_INFO (log->finish (slider->value ()).toStdString ());
      config->transceiver_rf_power (slider->value ());
    });
  QObject::connect (slider, &QSlider::valueChanged, box, [slider, value, send, log] (int v) {
      value->setText (QStringLiteral ("%1%").arg (v));
      log->changed (nbm::volumeChangeCause ());
      if (!slider->isSliderDown ()) send->start ();
    });
  QObject::connect (slider, &QSlider::sliderReleased, box, [send] { send->start (); });

  // solo per le catture a vista (NBM_GRAB, --test-mode): mostra il cursore senza radio, nulla parte verso la radio
  if (qEnvironmentVariableIsSet ("NBM_RFPOWER_DEMO"))
    {
      if (qEnvironmentVariableIntValue ("NBM_RFPOWER_DEMO") < 0)   // voce 504: -1 = la scritta «sulla radio»
        {
          showView (nbm::rfpower::viewFor (false, nbm::rfpower::kRfPowerFixedOnRig));
          return box;
        }
      QSignalBlocker b {slider};
      slider->setValue (qEnvironmentVariableIntValue ("NBM_RFPOWER_DEMO"));
      value->setText (QStringLiteral ("%1%").arg (slider->value ()));
      box->show ();
      return box;   // in prova la risposta della radio finta non lo nasconde
    }

  // lettura dalla radio: aggiorna il cursore senza rimandare nulla alla radio
  QObject::connect (config, &Configuration::transceiver_rf_power_level, box,
    [slider, value, send, log, showView] (bool available, int percent) {
      if (!available)
        {
          send->stop ();
          log->reset ();   // voce 446: il gruppo di cambi non partito non vale per la radio riaperta
          showView (nbm::rfpower::viewFor (available, percent));   // voce 504: nascosto o scritta
          return;
        }
      if (!slider->isSliderDown () && !send->isActive ())
        {
          QSignalBlocker b {slider};
          slider->setValue (percent);
          value->setText (QStringLiteral ("%1%").arg (percent));
          log->baseline (percent);
        }
      showView (nbm::rfpower::View::Slider);
    });
  return box;
}
