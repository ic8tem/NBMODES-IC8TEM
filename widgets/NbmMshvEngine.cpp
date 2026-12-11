// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmMshvEngine.hpp"
#include "NbmJt6mLevel.hpp"

#include <cmath>
#include <QDateTime>
#include <QTimer>
#include "Logger.hpp"
#include "qt_helpers.hpp"
#include "NbmApPskQuery.hpp"
#include "NbmPskConfirm.hpp"
#include "NbmFsk441Rx.hpp"
// per ultimo: l'intestazione di MSHV porta la macro I dei complessi C99
#include "HvDecoderMs/decoderms.h"
#undef I

namespace nbm
{
  int MshvEngine::fskThresholdDb_ {1};   // IC8TEM-Claude (10/12, voce 110)
  bool MshvEngine::fskPartial_ {false};
  bool MshvEngine::fskAccum_ {true};   // IC8TEM-Claude (10/12, voce 150)

  MshvEngine::MshvEngine (QObject * parent) : QObject {parent} {}
  MshvEngine::~MshvEngine () {release ();}

  QStringList MshvEngine::modes () {return {"JTMS", "FSK441", "FSK315", "ISCAT-A", "ISCAT-B", "JT6M"};}
  void MshvEngine::setMskFrameSum (bool on) {DecoderMs::SetMskSingleFrames (!on);}   // voce 9e

  int MshvEngine::mshvModeId (QString const& n)
  {
    // ordine di ModeStr in MSHV: MSK144, JTMS, FSK441, FSK315, ISCAT-A, ISCAT-B, JT6M
    static QStringList const ids {"MSK144", "JTMS", "FSK441", "FSK315", "ISCAT-A", "ISCAT-B", "JT6M"};
    auto const u = n.toUpper ();
    if (u == "FT8") return 11;     // MSHV: FT8 e FT4 (per il secondo canale e l'ascolto a banda larga)
    if (u == "FT4") return 13;
    if (u == "FT2") return 18;     // FT2 di MSHV: periodo 3,75 s
    if (u == "MSKMS") return 12;   // MSK144 con rapporti in dB dei modi MS (MSHV)
    return ids.indexOf (u);
  }

