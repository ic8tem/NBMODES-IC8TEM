#include "NbmRfPowerControl.hpp"

#include <QBoxLayout>
#include <QCoreApplication>
#include <QLabel>
#include <QObject>
#include <QSignalBlocker>
#include <QSlider>
#include <QTimer>

#include "Configuration.hpp"
#include "Logger.hpp"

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
  box->hide ();   // finche' la radio non dice di offrirla
  row->addWidget (box);

  // un solo comando alla radio quando il cursore si ferma (trascinamento, rotella o tasti)
  auto * send = new QTimer {box};
  send->setSingleShot (true);
  send->setInterval (300);
  QObject::connect (send, &QTimer::timeout, box, [slider, config] {
      LOG_INFO ("Potenza RF: l'operatore chiede " << slider->value () << "%");
      config->transceiver_rf_power (slider->value ());
    });
  QObject::connect (slider, &QSlider::valueChanged, box, [slider, value, send] (int v) {
      value->setText (QStringLiteral ("%1%").arg (v));
      if (!slider->isSliderDown ()) send->start ();
    });
  QObject::connect (slider, &QSlider::sliderReleased, box, [send] { send->start (); });

  // solo per le catture a vista (NBM_GRAB, --test-mode): mostra il cursore senza radio, nulla parte verso la radio
  if (qEnvironmentVariableIsSet ("NBM_RFPOWER_DEMO"))
    {
      QSignalBlocker b {slider};
      slider->setValue (qEnvironmentVariableIntValue ("NBM_RFPOWER_DEMO"));
      value->setText (QStringLiteral ("%1%").arg (slider->value ()));
      box->show ();
      return box;   // in prova la risposta della radio finta non lo nasconde
    }

  // lettura dalla radio: aggiorna il cursore senza rimandare nulla alla radio
  QObject::connect (config, &Configuration::transceiver_rf_power_level, box,
    [box, slider, value, send] (bool available, int percent) {
      if (!available)
        {
          send->stop ();
          box->hide ();
          return;
        }
      if (!slider->isSliderDown () && !send->isActive ())
        {
          QSignalBlocker b {slider};
          slider->setValue (percent);
          value->setText (QStringLiteral ("%1%").arg (percent));
        }
      box->show ();
    });
  return box;
}
