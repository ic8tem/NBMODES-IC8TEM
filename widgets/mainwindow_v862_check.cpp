// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (31/12, 1.19, voci 862, 863, 865, 866, 868, 871 e 872): prova senza schermo nelle cinque viste (ctest
// test_wsjtx_finestre_viste). Mai in trasmissione (NBM_TEST_NO_TX), pacchetti UDP solo su 127.0.0.1
#include "mainwindow.h"
#include "Network/MessageClient.hpp"
#include "ui_mainwindow.h"

#include <functional>
#include <memory>

#include <QApplication>
#include <QMenu>
#include <QMenuBar>
#include <QTimer>
#include <QUdpSocket>
#include <QWheelEvent>

#include "NbmCheckReport.hpp"

extern bool no_decodes_to_UDP;
extern QString ignoreList;   // esclusi, «CALL,CALL,»

namespace
{
  // un decoder che consegna le righe scritte dalla prova, come farebbe jt9
  class Lines final : public DecoderBackend
  {
  public:
    explicit Lines (QList<QByteArray> const& lines) : lines_ {lines} {}
    bool schedulesDecodes () const override {return false;}
    void start (LaunchSettings const&) override {}
    void restart () override {}
    void prepareForClose () override {}
    void shutdownAtClose () override {}
    bool ready () const override {return true;}
    bool running () const override {return true;}
    bool restartInProgress () const override {return false;}
    void beginInput () override {}
    void acceptAudio (short const *, int) override {}
    void applySettings (decoder_params_t const&) override {}
    bool submit (Audio) override {return false;}
    std::unique_ptr<CapturedDecode> capture () override {return {};}
    bool submit (CapturedDecode const&) override {return false;}
    void abandonDecode () override {}
    void discardRetainedAudio () override {}
    RetainedAudio retainedAudio () const override {return {};}
    qint64 activeRequest () const override {return 1;}
    bool hasPendingOutput () const override {return !lines_.isEmpty ();}
    void deliverOutput (OutputHandler const& handler) override
    {
      while (!lines_.isEmpty ())
        {
          Output o;
          o.kind = Output::Kind::Record;
          o.current = true;
          o.request = 1;
          o.text = lines_.takeFirst ();
          handler (o);
        }
    }
    bool activeProgress (qint32&) const override {return false;}
    QString failureDetail (QString const& reason) override {return reason;}
    QByteArray diagnosticsTail () override {return {};}
    QString diagnostics () const override {return {};}
  private:
    QList<QByteArray> lines_;
  };
}

