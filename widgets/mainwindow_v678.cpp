// IC8TEM-Claude (23/12, voce 678): prova senza schermo, solo con NBM_TEST_GUI (ctest test_wsjtx_split_keep_*). Si parte nella
// vista NBM_V678_START con una larghezza di Attivita' di banda salvata: tornando alla vista normale deve essere quella, e lo
// stesso dopo un giro per tutte le viste. Niente radio e niente TX
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QAction>
#include <QCoreApplication>
#include <QFile>
#include <QSplitter>
#include <QTextStream>
#include <QTimer>

#include <cmath>
#include <functional>
#include <memory>

#include "Logger.hpp"
#include "widgets/NbmBandDrag.hpp"

namespace
{
  int const kBand = 700, kRight = 500;   // disposizione classica: 700 px, come partendo dalla vista normale
  int const kShare = 330;                // Attivita' di banda a tutta altezza: millesimi scelti col mouse
  bool fullHeight () {return qEnvironmentVariable ("NBM_V678_START").endsWith (QLatin1String ("-alta"));}
}

void MainWindow::nbmSplitKeepSeed ()
{
  QSplitter sp {Qt::Horizontal};
  sp.addWidget (new QWidget);
  sp.addWidget (new QWidget);
  sp.setHandleWidth (6);
  sp.resize (kBand + kRight + 6, 200);
  sp.setSizes ({kBand, kRight});
  m_settings->setValue ("NBM/Layout/MainSplitV2", sp.saveState ());
  m_settings->setValue ("NBM/Layout/MainSplitV2Right", fullHeight ());
  m_settings->setValue ("NBM/Layout/Arrangement", fullHeight () ? QStringLiteral ("band") : QStringLiteral ("classic"));
  if (fullHeight ()) m_settings->setValue ("NBM/Layout/BandUserShare", kShare);
  else m_settings->remove ("NBM/Layout/BandUserShare");
  // voce 819: nella classica la larghezza salvata (px) diventa una quota, la prima volta
  for (auto const * k : {nbm::banddrag::classicKey (false), nbm::banddrag::classicSeenKey (), nbm::banddrag::classicPxKey ()}) m_settings->remove (k);
  auto const start = qEnvironmentVariable ("NBM_V678_START").section (QLatin1Char ('-'), 0, 0);
  m_settings->setValue ("NBM/Layout/Mshv", start == QLatin1String ("mshv"));
  m_settings->setValue ("NBM/Layout/Compact", start == QLatin1String ("compact"));
  m_settings->setValue ("NBM/Layout/Jtdx", start == QLatin1String ("jtdx"));
  auto const file = qEnvironmentVariable ("NBM_V678_CHECK");
  QTimer::singleShot (6000, this, [this, file] {nbmSplitKeepCheck (file);});
}

void MainWindow::nbmSplitKeepCheck (QString const& file)
{
  struct State {QStringList lines; int errors {0};};
  auto st = std::make_shared<State> ();
  auto check = [st] (QString const& what, bool ok, QString const& how) {
      st->lines << QStringLiteral ("%1 %2: %3").arg (ok ? QStringLiteral ("OK    ") : QStringLiteral ("ERRORE"), what, how);
      if (!ok) ++st->errors;
    };
  auto act = [this] (char const * n) {return [this, n] {if (auto * a = findChild<QAction *> (QString::fromLatin1 (n))) a->trigger ();};};
  // uscendo dalla compatta la finestra torna alla misura di prima: qui sempre larga
  auto normal = [this, act] {act ("nbmActViewNormal") (); resize (1900, 1000);};
  auto width = [this, check] (QString const& when) {
      return [this, check, when] {
          auto const s = ui->decodes_splitter->sizes ();
          int const tot = s.value (0) + s.value (1);
          int const share = fullHeight () ? kShare : m_settings->value (nbm::banddrag::classicKey (false), 0).toInt ();
          int const want = tot * share / 1000;
          check (when, share > 0 && !ui->decodes_splitter->property ("nbmMshv").toBool () && ui->decodes_splitter->property ("nbmRightCol").toBool () == fullHeight ()
                 && std::abs (s.value (0) - want) <= 6,
                 QStringLiteral ("Attivita' di banda %1 px su %2, salvata %3").arg (s.value (0)).arg (tot).arg (want));
        };
    };
  auto steps = std::make_shared<QList<std::function<void ()>>> ();
  *steps << [this, check] {
              check (QStringLiteral ("partenza"), ui->decodes_splitter->property ("nbmMshv").toBool () != qEnvironmentVariable ("NBM_V678_START").startsWith (QLatin1String ("normal")), qEnvironmentVariable ("NBM_V678_START"));
              resize (1900, 1000);
            }
         << normal << [] {} << width (QStringLiteral ("vista normale"))
         << act ("nbmActViewMshv") << act ("nbmActViewJtdx") << act ("nbmActViewCompact") << normal << [] {}
         << width (QStringLiteral ("dopo MSHV, JTDX e compatta"))
         << act ("nbmActViewCompact") << act ("nbmActViewMshv") << normal << [] {}
         << width (QStringLiteral ("dopo compatta e MSHV"))
         << act ("nbmActViewJtdx") << act ("nbmActViewMshv") << normal << [] {}
         << width (QStringLiteral ("dopo JTDX e MSHV"));
  auto next = std::make_shared<std::function<void (int)>> ();
  *next = [this, file, steps, next, st] (int i) {
      if (i < steps->size ())
        {
          (*steps)[i] ();
          QTimer::singleShot (1300, this, [next, i] {(*next) (i + 1);});
          return;
        }
      st->lines << QStringLiteral ("errori: %1").arg (st->errors);
      QFile f {file};
      if (f.open (QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
        {
          QTextStream ts {&f};
          ts.setCodec ("UTF-8");
          for (auto const& l : st->lines) ts << l << '\n';
        }
      LOG_INFO ("Prova voce 678 (divisore) scritta in " << file.toStdString ());
      QCoreApplication::exit (st->errors ? 1 : 0);
    };
  (*next) (0);
}
