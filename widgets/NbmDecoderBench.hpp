// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (6/12, IC8TEM: «inserire anche un benchmark che mi indichi: data e ora del periodo, banda,
// modo, numero di decodifiche totali, numero di decodifiche provenienti dalle tre passate di wsjtx 3.3.0
// b8, numero di decodifiche provenienti da sd decoder, numero di decodifiche provenienti da ldpc»).
// Benchmark dei decoder FT8, un periodo per riga:
//  - il decoder conta da dove viene ogni riga (lib/nbm_srcstat.f90) e scrive <temp>/nbm_ft8_sources.txt;
//  - a fine periodo record() aggiunge una riga a NBMODES-decoder-benchmark.csv (cartella dati, accanto ad
//    ALL.TXT) e una riga «BENCHMARK DECODER» al registro dettagliato;
//  - showWindow() mostra le ultime righe con i totali (Vista › Benchmark dei decoder FT8…).
// Colonne: data e ora UTC del periodo, banda, frequenza, modo, decoder usato (beta8 a 1 thread o
// multithread), totale, passate 1-3 di WSJT-X beta8 e loro somma, SD, superldpc, BP+OSD del multithread,
// FT8S, altre (drift, NB2, a7, a8). Le passate beta8 esistono solo col decoder a 1 thread; SD,
// superldpc e FT8S solo col multithread.
#ifndef NBM_DECODER_BENCH_HPP
#define NBM_DECODER_BENCH_HPP

#include <QChar>
#include <QString>
#include <QVector>
#include <QStringList>
#include <initializer_list>

class QWidget;

namespace nbm
{
  namespace decoderBench
  {
    // una riga del file del decoder: nutc nzhsym totale b8p1 b8p2 b8p3 ldpc sldpc sd s altre
    struct Sources
    {
      int nutc {-1};
      int nzhsym {0};
      int total {0};
      int b8[3] {0, 0, 0};
      int ldpc {0};      // BP + OSD del multithread
      int sldpc {0};     // superldpc (Decodium)
      int sd {0};
      int s {0};         // FT8S
      int other {0};
      int b8Sum () const {return b8[0] + b8[1] + b8[2];}
      QString decoder () const;   // "beta8", "multithread", "multithread+b8" o "-"
    };

    // funzioni pure (provate in tests/unit/common/test_nbm_decoder_bench.cpp)
    inline QString Sources::decoder () const
    {
      // IC8TEM-Claude (16/12): con «WSJT-X b8 in aggiunta» (ft8_engine_kernel.f90, run_b8_extra) nello stesso
      // periodo contano sia il multithread sia le passate di b8: la riga deve mostrare tutte le colonne
      bool const multi = ldpc + sldpc + sd + s > 0;
      if (b8Sum () > 0 && multi) return QStringLiteral ("multithread+b8");
      if (b8Sum () > 0) return QStringLiteral ("beta8");
      if (multi) return QStringLiteral ("multithread");
      return QStringLiteral ("-");
    }

    inline bool parse (QString const& line, Sources * out)
    {
      auto const f = line.simplified ().split (' ');
      if (f.size () < 11 || !out) return false;
      int v[11];
      for (int i = 0; i < 11; ++i)
        {
          bool ok {false};
          v[i] = f[i].toInt (&ok);
          if (!ok || v[i] < 0) return false;
        }
      out->nutc = v[0];
      out->nzhsym = v[1];
      out->total = v[2];
      out->b8[0] = v[3];
      out->b8[1] = v[4];
      out->b8[2] = v[5];
      out->ldpc = v[6];
      out->sldpc = v[7];
      out->sd = v[8];
      out->s = v[9];
      out->other = v[10];
      return true;
    }

    inline QStringList csvHeader ()
    {
      return {QStringLiteral ("data_utc"), QStringLiteral ("ora_utc"), QStringLiteral ("banda"), QStringLiteral ("frequenza_MHz"),
              QStringLiteral ("modo"), QStringLiteral ("decoder"), QStringLiteral ("totale"),
              QStringLiteral ("b8_passata1"), QStringLiteral ("b8_passata2"), QStringLiteral ("b8_passata3"), QStringLiteral ("b8_totale"),
              QStringLiteral ("sd"), QStringLiteral ("ldpc_superldpc"), QStringLiteral ("ldpc_bp_osd"), QStringLiteral ("ft8s"),
              QStringLiteral ("altre")};
    }

