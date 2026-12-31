// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_IF_TAP_ROW_HPP
#define NBM_IF_TAP_ROW_HPP
// IC8TEM-Claude (29/12, voce 821, IC8TEM: «dove usi una EXTIO che si collega ad un SDR che viene dichiarato come sintonizzato
// sulla IF della radio, questo lo accerti nel popup iniziale»): la domanda «dov'e' collegato il ricevitore», nel popup di MAP65 e
// QMAP e nella finestra di NBMODES. La risposta si ricorda per ogni DLL e per ogni ricevitore: si chiede una volta sola.
// Sotto, una riga con quello che si e' letto davvero (nbm::iftap::check). Mai una finestra, mai un blocco.
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDoubleSpinBox>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QList>
#include <QRegularExpression>
#include <QSettings>
#include <QSignalBlocker>
#include <QStringList>
#include <QWidget>
#include <functional>
#include <utility>
#include "Audio/NbmIfTap.hpp"
#include "Audio/NbmIqNeeds.hpp"
#include "Audio/NbmRadioCenter.hpp"
#include "widgets/NbmPopupOnlyCombo.hpp"

namespace nbm
{
  // quello che si e' risposto per un ricevitore
  struct IfTapChoice
  {
    bool on {false};
    double ifMHz {0};
    bool inverted {false};

    bool ready () const {return !on || ifMHz > 0;}
    double ifHz () const {return on ? double (qRound64 (ifMHz * 1e6)) : 0.0;}

    // l'I/Q dell'IC-7610 (anche con la DLL ExtIO) e del SunSDR sta dove sta la radio: non c'e' una IF da dichiarare
    static bool possible (QString const& backend, QString const& device)
    {
      return !backend.isEmpty () && !backend.startsWith (QLatin1String ("ic7610")) && backend != QLatin1String ("tci")
        && !(backend == QLatin1String ("extio") && extioCenterIsRadio (fileOf (device)));
    }

    // group: «NbmSource/» o «NBM/Map65/»
    static QString key (QString const& group, QString const& backend, QString const& device)
    {
      static QRegularExpression const odd {QStringLiteral ("[^a-z0-9]+")};
      auto const name = (backend == QLatin1String ("extio") ? fileOf (device) : device.trimmed ()).toLower ().replace (odd, QStringLiteral ("_"));
      return group + QStringLiteral ("IfTap/") + backend + (name.isEmpty () ? QString {} : '-' + name);
    }

    static IfTapChoice load (QSettings const& s, QString const& group, QString const& backend, QString const& device)
    {
      IfTapChoice c;
      auto const v = s.value (key (group, backend, device)).toStringList ();
      if (v.size () != 3 || !possible (backend, device)) return c;
      c.on = v[0] == QLatin1String ("if");
      c.ifMHz = v[1].toDouble ();
      c.inverted = v[2] == QLatin1String ("inverted");
      return c;
    }

    void save (QSettings& s, QString const& group, QString const& backend, QString const& device) const
    {
      auto const k = key (group, backend, device);
      QStringList const v {on ? "if" : "antenna", QString::number (ifMHz, 'f', 6), inverted ? "inverted" : "normal"};
      if (possible (backend, device) && (on || s.contains (k)) && s.value (k).toStringList () != v) s.setValue (k, v);
    }

  private:
    static QString fileOf (QString const& device) {return QFileInfo {QString {device}.trimmed ().replace ('\\', '/')}.completeBaseName ();}
  };

  class IfTapRow final : public QWidget
  {
  public:
    explicit IfTapRow (std::function<void ()> changed, QWidget * parent = nullptr)
      : QWidget {parent}
      , changed_ {std::move (changed)}
      , where_ {new QComboBox}
      , if_ {new QDoubleSpinBox}
      , ifLabel_ {new QLabel {text (QT_TRANSLATE_NOOP ("nbm::IfTapRow", "IF"))}}
      , inverted_ {new QCheckBox {text (QT_TRANSLATE_NOOP ("nbm::IfTapRow", "Inverted spectrum"))}}
    {
      auto * h = new QHBoxLayout {this};
      h->setContentsMargins (0, 0, 0, 0);
      where_->setObjectName (QStringLiteral ("nbmTapWhere"));
      where_->addItem (text (QT_TRANSLATE_NOOP ("nbm::IfTapRow", "Antenna or transverter")));
      where_->addItem (text (QT_TRANSLATE_NOOP ("nbm::IfTapRow", "IF output of the radio")));
      new PopupOnlyCombo {where_};
      if_->setObjectName (QStringLiteral ("nbmTapIf"));
      if_->setRange (0, 3000);
      if_->setDecimals (6);
      if_->setSuffix (QStringLiteral (" MHz"));
      if_->setToolTip (text (QT_TRANSLATE_NOOP ("nbm::IfTapRow", "The intermediate frequency of that output, from the manual of the radio: for example 8.215 or 73.095 MHz")));
      inverted_->setObjectName (QStringLiteral ("nbmTapInverted"));
      inverted_->setToolTip (text (QT_TRANSLATE_NOOP ("nbm::IfTapRow", "In some radios the IF spectrum is mirrored: tick it if a station that goes up in frequency is seen going down")));
      h->addWidget (new QLabel {text (QT_TRANSLATE_NOOP ("nbm::IfTapRow", "The receiver is connected to"))});
      h->addWidget (where_);
      h->addSpacing (12);
      h->addWidget (ifLabel_);
      h->addWidget (if_);
      h->addWidget (inverted_);
      h->addStretch (1);
      connect (where_, QOverload<int>::of (&QComboBox::currentIndexChanged), this, [this] {touched ();});
      connect (if_, QOverload<double>::of (&QDoubleSpinBox::valueChanged), this, [this] {touched ();});
      connect (inverted_, &QCheckBox::toggled, this, [this] {touched ();});
      set (IfTapChoice {});
    }

