// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (8/12, voce 10): QSO FSK441 simulato fra due stazioni finte, niente radio e niente trasmissione.
// Ogni periodo il messaggio di chi trasmette esce dal generatore FSK441 di MSHV (nbm_ms_txgen), passa da un canale con
// rumore e da 1 a 3 ping (scie meteoriche simulate), entra nel decoder FSK441 di MSHV (DecoderMs) e le righe decodificate
// guidano l'auto-sequenza IARU di NBMODES (nbm::fsk441) dell'altra stazione. IC8TEM chiama CQ, OH5K risponde col doppio
// clic. Riuscito = tutte e due registrano il QSO (OH5K all'RRR ricevuto mentre manda 73, IC8TEM al 73 ricevuto, e IC8TEM
// smette di trasmettere) e i
// messaggi in aria sono quelli IARU che MSHV e WSJT decodificano come testo libero.
// Uso: nbm_fsk441_qso_sim [seme]   (uscita 0 = QSO completo)
//      nbm_fsk441_qso_sim --wav <file.wav> "<testo>" [seme]   (un periodo a 12000 Hz per il collaudo a vista)
//      nbm_fsk441_qso_sim --decode <file.wav>...      (le righe che il decoder FSK441 di MSHV ricava da un WAV a 12000 Hz)
#include "nbm_ms_txgen.hpp"
#include "HvDecoderMs/decoderms.h"
#include "widgets/NbmFsk441Seq.hpp"
#include <QCoreApplication>
#include <QEventLoop>
#include <QTimer>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <random>

namespace
{
  int const kFsk441 = 2;   // id del modo in MSHV

  struct Station
  {
    QString my;
    QString his;
    int ntx {0};
    QString rptSent;
    int pingMs {0}, pingDb {-99};
    bool logged {false};
    bool stopped {false};
    QString text () const
    {
      auto const m = nbm::fsk441::messages (my, his, rptSent.isEmpty () ? nbm::fsk441::report (pingMs, pingDb) : rptSent);
      return m.tx[ntx];
    }
  };

  struct Line {int ms; int db; QString msg;};

  // 30 s di canale FSK441 (rumore + 1-3 ping) a 11025 Hz
  std::vector<int> channel (QString const& text, std::mt19937& rng);

  // Per il collaudo a vista: un periodo in un WAV mono 16 bit a 12000 Hz da aprire con File › Apri
  bool writeWav (QString const& path, QString const& text, std::mt19937& rng)
  {
    auto const raw = channel (text, rng);
    int const n = 30 * 12000;
    std::vector<short> pcm (n);
    for (int i = 0; i < n; ++i)
      {
        double const x = i * 11025.0 / 12000.0;
        int const j = std::min (int (x), int (raw.size ()) - 2);
        double const f = x - j;
        pcm[i] = short (raw[j] * (1 - f) + raw[j + 1] * f);
      }
    FILE * fp = std::fopen (path.toLocal8Bit ().constData (), "wb");
    if (!fp) return false;
    auto put32 = [fp] (unsigned v) {std::fwrite (&v, 4, 1, fp);};
    auto put16 = [fp] (unsigned short v) {std::fwrite (&v, 2, 1, fp);};
    std::fwrite ("RIFF", 1, 4, fp); put32 (36 + 2 * n); std::fwrite ("WAVEfmt ", 1, 8, fp);
    put32 (16); put16 (1); put16 (1); put32 (12000); put32 (24000); put16 (2); put16 (16);
    std::fwrite ("data", 1, 4, fp); put32 (2 * n);
    std::fwrite (pcm.data (), 2, n, fp);
    std::fclose (fp);
    return true;
  }