  void MshvEngine::ensure ()
  {
    if (dec_) return;
    DecoderMs::nbm_lazy_subdecoders = true;   // T1: solo i sotto-decoder del modo usato (FSK441: 14 MB invece di 104)
    // IC8TEM-Claude (4/12, T1 misura): le righe "T1 MSHV: ..." di decoderms vanno nel log verboso
    DecoderMs::nbm_log = [] (QString const& s) {LOG_INFO (s.toStdString ());};
    dec_ = new DecoderMs {""};   // sul heap: l'oggetto ha buffer molto grandi
    connect (dec_, &DecoderMs::EmitDecodetText, this, [this] (QStringList l, bool, bool) {
        // le righe di MSHV cambiano da modo a modo:
        //  MS (MSK144, JTMS, FSK, ISCAT): utc, t, durata ms, dB, ..., messaggio (6), DF (7)
        //  JT6M: utc, t, ..., messaggio (5)
        //  FT8/FT4: utc, dB, dt, DF, messaggio (4), ..., frequenza audio (ultimo)
        auto const at = [&l] (int i) {return l.value (i).trimmed ();};
        if (mode_ == "FT8" || mode_ == "FT4" || mode_ == "FT2")
          {
            if (l.size () < 5 || at (4).isEmpty ()) return;
            // IC8TEM-Claude (5/12, filtro a priori, revisione): colonna 5 = marca a priori di MSHV ("AP7", "? AP1")
            auto const ap = l.size () > 6 ? apTagFromMshv (at (5)) : QString {};
            if (!ap.isEmpty () && apGated_ && apFilterActiveAt (apDialHz_))
              {
                int const periodS = mode_ == "FT8" ? 15 : mode_ == "FT4" ? 8 : 4;
                // IC8TEM-Claude (9/12, voce 12): se manca la ripetizione basta il mittente nell'elenco PSKReporter
                // fresco della banda del canale (archivio comune, nessuna richiesta di rete in piu')
                QString why;
                if (!apWidePass (apGate_, pskConfirmCache (), apScope_ + '|' + mode_, at (4), ap, at (0), periodS,
                                 ApPskQuery::bandKey (apDialHz_, mode_), QDateTime::currentMSecsSinceEpoch (), &why))
                  {
                    LOG_INFO ("AP-filtro: MSHV " << mode_ << (apScope_.isEmpty () ? QString {} : QStringLiteral (" ") + apScope_)
                              << ", " << ap << " non mostrata (" << why << "): " << at (0) << ' ' << at (4));
                    return;
                  }
                if (why.contains (QLatin1String ("PSKReporter")))
                  LOG_INFO ("AP-filtro: MSHV " << mode_ << (apScope_.isEmpty () ? QString {} : QStringLiteral (" ") + apScope_)
                            << ", " << ap << " confermata (" << why << "): " << at (0) << ' ' << at (4));
              }
            else if (ap.isEmpty () && apGated_)
              apGate_.pass (apScope_ + '|' + mode_, at (4), {}, at (0), 15, QDateTime::currentMSecsSinceEpoch ());
            Q_EMIT decoded (at (0), at (2).toDouble (), 0, at (1).toInt (), at (l.size () - 1).toInt (), at (4), picking_, ap);
            return;
          }
        int const mi = mode_ == "JT6M" ? 5 : 6;
        if (l.size () <= mi) return;
        auto const msg = at (mi);
        if (msg.isEmpty ()) return;
        int df = 0;
        if (l.size () > mi + 1)
          {
            // revisione voce 148: in MSK144/MSKMS l'ultima colonna e' «<ident> <frequenza>» e ident puo' essere «*»,
            // «^» o «$» (decodermsk144.cpp): con «^ 1500» toInt dava 0; si prende l'ultimo pezzo
            df = at (l.size () - 1).remove ('*').section (' ', -1, -1, QString::SectionSkipEmpty).toInt ();
            // voce 148: MSKMS ha le colonne dell'MSK144 (frequenza in fondo), non quelle di FSK441
            if (mode_ != "JT6M" && mode_ != "MSK144" && mode_ != "MSKMS") df = at (mi + 1).remove ('*').trimmed ().toInt ();
          }
        // IC8TEM-Claude (10/12, voce 110): colonna 8 di FSK441/FSK315 = "p" per un ping corto accettato come parziale
        bool const partial = (mode_ == "FSK441" || mode_ == "FSK315") && at (8) == QLatin1String ("p");
        // IC8TEM-Claude (10/12, voce 148, IC8TEM: «voglio prove di miglioramento del jt6m»; ALL.TXT di MSHV del 10/12
        // 20:05, «R26 R26 DH8BQA IZ8DSX» largo 14.16 s): in JT6M la colonna 2 e' la larghezza del ping in secondi
        // (decoder6m, width_all: somma dei pezzi sopra soglia del periodo, come la mostra MSHV; con piu' ping separati
        // risulta piu' lunga del ping singolo, limite noto), non i ms; prima si passava 0 e il rapporto restava «26». La riga mediata ("* N" in
        // colonna 6, larghezza 0) non e' un ping: va segnata con "*" perche' non entri nel rapporto.
        int ms = at (2).toInt ();
        QString tag = partial ? QStringLiteral ("p") : QString {};
        // IC8TEM-Claude (10/12, voce 150): colonna 8 = "a" per la riga sommata dai ping deboli: si marca con la ★ in fondo
        // (in testa coprirebbe il primo nominativo, che serve per riconoscere le righe per me)
        QString msgOut = msg;
        if (mode_ == "FSK441" && at (8) == QLatin1String ("a"))
          {
            tag = QStringLiteral ("a");
            msgOut = msg + QLatin1Char {' '} + QChar {0x2605};
          }
        if (mode_ == "JT6M")
          {
            ms = int (std::lround (at (2).toDouble () * 1000.0));
            if (at (6).startsWith ('*')) tag = QStringLiteral ("*");
          }
        double t = at (1).toDouble ();
        int db = at (3).toInt ();
        // IC8TEM-Claude (10/12, voce 148, IC8TEM: «anche iscat e mskms hanno i rapporti come fsk441»): le righe ISCAT di
        // MSHV (decoderiscat.cpp) hanno altre colonne: 1 sincronismo, 2 dB, 3 tempo, 4 DF, 6 messaggio, 10 durata
        // analizzata (tana, s). Prima si leggevano come FSK441: durata = dB, dB = tempo, tempo = sincronismo.
        // MSKMS (MSK144 v1) da' gia' durata in ms (colonna 2) e dB (3) come FSK441.
        if (mode_.startsWith (QLatin1String ("ISCAT")))
          {
            t = at (3).toDouble ();
            db = at (2).toInt ();
            df = at (4).toInt ();
            ms = int (std::lround (at (10).toDouble () * 1000.0));
          }
        Q_EMIT decoded (at (0), t, ms, db, df, msgOut, picking_, tag);
      }, Qt::QueuedConnection);
    // IC8TEM-Claude (5/12, T3 multimodo): le righe FT8/FT4/FT2 fanno due passi in coda (sotto-decoder -> DecoderMs
    // nel thread principale -> qui), la fine del periodo uno solo. Con il thread principale occupato la fine
    // arrivava prima delle ultime righe (Qt consegna nel giro dopo gli eventi messi durante un giro) e queste
    // finivano sul periodo dopo in coda: dial e modo sbagliati nell'ascolto a banda larga (visto col file misto
    // FT8/FT4, 20 canali). Ora la fine si segnala un passo dopo, quando le righe gia' in viaggio sono arrivate.
    // La fine vale solo se e' quella della richiesta in corso: una decodifica vecchia che finisce dopo il
    // timeout di 2 s (o dopo una richiesta piu' nuova) non chiude la richiesta dopo e non da' un secondo finished.
    connect (dec_, &DecoderMs::EmitDecode, this, [this] (bool on, int) {
        if (on) return;
        int const run = runGen_;
        QMetaObject::invokeMethod (this, [this, run] {
            if (run != gen_) return;
            busy_ = false;
            Q_EMIT finished ();
          }, Qt::QueuedConnection);
      }, Qt::QueuedConnection);
    LOG_INFO ("Modi MS di MSHV: decoder creato");
  }