    // riga CSV: utcDate "yyyy-MM-dd", band "20m", dialMHz frequenza della radio
    inline QString csvLine (QString const& utcDate, QString const& band, double dialMHz, QString const& mode, Sources const& s)
    {
      auto const t = QStringLiteral ("%1:%2:%3").arg (s.nutc / 10000, 2, 10, QChar {'0'})
        .arg (s.nutc / 100 % 100, 2, 10, QChar {'0'}).arg (s.nutc % 100, 2, 10, QChar {'0'});
      QStringList f {utcDate, t, band, QString::number (dialMHz, 'f', 6), mode, s.decoder ()};
      for (int n : {s.total, s.b8[0], s.b8[1], s.b8[2], s.b8Sum (), s.sd, s.sldpc, s.ldpc, s.s, s.other})
        f << QString::number (n);
      return f.join (';');
    }

    // IC8TEM-Claude (7/12, IC8TEM: «tabella compilata con quanti piu' dati pieni a sinistra e quanti piu' dati vuoti
    // a destra … un senso di chi parte prima come decoder»). Colonne del CSV (csvHeader) nell'ordine mostrato: prima
    // quelle del decoder in uso, nell'ordine in cui intervengono, poi quelle dell'altro decoder (vuote).
    // Multithread: BP+OSD (JTDX) -> superldpc (Decodium) -> SD (MSHV) -> FT8S (JTDX, nel QSO) -> altre.
    // Un thread: passate 1-3 di WSJT-X beta8 -> altre.
    enum Column {DateCol, TimeCol, BandCol, MHzCol, ModeCol, DecoderCol, TotalCol, B8P1, B8P2, B8P3, B8Sum, SdCol,
                 SldpcCol, LdpcCol, Ft8sCol, OtherCol, ColumnCount};
    inline QVector<int> displayOrder (bool beta8)
    {
      QVector<int> order {DateCol, TimeCol, BandCol, MHzCol, ModeCol, DecoderCol, TotalCol};
      QVector<int> const multi {LdpcCol, SldpcCol, SdCol, Ft8sCol};
      QVector<int> const b8 {B8P1, B8P2, B8P3, B8Sum};
      if (beta8) order << b8 << OtherCol << multi;
      else order << multi << OtherCol << b8;
      return order;
    }
    // la colonna appartiene a un decoder diverso da quello della riga? (allora si mostra «—», non 0)
    inline bool notInDecoder (int column, QString const& rowDecoder)
    {
      bool const b8 = column >= B8P1 && column <= B8Sum;
      bool const multi = column >= SdCol && column <= Ft8sCol;
      if (rowDecoder == QLatin1String ("beta8")) return multi;
      if (rowDecoder == QLatin1String ("multithread")) return b8;
      return false;
    }
    // software di provenienza e posto nell'ordine (0 = senza numero) per l'intestazione
    inline QString origin (int column, bool beta8)
    {
      auto const nth = [] (int n, char const * name) {return QStringLiteral ("%1° %2").arg (n).arg (QLatin1String (name));};
      switch (column)
        {
        case B8P1: return beta8 ? nth (1, "WSJT-X b8") : QStringLiteral ("WSJT-X b8");
        case B8P2: return beta8 ? nth (2, "WSJT-X b8") : QStringLiteral ("WSJT-X b8");
        case B8P3: return beta8 ? nth (3, "WSJT-X b8") : QStringLiteral ("WSJT-X b8");
        case B8Sum: return QStringLiteral ("WSJT-X b8");
        case LdpcCol: return beta8 ? QStringLiteral ("JTDX") : nth (1, "JTDX");
        case SldpcCol: return beta8 ? QStringLiteral ("Decodium") : nth (2, "Decodium");
        case SdCol: return beta8 ? QStringLiteral ("MSHV") : nth (3, "MSHV");
        case Ft8sCol: return beta8 ? QStringLiteral ("JTDX") : nth (4, "JTDX");
        case OtherCol: return beta8 ? QStringLiteral ("4°") : QStringLiteral ("5°");
        default: return {};
        }
    }

    QString csvPath (QString const& dataDir);
    // da chiamare a ogni fine decodifica: registra solo la decodifica finale del periodo, una volta.
    // finalHsym = nzhsym della finale (m_hsymStop: 50 col decoder a un thread, 48 o 49 col multithread)
    void record (QString const& tempDir, QString const& dataDir, QString const& mode, QString const& band, double dialMHz,
                 int finalHsym);
    void showWindow (QWidget * parent, QString const& dataDir);
  }
}

#endif
