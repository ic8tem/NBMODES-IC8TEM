// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_FT8_LIGHT_HPP___
#define NBM_FT8_LIGHT_HPP___

// IC8TEM-Claude (23/12, voce 742, IC8TEM: «Chiedi al primo avvio»): sui PC con 2 core e 4 GB, al primo avvio, NBMODES
// chiede se usare il decoder FT8 leggero (1 ciclo, sensibilita' 2) o quello pieno (3 cicli, sensibilita' 3, di serie).
// Mai leggero da solo: chiudendo l'avviso resta quello pieno. Banco 542, punto D1, sull'i7: 5,4 -> 1,3 s di CPU a periodo,
// 1059 righe contro 1110 (-4,6%) su una banda affollata.
// Una volta sola, e solo a chi parte da zero: chi aggiorna o ha gia' toccato il decoder non vede niente (gli resta la voce
// di menu). Avviso non modale (lezione della 736). Regole pure qui, prova in tests/unit/common/test_nbm_ft8_light.cpp.

#include <QCoreApplication>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QString>

namespace nbm
{
  namespace ft8light
  {
    // impostazioni del decoder FT8 che contano per sapere se l'operatore ha gia' scelto (valori di serie)
    struct Decoder
    {
      bool multithread {true};
      int cycles {3};
      int sensitivity {3};
      int threads {0};      // 0 = Auto
      int thinning {0};     // 0 = automatica
      int swlCycles {0};    // 0 = come sopra
    };

    enum class Kind {Full, Light, Other};

    inline Kind kindOf (Decoder const& d)
    {
      if (d.multithread && d.cycles == 3 && d.sensitivity == 3) return Kind::Full;
      if (d.multithread && d.cycles == 1 && d.sensitivity == 2) return Kind::Light;
      return Kind::Other;
    }

    // voce 931: si propone il leggero solo a chi ha scelto un decoder piu' pesante (non a chi e' gia' a 1 ciclo)
    inline bool lightWouldHelp (Decoder const& d)
    {
      return !d.multithread || d.cycles > 1 || d.sensitivity > 2;
    }

    inline bool alreadyChosen (Decoder const& d)
    {
      return kindOf (d) != Kind::Full || d.threads != 0 || d.thinning != 0 || d.swlCycles != 0;
    }

    // Un PC «da 4 GB» dice meno di 4096 MB e uno da 6 GB circa 5900: soglia 5000 MB come NbmPanelLines.hpp. Core veri,
    // non thread: un 2 core con Hyper-Threading e' un PC a 2 core. Dato non noto (0 o meno): non e' lento
    inline bool slowPc (int cores, qint64 ramMB)
    {
      return cores > 0 && cores <= 2 && ramMB > 0 && ramMB < 5000;
    }

    // NBM/Ft8LightAsk: assente = mai guardato, «pending» = da chiedere appena le finestre del primo avvio sono chiuse (anche
    // all'avvio dopo, se il programma si e' chiuso prima), «done» = fatto
    inline QString askKey () {return QStringLiteral ("NBM/Ft8LightAsk");}
    inline QString pending () {return QStringLiteral ("pending");}
    inline QString done () {return QStringLiteral ("done");}

    struct Start
    {
      bool testModeWithoutGui {false};   // --test-mode delle prove automatiche
      bool firstRunNow {false};          // la finestra del primo avvio non e' ancora mai stata chiusa
      bool hadDecoderSettings {false};   // nel .ini ci sono gia' impostazioni del decoder: e' un aggiornamento
      int cores {0};
      qint64 ramMB {0};
    };

    // stato da salvare all'avvio (quello di prima se non cambia niente)
    inline QString stateAtStart (QString const& saved, Start const& s)
    {
      if (s.testModeWithoutGui || saved == pending () || saved == done ()) return saved;
      return s.firstRunNow && !s.hadDecoderSettings && slowPc (s.cores, s.ramMB) ? pending () : done ();
    }

    enum class Step {Wait, Ask, Drop};

    // a ogni giro del timer: si aspetta che il benvenuto e le altre finestre modali siano chiusi
    inline Step step (QString const& state, bool firstRunDone, bool modalOpen, Decoder const& now)
    {
      if (state != pending ()) return Step::Drop;
      if (!firstRunDone || modalOpen) return Step::Wait;
      return alreadyChosen (now) ? Step::Drop : Step::Ask;   // scelto nel frattempo dalle Impostazioni o dal menu
    }

    inline QString tr (char const * text) {return QCoreApplication::translate ("nbm::Ft8Light", text);}

    inline QString text (int cores, qint64 ramMB, Kind now)
    {
      QString t;
      if (cores > 0 && ramMB > 0)
        t = tr ("This PC has %1 cores and %2 GB of memory.").arg (cores).arg (QLocale {}.toString (ramMB / 1024., 'f', 1));
      if (slowPc (cores, ramMB)) t += QLatin1Char {' '} + tr ("With the full FT8 decoder the decodes may arrive late.");
      if (!t.isEmpty ()) t += QStringLiteral ("\n\n");
      t += tr ("Light: about a quarter of the work, about 5% fewer decodes on a crowded band.") + QLatin1Char {'\n'}
        + tr ("Full: all the decodes. If the PC cannot keep up, NBMODES lightens the work by itself.") + QStringLiteral ("\n\n")
        + tr ("In use now: %1.").arg (Kind::Full == now ? tr ("full") : Kind::Light == now ? tr ("light") : tr ("your own settings"))
        + QLatin1Char {'\n'} + tr ("You can change it at any time: ☰ › Decode › PC power › Light or full FT8 decoder…");
      return t;
    }

    // Non modale, si cancella da sola. Esc e la X lasciano tutto com'e'. Non prende il fuoco: chi sta scrivendo non
    // sceglie per sbaglio
    struct Box
    {
      QMessageBox * box;
      QPushButton * light;
      QPushButton * full;
    };

    inline Box makeBox (QWidget * parent, int cores, qint64 ramMB, Kind now)
    {
      auto * b = new QMessageBox {QMessageBox::Question, tr ("Light or full FT8 decoder"), text (cores, ramMB, now),
                                  QMessageBox::NoButton, parent};
      b->setObjectName (QStringLiteral ("nbmFt8LightBox"));
      b->setAttribute (Qt::WA_DeleteOnClose);
      b->setAttribute (Qt::WA_ShowWithoutActivating);
      b->setWindowModality (Qt::NonModal);
      b->setTextFormat (Qt::PlainText);
      auto * light = b->addButton (tr ("Light decoder"), QMessageBox::AcceptRole);
      auto * full = b->addButton (tr ("Full decoder"), QMessageBox::AcceptRole);
      auto * keep = b->addButton (tr ("Leave it as it is"), QMessageBox::RejectRole);
      b->setDefaultButton (keep);
      b->setEscapeButton (keep);
      return {b, light, full};
    }
  }
}

#endif