  bool MshvEngine::setMode (QString const& name)
  {
    int const id = mshvModeId (name);
    if (id < 0 || (id == 0 && !allowMsk144_)) return false;
    ensure ();
    dec_->setMode (id);
    mode_ = name.toUpper ();
    applyFskRx ();
    ++modeSerial_;   // IC8TEM-Claude (5/12, T3 multimodo): una richiesta in attesa del thread non vale piu'
    LOG_INFO ("Modi MS di MSHV: modo " << mode_);
    return true;
  }

  void MshvEngine::setFskRx (int thresholdDb, bool partial)
  {
    fskThresholdDb_ = fsk441rx::clampThreshold (thresholdDb);
    fskPartial_ = partial;
    // a thread fermo: le soglie si leggono durante la decodifica; altrimenti valgono dal prossimo cambio di modo/periodo
    if (dec_ && !dec_->nbmThreadBusy ()) applyFskRx ();
    LOG_INFO ("Modi MS di MSHV: FSK, soglia dei ping " << fskThresholdDb_ << " dB, testo parziale dei ping corti "
              << (partial ? "acceso" : "spento"));
  }

  void MshvEngine::setFskAccum (bool on)
  {
    fskAccum_ = on;
    LOG_INFO ("Modi MS di MSHV: FSK441, somma dei ping deboli " << (on ? "accesa" : "spenta"));
  }

  void MshvEngine::setFskImpulseReject (bool on)
  {
    if (DecoderMs::nbm_fsk_impulse_reject == on) return;
    DecoderMs::nbm_fsk_impulse_reject = on;
    LOG_INFO ("Modi MS di MSHV: scarto degli impulsi FSK441 " << (on ? "acceso" : "spento"));
  }