void MainWindow::nbmV862Check (QString const& file)
{
  struct State {QStringList out; int errors {0}; QUdpSocket in; QByteArray got; int base {0};};
  auto st = std::make_shared<State> ();
  auto check = [st] (QString const& what, bool ok) {
      st->out << (ok ? QStringLiteral ("ok      ") : QStringLiteral ("ERRORE  ")) + what;
      if (!ok) ++st->errors;
    };
  auto drain = [st] {
      st->got.clear ();
      while (st->in.hasPendingDatagrams ())
        {
          QByteArray d (int (st->in.pendingDatagramSize ()), 0);
          st->in.readDatagram (d.data (), d.size ());
          st->got += d;
        }
    };
  auto wheel = [] (DisplayText * t, int steps) {
      for (int i = 0; i < std::abs (steps); ++i)
        {
          auto const p = t->viewport ()->rect ().center ();
          QWheelEvent e {p, t->viewport ()->mapToGlobal (p), {}, {0, steps > 0 ? 120 : -120}, Qt::NoButton, Qt::ControlModifier, Qt::NoScrollPhase, false};
          QCoreApplication::sendEvent (t->viewport (), &e);
        }
    };
  auto points = [] (DisplayText * t) {return QTextCursor {t->document ()->lastBlock ()}.charFormat ().font ().pointSize ();};

  auto steps = std::make_shared<QList<std::function<void ()>>> ();
  *steps << [=] {
      nbmDropAlerts (true);
      m_config.set_my_station (QStringLiteral ("IC8TEM"), QStringLiteral ("JN70"));
      check (QStringLiteral ("presa UDP di prova"), st->in.bind (QHostAddress {QHostAddress::LocalHost}, 0));
      m_messageClient->set_server_port (st->in.localPort ());
      m_messageClient->set_server (QStringLiteral ("127.0.0.1"), {});
      ui->actionFT8->trigger ();
    } << [=] {
      // voce 871
      drain ();
      no_decodes_to_UDP = false;
      ui->cbBypass->setChecked (false);
      // il filtro degli esclusi: quello per continente vuole cty.dat, che nella cartella di compilazione non c'e'
      bool const hide = ui->actionHideIgnored->isChecked ();
      auto const list = ignoreList;
      ui->actionHideIgnored->setChecked (true);
      ignoreList = QStringLiteral ("DL1XYZ,F1XYZ,");
      auto const owner = m_decodeOwner;
      m_decodeOwner = DecodeOwner::Jt9;
      m_activeJt9Decode.context = currentDecodeOperatingContext ();
      m_activeJt9Decode.obsolete = false;
      auto const hms = QDateTime::currentDateTimeUtc ().toString (QStringLiteral ("hhmmss")).toLatin1 ();
      std::unique_ptr<DecoderBackend> lines {new Lines {{hms + " -10  0.1 1500 ~  CQ DL1XYZ JN48                       \n",
                                                         hms + " -11  0.1 1700 ~  CQ K1ABC FN42                        \n"}}};
      lines.swap (m_decoderBackend);
      readFromStdout ();
      lines.swap (m_decoderBackend);
      m_decodeOwner = owner;
      nbmFastDecodeLine (QString::fromLatin1 (hms + " -12  0.1 1900 ~  CQ F1XYZ JN18"));   // la strada di MSK144
      postDecode (true, QString::fromLatin1 (hms + " -23  0.1  900 ~  CQ G4FLS IO91"), true);   // falsa per il programma
      ui->actionHideIgnored->setChecked (hide);
      ignoreList = list;
      auto const seen = ui->decodedTextBrowser->toPlainText ();
      check (QStringLiteral ("filtro degli esclusi: DL1XYZ e F1XYZ nascoste, K1ABC in vista (%1)").arg (seen.right (120).simplified ()), !seen.contains ("DL1XYZ") && !seen.contains ("F1XYZ") && seen.contains ("K1ABC"));
    } << [=] {
      drain ();
      check (QStringLiteral ("UDP: arriva anche la riga nascosta"), st->got.contains ("CQ DL1XYZ JN48") && st->got.contains ("CQ K1ABC FN42"));
      check (QStringLiteral ("UDP: una volta sola"), st->got.count ("CQ DL1XYZ JN48") == 1 && st->got.count ("CQ K1ABC FN42") == 1);
      check (QStringLiteral ("UDP: anche dalla strada di MSK144"), st->got.count ("CQ F1XYZ JN18") == 1);
      check (QStringLiteral ("UDP: la decodifica falsa no"), !st->got.contains ("G4FLS"));
      // voce 872
      auto const on = m_settings->value (QStringLiteral ("NBM/Sdr/Enabled"));
      auto const backend = m_nbmSdrBackend;
      m_settings->setValue (QStringLiteral ("NBM/Sdr/Enabled"), true);
      for (auto const& b : {QStringLiteral ("kiwisdr"), QStringLiteral ("rtlsdr")})
        {
          m_nbmSdrBackend = b;
          check (QStringLiteral ("ricezione da %1: spot %2").arg (b, nbmHeardByKiwi () ? "fermi" : "permessi"), nbmHeardByKiwi () == b.startsWith ("kiwi"));
        }
      m_nbmSdrBackend = backend;
      if (on.isValid ()) m_settings->setValue (QStringLiteral ("NBM/Sdr/Enabled"), on);
      else m_settings->remove (QStringLiteral ("NBM/Sdr/Enabled"));
      // voce 868
      auto * bundle = findChild<QAction *> (QStringLiteral ("nbmActSupportBundle"));
      bool root = false;
      for (auto * m : findChildren<QMenu *> (QStringLiteral ("nbmMenuMain"))) root = root || m->actions ().contains (bundle);
      check (QStringLiteral ("pacchetto per l'assistenza in fondo al menu ☰"), bundle && root);
      // voce 866
      ui->actionQ65->trigger ();
    } << [=] {
      nbmQ65Averages (3, 2);
      auto const t = ui->actionInclude_averaging->text ();
      check (QStringLiteral ("Q65, periodi sommati: «%1»").arg (t), t.contains ('3') && t.contains ('2') && ndecodes_label.text ().contains ('3'));
      // voce 865
      nbmDropAlerts (false);
      for (int const s : {590, 170, 50})
        {
          nbmMoonEndStep (QStringLiteral ("DL1XYZ JN48"), s);
          QStringList up;
          for (int const m : {10, 3, 1}) if (nbmHasAlert (QStringLiteral ("moonend%1").arg (m))) up << QString::number (m);
          check (QStringLiteral ("Luna, mancano %1 s: avviso «%2»").arg (s).arg (up.join (' ')), up == QStringList {s > 180 ? "10" : s > 60 ? "3" : "1"});
        }
      nbmMoonEndStep ({}, -1);
      nbmDropAlerts (true);
      ui->actionFT8->trigger ();
    } << [=] {
      check (QStringLiteral ("fuori dal Q65 la voce torna com'era"), !ui->actionInclude_averaging->text ().contains ('\t'));
      for (int i = 0; i < 6; ++i) ui->decodedTextBrowser->insertText (QStringLiteral ("12041%1 -12  0.1 1220 ~  CQ ZS6ABC KG33").arg (i));
    };

  // voci 862 e 863 in ogni vista, col menu ☰ sempre raggiungibile (voce 922)
  for (auto const * v : {"nbmActViewNormal", "nbmActViewCompact", "nbmActView1024", "nbmActViewJtdx", "nbmActViewMshv"})
    {
      auto const name = QString::fromLatin1 (v).mid (10);
      *steps << [=] {
          nbmDropAlerts (true);
          if (auto * a = findChild<QAction *> (QString::fromLatin1 (v)); a && !a->isChecked ()) a->trigger ();
        } << [=] {
          resize (1024, 768);
          if (auto * a = findChild<QAction *> (QStringLiteral ("nbmActDecodeSize"))) a->trigger ();
        } << [=] {
          st->base = points (ui->decodedTextBrowser);
          wheel (ui->decodedTextBrowser, 3);
        } << [=] {
          int const l = points (ui->decodedTextBrowser), r = points (ui->decodedTextBrowser2);
          check (QStringLiteral ("%1: Ctrl e rotella, %2 pt -> %3 e %4").arg (name).arg (st->base).arg (l).arg (r), l == st->base + 3 && r == l);
          auto * ham = findChild<QWidget *> (QStringLiteral ("nbmHamburger"));
          check (name + QStringLiteral (": ☰ in vista col carattere grande"),
                 (menuBar ()->isVisible () && menuBar ()->height () > 8) || (ham && ham->isVisible () && !ham->visibleRegion ().isEmpty ()));
          check (QStringLiteral ("%1: finestra non allargata (%2x%3)").arg (name).arg (width ()).arg (height ()), width () <= 1024 && height () <= 768);
          auto * size = findChild<QAction *> (QStringLiteral ("nbmActDecodeSize"));
          check (name + QStringLiteral (": Ctrl+0 vale nella finestra"), size && size->shortcut () == QKeySequence {QStringLiteral ("Ctrl+0")} && actions ().contains (size));
          if (size) size->trigger ();
          // righe alterne: il disegno del pannello cambia, il testo no
          auto * stripes = findChild<QAction *> (QStringLiteral ("nbmActBandStripes"));
          auto * t = ui->decodedTextBrowser;
          auto const text = t->toPlainText ();
          auto const off = t->viewport ()->grab ().toImage ();
          if (stripes) stripes->setChecked (true);
          auto const on = t->viewport ()->grab ().toImage ();
          if (stripes) stripes->setChecked (false);
          auto const back = t->viewport ()->grab ().toImage ();
          check (name + QStringLiteral (": righe alterne accese e spente"), stripes && !off.isNull () && off != on && off == back && text == t->toPlainText ());
        } << [=] {
          check (QStringLiteral ("%1: Ctrl+0 riporta a %2 pt").arg (name).arg (st->base), points (ui->decodedTextBrowser) == st->base && points (ui->decodedTextBrowser2) == st->base);
        };
    }

  auto run = std::make_shared<std::function<void (int)>> ();
  *run = [=] (int i) {
      if (i < steps->size ())
        {
          steps->at (i) ();
          QTimer::singleShot (1200, this, [run, i] {(*run) (i + 1);});
          return;
        }
      check (QStringLiteral ("Abilita TX mai acceso"), !m_auto);
      nbm::writeCheckReport (file, st->out, st->errors);
      QApplication::exit (st->errors ? 1 : 0);
    };
  (*run) (0);
}
