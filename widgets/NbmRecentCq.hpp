#ifndef NBM_RECENT_CQ_HPP
#define NBM_RECENT_CQ_HPP

// IC8TEM-Claude (31/12, voce 915, IC8TEM: «nominativi letti senza dubbi negli ultimi minuti sulla stessa banda: aiuto quando
// richiamano CQ»). Elenco di chi ha chiamato CQ negli ultimi 5 minuti, con l'ultimo CQ e dove trasmetteva l'ultima volta. La
// fase tardiva lo passa al decoder (lib/ft8/nbm_ft8_recent_cq.f90), che cerca lo stesso CQ piu' debole.
// Entrano solo righe sicure: mai con «?» o con una sigla a priori (a1..a9, q0..), quindi mai quelle trovate con questo stesso
// aiuto («a7»): un errore non si conferma da solo. L'elenco si svuota quando la radio cambia frequenza (quindi anche banda).

#include <algorithm>
#include <QByteArray>
#include <QHash>
#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <QVector>

namespace nbm {

class RecentCq
{
public:
  static constexpr int kMaxAgeS = 300;
  static constexpr int kMaxSent = 60;      // RQ_MAX del decoder: le piu' recenti
  static constexpr int kMaxKept = 400;
  static constexpr qint64 kSameDialHz = 5; // oltre, le frequenze audio non sono piu' quelle

  // una riga del decoder FT8 («hhmmss snr dt hz ~  messaggio  sigla») e la frequenza della radio in quel periodo.
  // late: riga della fase tardiva, arriva dopo: se la radio e' gia' altrove si lascia perdere
  void note (QString const& line, qint64 dialHz, bool late = false)
  {
    static QRegularExpression const re {R"(^(\d\d)(\d\d)(\d\d)\s+-?\d+\s+(-?[\d.]+)\s+(\d+)\s+~\s+(\S.*)$)"};
    auto const m = re.match (line.trimmed ());
    if (!m.hasMatch ()) return;
    if (qAbs (dialHz - dialHz_) > kSameDialHz)
      {
        if (late) return;
        clear ();
        dialHz_ = dialHz;
      }
    auto w = m.captured (6).split (' ', Qt::SkipEmptyParts);
    for (auto const& x : w) if (doubtful (x)) return;
    bool const cq = w[0] == QLatin1String ("CQ");
    int const at = cq && w.size () > 2 && isDirection (w[1]) ? 2 : 1;
    if (w.size () <= at || w.size () > at + 2) return;
    auto call = w[at];
    if (!cq) call.remove ('<').remove ('>');
    if (!isCall (call)) return;
    if (cq && w.size () == at + 2 && !isGrid (w[at + 1])) return;
    int const sec = m.captured (1).toInt () * 3600 + m.captured (2).toInt () * 60 + m.captured (3).toInt ();
    auto it = list_.find (call);
    if (it == list_.end ())
      {
        if (!cq) return;                   // mai sentito chiamare CQ
        if (list_.size () >= kMaxKept) prune (sec);
        if (list_.size () >= kMaxKept) return;
        it = list_.insert (call, Entry {});
      }
    else if (age (sec, it->lastS) > 43200) return;   // riga di un periodo piu' vecchio
    if (cq)
      {
        it->cq = w.join (' ');
        it->cqS = sec;
      }
    it->lastS = sec;
    it->dt = m.captured (4);
    it->hz = m.captured (5).toInt ();
  }

  void clear () {list_.clear ();}
  int size () const {return list_.size ();}

  // per il periodo utc (hhmmss): chi chiamava CQ negli stessi periodi (pari o dispari) e in questo non si e' ancora letto.
  // Una riga a stazione, «hz dt CQ ...», le piu' recenti prima
  QByteArray list (QString const& utc) const
  {
    int const now = utc.left (2).toInt () * 3600 + utc.mid (2, 2).toInt () * 60 + utc.mid (4, 2).toInt ();
    QVector<Entry const *> v;
    for (auto const& e : list_)
      {
        int const a = age (now, e.cqS);
        if (!e.cq.isEmpty () && a > 0 && a <= kMaxAgeS && a % 30 == 0 && e.lastS != now) v << &e;
      }
    std::sort (v.begin (), v.end (), [now] (Entry const * x, Entry const * y) {
        int const a = age (now, x->cqS), b = age (now, y->cqS);
        return a != b ? a < b : x->hz < y->hz;
      });
    QByteArray out;
    for (auto const * e : v.mid (0, kMaxSent))
      out += QByteArray::number (e->hz) + ' ' + e->dt.toLatin1 () + ' ' + e->cq.toLatin1 () + '\n';
    return out;
  }

private:
  struct Entry
  {
    QString cq;
    QString dt;
    int cqS {0};
    int lastS {0};
    int hz {0};
  };

  static int age (int now, int then) {return ((now - then) % 86400 + 86400) % 86400;}   // anche a cavallo di mezzanotte
  void prune (int now)
  {
    for (auto it = list_.begin (); it != list_.end ();)
      if (age (now, it->cqS) > kMaxAgeS) it = list_.erase (it); else ++it;
  }
  static bool doubtful (QString const& x)
  {
    static QRegularExpression const re {R"(^(a\d+|q\d+#?|d|\?|\^|\*|\.|\d+%|\([A-Z]\))$|[?;]|\.\.\.)"};
    return re.match (x).hasMatch ();
  }
  static bool isDirection (QString const& x)
  {
    static QRegularExpression const re {R"(^[A-Z]{1,4}$)"};
    return re.match (x).hasMatch ();
  }
  static bool isCall (QString const& x)
  {
    static QRegularExpression const re {R"(^(?=.*\d)(?=.*[A-Z])[A-Z0-9/]{3,11}$)"};
    return re.match (x).hasMatch ();
  }
  static bool isGrid (QString const& x)
  {
    static QRegularExpression const re {R"(^[A-R]{2}\d\d$)"};
    return re.match (x).hasMatch ();
  }

  QHash<QString, Entry> list_;
  qint64 dialHz_ {-1};
};

}

#endif