  std::vector<int> channel (QString const& text, std::mt19937& rng)
  {
    std::vector<float> w;
    int const n = nbm_ms_txgen (text.toLatin1 ().constData (), kFsk441, w);
    int const N = 30 * 11025;   // 30 s su 144 (IC8TEM)
    std::vector<int> raw (N);
    std::normal_distribution<double> g (0, 300);
    std::uniform_real_distribution<double> u (0.5, 28.0), tau (0.08, 0.6);
    int const k = 1 + int (rng () % 3);
    double t0[3], ta[3];
    for (int i = 0; i < k; ++i) {t0[i] = u (rng); ta[i] = tau (rng);}
    for (int i = 0; i < N; ++i)
      {
        double s = 0;
        if (4 * i + 3 < n) s = (w[4*i] + w[4*i+1] + w[4*i+2] + w[4*i+3]) / 4;
        double const t = i / 11025.0;
        double env = 0;
        for (int j = 0; j < k; ++j) if (t >= t0[j]) env += std::exp (-(t - t0[j]) / ta[j]);
        raw[i] = int (std::max (-32767.0, std::min (32767.0, g (rng) + 3000 * env * s)));
      }
    return raw;
  }

  QList<Line> decodeRaw (DecoderMs& d, std::vector<int>& raw);

  QList<Line> airPeriod (DecoderMs& d, QString const& text, std::mt19937& rng)
  {
    auto raw = channel (text, rng);
    return decodeRaw (d, raw);
  }

  // Per il collaudo: un WAV mono 16 bit a 12000 Hz (come quelli di --wav) riportato a 11025 Hz e decodificato
  bool readWav (QString const& path, std::vector<int>& raw)
  {
    FILE * fp = std::fopen (path.toLocal8Bit ().constData (), "rb");
    if (!fp) return false;
    std::vector<short> pcm;
    char hdr[44];
    if (std::fread (hdr, 1, 44, fp) == 44)
      {
        short s;
        while (std::fread (&s, 2, 1, fp) == 1) pcm.push_back (s);
      }
    std::fclose (fp);
    if (pcm.size () < 12000) return false;
    int const n = int (pcm.size () * 11025.0 / 12000.0) - 1;
    raw.resize (n);
    for (int i = 0; i < n; ++i)
      {
        double const x = i * 12000.0 / 11025.0;
        int const j = std::min (int (x), int (pcm.size ()) - 2);
        double const f = x - j;
        raw[i] = int (pcm[j] * (1 - f) + pcm[j + 1] * f);
      }
    return true;
  }

  QList<Line> decodeRaw (DecoderMs& d, std::vector<int>& raw)
  {
    int const N = int (raw.size ());
    QList<Line> out;
    auto c = QObject::connect (&d, &DecoderMs::EmitDecodetText, [&] (QStringList l, bool, bool) {
        // utc, t, durata ms, dB, ..., messaggio (6), DF (7): come nbm::MshvEngine
        if (l.size () > 6) out << Line {l[2].toInt (), l[3].toInt (), l[6].trimmed ()};
      });
    QEventLoop loop;
    auto c2 = QObject::connect (&d, &DecoderMs::EmitDecode, &loop, [&] (bool busy, int) {if (!busy) loop.quit ();});
    QTimer::singleShot (0, [&] {d.SetDecode (raw.data (), N, "120000", 0, 0, false, false, false);});
    QTimer::singleShot (12000, &loop, &QEventLoop::quit);
    loop.exec ();
    QObject::disconnect (c);
    QObject::disconnect (c2);
    return out;
  }

  // come MainWindow::nbmFsk441Decode / nbmFsk441Apply, senza finestre
  void receive (Station& s, Line const& l, char const * name)
  {
    auto const r = nbm::fsk441::parse (l.msg, s.my, s.his);
    if (r.hasHis)
      {
        s.pingMs = std::max (s.pingMs, l.ms);
        s.pingDb = std::max (s.pingDb, l.db);
      }
    auto const st = nbm::fsk441::next (s.ntx, l.msg, s.my, s.his);
    if (!st.hisCall.isEmpty ())
      {
        s.his = st.hisCall;
        s.pingMs = l.ms;
        s.pingDb = l.db;
      }
    if ((st.ntx == 2 || st.ntx == 3) && s.rptSent.isEmpty ()) s.rptSent = nbm::fsk441::report (s.pingMs, s.pingDb);
    if (st.ntx) s.ntx = st.ntx;
    if (st.log) s.logged = true;
    if (st.stopTx) s.stopped = true;
    if (st.ntx || st.log || st.stopTx)
      std::printf ("    %s: \"%s\" -> %s\n", name, l.msg.toLatin1 ().constData (), st.why.toLatin1 ().constData ());
  }
}