    IfTapChoice choice () const
    {
      IfTapChoice c;
      c.on = where_->currentIndex () == 1 && !off_;
      c.ifMHz = if_->value ();
      c.inverted = inverted_->isChecked ();
      return c;
    }

    void set (IfTapChoice const& c)
    {
      QSignalBlocker const a {where_}, b {if_}, d {inverted_};
      where_->setCurrentIndex (c.on ? 1 : 0);
      if_->setValue (c.ifMHz);
      inverted_->setChecked (c.inverted);
      arrange ();
    }

    // il ricevitore e' un altro, o la DLL: ritrova la sua risposta. typing: si sta ancora scrivendo il nome nel campo
    void setReceiver (QSettings const& s, QString const& group, QString const& backend, QString const& device, bool typing)
    {
      off_ = !IfTapChoice::possible (backend, device);
      setVisible (!off_);
      if (!typing || s.contains (IfTapChoice::key (group, backend, device))) set (IfTapChoice::load (s, group, backend, device));
    }

    // Prima di aprire: che cosa si puo' sapere e che cosa no
    static QString before (IfTapChoice const& c)
    {
      return !c.ready () ? text (QT_TRANSLATE_NOOP ("nbm::IfTapRow", "Write the IF of the radio."))
        : text (QT_TRANSLATE_NOOP ("nbm::IfTapRow", "The receiver stays on the IF and the frequency follows the radio. Where the cable goes, and whether the spectrum is inverted, cannot be read: check with a station whose frequency you know."));
    }

    // Aperto: quello che si e' letto. RateTooLow lo dice gia' lo stato
    static QString line (QList<int> const& items, double ifHz, double sdrHz)
    {
      using iftap::Item;
      QStringList t;
      for (int i : items)
        switch (Item (i))
          {
          case Item::CentreIsRadio: t << text (QT_TRANSLATE_NOOP ("nbm::IfTapRow", "This receiver tunes the radio itself, so it is not on its IF: choose the antenna.")); break;
          case Item::OutOfReach: t << text (QT_TRANSLATE_NOOP ("nbm::IfTapRow", "The receiver is on %1 and does not reach the IF, %2.")).arg (iqneeds::mhz (sdrHz), iqneeds::mhz (ifHz)); break;
          case Item::RadioSilent: t << text (QT_TRANSLATE_NOOP ("nbm::IfTapRow", "The radio does not answer (CAT): the last known frequency is used and may be wrong.")); break;
          case Item::RadioByHand: t << text (QT_TRANSLATE_NOOP ("nbm::IfTapRow", "The frequency of the radio is the one written by hand: change it when you tune. With the CAT of NBMODES it follows by itself.")); break;
          case Item::CentreUnread: t << text (QT_TRANSLATE_NOOP ("nbm::IfTapRow", "The receiver does not say its frequency: it cannot be checked.")); break;
          case Item::CentreElsewhere:
          case Item::CentreOk: t << text (QT_TRANSLATE_NOOP ("nbm::IfTapRow", "Checked: the receiver is on %1 and covers the IF.")).arg (iqneeds::mhz (sdrHz)); break;
          case Item::OthersOff: t << text (QT_TRANSLATE_NOOP ("nbm::IfTapRow", "Meanwhile the reception of NBMODES from the SDR is off.")); break;
          case Item::TxUnseen: t << text (QT_TRANSLATE_NOOP ("nbm::IfTapRow", "Your transmissions cannot be seen, so they are not muted.")); break;
          case Item::Narrow: t << text (QT_TRANSLATE_NOOP ("nbm::IfTapRow", "Only what passes the filters of the radio is received.")); break;
          case Item::RadioOk: t << text (QT_TRANSLATE_NOOP ("nbm::IfTapRow", "The radio answers and is followed.")); break;
          case Item::RateTooLow: break;
          }
      return t.join (' ');
    }

  private:
    static QString text (char const * t) {return QCoreApplication::translate ("nbm::IfTapRow", t);}
    void arrange ()
    {
      bool const on = where_->currentIndex () == 1;
      ifLabel_->setVisible (on);
      if_->setVisible (on);
      inverted_->setVisible (on);
    }
    void touched ()
    {
      arrange ();
      if (changed_) changed_ ();
    }

    std::function<void ()> changed_;
    QComboBox * where_;
    QDoubleSpinBox * if_;
    QLabel * ifLabel_;
    QCheckBox * inverted_;
    bool off_ {false};
  };
}

#endif
