// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmMshvEngine.hpp"
#include "NbmJt6mLevel.hpp"

#include <cmath>
#include <QDateTime>
#include <QTimer>
#include <QCoreApplication>
#include "Logger.hpp"
#include "qt_helpers.hpp"
#include "NbmApPskQuery.hpp"
#include "NbmPskConfirm.hpp"
#include "NbmFsk441Rx.hpp"
#include "NbmMshvSettings.hpp"
// per ultimo: l'intestazione di MSHV porta la macro I dei complessi C99
#include "HvDecoderMs/decoderms.h"
#undef I

namespace nbm
{
  int MshvEngine::fskThresholdDb_ {1};   // IC8TEM-Claude (10/12, voce 110)
  bool MshvEngine::fskPartial_ {false};
  bool MshvEngine::fskAccum_ {true};   // IC8TEM-Claude (10/12, voce 150)
  int MshvEngine::sLimitJtms_ {1};    // IC8TEM-Claude (11/12, voce 220): valori di serie di NbmMshvSettings.hpp
  int MshvEngine::sLimitIscat_ {1};
  int MshvEngine::sLimitJt6m_ {1};
  bool MshvEngine::mskShort_ {false}; // voce MSHV 231
  bool MshvEngine::mskSwl_ {false};

  void MshvEngine::setSLimit (QString const& mode, int db)
  {
    auto const s = mshvset::sLimitSpec (mode);
    if (!s.valid) return;
    int const v = mshvset::clampSLimit (mode, db);
    if (s.family == QLatin1String ("JTMS")) sLimitJtms_ = v;
    else if (s.family == QLatin1String ("ISCAT")) sLimitIscat_ = v;
    else sLimitJt6m_ = v;
  }

  int MshvEngine::sLimit (QString const& mode)
  {
    auto const s = mshvset::sLimitSpec (mode);
    if (!s.valid) return fsk441rx::kThresholdMshv;
    return s.family == QLatin1String ("JTMS") ? sLimitJtms_ : s.family == QLatin1String ("ISCAT") ? sLimitIscat_ : sLimitJt6m_;
  }

