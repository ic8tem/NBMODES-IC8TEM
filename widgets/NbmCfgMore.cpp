// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 526: legami fra le linguette delle Impostazioni e le chiavi NBM/. Vedi NbmCfgMore.hpp.
#include "NbmCfgMore.hpp"

#include <cmath>

#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QSettings>
#include <QSpinBox>

namespace nbm
{
  namespace cfgmore
  {
    bool same (QVariant const& a, QVariant const& b)
    {
      if (a.userType () == QMetaType::QStringList || b.userType () == QMetaType::QStringList)
        return a.toStringList () == b.toStringList ();
      if (a.userType () == QMetaType::Bool || b.userType () == QMetaType::Bool)
        return a.toBool () == b.toBool ();
      if (a.userType () == QMetaType::Double || b.userType () == QMetaType::Double)
        return std::abs (a.toDouble () - b.toDouble ()) < 1e-9;
      return a.toString () == b.toString ();
    }
  }

  CfgMore::CfgMore (QSettings * settings, QObject * parent)
    : QObject {parent}
    , settings_ {settings}
  {
  }

  void CfgMore::bind (QString const& key, QVariant const& def, std::function<QVariant ()> get,
                      std::function<void (QVariant const&)> set)
  {
    binds_.push_back ({key, def, std::move (get), std::move (set)});
  }

  QCheckBox * CfgMore::check (QString const& key, bool def, QString const& text, QString const& tip)
  {
    auto * cb = new QCheckBox {text};
    cb->setObjectName (QStringLiteral ("nbmCfg_") + QString {key}.replace (QLatin1Char {'/'}, QLatin1Char {'_'}));
    if (!tip.isEmpty ()) cb->setToolTip (tip);
    bind (key, def, [cb] {return QVariant {cb->isChecked ()};}, [cb] (QVariant const& v) {cb->setChecked (v.toBool ());});
    return cb;
  }

  QSpinBox * CfgMore::spin (QString const& key, int def, int min, int max, QString const& suffix, QString const& tip)
  {
    auto * sb = new QSpinBox;
    sb->setObjectName (QStringLiteral ("nbmCfg_") + QString {key}.replace (QLatin1Char {'/'}, QLatin1Char {'_'}));
    sb->setRange (min, max);
    if (!suffix.isEmpty ()) sb->setSuffix (suffix);
    if (!tip.isEmpty ()) sb->setToolTip (tip);
    // un valore del .ini fuori intervallo (messo a mano o da un'importazione) resta com'e' finche' non si tocca lo spin:
    // un OK senza cambiamenti non deve riscriverlo
    bind (key, def,
          [sb] {
            auto const raw = sb->property ("nbmRaw");
            if (raw.isValid () && sb->value () == sb->property ("nbmRawShown").toInt ()) return raw;
            return QVariant {sb->value ()};
          },
          [sb, min, max, def] (QVariant const& v) {
            bool ok = false;
            int const i = v.toInt (&ok);
            sb->setValue (qBound (min, ok ? i : def, max));
            bool const out = ok && (i < min || i > max);
            sb->setProperty ("nbmRaw", out ? v : QVariant {});
            sb->setProperty ("nbmRawShown", sb->value ());
          });
    return sb;
  }

  QDoubleSpinBox * CfgMore::dspin (QString const& key, double def, double min, double max, int decimals, double scale,
                                   QString const& tip)
  {
    auto * sb = new QDoubleSpinBox;
    sb->setObjectName (QStringLiteral ("nbmCfg_") + QString {key}.replace (QLatin1Char {'/'}, QLatin1Char {'_'}));
    sb->setDecimals (decimals);
    sb->setRange (min, max);
    sb->setSingleStep (std::pow (10., -decimals));
    if (!tip.isEmpty ()) sb->setToolTip (tip);
    bool const integral = scale != 1.;
    bind (key, integral ? QVariant {qRound (def * scale)} : QVariant {def},
          [sb, scale, integral] {return integral ? QVariant {qRound (sb->value () * scale)} : QVariant {sb->value ()};},
          [sb, scale, min, max, def] (QVariant const& v) {
            bool ok = false;
            double const d = v.toDouble (&ok);
            sb->setValue (qBound (min, ok ? d / scale : def, max));
          });
    return sb;
  }