  void MshvEngine::applyFskRx ()
  {
    if (!dec_) return;
    bool const fsk = mode_ == "FSK441" || mode_ == "FSK315";
    // F Tol sempre al massimo del modo (400 Hz, il valore di MSHV); fuori dai modi FSK i valori di MSHV
    dec_->SetDfSdb (fsk ? fskThresholdDb_ : fsk441rx::kThresholdMshv, fsk441rx::kDfTolMax);
    // statici di DecoderMs: valgono anche per il secondo canale SDR in FSK441 (stessa scelta dell'operatore)
    DecoderMs::nbm_fsk_partial = fsk && fskPartial_;
    DecoderMs::nbm_fsk_min_width_ms = fsk && fskPartial_ ? fsk441rx::kPartialMinWidthMs : fsk441rx::kMshvMinWidthMs;
    DecoderMs::nbm_fsk_partial_max_s = fsk441rx::kPartialMaxS;
    DecoderMs::nbm_fsk_accum = fskAccum_;   // voce 150: la usa solo FSK441 (decodifica del periodo)
    // le stringhe del vincolo solo a thread fermo (revisione: setMode chiama questa funzione anche durante una
    // decodifica; startDecode la richiama comunque a thread fermo prima di ogni periodo)
    if (!dec_->nbmThreadBusy ()) dec_->nbmSetFskQso (qsoMy_, qsoHis_);
  }

  void MshvEngine::release ()
  {
    if (!dec_) return;
    delete dec_;
    dec_ = nullptr;
    mode_.clear ();
    ++modeSerial_;
    LOG_INFO ("Modi MS di MSHV: decoder liberato");
  }

  std::vector<int> MshvEngine::resample12kTo11025 (short const * x, int n)
  {
    // filtro sinc finestrato (taglio 5 kHz, 32 coefficienti per lato)
    double const ratio = 12000.0 / 11025.0, fc = 5000.0 / 12000.0;
    int const m = int (n / ratio), half = 32;
    std::vector<int> y (m);
    for (int k = 0; k < m; ++k)
      {
        double const t = k * ratio;
        int const c = int (t);
        double s = 0, w = 0;
        for (int i = c - half + 1; i <= c + half; ++i)
          {
            if (i < 0 || i >= n) continue;
            double const d = t - i;
            double const sinc = std::fabs (d) < 1e-9 ? 2 * fc : std::sin (2 * M_PI * fc * d) / (M_PI * d);
            double const win = 0.5 + 0.5 * std::cos (M_PI * d / half);
            s += x[i] * sinc * win;
            w += sinc * win;
          }
        y[k] = int (std::lround (w != 0 ? s / w : 0));
      }
    return y;
  }

  bool MshvEngine::threadBusy () const {return dec_ && dec_->nbmThreadBusy ();}
  QString MshvEngine::runningUtc () const {return threadBusy () ? runUtc_ : QString {};}

  void MshvEngine::decodePeriod (short const * x, int n, QString const& utc, QString const& mode)
  {
    QString const m = mode.isEmpty () ? mode_ : mode.toUpper ();   // IC8TEM-Claude (5/12, T3 multimodo)
    if (!dec_ || mode_.isEmpty () || m.isEmpty () || n < 12000) return;
    if (m == "MSK144" || m == "MSKMS" || m == "FT8" || m == "FT4" || m == "FT2") buf_.assign (x, x + n);   // MSHV: 12000 Hz
    else buf_ = resample12kTo11025 (x, n);
    if (m == "JT6M") jt6m::normalize (buf_);   // IC8TEM-Claude (10/12, voce 148): livello fisso (NbmJt6mLevel.hpp)
    picking_ = false;
    busy_ = true;
    ++gen_;   // una richiesta nuova sostituisce quella che aspettava ancora il thread
    reqMode_ = m;
    reqSerial_ = modeSerial_;
    startDecode (utc, 0, 0, 0, gen_);
  }

