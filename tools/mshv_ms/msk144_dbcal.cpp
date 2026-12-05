// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (5/12, MS-dB): banco offline per confrontare i dB di MSK144 tra WSJT-X e MSHV.
// Lo stesso WAV (12000 Hz, 16 bit mono) passa:
//  - a mskrtd di WSJT-X come in hspec: blocchi di 7168 campioni a passi di mezzo blocco (3584),
//    con lo stato (rumore pnoise) che prosegue da un periodo all'altro come nel programma;
//  - al decoder MSK144 del periodo di MSHV (DecoderMs, modo 0), come la doppia passata.
// Stampa le righe grezze (W e M) e le coppie dello stesso ping: stesso messaggio e |dT| <= 0,6 s,
// la stessa regola della fusione (WM) in Band activity.
// Uso: nbm_msk144_dbcal [-ftol N] [-rx F] [-depth D] file1.wav file2.wav ...
// Righe: W<TAB>file<TAB>T<TAB>dB<TAB>DF<TAB>messaggio
//        M<TAB>file<TAB>T<TAB>ms<TAB>dB<TAB>DF<TAB>messaggio
//        P<TAB>file<TAB>dB_WSJTX<TAB>dB_MSHV<TAB>ms<TAB>DF_W<TAB>DF_M<TAB>T<TAB>messaggio
//        U<TAB>file<TAB>W|M<TAB>dB<TAB>ms<TAB>messaggio   (ping visto da un solo decoder)
#include "HvDecoderMs/decoderms.h"
#undef I
#include <QCoreApplication>
#include <QEventLoop>
#include <QFile>
#include <QTimer>
#include <QRegularExpression>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <vector>

extern "C" void mskrtd_ (short id2[], int * nutc0, float * tsec, int * ntol, int * nrxfreq, int * ndepth,
                         char const * mycall, char const * hiscall, bool * bshmsg, bool * btrain,
                         double const pcoeffs[], bool * bswl, char const * datadir, char line[],
                         size_t, size_t, size_t, size_t);

namespace
{
  struct Dec {double t; int ms; int db; int df; QString msg;};

  // WAV PCM: cerca il blocco "data" (i WAV di NBMODES hanno anche LIST/INFO in coda)
  std::vector<short> readWav (char const * path)
  {
    QFile f {path};
    if (!f.open (QIODevice::ReadOnly)) return {};
    QByteArray const b = f.readAll ();
    int pos = 12;
    while (pos + 8 <= b.size ())
      {
        quint32 len;
        std::memcpy (&len, b.constData () + pos + 4, 4);
        if (b.mid (pos, 4) == "data")
          {
            int const n = int (std::min<qint64> (len, b.size () - pos - 8) / 2);
            std::vector<short> x (n);
            std::memcpy (x.data (), b.constData () + pos + 8, size_t (n) * 2);
            return x;
          }
        if (len > quint32 (b.size ())) break;   // blocco corrotto
        pos += 8 + int (len) + int (len & 1);
      }
    return {};
  }
}