  void MshvEngine::setMskRx (bool shortMsgs, bool swl)
  {
    mskShort_ = shortMsgs;
    mskSwl_ = swl;
  }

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
    DecoderMs::nbm_lazy_subdecoders = true;   // T1: solo i sotto-decoder del modo usato (voce 925: un motore nuovo impegna 1-3 MB, FT8 10)
    // IC8TEM-Claude (4/12, T1 misura): le righe "T1 MSHV: ..." di decoderms vanno nel log verboso
    DecoderMs::nbm_log = [] (QString const& s) {LOG_INFO (s.toStdString ());};
    dec_ = new DecoderMs {""};   // sul heap: l'oggetto ha buffer molto grandi
    connect (dec_, &DecoderMs::EmitDecodetText, this, [this] (QStringList l, bool, bool) {
        // le righe di MSHV cambiano da modo a modo:
        //  MS (MSK144, JTMS, FSK, ISCAT): utc, t, durata ms, dB, ..., messaggio (6), DF (7)
        //  JT6M: utc, t, ..., messaggio (5)
        //  FT8/FT4: utc, dB, dt, DF, messaggio (4), ..., frequenza audio (ultimo)
        auto const at = [&l] (int i) {return l.value (i).trimmed ();};
        // IC8TEM-Claude (22/12, voce 551): il modo della decodifica partita, non quello scelto intanto con un clic: le
        // colonne cambiano da modo a modo e le ultime righe del periodo si leggevano e si segnavano col modo nuovo
        QString const rowMd = rowMode ();
        if (rowMd == "FT8" || rowMd == "FT4" || rowMd == "FT2")
          {
            if (l.size () < 5 || at (4).isEmpty ()) return;
            // IC8TEM-Claude (5/12, filtro a priori, revisione): colonna 5 = marca a priori di MSHV ("AP7", "? AP1")
            auto const ap = l.size () > 6 ? apTagFromMshv (at (5)) : QString {};
            if (!ap.isEmpty () && apGated_ && apFilterActiveAt (apDialHz_))
              {
                int const periodS = rowMd == "FT8" ? 15 : rowMd == "FT4" ? 8 : 4;
                // IC8TEM-Claude (9/12, voce 12): se manca la ripetizione basta il mittente nell'elenco PSKReporter
                // fresco della banda del canale (archivio comune, nessuna richiesta di rete in piu')
                QString why;
                if (!apWidePass (apGate_, pskConfirmCache (), apScope_ + '|' + rowMd, at (4), ap, at (0), periodS,
                                 ApPskQuery::bandKey (apDialHz_, rowMd), QDateTime::currentMSecsSinceEpoch (), &why))
                  {
                    LOG_INFO ("AP-filtro: MSHV " << rowMd << (apScope_.isEmpty () ? QString {} : QStringLiteral (" ") + apScope_)
                              << ", " << ap << " non mostrata (" << why << "): " << at (0) << ' ' << at (4));
                    return;
                  }
                if (why.contains (QLatin1String ("PSKReporter")))
                  LOG_INFO ("AP-filtro: MSHV " << rowMd << (apScope_.isEmpty () ? QString {} : QStringLiteral (" ") + apScope_)
                            << ", " << ap << " confermata (" << why << "): " << at (0) << ' ' << at (4));
              }
            else if (ap.isEmpty () && apGated_)
              apGate_.pass (apScope_ + '|' + rowMd, at (4), {}, at (0), 15, QDateTime::currentMSecsSinceEpoch ());
            Q_EMIT decoded (at (0), at (2).toDouble (), 0, at (1).toInt (), at (l.size () - 1).toInt (), at (4), picking_, ap);
            return;
          }
        int const mi = rowMd == "JT6M" ? 5 : 6;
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
            if (rowMd != "JT6M" && rowMd != "MSK144" && rowMd != "MSKMS") df = at (mi + 1).remove ('*').trimmed ().toInt ();
          }
        // IC8TEM-Claude (10/12, voce 110): colonna 8 di FSK441/FSK315 = "p" per un ping corto accettato come parziale
        bool const partial = (rowMd == "FSK441" || rowMd == "FSK315") && at (8) == QLatin1String ("p");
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
        if (rowMd == "FSK441" && at (8) == QLatin1String ("a"))
          {
            tag = QStringLiteral ("a");
            msgOut = msg + QLatin1Char {' '} + QChar {0x2605};
          }
        if (rowMd == "JT6M")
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
        if (rowMd.startsWith (QLatin1String ("ISCAT")))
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
    // IC8TEM-Claude (1/1, voce 943, seguito): la fine di un ping fermato puo' arrivare quando il periodo e' gia' partito, e
    // runGen_ e' gia' il suo: il periodo sembrava finito subito, le sue righe uscivano come di un clic e il clic in attesa
    // partiva prima. Si contano le decodifiche partite (segnale diretto, da SetDecode nel thread della finestra) e non finite
    pendingEnds_ = 0;
    connect (dec_, &DecoderMs::EmitDecode, this, [this] (bool on, int) {if (on) ++pendingEnds_;}, Qt::DirectConnection);
    connect (dec_, &DecoderMs::EmitDecode, this, [this] (bool on, int) {
        if (on) return;
        if (pendingEnds_ > 0 && --pendingEnds_ > 0) return;   // fine di una decodifica vecchia: un'altra e' gia' partita
        int const run = runGen_;
        bool const lost = dec_ && dec_->nbmPeriodLost ();   // voce 713
        QMetaObject::invokeMethod (this, [this, run, lost] {
            if (run != gen_) return;
            busy_ = false;
            if (lost) Q_EMIT periodSkipped (runUtc_);
            Q_EMIT finished ();
          }, Qt::QueuedConnection);
      }, Qt::QueuedConnection);
    // IC8TEM-Claude (12/12, log di IZ7NLJ): il clic che aspettava il periodo parte dopo chi ascolta finished (che puo'
    // chiedere subito il periodo seguente: allora il clic aspetta ancora)
    connect (this, &MshvEngine::finished, this, &MshvEngine::startPendingPick,
             static_cast<Qt::ConnectionType> (Qt::QueuedConnection | Qt::UniqueConnection));   // ensure dopo release: una sola
    LOG_INFO ("Modi MS di MSHV: decoder creato");
  }

