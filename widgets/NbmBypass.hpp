// -*- Mode: C++ -*-
#ifndef NBM_BYPASS_HPP__
#define NBM_BYPASS_HPP__

#include <initializer_list>

#include <QAbstractButton>
#include <QSignalBlocker>
#include <QString>

// IC8TEM-Claude (16/12, voce 399, IC8TEM: «bypass supera tutte le filtrazioni a prescindere [...] non posso attivarli
// entrambi. se attivo bypass, automaticamente disattivi il pulsante filtri. questo lo armonizzi in tutte le GUI»):
// la regola sta qui, sulle caselle che fanno da stato (BP, «Filtri accesi», CQ/73); i pulsanti delle viste le seguono
namespace nbm
{
  namespace bypass
  {
    // Bypass e un filtro non stanno mai accesi insieme: accendere l'uno spegne l'altro; spegnere Bypass non riaccende
    // niente. Se al collegamento sono accesi tutti e due (impostazioni vecchie), vince Bypass.
    inline void exclusive (QAbstractButton * bypass, std::initializer_list<QAbstractButton *> filters)
    {
      if (!bypass) return;
      for (auto * filter : filters)
        {
          if (!filter) continue;
          QObject::connect (bypass, &QAbstractButton::toggled, filter, [filter] (bool on) {
              if (on) filter->setChecked (false);
            });
          QObject::connect (filter, &QAbstractButton::toggled, bypass, [bypass] (bool on) {
              if (on) bypass->setChecked (false);
            });
          if (bypass->isChecked ()) filter->setChecked (false);
        }
    }

    // pulsante a due stati di una vista: e' lo specchio della casella, nei due sensi
    inline void mirror (QAbstractButton * button, QAbstractButton * box)
    {
      if (!button || !box) return;
      button->setCheckable (true);
      button->setChecked (box->isChecked ());
      QObject::connect (button, &QAbstractButton::toggled, box, [box] (bool on) {
          if (box->isChecked () != on) box->setChecked (on);
        });
      QObject::connect (box, &QAbstractButton::toggled, button, [button] (bool on) {
          if (button->isChecked () != on) button->setChecked (on);
        });
    }

    // acceso si deve vedere a colpo d'occhio: arancione pieno (diverso dal verde di «Filtri» e dal blu degli altri)
    inline QString style (QString const& selector)
    {
      return QStringLiteral ("%1:checked {background: #d9650b; color: white; border: 1px solid #ff9a3d; font-weight: 700;}")
          .arg (selector);
    }
  }
}

#endif