int main (int argc, char ** argv)
{
  QCoreApplication app (argc, argv);
  int ntol = 200, nrx = 1500, ndepth = 3, a = 1;
  for (; a + 1 < argc && argv[a][0] == '-'; a += 2)
    {
      if (!std::strcmp (argv[a], "-ftol")) ntol = std::atoi (argv[a + 1]);
      else if (!std::strcmp (argv[a], "-rx")) nrx = std::atoi (argv[a + 1]);
      else if (!std::strcmp (argv[a], "-depth")) ndepth = std::atoi (argv[a + 1]);
    }
  if (a >= argc) {std::fprintf (stderr, "uso: nbm_msk144_dbcal [-ftol N] [-rx F] [-depth D] file.wav ...\n"); return 2;}

  auto * d = new DecoderMs {""};
  d->setMode (0);   // MSK144 di MSHV (12000 Hz), come MshvEngine::setMode ("MSK144")
  std::vector<Dec> mshv;
  // stessa lettura dei campi di MshvEngine: utc, t, durata ms, dB, ..., messaggio (6), DF (ultimo)
  QObject::connect (d, &DecoderMs::EmitDecodetText, &app, [&] (QStringList l, bool, bool) {
      auto const at = [&l] (int i) {return l.value (i).trimmed ();};
      if (l.size () <= 6 || at (6).isEmpty ()) return;
      // ultimo campo = identificatore ('*', '^', '#'...) + spazio + frequenza: si prende l'ultima parola
      int const df = at (l.size () - 1).section (' ', -1, -1, QString::SectionSkipEmpty).toInt ();
      mshv.push_back ({at (1).toDouble (), at (2).toInt (), at (3).toInt (), df, at (6)});
    }, Qt::QueuedConnection);

  char const mycall[] = "IC8TEM      ", hiscall[] = "            ", ddir[] = ".";
  double const pcoeffs[5] {0, 0, 0, 0, 0};
  for (int nf = 0; a < argc; ++a, ++nf)
    {
      auto x = readWav (argv[a]);
      if (x.size () < 7168) continue;
      int const n = int (x.size ());
      // WSJT-X: mskrtd come in hspec (k = campioni arrivati, finestra id2(k-7168:k-1))
      std::vector<Dec> wsjtx;
      int nutc0 = 100000 + nf;   // un "UTC" diverso per file: azzera il controllo dei doppioni come a ogni periodo
      bool bshmsg = true, btrain = false, bswl = false;
      for (int k = 7168; k <= n; k += 3584)
        {
          // come hspec: niente mskrtd se una delle due meta' del blocco e' tutta a zero
          bool z1 = true, z2 = true;
          for (int i = k - 7168; i < k - 3584 && z1; ++i) z1 = !x[i];
          for (int i = k - 3584; i < k && z2; ++i) z2 = !x[i];
          if (z1 || z2) continue;
          float tsec = (k - 7168) / 12000.0f;
          char line[81];
          line[0] = 0;
          std::memset (line + 1, ' ', 79);
          line[80] = 0;
          mskrtd_ (x.data () + k - 7168, &nutc0, &tsec, &ntol, &nrx, &ndepth, mycall, hiscall,
                   &bshmsg, &btrain, pcoeffs, &bswl, ddir, line, 12, 12, 1, 80);
          if (!line[0]) continue;
          // formato mskrtd: i6.6,i4,f5.1,i5,a4,a37
          QString const s = QString::fromLatin1 (line, 80);
          bool ok = false;
          Dec w;
          w.db = s.mid (6, 4).trimmed ().toInt (&ok);
          if (!ok) continue;
          w.t = s.mid (10, 5).trimmed ().toDouble ();
          w.df = s.mid (15, 5).trimmed ().toInt ();
          w.ms = 0;
          w.msg = s.mid (24, 37).section (QChar (0), 0, 0).simplified ();
          if (w.msg.isEmpty ()) continue;
          wsjtx.push_back (w);
        }
      // MSHV: periodo intero
      mshv.clear ();
      std::vector<int> raw (x.begin (), x.end ());
      QEventLoop loop;
      auto c = QObject::connect (d, &DecoderMs::EmitDecode, &loop, [&] (bool busy, int) {if (!busy) loop.quit ();},
                                 Qt::QueuedConnection);
      QTimer::singleShot (0, &loop, [&] {d->SetDecode (raw.data (), n, QString::asprintf ("%06d", nutc0), 0, 0, false, false, false);});
      QTimer::singleShot (30000, &loop, &QEventLoop::quit);
      loop.exec ();
      QObject::disconnect (c);
      QCoreApplication::processEvents ();   // righe M ancora in coda

      char const * f = argv[a];
      for (auto const& w : wsjtx) std::printf ("W\t%s\t%.1f\t%d\t%d\t%s\n", f, w.t, w.db, w.df, w.msg.toLatin1 ().constData ());
      for (auto const& m : mshv) std::printf ("M\t%s\t%.2f\t%d\t%d\t%d\t%s\n", f, m.t, m.ms, m.db, m.df, m.msg.toLatin1 ().constData ());
      // coppie: per ogni decodifica MSHV, il miglior dB WSJT-X dello stesso messaggio entro 0,6 s
      std::vector<bool> wUsed (wsjtx.size (), false);
      for (auto const& m : mshv)
        {
          int best = -1;
          for (size_t i = 0; i < wsjtx.size (); ++i)
            if (wsjtx[i].msg == m.msg.simplified () && std::fabs (wsjtx[i].t - m.t) <= 0.6
                && (best < 0 || wsjtx[i].db > wsjtx[best].db)) best = int (i);
          if (best < 0)
            {
              std::printf ("U\t%s\tM\t%d\t%d\t%s\n", f, m.db, m.ms, m.msg.toLatin1 ().constData ());
              continue;
            }
          for (size_t i = 0; i < wsjtx.size (); ++i)
            if (wsjtx[i].msg == m.msg.simplified () && std::fabs (wsjtx[i].t - m.t) <= 0.6) wUsed[i] = true;
          std::printf ("P\t%s\t%d\t%d\t%d\t%d\t%d\t%.2f\t%s\n", f, wsjtx[best].db, m.db, m.ms, wsjtx[best].df, m.df, m.t,
                       m.msg.toLatin1 ().constData ());
        }
      for (size_t i = 0; i < wsjtx.size (); ++i)
        if (!wUsed[i]) std::printf ("U\t%s\tW\t%d\t0\t%s\n", f, wsjtx[i].db, wsjtx[i].msg.toLatin1 ().constData ());
      std::fflush (stdout);
    }
  return 0;
}
