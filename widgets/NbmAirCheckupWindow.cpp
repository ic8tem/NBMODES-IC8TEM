// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 135: finestra del collaudo in aria RX/TX guidato. Vedi NbmAirCheckupWindow.hpp.
#include "NbmAirCheckupWindow.hpp"
#include "NbmTheme.hpp"
#include "NbmAllTxtFiles.hpp"   // voce 497: anche ALL-AAAA-MM.TXT

#include <QApplication>
#include <QAudioDeviceInfo>
#include <QCloseEvent>
#include <QColor>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHash>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSet>
#include <QSettings>
#include <QSignalBlocker>
#include <QStandardPaths>
#include <QSysInfo>
#include <QThread>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

#include "Logger.hpp"
#include <boost/log/core.hpp>
#include "NbmAirCheckup.hpp"
#include "NbmCollaudo.hpp"   // nbm::ZipWriter

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace
{
  using namespace nbm::aircheck;

  QString const kGroup = QStringLiteral ("NBM/CollaudoAria/");
  QString const kFolder = QStringLiteral ("NBMODES-COLLAUDO-ARIA");
  qint64 const kVerboseMax = 60ll * 1024 * 1024;   // registro della sessione: oltre, solo la parte finale
  qint64 const kWavMax = 200ll * 1024 * 1024;      // WAV nello zip, in tutto

  QString utcText (QDateTime const& t) {return t.toString (QStringLiteral ("yyyy-MM-dd HH:mm:ss"));}

  // parte di un file da «from» in poi, al massimo «max» byte (gli ultimi)
  QByteArray readFrom (QString const& path, qint64 from, qint64 max, bool * cut = nullptr)
  {
    QFile f {path};
    if (cut) *cut = false;
    if (!f.open (QIODevice::ReadOnly)) return {};
    if (from < 0 || from > f.size ()) from = 0;
    if (f.size () - from > max) {from = f.size () - max; if (cut) *cut = true;}
    f.seek (from);
    return f.readAll ();
  }

  // foto della 1.19 (1/1/2027): i colori fissi erano per il fondo chiaro, nei temi scuri serve la tinta chiara
  QString tint (char const * light, char const * dark)
  {
    return QLatin1String (nbm::isDarkTheme (qApp->property ("nbmTheme").toString ()) ? dark : light);
  }

  class Window final : public QWidget, public nbm::AirCheckup
  {
  public:
    Window (QSettings * settings, nbm::AirCheckupHooks hooks, QWidget * parent)
      : QWidget {parent, Qt::Window}
      , st_ {settings}
      , h_ {std::move (hooks)}
      , steps_ {defaultSteps ()}
      , ev_ (steps_.size ())
    {
      setObjectName (QStringLiteral ("nbmAirCheckup"));
      setProperty ("nbmWindow", true);   // sfondo del tema
      setAttribute (Qt::WA_StyledBackground);
      setWindowTitle (QStringLiteral ("Collaudo in aria RX/TX — IC-7300 + microHAM"));
      resize (980, 660);
      buildUi ();
      load ();
      timer_.setInterval (3000);
      QObject::connect (&timer_, &QTimer::timeout, this, [this] {poll ();});
    }

    QWidget * widget () override {return this;}

    void open () override
    {
      if (!start_.isValid ()) startSession ();
      wavOn ();
      show ();
      raise ();
      activateWindow ();
      if (!timer_.isActive ()) timer_.start ();
      beginStep (cur_);
    }

    void rig (bool online, double freqHz, int mode, bool ptt, unsigned powerMw, unsigned swr100, unsigned alc) override
    {
      last_.online = online;
      if (freqHz > 0) last_.hz = freqHz;
      if (mode > 0) last_.mode = mode;
      last_.ptt = ptt;
      if (!isVisible () || !start_.isValid ()) return;
      ev_[cur_].rig (online, freqHz, mode, ptt, powerMw, swr100, alc);
      if (ptt != lastPtt_)
        {
          lastPtt_ = ptt;
          if (!ptt && ev_[cur_].txSamples)
            LOG_INFO ("COLLAUDO-ARIA: passo " << steps_[cur_].id.toStdString () << " TX finita: "
                      << txSummary (ev_[cur_]).toStdString ());
        }
    }

    void failure (QString const& why) override
    {
      if (!isVisible () || !start_.isValid ()) return;
      ev_[cur_].failure (why);
      LOG_WARN ("COLLAUDO-ARIA: passo " << steps_[cur_].id.toStdString () << " errore della radio: " << why.toStdString ());
    }

    void demo (QString const& dir);

  protected:
    void closeEvent (QCloseEvent * e) override
    {
      saveNote ();
      timer_.stop ();
      wavRestore ();
      QWidget::closeEvent (e);
    }

  private:
    struct Last {bool online {false}; double hz {0.}; int mode {-1}; bool ptt {false};};

    // ------------------------------------------------------------------ interfaccia
    void buildUi ()
    {
      auto * v = new QVBoxLayout {this};
      v->setContentsMargins (12, 10, 12, 10);
      v->setSpacing (6);
      auto * head = new QLabel {QStringLiteral ("Collaudo in aria RX/TX guidato"), this};
      head->setStyleSheet (QStringLiteral ("font-size: 15pt; font-weight: bold;"));
      v->addWidget (head);
      auto * safe = new QLabel {QStringLiteral ("Il collaudo non comanda la radio e non trasmette mai: ogni TX la avvii tu "
                                                "col pulsante scritto nel passo. Prima a bassa potenza, l'alta solo se la "
                                                "bassa è riuscita; resta sempre davanti alla radio."), this};
      safe->setWordWrap (true);
      v->addWidget (safe);
      session_ = new QLabel {this};
      session_->setWordWrap (true);
      session_->setStyleSheet (QStringLiteral ("color: %1;").arg (tint ("#555555", "#B8B8B8")));
      v->addWidget (session_);

      auto * body = new QHBoxLayout;
      list_ = new QListWidget {this};
      list_->setObjectName (QStringLiteral ("nbmAirSteps"));
      list_->setMinimumWidth (300);
      list_->setMaximumWidth (360);
      list_->setWordWrap (true);
      list_->setHorizontalScrollBarPolicy (Qt::ScrollBarAlwaysOff);
      body->addWidget (list_);

      auto * right = new QVBoxLayout;
      right->setSpacing (5);
      counter_ = new QLabel {this};
      right->addWidget (counter_);
      title_ = new QLabel {this};
      title_->setWordWrap (true);
      title_->setStyleSheet (QStringLiteral ("font-size: 13pt; font-weight: bold;"));
      right->addWidget (title_);
      auto section = [this, right] (QString const& caption) {
        auto * c = new QLabel {caption, this};
        c->setStyleSheet (QStringLiteral ("font-weight: bold; margin-top: 3px;"));
        right->addWidget (c);
        auto * l = new QLabel {this};
        l->setWordWrap (true);
        l->setTextInteractionFlags (Qt::TextSelectableByMouse);
        right->addWidget (l);
        return l;
      };
      action_ = section (QStringLiteral ("Cosa fare"));
      expected_ = section (QStringLiteral ("Esito atteso"));
      tx_ = new QLabel {this};
      tx_->setWordWrap (true);
      tx_->setStyleSheet (QStringLiteral ("background: #fff3cd; color: #5c4400; border: 1px solid #e0b100;"
                                          " border-radius: 4px; padding: 6px;"));
      right->addWidget (tx_);
      blocked_ = new QLabel {this};
      blocked_->setWordWrap (true);
      blocked_->setStyleSheet (QStringLiteral ("color: %1;").arg (tint ("#b00020", "#FF8A80")));
      right->addWidget (blocked_);
      measures_ = section (QStringLiteral ("Cosa vede il programma (ogni 3 secondi)"));
      measures_->setObjectName (QStringLiteral ("nbmAirMeasures"));
      measures_->setStyleSheet (QStringLiteral ("border: 1px solid #bbb; border-radius: 4px; padding: 6px;"));
      auto * nc = new QLabel {QStringLiteral ("Nota (facoltativa)"), this};
      nc->setStyleSheet (QStringLiteral ("font-weight: bold; margin-top: 3px;"));
      right->addWidget (nc);
      note_ = new QPlainTextEdit {this};
      note_->setPlaceholderText (QStringLiteral ("Cosa hai visto: valori sulla radio, messaggi, odori, rumori…"));
      note_->setMaximumHeight (64);
      right->addWidget (note_);
      auto * btns = new QHBoxLayout;
      auto button = [this, btns] (QString const& text, QString const& color, Outcome o) {
        auto * b = new QPushButton {text, this};
        b->setMinimumHeight (32);
        if (!color.isEmpty ())
          b->setStyleSheet (QStringLiteral ("QPushButton {background: %1; color: white; font-weight: bold;"
                                            " padding: 4px 14px; border-radius: 4px;}").arg (color));
        QObject::connect (b, &QPushButton::clicked, this, [this, o] {decide (o);});
        btns->addWidget (b);
        return b;
      };
      button (QStringLiteral ("Riuscito"), QStringLiteral ("#2e7d32"), Outcome::Passed);
      button (QStringLiteral ("Non riuscito"), QStringLiteral ("#c62828"), Outcome::Failed);
      button (QStringLiteral ("Salta"), {}, Outcome::Skipped);
      accept_ = new QPushButton {QStringLiteral ("Come dice il programma"), this};
      accept_->setToolTip (QStringLiteral ("Usa l'esito proposto dal programma per questo passo"));
      QObject::connect (accept_, &QPushButton::clicked, this, [this] {
          if (steps_[cur_].autoOutcome != Outcome::Pending) decide (steps_[cur_].autoOutcome);
        });
      btns->addWidget (accept_);
      btns->addStretch ();
      right->addLayout (btns);
      right->addStretch ();
      body->addLayout (right, 1);
      v->addLayout (body, 1);

      auto * foot = new QHBoxLayout;
      verdict_ = new QLabel {this};
      verdict_->setWordWrap (true);
      verdict_->setTextInteractionFlags (Qt::TextSelectableByMouse);
      foot->addWidget (verdict_, 1);
      auto * zip = new QPushButton {QStringLiteral ("Prepara zip per Claude"), this};
      zip->setDefault (true);
      QObject::connect (zip, &QPushButton::clicked, this, [this] {makeZip (false);});
      foot->addWidget (zip);
      auto * folder = new QPushButton {QStringLiteral ("Apri cartella"), this};
      QObject::connect (folder, &QPushButton::clicked, this, [this] {
          QDesktopServices::openUrl (QUrl::fromLocalFile (outDir ().absolutePath ()));
        });
      foot->addWidget (folder);
      auto * fresh = new QPushButton {QStringLiteral ("Nuovo collaudo"), this};
      QObject::connect (fresh, &QPushButton::clicked, this, [this] {newSession ();});
      foot->addWidget (fresh);
      v->addLayout (foot);

      for (int i = 0; i < steps_.size (); ++i) list_->addItem (QString {});
      QObject::connect (list_, &QListWidget::currentRowChanged, this, [this] (int row) {
          if (row < 0 || row == cur_ || refreshing_) return;
          saveNote ();
          beginStep (row);
        });
    }

    // ------------------------------------------------------------------ sessione
    void load ()
    {
      start_ = st_->value (kGroup + QStringLiteral ("Inizio")).toDateTime ();
      if (start_.isValid ()) start_.setTimeSpec (Qt::UTC);
      verboseOffset_ = st_->value (kGroup + QStringLiteral ("RegistroDa"), 0).toLongLong ();
      for (auto& s : steps_)
        {
          auto const k = kGroup + s.id + QLatin1Char ('/');
          s.outcome = outcomeFromKey (st_->value (k + QStringLiteral ("Esito")).toString ());
          s.note = st_->value (k + QStringLiteral ("Nota")).toString ();
          s.autoOutcome = outcomeFromKey (st_->value (k + QStringLiteral ("AutoEsito")).toString ());
          s.autoText = st_->value (k + QStringLiteral ("Auto")).toString ();
          s.startedUtc = st_->value (k + QStringLiteral ("Ora")).toDateTime ();
          if (s.startedUtc.isValid ()) s.startedUtc.setTimeSpec (Qt::UTC);
        }
      cur_ = qBound (0, st_->value (kGroup + QStringLiteral ("Passo"), 0).toInt (), steps_.size () - 1);
      markTails ();
    }

    void startSession ()
    {
      start_ = QDateTime::currentDateTimeUtc ();
      boost::log::core::get ()->flush ();   // voce 885: il registro si scrive a gruppi
      QFileInfo const verbose {QDir {h_.verboseDir}.filePath (QStringLiteral ("NBMODES-verbose.log"))};
      verboseOffset_ = verbose.exists () ? verbose.size () : 0;
      st_->setValue (kGroup + QStringLiteral ("Inizio"), start_);
      st_->setValue (kGroup + QStringLiteral ("RegistroDa"), verboseOffset_);
      st_->sync ();
      LOG_INFO ("COLLAUDO-ARIA: inizio del collaudo " << h_.version.toStdString () << " (" << utcText (start_).toStdString () << " UTC)");
      markTails ();
    }

    void newSession ()
    {
      if (QMessageBox::question (this, windowTitle (), QStringLiteral ("Comincio un collaudo nuovo? Esiti e note di questo "
                                                                       "si cancellano (gli zip già fatti restano).")) != QMessageBox::Yes)
        return;
      LOG_INFO ("COLLAUDO-ARIA: collaudo azzerato dall'operatore");
      auto const keepWav = st_->value (kGroup + QStringLiteral ("SalvaPrima"));
      st_->remove (QStringLiteral ("NBM/CollaudoAria"));
      if (keepWav.isValid ()) st_->setValue (kGroup + QStringLiteral ("SalvaPrima"), keepWav);
      steps_ = defaultSteps ();
      ev_ = QVector<Evidence> (steps_.size ());
      cur_ = 0;
      startSession ();
      beginStep (0);
    }

    // punto di partenza della lettura di ALL.TXT, ADIF e WAV: da adesso in poi
    void markTails ()
    {
      allOffsets_.clear ();
      if (h_.logDir)
        for (auto const& fi : QDir {h_.logDir ()}.entryInfoList ({QStringLiteral ("*ALL.TXT")}, QDir::Files))
          {
            // revisione 12/12 sera (C1): ALL.TXT puo' essere ancora aperto da write_all, e su NTFS la dimensione letta
            // dalla cartella resta quella dell'ultima chiusura: si legge dal file aperto, come in readAll
            QFile f {fi.absoluteFilePath ()};
            allOffsets_.insert (fi.fileName (), f.open (QIODevice::ReadOnly) ? f.size () : fi.size ());
          }
      adifPath_ = h_.adifPath ? h_.adifPath () : QString {};
      adifOffset_ = QFileInfo {adifPath_}.size ();
      wavSeen_.clear ();
      if (h_.saveDir)
        for (auto const& f : QDir {h_.saveDir ()}.entryList ({QStringLiteral ("*.wav")}, QDir::Files))
          wavSeen_.insert (f);
    }

    void wavOn ()
    {
      if (!h_.saveMode || !h_.setSaveMode) return;
      auto const now = h_.saveMode ();
      if (now != QLatin1String ("all"))
        {
          if (!st_->contains (kGroup + QStringLiteral ("SalvaPrima"))) st_->setValue (kGroup + QStringLiteral ("SalvaPrima"), now);
          h_.setSaveMode (QStringLiteral ("all"));
          LOG_INFO ("COLLAUDO-ARIA: «Salva tutto» acceso per il collaudo (prima: " << now.toStdString () << ")");
        }
    }

    void wavRestore ()
    {
      if (!h_.setSaveMode || !st_->contains (kGroup + QStringLiteral ("SalvaPrima"))) return;
      auto const before = st_->value (kGroup + QStringLiteral ("SalvaPrima")).toString ();
      st_->remove (kGroup + QStringLiteral ("SalvaPrima"));
      h_.setSaveMode (before);
      LOG_INFO ("COLLAUDO-ARIA: salvataggio dei WAV rimesso com'era (" << before.toStdString () << ")");
    }

    // ------------------------------------------------------------------ passi
    void beginStep (int i)
    {
      if (i < 0 || i >= steps_.size ()) return;
      cur_ = i;
      auto& s = steps_[i];
      if (!s.startedUtc.isValid ())
        {
          s.startedUtc = QDateTime::currentDateTimeUtc ();
          st_->setValue (kGroup + s.id + QStringLiteral ("/Ora"), s.startedUtc);
        }
      st_->setValue (kGroup + QStringLiteral ("Passo"), i);
      stepStartUtc_ = QDateTime::currentDateTimeUtc ();
      // lo stato della radio gia' noto vale anche per questo passo
      ev_[i].rig (last_.online, last_.hz, last_.mode, false, 0, 0, 0);
      lastPtt_ = false;
      LOG_INFO ("COLLAUDO-ARIA: passo " << (i + 1) << " " << s.id.toStdString () << " INIZIO (" << s.title.toStdString () << ")");
      reevaluate (i);
      refresh ();
    }

    void reevaluate (int i)
    {
      Evidence const* lowRef = nullptr;
      if (steps_[i].kind == Kind::TxHigh)
        for (int k = 0; k < steps_.size (); ++k)
          if (steps_[k].kind == Kind::TxLow && steps_[k].band == steps_[i].band) lowRef = &ev_[k];
      auto const r = evaluate (steps_[i], ev_[i], lowRef);
      steps_[i].autoOutcome = r.outcome;
      steps_[i].autoText = r.text;
    }

    void decide (Outcome o)
    {
      auto& s = steps_[cur_];
      reevaluate (cur_);
      s.outcome = o;
      s.note = note_->toPlainText ().trimmed ();
      auto const k = kGroup + s.id + QLatin1Char ('/');
      st_->setValue (k + QStringLiteral ("Esito"), outcomeKey (o));
      st_->setValue (k + QStringLiteral ("Nota"), s.note);
      st_->setValue (k + QStringLiteral ("AutoEsito"), outcomeKey (s.autoOutcome));
      st_->setValue (k + QStringLiteral ("Auto"), s.autoText);
      LOG_INFO ("COLLAUDO-ARIA: passo " << (cur_ + 1) << " " << s.id.toStdString () << " FINE " << outcomeWord (o).toStdString ()
                << " | programma: " << outcomeWord (s.autoOutcome).toStdString () << " " << s.autoText.toStdString ()
                << (s.note.isEmpty () ? std::string {} : " | nota: " + s.note.simplified ().toStdString ()));
      saveReport ();
      int next = -1;
      for (int k2 = 1; k2 <= steps_.size (); ++k2)
        {
          int const j = (cur_ + k2) % steps_.size ();
          if (steps_[j].outcome == Outcome::Pending) {next = j; break;}
        }
      if (next >= 0) beginStep (next);
      else
        {
          refresh ();
          LOG_INFO ("COLLAUDO-ARIA: tutti i passi hanno un esito: " << verdictWord (verdict (steps_).verdict).toStdString ());
          if (!demo_)
            QMessageBox::information (this, windowTitle (), QStringLiteral ("Tutti i passi hanno un esito.\n%1\n\n"
                                                                          "Premi «Prepara zip per Claude».")
                                      .arg (verdictWord (verdict (steps_).verdict)));
        }
    }

    void saveNote ()
    {
      auto& s = steps_[cur_];
      auto const n = note_->toPlainText ().trimmed ();
      if (n == s.note) return;
      s.note = n;
      st_->setValue (kGroup + s.id + QStringLiteral ("/Nota"), n);
    }

    // ------------------------------------------------------------------ letture (solo file, mai la radio)
    void poll ()
    {
      if (!isVisible () || !start_.isValid ()) return;
      readAll ();
      readAdif ();
      readWavs ();
      reevaluate (cur_);
      refreshMeasures ();
    }

    void readAll ()
    {
      if (!h_.logDir) return;
      for (auto const& fi : QDir {h_.logDir ()}.entryInfoList ({QStringLiteral ("*ALL.TXT")}, QDir::Files))
        {
          // IC8TEM-Claude (12/12, voce 390 C1, revisione): NBMODES ora tiene ALL.TXT aperto per 1 s mentre scrive e
          // su NTFS la dimensione letta dalla cartella (fi.size) si aggiorna solo alla chiusura: sembrava un file
          // ricominciato e si rileggeva tutto (eventi doppi). La dimensione vera si legge dal file aperto.
          QFile f {fi.absoluteFilePath ()};
          if (!f.open (QIODevice::ReadOnly)) continue;
          qint64 const size = f.size ();
          qint64 off = allOffsets_.value (fi.fileName (), 0);
          if (size < off) off = 0;   // cancellato e ricominciato
          if (size == off) continue;
          f.seek (off);
          auto const chunk = f.read (4 * 1024 * 1024);
          int const lastNl = chunk.lastIndexOf ('\n');
          if (lastNl < 0) continue;   // riga ancora a meta'
          allOffsets_[fi.fileName ()] = off + lastNl + 1;
          for (auto const& line : QString::fromUtf8 (chunk.left (lastNl)).split (QLatin1Char ('\n')))
            addAllLine (ev_[cur_], steps_[cur_], parseAllLine (line));
        }
    }

    void readAdif ()
    {
      if (!h_.adifPath) return;
      auto const path = h_.adifPath ();
      QFileInfo const fi {path};
      if (path != adifPath_ || fi.size () < adifOffset_) {adifPath_ = path; adifOffset_ = fi.size (); return;}
      if (fi.size () == adifOffset_) return;
      auto const chunk = QString::fromUtf8 (readFrom (path, adifOffset_, 4 * 1024 * 1024));
      int const lastEor = chunk.lastIndexOf (QLatin1String ("<eor>"), -1, Qt::CaseInsensitive);
      if (lastEor < 0) return;
      adifOffset_ += chunk.left (lastEor + 5).toUtf8 ().size ();
      int pos = 0;
      auto const band = QStringLiteral ("%1m").arg (steps_[cur_].band);
      while (true)
        {
          int const end = chunk.indexOf (QLatin1String ("<eor>"), pos, Qt::CaseInsensitive);
          if (end < 0 || end > lastEor) break;
          auto const rec = chunk.mid (pos, end - pos);
          pos = end + 5;
          auto const call = adifField (rec, QStringLiteral ("CALL"));
          auto const mode = adifField (rec, QStringLiteral ("MODE"));
          auto const sub = adifField (rec, QStringLiteral ("SUBMODE"));
          LOG_INFO ("COLLAUDO-ARIA: passo " << steps_[cur_].id.toStdString () << " QSO registrato " << call.toStdString ()
                    << " " << adifField (rec, QStringLiteral ("BAND")).toStdString () << " " << mode.toStdString ());
          if (adifField (rec, QStringLiteral ("BAND")).compare (band, Qt::CaseInsensitive) == 0
              && (steps_[cur_].mode.isEmpty () || mode == steps_[cur_].mode || sub == steps_[cur_].mode))
            {
              ++ev_[cur_].qsoLogged;
              ev_[cur_].lastQso = call + QLatin1Char (' ') + (sub.isEmpty () ? mode : sub);
            }
        }
    }

    void readWavs ()
    {
      if (!h_.saveDir) return;
      auto const now = QDateTime::currentDateTime ();
      for (auto const& fi : QDir {h_.saveDir ()}.entryInfoList ({QStringLiteral ("*.wav")}, QDir::Files, QDir::Time | QDir::Reversed))
        {
          if (wavSeen_.contains (fi.fileName ())) continue;
          if (fi.lastModified ().msecsTo (now) < 2000) continue;   // ancora in scrittura
          wavSeen_.insert (fi.fileName ());
          if (steps_[cur_].kind != Kind::Rx || fi.size () > 8 * 1024 * 1024) continue;
          QFile f {fi.absoluteFilePath ()};
          if (!f.open (QIODevice::ReadOnly)) continue;
          auto const w = wavLevel (f.readAll ());
          if (w.valid) ev_[cur_].wav (w.db, w.clipped);
        }
    }

    // ------------------------------------------------------------------ disegno
    static QString mark (Outcome o)
    {
      switch (o)
        {
        case Outcome::Passed: return QStringLiteral ("✔");
        case Outcome::Failed: return QStringLiteral ("✘");
        case Outcome::Skipped: return QStringLiteral ("↷");
        default: return QStringLiteral ("○");
        }
    }

    void refresh ()
    {
      refreshing_ = true;
      for (int i = 0; i < steps_.size (); ++i)
        {
          auto const& s = steps_[i];
          auto * it = list_->item (i);
          it->setText (QStringLiteral ("%1 %2%3%4").arg (mark (s.outcome), s.title,
                                                         s.needsTx () ? QStringLiteral (" (TX)") : QString {},
                                                         s.optional ? QStringLiteral (" ·facolt.") : QString {}));
          it->setForeground (s.outcome == Outcome::Passed ? QColor {tint ("#2e7d32", "#81C784")}
                             : s.outcome == Outcome::Failed ? QColor {tint ("#c62828", "#FF8A80")}
                             : s.outcome == Outcome::Skipped ? QColor {tint ("#777777", "#A0A0A0")} : QColor {tint ("#000000", "#E8E8E8")});
        }
      list_->setCurrentRow (cur_);
      refreshing_ = false;

      auto const& s = steps_[cur_];
      counter_->setText (QStringLiteral ("Passo %1 di %2%3 — esito: %4").arg (cur_ + 1).arg (steps_.size ())
                         .arg (s.optional ? QStringLiteral (" (facoltativo)") : QString {}, outcomeWord (s.outcome)));
      title_->setText (s.title);
      action_->setText (s.action);
      expected_->setText (s.expected);
      tx_->setVisible (s.needsTx ());
      tx_->setText (QStringLiteral ("⚠ Questo passo trasmette: premi TU «%1» nella finestra principale. "
                                    "Il collaudo non trasmette da solo. Controlla prima che la frequenza sia libera.")
                    .arg (s.txButton));
      QStringList blockers;
      for (auto const& dep : s.dependsOn)
        for (auto const& o : steps_)
          if (o.id == dep && (o.outcome == Outcome::Failed || o.outcome == Outcome::Skipped)) blockers << o.title;
      blocked_->setVisible (!blockers.isEmpty ());
      blocked_->setText (QStringLiteral ("Attenzione: dipende da passi non riusciti o saltati (%1). Puoi farlo lo stesso o saltarlo.")
                         .arg (blockers.join (QStringLiteral ("; "))));
      {
        QSignalBlocker b {note_};
        note_->setPlainText (s.note);
      }
      session_->setText (QStringLiteral ("Collaudo iniziato il %1 UTC · WAV: «Salva tutto» acceso finché questa finestra "
                                         "è aperta · lo zip va in Documenti\\%2")
                         .arg (utcText (start_), kFolder));
      refreshMeasures ();
      auto const v = verdict (steps_);
      int done = 0;
      for (auto const& x : steps_) done += x.outcome != Outcome::Pending;
      verdict_->setText (QStringLiteral ("<b>%1</b> · %2 passi su %3 con esito%4")
                         .arg (verdictWord (v.verdict)).arg (done).arg (steps_.size ())
                         .arg (v.failed.isEmpty () ? QString {} : QStringLiteral (" · non riusciti: ") + v.failed.join (QStringLiteral ("; "))));
    }

    void refreshMeasures ()
    {
      auto const& s = steps_[cur_];
      auto const& e = ev_[cur_];
      QString radio = last_.hz > 0
        ? QStringLiteral ("Radio: %1 MHz, %2%3").arg (num (last_.hz / 1e6, 4),
                                                       last_.mode == kModeDigU ? QStringLiteral ("USB-D")
                                                       : last_.mode == kModeUsb ? QStringLiteral ("USB")
                                                       : QStringLiteral ("modo %1").arg (last_.mode),
                                                       last_.ptt ? QStringLiteral (", IN TX") : QString {})
        : QStringLiteral ("Radio: nessuna lettura ancora");
      if (e.txSamples) radio += QStringLiteral ("<br>TX in questo passo: ") + txSummary (e);
      QString color = s.autoOutcome == Outcome::Passed ? tint ("#2e7d32", "#81C784")
        : s.autoOutcome == Outcome::Failed ? tint ("#c62828", "#FF8A80") : tint ("#555555", "#B8B8B8");
      measures_->setText (QStringLiteral ("%1<br><span style='color:%2'><b>%3</b> %4</span>")
                          .arg (radio.toHtmlEscaped ().replace (QStringLiteral ("&lt;br&gt;"), QStringLiteral ("<br>")), color,
                                s.autoOutcome == Outcome::Pending ? QStringLiteral ("In attesa:") : outcomeWord (s.autoOutcome) + QLatin1Char (':'),
                                s.autoText.toHtmlEscaped ()));
      accept_->setEnabled (s.autoOutcome != Outcome::Pending);
    }

    // ------------------------------------------------------------------ rapporto e zip
    QDir outDir () const
    {
      if (!demoDir_.isEmpty ()) return QDir {demoDir_};   // foto in --test-mode: niente nei Documenti veri
      QDir base {QStandardPaths::writableLocation (QStandardPaths::DocumentsLocation)};
      base.mkpath (kFolder);
      base.cd (kFolder);
      return base;
    }

    QString reportText () const
    {
      return report (steps_, h_.header ? h_.header () : h_.version,
                     start_, QDateTime::currentDateTimeUtc ());
    }

    void saveReport ()
    {
      QFile f {outDir ().filePath (QStringLiteral ("collaudo-rapporto-%1.txt").arg (start_.toString (QStringLiteral ("yyyyMMdd-HHmmss"))))};
      if (f.open (QIODevice::WriteOnly | QIODevice::Truncate)) f.write (reportText ().toUtf8 ());
    }

    QString pcText () const
    {
      QString t;
      t += QStringLiteral ("Sistema: %1 (kernel %2, %3)\n").arg (QSysInfo::prettyProductName (), QSysInfo::kernelVersion (),
                                                                 QSysInfo::currentCpuArchitecture ());
      t += QStringLiteral ("Processori logici: %1\n").arg (QThread::idealThreadCount ());
#ifdef Q_OS_WIN
      MEMORYSTATUSEX m;
      m.dwLength = sizeof m;
      if (GlobalMemoryStatusEx (&m))
        t += QStringLiteral ("RAM: %1 MB in tutto, %2 MB libera\n").arg (m.ullTotalPhys / (1024 * 1024)).arg (m.ullAvailPhys / (1024 * 1024));
#endif
      t += QStringLiteral ("\nSchede audio di ingresso:\n");
      for (auto const& d : QAudioDeviceInfo::availableDevices (QAudio::AudioInput)) t += QStringLiteral ("  ") + d.deviceName () + QLatin1Char ('\n');
      t += QStringLiteral ("Schede audio di uscita:\n");
      for (auto const& d : QAudioDeviceInfo::availableDevices (QAudio::AudioOutput)) t += QStringLiteral ("  ") + d.deviceName () + QLatin1Char ('\n');
      return t;
    }

    void makeZip (bool quiet)
    {
      saveNote ();
      if (start_.isValid ()) LOG_INFO ("COLLAUDO-ARIA: preparo lo zip");
      QApplication::setOverrideCursor (Qt::WaitCursor);
      auto const stamp = QDateTime::currentDateTimeUtc ().toString (QStringLiteral ("yyyyMMdd-HHmmss"));
      auto const dir = outDir ();
      auto const zipPath = dir.filePath (QStringLiteral ("collaudo-aria-%1-UTC.zip").arg (stamp));
      QStringList added, notes;
      nbm::ZipWriter zip {zipPath};
      auto add = [&] (QString const& name, QByteArray const& data) {if (zip.add (name, data)) added << name;};
      if (zip.isOpen ())
        {
          // 1) registro verboso dal punto d'inizio del collaudo
          bool cut = false;
          boost::log::core::get ()->flush ();   // voce 885: il registro si scrive a gruppi
          auto const verbose = QDir {h_.verboseDir}.filePath (QStringLiteral ("NBMODES-verbose.log"));
          if (QFileInfo::exists (verbose))
            add (QStringLiteral ("NBMODES-verbose-collaudo.log"), readFrom (verbose, verboseOffset_, kVerboseMax, &cut));
          if (cut) notes << QStringLiteral ("registro verboso troppo grande: solo gli ultimi 60 MB");
          // 2) ALL.TXT della sessione (letto a righe: anche file di anni non pesano in RAM)
          QByteArray all;
          if (h_.logDir)
            // IC8TEM-Claude (18/12, voce 497): anche il mese appena chiuso (ALL-AAAA-MM.TXT), se il collaudo e'
            // passato per la mezzanotte di fine mese
            for (auto const& path : nbm::alltxt::historyFiles (QDir {h_.logDir ()}))
              {
                QFileInfo const fi {path};
                if (fi.lastModified ().toUTC () < start_) continue;
                QFile f {fi.absoluteFilePath ()};
                if (!f.open (QIODevice::ReadOnly)) continue;
                while (!f.atEnd ())
                  {
                    auto const line = f.readLine ();
                    auto const a = parseAllLine (QString::fromUtf8 (line));
                    if (a.utc.isValid () && a.utc >= start_.addSecs (-60)) all += line;
                  }
              }
          add (QStringLiteral ("ALL-collaudo.txt"), all);
          // 3) QSO del collaudo (anche fuori dallo zip, da importare a mano nel log normale)
          int nQso = 0;
          if (h_.adifPath)
            {
              QFile f {h_.adifPath ()};
              if (f.open (QIODevice::ReadOnly))
                {
                  auto const adi = adifSince (QString::fromUtf8 (f.readAll ()), start_, &nQso);
                  add (QStringLiteral ("qso-collaudo.adi"), adi.toUtf8 ());
                  QFile out {dir.filePath (QStringLiteral ("qso-collaudo-%1.adi").arg (stamp))};
                  if (nQso && out.open (QIODevice::WriteOnly | QIODevice::Truncate)) out.write (adi.toUtf8 ());
                }
            }
          // 4) impostazioni senza credenziali
          if (h_.iniPath)
            {
              st_->sync ();
              QFile f {h_.iniPath ()};
              if (f.open (QIODevice::ReadOnly))
                {
                  int removed = 0;
                  auto const clean = sanitizeIni (QString::fromUtf8 (f.readAll ()), &removed);
                  add (QStringLiteral ("impostazioni-senza-credenziali.ini"), clean.toUtf8 ());
                  notes << QStringLiteral ("dall'ini tolti %1 valori (password, chiavi, utenti)").arg (removed);
                }
            }
          // 5) PC
          add (QStringLiteral ("pc.txt"), pcText ().toUtf8 ());
          // 6) WAV della sessione, i piu' vecchi per primi, fino a 200 MB
          qint64 wavBytes = 0;
          int wavIn = 0, wavOut = 0;
          if (h_.saveDir)
            for (auto const& fi : QDir {h_.saveDir ()}.entryInfoList ({QStringLiteral ("*.wav")}, QDir::Files, QDir::Time | QDir::Reversed))
              {
                if (fi.lastModified ().toUTC () < start_) continue;
                if (wavBytes + fi.size () > kWavMax) {++wavOut; continue;}
                QFile f {fi.absoluteFilePath ()};
                if (!f.open (QIODevice::ReadOnly)) continue;
                if (zip.add (QStringLiteral ("wav/") + fi.fileName (), f.readAll ())) {++wavIn; wavBytes += fi.size ();}
              }
          notes << QStringLiteral ("%1 WAV nello zip (%2 MB)").arg (wavIn).arg (wavBytes / (1024 * 1024));
          if (wavOut) notes << QStringLiteral ("%1 WAV lasciati fuori (oltre 200 MB)").arg (wavOut);
          notes << QStringLiteral ("%1 QSO del collaudo").arg (nQso);
          // 7) rapporto (per ultimo: dice cosa c'e' nello zip)
          auto text = reportText ();
          text += QStringLiteral ("\nFile nello zip: ") + added.join (QStringLiteral (", ")) + (wavIn ? QStringLiteral (", wav/…\n") : QStringLiteral ("\n"));
          text += QStringLiteral ("Note: ") + notes.join (QStringLiteral ("; ")) + QLatin1Char ('\n');
          zip.add (QStringLiteral ("collaudo-rapporto.txt"), text.toUtf8 ());
          saveReport ();
        }
      bool const good = zip.close ();
      QApplication::restoreOverrideCursor ();
      auto const shown = QDir::toNativeSeparators (zipPath);
      LOG_INFO ("COLLAUDO-ARIA: zip " << (good ? "pronto " : "NON riuscito ") << shown.toStdString () << " (" << notes.join (QStringLiteral ("; ")).toStdString () << ")");
      lastZip_ = good ? zipPath : QString {};
      if (quiet) return;
      if (!good)
        {
          QMessageBox::warning (this, windowTitle (), QStringLiteral ("Non riesco a scrivere lo zip:\n%1").arg (shown));
          return;
        }
      QMessageBox box {QMessageBox::Information, windowTitle (),
                       QStringLiteral ("Zip pronto (non è stato inviato nulla):\n%1\n\n%2\n\nDì a Claude che è pronto: lo legge da "
                                       "questa cartella. Il file qso-collaudo-….adi accanto si importa a mano nel log normale.")
                       .arg (shown, notes.join (QStringLiteral ("\n"))),
                       QMessageBox::NoButton, this};
      auto * open = box.addButton (QStringLiteral ("Apri cartella"), QMessageBox::ActionRole);
      box.addButton (QMessageBox::Close);
      box.exec ();
      if (box.clickedButton () == open) QDesktopServices::openUrl (QUrl::fromLocalFile (dir.absolutePath ()));
    }

    QSettings * st_;
    nbm::AirCheckupHooks h_;
    QVector<Step> steps_;
    QVector<Evidence> ev_;
    int cur_ {0};
    QDateTime start_;
    QDateTime stepStartUtc_;
    qint64 verboseOffset_ {0};
    Last last_;
    bool lastPtt_ {false};
    QHash<QString, qint64> allOffsets_;
    QString adifPath_;
    qint64 adifOffset_ {0};
    QSet<QString> wavSeen_;
    QTimer timer_;
    bool refreshing_ {false};
    bool demo_ {false};
    QString demoDir_;
    QString lastZip_;

    QListWidget * list_ {nullptr};
    QLabel * session_ {nullptr};
    QLabel * counter_ {nullptr};
    QLabel * title_ {nullptr};
    QLabel * action_ {nullptr};
    QLabel * expected_ {nullptr};
    QLabel * tx_ {nullptr};
    QLabel * blocked_ {nullptr};
    QLabel * measures_ {nullptr};
    QLabel * verdict_ {nullptr};
    QPlainTextEdit * note_ {nullptr};
    QPushButton * accept_ {nullptr};
  };

  // Foto per la documentazione e prova a vista (NBM_TEST_GUI=1 NBM_AIR_DEMO=<cartella>, solo --test-mode):
  // misure finte inserite qui dentro, nessun comando verso la radio, nessuna TX.
  void Window::demo (QString const& dir)
  {
    demo_ = true;
    demoDir_ = dir;
    QDir {}.mkpath (dir);
    auto shot = [this, dir] (QString const& name) {
      QApplication::processEvents ();
      QWidget::grab ().save (QDir {dir}.filePath (name));
      LOG_INFO ("COLLAUDO-ARIA (foto): " << name.toStdString ());
    };
    auto index = [this] (QString const& id) {for (int i = 0; i < steps_.size (); ++i) if (steps_[i].id == id) return i; return 0;};
    rig (true, 14074000., kModeDigU, false, 0, 0, 0);
    shot (QStringLiteral ("aria-1-cat.png"));
    decide (Outcome::Passed);                                   // cat
    for (int i = 0; i < 4; ++i) rig (true, 14074000., kModeDigU, true, 9800, 115, 40);
    rig (true, 14074000., kModeDigU, false, 0, 0, 0);
    reevaluate (cur_); refresh ();
    shot (QStringLiteral ("aria-2-ptt.png"));
    decide (Outcome::Passed);                                   // ptt
    decide (Outcome::Passed);                                   // audio
    beginStep (index (QStringLiteral ("b20_rx_ft8")));
    for (auto dt : {0.1, 0.2, -0.1, 0.3, 0.2, 0.0, 0.1, 0.4}) {ev_[cur_].dt << dt; ev_[cur_].snr << -12;}
    ev_[cur_].wav (44., 0);
    ev_[cur_].wav (46., 0);
    reevaluate (cur_); refresh ();
    shot (QStringLiteral ("aria-3-rx20.png"));
    decide (Outcome::Passed);
    for (int i = 0; i < 4; ++i) rig (true, 14074000., kModeDigU, true, 10200, 130, 60);
    rig (true, 14074000., kModeDigU, false, 0, 0, 0);
    reevaluate (cur_); refresh ();
    shot (QStringLiteral ("aria-4-tx20-bassa.png"));
    decide (Outcome::Passed);
    for (int i = 0; i < 4; ++i) rig (true, 14074000., kModeDigU, true, 56000, 190, 420);
    rig (true, 14074000., kModeDigU, false, 0, 0, 0);
    reevaluate (cur_); refresh ();
    shot (QStringLiteral ("aria-5-tx20-alta-rf.png"));
    makeZip (true);
    shot (QStringLiteral ("aria-6-dopo-zip.png"));
    LOG_INFO ("COLLAUDO-ARIA (foto): zip di prova " << lastZip_.toStdString ());
  }
}

namespace nbm
{
  AirCheckup * AirCheckup::create (QSettings * settings, AirCheckupHooks hooks, QWidget * parent)
  {
    auto * w = new Window {settings, std::move (hooks), parent};
    if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_AIR_DEMO")
        && QStandardPaths::isTestModeEnabled ())
      QTimer::singleShot (6000, w, [w] {w->open (); w->demo (qEnvironmentVariable ("NBM_AIR_DEMO"));});
    return w;
  }
}