  bool MshvEngine::setMode (QString const& name)
  {
    int const id = mshvModeId (name);
    if (id < 0 || (id == 0 && !allowMsk144_))
      {
        LOG_WARN ("Modi MS di MSHV: modo " << name << " rifiutato, questo motore non decodifica");   // voce 943: prima taceva
        return false;
      }
    ensure ();
    // IC8TEM-Claude (22/12, voce 551, revisione avversaria): se il thread sta decodificando DecoderMs tiene il modo nuovo
    // in attesa (prima lo cambiava sotto il thread); lo mette startDecode, con le soglie, prima del periodo dopo
    dec_->setMode (id);
    mode_ = name.toUpper ();
    if (!dec_->nbmThreadBusy ()) applyFskRx ();
    ++modeSerial_;   // IC8TEM-Claude (5/12, T3 multimodo): una richiesta in attesa del thread non vale piu'
    LOG_INFO ("Modi MS di MSHV: modo " << mode_);
    return true;
  }

  void MshvEngine::setFskRx (int thresholdDb, bool partial)
  {
    fskThresholdDb_ = fsk441rx::savedThreshold (thresholdDb);
    fskPartial_ = partial;
    // a thread fermo: le soglie si leggono durante la decodifica; altrimenti valgono dal prossimo cambio di modo/periodo
    if (dec_ && !dec_->nbmThreadBusy ()) applyFskRx ();
    LOG_INFO ("Modi MS di MSHV: FSK, soglia dei ping " << (fskThresholdDb_ == fsk441rx::kThresholdAuto ? QStringLiteral ("Auto") : QString::number (fskThresholdDb_) + QStringLiteral (" dB")) << ", testo parziale dei ping corti "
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
    // IC8TEM-Claude (11/12, voce 220): JTMS, ISCAT e JT6M col loro «S Limit»; gli altri modi col valore di MSHV
    dec_->SetDfSdb (fsk ? (fskThresholdDb_ == fsk441rx::kThresholdAuto ? fskAutoDb_ : fskThresholdDb_) : sLimit (mode_), fsk441rx::kDfTolMax);
    // IC8TEM-Claude (11/12, voce MSHV 231): MSK144 di MSHV, «Sh» e «SWL» come le caselle della scheda MSK144 (messaggi
    // brevi, ascolto degli altri QSO). Si danno a ogni periodo, a thread fermo (startDecode). I messaggi brevi del mio QSO
    // (<MIO SUO> R+06) si riconoscono solo con gli hash dei due nominativi: senza DX nessun hash (posti vuoti = "FALSE").
    // In MSHV SWL vale solo insieme a Sh. Revisione: l'equalizzazione Rx (voce 221) MSHV la usa solo nella decodifica in
    // tempo reale, che qui non gira: tolta
    if (mode_ == QLatin1String ("MSK144") || mode_ == QLatin1String ("MSKMS"))
      {
        dec_->SetShOpt (mskShort_);
        dec_->SetSwlOpt (mskSwl_);
        bool const qso = mskShort_ && !qsoMy_.isEmpty () && !qsoHis_.isEmpty ();
        dec_->nbm_SetMsk40Qso (qso ? qsoMy_ : QString {}, qso ? qsoHis_ : QString {});
      }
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
    // IC8TEM-Claude (11/12, voce 180 = T1 #9): ~DecoderMs ora libera anche i sotto-decoder, che il thread di MSHV
    // legge mentre decodifica: con il thread ancora in corsa (display MS rimesso su MSK144 a meta' decodifica)
    // si cancellava l'oggetto sotto i piedi del thread. Ora il decoder si stacca subito dal motore (niente piu'
    // righe ne' fine) e si cancella dopo, a thread fermo per 2 s di fila (10 controlli a 200 ms; anche se sembra fermo,
    // dopo thred_busy = false il thread fa ancora pthread_detach sull'oggetto, e su un PC carico puo' restare sospeso). Senza bloccare la GUI.
    {
        DecoderMs * const old = dec_;
        disconnect (old, nullptr, this, nullptr);
        if (old->nbmThreadBusy ()) LOG_INFO ("Modi MS di MSHV: decoder da liberare ancora occupato, lo libero a thread fermo");
        struct Later
        {
          static void check (DecoderMs * d, int tries, int idle)
          {
            // IC8TEM-Claude (20/12, voce 551): anche nessun thread vivo (si stacca e conta fino all'ultima istruzione)
            idle = d->nbmThreadBusy () || d->nbmLiveThreads () > 0 ? 0 : idle + 1;
            if (idle >= 10) {delete d; return;}
            if (tries >= 300)   // 60 s: il thread non finisce, meglio lasciarlo in memoria che cancellarlo sotto di lui
              {
                LOG_WARN ("Modi MS di MSHV: thread ancora occupato dopo 60 s, decoder lasciato in memoria");
                return;
              }
            QTimer::singleShot (200, QCoreApplication::instance (), [d, tries, idle] {check (d, tries + 1, idle);});
          }
        };
        QTimer::singleShot (200, QCoreApplication::instance (), [old] {Later::check (old, 0, 0);});
    }
    dec_ = nullptr;
    mode_.clear ();
    runMode_.clear ();
    ++modeSerial_;
    // IC8TEM-Claude (12/12, revisione): la fine del periodo che girava non arrivera' piu' (decoder staccato): senza
    // azzerare busy_ i clic dei 60 s dopo restavano in attesa di un periodo che non c'e'
    busy_ = false;
    pendingPick_ = PendingPick {};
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

  int MshvEngine::liveThreads () {return DecoderMs::nbmAllLiveThreads ();}   // voce 551
  bool MshvEngine::threadBusy () const {return dec_ && dec_->nbmThreadBusy ();}
  QString MshvEngine::runningUtc () const {return threadBusy () ? runUtc_ : QString {};}

  void MshvEngine::decodePeriod (short const * x, int n, QString const& utc, QString const& mode)
  {
    QString const m = mode.isEmpty () ? mode_ : mode.toUpper ();   // IC8TEM-Claude (5/12, T3 multimodo)
    if (!dec_ || mode_.isEmpty () || m.isEmpty () || n < 12000) return;
    // IC8TEM-Claude (1/1, voce 943, seguito): in MSK144 un ping che non si legge costa a MSHV da 2 a 7 s di media «da
    // operatore» (misurati sulle registrazioni vere, i7-7700; il periodo intero 0,2-0,5 s). Il periodo aspettava il thread 2 s e
    // poi si perdeva intero. Ora passa avanti: la media si ferma. Il clic dell'operatore riparte, una volta, dopo il periodo;
    // la decodifica partita da sola no, perche' il suo ping e' gia' nel periodo
    if (averagingPick ())
      {
        dec_->nbmStopPick ();
        bool const again = !pickLive_ && !pickResumed_ && !pendingPick_.valid && reqSerial_ == modeSerial_;
        if (again) pendingPick_ = PendingPick {std::move (buf_), pickUtc_, pickIstart_, pickSide_, modeSerial_, true, false};
        LOG_INFO ("Modi MS di MSHV: periodo " << utc << ", la decodifica del ping si ferma" << (again ? " e riparte dopo" : ""));
      }
    if (m == "MSK144" || m == "MSKMS" || m == "FT8" || m == "FT4" || m == "FT2") buf_.assign (x, x + n);   // MSHV: 12000 Hz
    else buf_ = resample12kTo11025 (x, n);
    if (m == "JT6M") jt6m::normalize (buf_);   // IC8TEM-Claude (10/12, voce 148): livello fisso (NbmJt6mLevel.hpp)
    picking_ = false;
    busy_ = true;
    busySinceMs_ = QDateTime::currentMSecsSinceEpoch ();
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
  // anche lei: se sostituisce un clic in attesa, la fine arriva comunque dalla sua decodifica (revisione 12/12: un
  // periodo in attesa non si sostituisce piu', il clic aspetta dietro di lui: startPendingPick).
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
        if (attempt < (averagingPick () ? 1000 : 100))   // voce 943: in MSK144 un ping aspetta il clic dell'operatore fino a 20 s (conta solo l'ultimo chiesto)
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
    else dec_->nbmApplyNextMode ();   // voce 551: modo scelto durante la decodifica precedente
    runGen_ = gen;   // la fine che arrivera' e' di questa richiesta
    runUtc_ = utc;
    runMode_ = mode_;   // voce 551: qui mode_ e' il modo della richiesta (reqMode_)
    // IC8TEM-Claude (30/12, voce 906): soglia «Auto», dal rumore del periodo intero; un clic (quasi tutto ping) usa l'ultima
    if (side == 0 && fskThresholdDb_ == fsk441rx::kThresholdAuto && (mode_ == "FSK441" || mode_ == "FSK315"))
      {
        double const spread = fsk441rx::noiseSpreadDb (buf_.data (), int (buf_.size ()), 11025);
        int const db = fsk441rx::autoThreshold (spread);
        if (db != fskAutoDb_) LOG_INFO ("Modi MS di MSHV: FSK, soglia Auto da " << fskAutoDb_ << " a " << db << " dB (respiro del rumore " << spread << " dB)");
        fskAutoDb_ = db;
      }
    applyFskRx ();   // IC8TEM-Claude (10/12, voce 110): soglia e parziali scelti anche durante la decodifica precedente
    // IC8TEM-Claude (17/12, voce 483 seguito): limite alto di FT8/FT4/FT2/Q65; frequenza RX (1270.46) e inizio (200 Hz)
    // restano i valori di serie di DecoderMs, che NBMODES non ha mai cambiato. A thread fermo, come applyFskRx
    if (decodeHighHz_ > 0) dec_->SetRxFreqF0F1 (1270.46, 200.0, double (decodeHighHz_));
    dec_->SetDecode (buf_.data (), int (buf_.size ()), utc, istart, side, false, false, false);
  }

  void MshvEngine::decodePick (short const * x, int n, double t0, double t1, bool wide, QString const& utc, bool live)
  {
    if (!dec_ || mode_.isEmpty ()) return;
    int const a = std::max (0, int (t0 * 12000)), b = std::min (n, int (t1 * 12000));
    if (b - a < 2400) return;
    // IC8TEM-Claude (12/12, voce 390 B5, IC8TEM: «studia se è ancora possibile ottenere ottimizzazioni dell'uso di CPU e
    // RAM»; scelto «A1 A2 B1 B5»): in MSK144 (e MSKMS) MSHV lavora a 12000 Hz, come in decodePeriod qui sopra. Il clic
    // e i ping automatici «doppi» o «solo MSHV» arrivavano invece ricampionati a 11025 Hz: frequenze e velocità
    // sbagliate dell'8,8% (righe (M)/(WM) perse) e un ricampionamento inutile sulla GUI. Lo stesso per FT8/FT4/FT2
    // (secondo canale, revisione). Gli altri modi MS di MSHV (FSK441, JTMS, ISCAT, JT6M) restano a 11025 Hz
    bool const at12k = mode_ == QLatin1String ("MSK144") || mode_ == QLatin1String ("MSKMS") || mode_ == QLatin1String ("FT8")
                       || mode_ == QLatin1String ("FT4") || mode_ == QLatin1String ("FT2");   // stessi modi di decodePeriod
    std::vector<int> v;
    if (at12k) v.assign (x + a, x + b);
    else v = resample12kTo11025 (x + a, b - a);
    // voce 148 (revisione): la finestra del clic e' quasi tutta ping: il rumore si misura su tutto il periodo (12 kHz,
    // il ricampionamento a 11025 Hz lo cambia di poco)
    if (mode_ == "JT6M") jt6m::normalize (v, jt6m::noiseRms (x, size_t (n)));
    // Left=1 Right=3, t_istart = inizio della zona in campioni alla frequenza di MSHV (11025 Hz, 12000 in MSK144)
    int const istart = at12k ? a : int (a * 11025.0 / 12000.0), side = wide ? 3 : 1;
    // IC8TEM-Claude (12/12, log di IZ7NLJ, IC8TEM: «tutte»): prima il clic sostituiva la decodifica del periodo che
    // aspettava il thread di MSHV (++gen_) e la fine di quella gia' partita non contava piu': cliccando vicino al cambio
    // di periodo (IZ7NLJ cliccava di continuo, 12 clic in coda alle 09:28:29) MSHV perdeva il periodo intero. Ora il
    // clic aspetta dietro al periodo (uno solo, l'ultimo) e parte alla sua fine. Oltre 60 s si considera finita.
    // (Unione 1.10.0: sostituisce il «clic lasciato cadere» della revisione delle unioni, stesso caso.)
    if (busy_ && !picking_ && QDateTime::currentMSecsSinceEpoch () - busySinceMs_ < 60000)
      {
        if (live && pendingPick_.valid && !pendingPick_.live) return;   // voce 943: il clic dell'operatore in attesa resta
        pendingPick_ = PendingPick {std::move (v), utc, istart, side, modeSerial_, true, live};
        LOG_INFO ("Modi MS di MSHV: clic sul display in attesa della decodifica del periodo");
        return;
      }
    // IC8TEM-Claude (12/12, revisione delle unioni 1.10.0, punto 1): il clic che parte subito e' piu' nuovo di quello in
    // attesa: senza svuotarlo, startPendingPick (in coda dopo la fine del periodo) rimetteva il clic vecchio (++gen_) e
    // quello nuovo si perdeva in silenzio
    pendingPick_ = PendingPick {};
    // voce 943, seguito (IC8TEM: «se incontra un ping lo deve decodificare all'istante»): il ping nuovo ferma la media di
    // quello prima (anche 11 s di attesa misurati); un ping partito da solo non ferma pero' il clic dell'operatore
    if (averagingPick () && (pickLive_ || !live)) dec_->nbmStopPick ();
    buf_ = std::move (v);
    picking_ = true;
    notePick (utc, istart, side, live, false);
    ++gen_;   // sostituisce un clic precedente che aspettava ancora il thread
    reqMode_ = mode_;
    reqSerial_ = modeSerial_;
    startDecode (utc, istart, side, 0, gen_);
  }

  // voce 943: il thread sta decodificando un ping in MSK144 (l'unico modo con la media lunga di opdetmsk144)
  bool MshvEngine::averagingPick () const
  {
    return picking_ && (mode_ == QLatin1String ("MSK144") || mode_ == QLatin1String ("MSKMS")) && dec_ && dec_->nbmThreadBusy ();
  }

  void MshvEngine::notePick (QString const& utc, int istart, int side, bool live, bool resumed)
  {
    pickUtc_ = utc;
    pickIstart_ = istart;
    pickSide_ = side;
    pickLive_ = live;
    pickResumed_ = resumed;
  }

  void MshvEngine::startPendingPick ()
  {
    if (!pendingPick_.valid || busy_) return;
    PendingPick p = std::move (pendingPick_);
    pendingPick_ = PendingPick {};
    if (!dec_ || mode_.isEmpty () || p.serial != modeSerial_) return;   // modo cambiato o decoder liberato nel frattempo
    LOG_INFO ("Modi MS di MSHV: periodo decodificato, parte il clic sul display che aspettava");
    buf_ = std::move (p.buf);
    picking_ = true;
    notePick (p.utc, p.istart, p.side, p.live, true);
    ++gen_;
    reqMode_ = mode_;
    reqSerial_ = modeSerial_;
    startDecode (p.utc, p.istart, p.side, 0, gen_);
  }
}
