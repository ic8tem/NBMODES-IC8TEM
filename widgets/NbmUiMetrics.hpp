// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_UI_METRICS_HPP
#define NBM_UI_METRICS_HPP

// IC8TEM-Claude (22/12, voce 554, IC8TEM: «iw1acl segnala su linux e mac troppo spazio perso nella gui principale»).
// La disposizione della finestra principale e' misurata con i margini di Windows (9 px intorno, 6 px fra i comandi, barre di
// scorrimento da 17 px). Dove il programma non li scrive, Qt li chiede allo stile del sistema: Breeze (KDE) da' barre da
// 21 px e comandi piu' alti, lo stile del Mac 12-20 px di margine e spazi diversi per ogni coppia di comandi. Qui uno
// stile sottile sopra quello del sistema li riporta alle misure di Windows; il disegno resta quello del sistema.
// Si abbassa soltanto: uno stile gia' piu' compatto resta com'e'. Su Windows non si installa.

#include <QApplication>
#include <QFont>
#include <QByteArray>
#include <QProxyStyle>
#include <QString>
#include <QStyle>

#include <algorithm>

namespace nbm
{
  namespace uimetrics
  {
    enum class Like {Native, Linux, Mac};

    // misura compatta di una metrica dello stile (base = quella dello stile del sistema)
    inline int compact (QStyle::PixelMetric m, int base, bool mac)
    {
      switch (m)
        {
        case QStyle::PM_LayoutLeftMargin:
        case QStyle::PM_LayoutTopMargin:
        case QStyle::PM_LayoutRightMargin:
        case QStyle::PM_LayoutBottomMargin:
          return base < 0 ? 9 : std::min (base, 9);
        case QStyle::PM_LayoutHorizontalSpacing:
        case QStyle::PM_LayoutVerticalSpacing:
          return base < 0 ? 6 : std::min (base, 6);   // -1 (Mac) = «chiedi per ogni coppia di comandi»
        default:
          break;
        }
      // sul Mac barre, cursori e caselle li disegna il sistema a misura fissa: stringerli li taglierebbe
      if (mac) return base;
      switch (m)
        {
        case QStyle::PM_ScrollBarExtent: return std::min (base, 17);
        case QStyle::PM_SliderThickness:
        case QStyle::PM_SliderControlThickness: return std::min (base, 22);
        case QStyle::PM_CheckBoxLabelSpacing:
        case QStyle::PM_RadioButtonLabelSpacing: return std::min (base, 6);
        default: return base;
        }
    }

    // solo per le prove su Windows: le misure degli altri sistemi (Breeze di KDE; stile del Mac di Qt 5)
    inline int like (QStyle::PixelMetric m, int base, Like l)
    {
      if (l == Like::Native) return base;
      bool const mac = l == Like::Mac;
      switch (m)
        {
        case QStyle::PM_LayoutLeftMargin:
        case QStyle::PM_LayoutRightMargin:
        case QStyle::PM_LayoutTopMargin:
        case QStyle::PM_LayoutBottomMargin: return mac ? 20 : 10;
        case QStyle::PM_LayoutHorizontalSpacing:
        case QStyle::PM_LayoutVerticalSpacing: return mac ? 12 : 8;
        case QStyle::PM_ScrollBarExtent: return mac ? 15 : 21;
        case QStyle::PM_SliderThickness:
        case QStyle::PM_SliderControlThickness: return mac ? 24 : 26;
        case QStyle::PM_CheckBoxLabelSpacing:
        case QStyle::PM_RadioButtonLabelSpacing: return 8;
        default: return base;
        }
    }

    class CompactStyle final : public QProxyStyle
    {
    public:
      CompactStyle (QString const& baseKey, bool mac, Like pretend, bool tighten)
        : QProxyStyle {baseKey}, mac_ {mac}, pretend_ {pretend}, tighten_ {tighten} {}
      int pixelMetric (PixelMetric m, QStyleOption const * o = nullptr, QWidget const * w = nullptr) const override
      {
        int const base = like (m, QProxyStyle::pixelMetric (m, o, w), pretend_);
        return tighten_ ? compact (m, base, mac_) : base;
      }
    private:
      bool mac_;
      Like pretend_;
      bool tighten_;
    };

    // Prove su Windows (solo --test-mode): NBM_UI_LIKE=linux|mac finge le misure di quel sistema, NBM_UI_RAW=1 le lascia
    // come le darebbe il sistema (per confrontare prima e dopo)
    inline void install (QApplication& app, bool testMode)
    {
#if defined (Q_OS_WIN)
      auto const env = testMode ? qgetenv ("NBM_UI_LIKE") : QByteArray {};
      Like const pretend = env == "linux" ? Like::Linux : env == "mac" ? Like::Mac : Like::Native;
      // senza schermo «MS Shell Dlg 2» non esiste e uscirebbe un carattere a passo fisso, molto piu' largo: su Windows e' Tahoma
      if (env == "windows") QFont::insertSubstitution (QStringLiteral ("MS Shell Dlg 2"), QStringLiteral ("Tahoma"));
      if (pretend == Like::Native) return;
      bool const mac = pretend == Like::Mac;
#elif defined (Q_OS_MAC)
      Like const pretend = Like::Native;
      bool const mac = true;
#else
      Like const pretend = Like::Native;
      bool const mac = false;
#endif
      bool const raw = testMode && qgetenv ("NBM_UI_RAW") == "1";
      auto const key = app.style () ? app.style ()->objectName () : QString {};
      if (key.isEmpty ()) return;   // stile senza nome (non della fabbrica di Qt): non si sa rifare, resta com'e'
      app.setStyle (new CompactStyle {key, mac, pretend, !raw});
    }
  }
}

#endif