int main (int argc, char ** argv)
{
  QCoreApplication app (argc, argv);
  if (argc > 3 && QByteArray {argv[1]} == "--wav")
    {
      // nbm_fsk441_qso_sim --wav <file.wav> "<testo>" [seme]
      std::mt19937 wrng (argc > 4 ? atoi (argv[4]) : 441);
      bool const ok = writeWav (QString::fromLocal8Bit (argv[2]), QString::fromLatin1 (argv[3]).toUpper (), wrng);
      std::printf ("%s %s\n", ok ? "scritto" : "ERRORE", argv[2]);
      return ok ? 0 : 1;
    }
  std::mt19937 rng (argc > 1 ? atoi (argv[1]) : 441);
  if (std::getenv ("NBM_LAZY")) DecoderMs::nbm_lazy_subdecoders = true;   // come nbm::MshvEngine nell'app
  auto * d = new DecoderMs {""};   // sul heap: buffer grandi
  d->setMode (kFsk441);
  if (argc > 2 && QByteArray {argv[1]} == "--decode")
    {
      // nbm_fsk441_qso_sim --decode <file.wav>...   (le righe FSK441 che MSHV ne ricava)
      int tot = 0;
      for (int a = 2; a < argc; ++a)
        {
          std::vector<int> raw;
          if (!readWav (QString::fromLocal8Bit (argv[a]), raw)) {std::printf ("%s: non letto\n", argv[a]); continue;}
          auto const lines = decodeRaw (*d, raw);
          std::printf ("%s: %d righe\n", argv[a], int (lines.size ()));
          for (auto const& l : lines) std::printf ("    %d ms %d dB \"%s\"\n", l.ms, l.db, l.msg.toLatin1 ().constData ());
          tot += int (lines.size ());
        }
      return tot ? 0 : 1;
    }
  Station a; a.my = QStringLiteral ("IC8TEM"); a.ntx = 6;    // chiama CQ
  Station b; b.my = QStringLiteral ("OH5K");      // ascolta
  bool aFirst = true;
  QStringList aired;
  for (int p = 0; p < 40 && !(a.logged && b.logged && a.stopped); ++p, aFirst = !aFirst)
    {
      Station& tx = aFirst ? a : b;
      Station& rx = aFirst ? b : a;
      char const * rxName = aFirst ? "OH5K" : "IC8TEM";
      if (tx.ntx == 0 || tx.stopped) continue;
      QString const text = tx.text ();
      aired << text;
      std::printf ("periodo %2d  %s Tx%d \"%s\"\n", p, aFirst ? "IC8TEM" : "OH5K  ", tx.ntx, text.toLatin1 ().constData ());
      auto const lines = airPeriod (*d, text, rng);
      for (auto const& l : lines)
        {
          std::printf ("    RX %s: %d ms %d dB \"%s\"\n", rxName, l.ms, l.db, l.msg.toLatin1 ().constData ());
          if (rx.ntx == 0)
            {
              // OH5K: doppio clic sulla riga del CQ
              auto const s = nbm::fsk441::pick (l.msg, rx.my);
              if (s.ntx) {rx.his = s.hisCall; rx.ntx = s.ntx; std::printf ("    %s: %s\n", rxName, s.why.toLatin1 ().constData ());}
              continue;
            }
          receive (rx, l, rxName);
        }
    }
  delete d;
  std::printf ("IC8TEM: DX %s, inviato %s, log %s, fine TX %s\n", a.his.toLatin1 ().constData (), a.rptSent.toLatin1 ().constData (),
               a.logged ? "si" : "no", a.stopped ? "si" : "no");
  std::printf ("OH5K:   DX %s, inviato %s, log %s\n", b.his.toLatin1 ().constData (), b.rptSent.toLatin1 ().constData (),
               b.logged ? "si" : "no");
  bool const ok = a.logged && b.logged && a.stopped && a.his == "OH5K" && b.his == "IC8TEM"
    && aired.contains ("OH5K IC8TEM " + a.rptSent) && aired.contains ("RRR") && aired.contains ("73");
  std::printf ("%s\n", ok ? "QSO FSK441 simulato: OK" : "QSO FSK441 simulato: FALLITO");
  return ok ? 0 : 1;
}