  QLineEdit * CfgMore::line (QString const& key, QString const& def, QString const& placeholder, QString const& tip)
  {
    auto * le = new QLineEdit;
    le->setObjectName (QStringLiteral ("nbmCfg_") + QString {key}.replace (QLatin1Char {'/'}, QLatin1Char {'_'}));
    if (!placeholder.isEmpty ()) le->setPlaceholderText (placeholder);
    if (!tip.isEmpty ()) le->setToolTip (tip);
    // svuotato dall'operatore: se c'e' un valore di serie la chiave si toglie (il programma torna al valore di serie)
    bind (key, def,
          [le, def] {
            auto const t = le->text ().trimmed ();
            return t.isEmpty () && !def.isEmpty () ? QVariant {} : QVariant {t};
          },
          [le] (QVariant const& v) {le->setText (v.toString ());});
    return le;
  }

  QComboBox * CfgMore::combo (QString const& key, QVariant const& def, QVector<QPair<QString, QVariant>> const& items,
                              QString const& tip)
  {
    auto * cb = new QComboBox;
    cb->setObjectName (QStringLiteral ("nbmCfg_") + QString {key}.replace (QLatin1Char {'/'}, QLatin1Char {'_'}));
    for (auto const& it : items) cb->addItem (it.first, it.second);
    if (!tip.isEmpty ()) cb->setToolTip (tip);
    bind (key, def,
          [cb] {
            auto const raw = cb->property ("nbmRaw");
            if (raw.isValid () && cb->currentIndex () == cb->property ("nbmRawShown").toInt ()) return raw;
            return cb->currentData ();
          },
          [cb, def] (QVariant const& v) {
            int at = -1;
            for (int i = 0; i < cb->count () && at < 0; ++i) if (cfgmore::same (cb->itemData (i), v)) at = i;
            bool const listed = at >= 0;
            for (int i = 0; i < cb->count () && at < 0; ++i) if (cfgmore::same (cb->itemData (i), def)) at = i;
            cb->setCurrentIndex (qMax (0, at));
            // valore fuori elenco: resta com'e' finche' l'operatore non sceglie altro
            cb->setProperty ("nbmRaw", listed || !v.isValid () ? QVariant {} : v);
            cb->setProperty ("nbmRawShown", cb->currentIndex ());
          });
    return cb;
  }

  void CfgMore::load ()
  {
    for (auto const& b : binds_) b.set (settings_->value (b.key, b.def));
    Q_EMIT loaded ();
  }

  QStringList CfgMore::save ()
  {
    QStringList changed;
    for (auto const& b : binds_)
      {
        auto const v = b.get ();
        if (!cfgmore::same (settings_->value (b.key, b.def), v))
          {
            if (v.isValid ()) settings_->setValue (b.key, v);
            else settings_->remove (b.key);
            changed << b.key;
          }
      }
    return changed;
  }

  void CfgMore::tag (QAction * action, QString const& key, QVariant const& def)
  {
    if (!action) return;
    action->setProperty ("nbmKey", key);
    action->setProperty ("nbmDef", def);
  }

  void CfgMore::tagValue (QAction * action, QString const& key, QVariant const& value)
  {
    if (!action) return;
    action->setProperty ("nbmKey", key);
    action->setProperty ("nbmValue", value);
  }

  int CfgMore::syncActions (QObject * root, QSettings * settings, QStringList const& keys)
  {
    if (!root || !settings || keys.isEmpty ()) return 0;
    int n = 0;
    for (auto * a : root->findChildren<QAction *> ())
      {
        auto const key = a->property ("nbmKey").toString ();
        if (key.isEmpty () || !a->isCheckable () || !a->isEnabled () || !keys.contains (key)) continue;
        auto const value = a->property ("nbmValue");
        if (value.isValid ())
          {
            // gruppo esclusivo: si accende solo la voce col valore salvato (il gestore riscrive lo stesso valore)
            if (!a->isChecked () && cfgmore::same (settings->value (key), value)) {a->trigger (); ++n;}
            continue;
          }
        bool const want = settings->value (key, a->property ("nbmDef")).toBool ();
        if (a->isChecked () != want) {a->trigger (); ++n;}
      }
    return n;
  }
}
