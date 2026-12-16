// -*- Mode: C++ -*-
// IC8TEM-Claude (16/12, voce 449, IW1ACL: «quando abilito la visualizzazione di tutte le schede audio LINUX: forse
// appare una finestra trasparente ma vuota; tuttavia le schede si possono vedere una ad una tramite le frecce su giù»):
// tendine delle schede audio (Impostazioni › Audio) sicure anche con decine di dispositivi.
//
// Causa probabile (non provata su Linux, che qui non c'e'; pacchetto Linux nativo .deb o AppImage): gli stili Qt di
// Linux (Fusion, GTK) aprono la tendina «a menu» (QStyle::SH_ComboBox_Popup): ignorano maxVisibleItems e mettono
// tutte le voci in un popup posato sulla voce scelta, largo quanto il nome piu' lungo. Togliendo «Nascondi i
// sottodispositivi ALSA CARD» l'elenco passa da pochi nomi a decine (sysdefault, front, surround40...71, iec958,
// hdmi, dmix, dsnoop, hw, plughw per ogni scheda), con le voci del tema NBMODES alte 26 px: il popup prende tutto lo
// schermo (prova con Fusion e 80 nomi: 800x600 su uno schermo 800x600, contro una tendina larga 300) e il compositore
// lo mostra trasparente e vuoto. Con la tendina chiusa le frecce su/giu' cambiano la voce senza popup, per questo
// «le schede si possono vedere una ad una».
//
// Rimedio, uguale su tutti i sistemi (su Windows lo stile windowsvista usa gia' l'elenco classico, quindi non
// cambia niente e non costa niente sui PC vecchi):
//  - elenco classico sotto la tendina (combobox-popup: 0) con al massimo kMaxVisibleItems voci e la barra di
//    scorrimento: anche Fusion e GTK rispettano maxVisibleItems. Con l'elenco classico Qt usa il disegno delle voci
//    di Windows: su Linux le due tendine audio hanno righe piu' basse delle altre (come su Windows);
//  - popup largo quanto la tendina (con l'elenco classico Qt non lo allarga al nome piu' lungo), nomi lunghi
//    accorciati in mezzo («surround51:…,DEV=0») e nome intero nel fumetto di ogni voce;
//  - popup opaco: sono gia' i valori di serie di Qt, scritti qui per chiarezza (uno stile di terzi come Kvantum
//    puo' comunque cambiarli);
//  - (in Configuration.cpp) l'elenco si riempie come prima appena prima dell'apertura (LazyFillComboBox), e
//    quando si tocca la casella una riga nel registro verboso dice quanti dispositivi ci sono.
//
// La parte pura (filtro e riga del registro) e la preparazione della tendina sono provate in
// tests/unit/common/test_nbm_audio_device_combo.cpp, anche con lo stile Fusion e 80 dispositivi finti.
#ifndef NBM_AUDIO_DEVICE_COMBO_HPP__
#define NBM_AUDIO_DEVICE_COMBO_HPP__

#include <QAbstractItemView>
#include <QComboBox>
#include <QLatin1String>
#include <QString>
#include <QStringList>
#include <QWidget>
#include <QtGlobal>

namespace nbm
{
  namespace audiolist
  {
    // Voci visibili nel popup: 12 righe (al piu' 26 px l'una) stanno anche in uno schermo 1024x600
    constexpr int kMaxVisibleItems {12};

    // Sottodispositivi ALSA che la casella «Nascondi i sottodispositivi ALSA CARD» toglie (solo Linux)
    inline bool isAlsaCardSubdevice (QString const& name)
    {
      return name.contains (QLatin1String {"CARD="});
    }

    // Vero se il dispositivo va tolto dall'elenco. alsaFilter e' vero solo nella build per Linux (e macOS): su
    // Windows (anche sotto Wine) i nomi non hanno «CARD=» e la casella non filtra niente.
    inline bool hiddenByCardFilter (QString const& name, bool hideCard, bool alsaFilter)
    {
      return alsaFilter && hideCard && isAlsaCardSubdevice (name);
    }

    // Dispositivi trovati dal sistema (solo i nomi: prima del controllo del formato, che con ALSA li apre)
    struct Count
    {
      int shown {0};    // restano nell'elenco
      int hidden {0};   // tolti dalla casella
    };

    inline Count countDevices (QStringList const& names, bool hideCard, bool alsaFilter)
    {
      Count c;
      for (auto const& n : names)
        {
          if (hiddenByCardFilter (n, hideCard, alsaFilter)) ++c.hidden;
          else ++c.shown;
        }
      return c;
    }

    // Riga del registro verboso scritta quando si tocca la casella
    inline QString cardFilterLogLine (bool hideCard, bool alsaFilter, Count in, Count out)
    {
      auto line = QString {"Schede audio (voce 449): casella «Nascondi i sottodispositivi ALSA CARD» %1: trovati %2 "
                           "ingressi e %3 uscite"}
        .arg (hideCard ? QLatin1String {"accesa"} : QLatin1String {"spenta"})
        .arg (qMax (0, in.shown + in.hidden)).arg (qMax (0, out.shown + out.hidden));
      if (!alsaFilter)
        line += QLatin1String {" (su Windows la casella non filtra niente)"};
      else
        line += QString {", nell'elenco %1 e %2, nascosti %3 e %4"}
          .arg (qMax (0, in.shown)).arg (qMax (0, out.shown)).arg (qMax (0, in.hidden)).arg (qMax (0, out.hidden));
      return line;
    }

    // Da chiamare una volta, dopo la creazione della tendina
    inline void setupDeviceCombo (QComboBox * combo)
    {
      if (!combo) return;
      combo->setMaxVisibleItems (kMaxVisibleItems);
      // combobox-popup: 0 = elenco classico anche con gli stili che usano il popup a menu (Fusion, GTK, macOS);
      // si aggiunge al foglio della tendina (di solito vuoto): il tema dell'applicazione resta valido
      auto const rule = QLatin1String {"QComboBox { combobox-popup: 0; }"};
      if (!combo->styleSheet ().contains (rule))
        combo->setStyleSheet (combo->styleSheet () + rule);
      if (auto * view = combo->view ())
        {
          view->setTextElideMode (Qt::ElideMiddle);
          view->setHorizontalScrollBarPolicy (Qt::ScrollBarAlwaysOff);
          view->setVerticalScrollBarPolicy (Qt::ScrollBarAsNeeded);
          if (auto * popup = view->window ())   // il contenitore del popup (finestra a se')
            {
              popup->setAttribute (Qt::WA_TranslucentBackground, false);
              popup->setAutoFillBackground (true);
            }
        }
    }

    // Nome intero nel fumetto di ogni voce (le voci lunghe nel popup sono accorciate in mezzo)
    inline void setFullNameTooltips (QComboBox * combo)
    {
      if (!combo) return;
      for (int i = 0; i < combo->count (); ++i)
        combo->setItemData (i, combo->itemText (i), Qt::ToolTipRole);
    }
  }
}

#endif