  // IC8TEM-Claude (5/12, T3): misura dell'ascolto a banda larga su 2 core, la decodifica si fermava per sempre
  // («N periodi saltati» in aumento, CPU a zero). MSHV emette EmitDecode(false) e solo dopo azzera thred_busy:
  // chi mette in fila i periodi (WideWatch, fase tardiva) chiede il successivo appena arriva finished, e se il
  // thread non ha ancora azzerato thred_busy SetDecode torna senza fare nulla e senza segnalare la fine.
  // Ora si aspetta (20 ms alla volta, al massimo 2 s) che il thread abbia finito; se non finisce si segnala
  // comunque la fine, cosi' chi aspetta non resta bloccato. La scelta col mouse (decodePick) passa di qui
  // anche lei: se sostituisce un periodo in attesa, la fine arriva comunque dalla sua decodifica.
  // Limite noto: SetDecode torna in silenzio anche sotto le lunghezze minime di MSHV (FT8 6 s, FT4 4 s, FT2 2 s);
  // oggi i periodi passati sono piu' lunghi (WideWatch almeno l'80% del periodo, fase tardiva periodi interi).
  // IC8TEM-Claude (5/12, T3 multimodo): il modo del periodo (banda larga FT8+FT4) si mette qui, a thread fermo;
  // un setMode/release da fuori durante l'attesa chiude la richiesta (il modo l'ha scelto l'operatore).
  void MshvEngine::startDecode (QString const& utc, int istart, int side, int attempt, int gen)
  {
    if (gen != gen_) return;   // sostituita da una richiesta piu' nuova
    if (!dec_ || reqSerial_ != modeSerial_)   // decoder liberato o modo cambiato da fuori durante l'attesa
      {
        busy_ = false;
        Q_EMIT finished ();
        return;
      }
    if (dec_->nbmThreadBusy ())
      {
        if (attempt < 100)
          {
            QTimer::singleShot (20, this, [this, utc, istart, side, attempt, gen] {startDecode (utc, istart, side, attempt + 1, gen);});
            return;
          }
        LOG_WARN ("Modi MS di MSHV: decoder ancora occupato dopo 2 s, periodo " << utc.toStdString () << " saltato");
        busy_ = false;
        Q_EMIT finished ();
        return;
      }
    if (attempt > 0)
      LOG_INFO ("Modi MS di MSHV: thread del periodo prima ancora occupato, decodifica partita dopo " << 20 * attempt << " ms");
    if (mode_ != reqMode_)
      {
        int const id = mshvModeId (reqMode_);
        if (id < 0 || (id == 0 && !allowMsk144_))
          {
            busy_ = false;
            Q_EMIT finished ();
            return;
          }
        dec_->setMode (id);   // niente log: in multimodo cambia a ogni periodo
        mode_ = reqMode_;
      }
    runGen_ = gen;   // la fine che arrivera' e' di questa richiesta
    runUtc_ = utc;
    applyFskRx ();   // IC8TEM-Claude (10/12, voce 110): soglia e parziali scelti anche durante la decodifica precedente
    dec_->SetDecode (buf_.data (), int (buf_.size ()), utc, istart, side, false, false, false);
  }

  void MshvEngine::decodePick (short const * x, int n, double t0, double t1, bool wide, QString const& utc)
  {
    if (!dec_ || mode_.isEmpty ()) return;
    int const a = std::max (0, int (t0 * 12000)), b = std::min (n, int (t1 * 12000));
    if (b - a < 2400) return;
    buf_ = resample12kTo11025 (x + a, b - a);
    // voce 148 (revisione): la finestra del clic e' quasi tutta ping: il rumore si misura su tutto il periodo (12 kHz,
    // il ricampionamento a 11025 Hz lo cambia di poco)
    if (mode_ == "JT6M") jt6m::normalize (buf_, jt6m::noiseRms (x, size_t (n)));
    picking_ = true;
    // Left=1 Right=3, t_istart = inizio della zona in campioni a 11025 Hz
    // IC8TEM-Claude (5/12, T3): buf_ cambia, una decodifica del periodo in attesa viene sostituita da questa
    ++gen_;
    reqMode_ = mode_;
    reqSerial_ = modeSerial_;
    startDecode (utc, int (a * 11025.0 / 12000.0), wide ? 3 : 1, 0, gen_);
  }
}
