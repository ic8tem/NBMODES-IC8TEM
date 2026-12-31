// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (31/12, voce 869, decisione di IC8TEM del 30/12: riascolto e nuova decodifica degli ultimi 10 minuti, spento di
// serie, solo ricezione). Parte pura: quali periodi tenere su disco (niente RAM in piu' sui PC da 4 GB).
#ifndef NBM_LAST10_HPP_
#define NBM_LAST10_HPP_

#include <QDir>
#include <QString>
#include <QStringList>

namespace nbm
{
  class Last10
  {
  public:
    static int constexpr kSeconds = 600;

    static bool modeAllowed (QString const& mode)
    {
      static QStringList const modes {"FT8", "FT4", "Q65", "JT65", "JT9", "JT4", "FST4", "MSK144"};
      return modes.contains (mode);
    }

    // periodi che stanno in 10 minuti (almeno uno: FST4 da 15 e 30 minuti)
    static int periods (double trPeriod) {return trPeriod > 0 ? qMax (1, int (kSeconds / trPeriod)) : 1;}

    static QString key (QString const& mode, int subMode, double trPeriod, QString const& band)
    {
      return QStringLiteral ("%1|%2|%3|%4").arg (mode).arg (subMode).arg (trPeriod).arg (band);
    }

    // un periodo in piu' (nome senza cartella ne' «.wav»). Cambiati modo, durata o banda si ricomincia: un file di un altro
    // modo nel decoder di adesso non darebbe niente
    void add (QString const& key, QString const& name, double trPeriod)
    {
      if (key != key_) {names_.clear (); key_ = key;}
      names_.removeAll (name);
      names_ << name;
      while (names_.size () > periods (trPeriod)) names_.removeFirst ();
    }
    void clear () {names_.clear (); key_.clear ();}
    QStringList names (QString const& key) const {return key == key_ ? names_ : QStringList {};}

    // toglie dalla cartella ogni WAV che non serve piu' (anche quelli rimasti da un avvio prima)
    void prune (QDir const& dir) const
    {
      for (auto const& f : dir.entryList ({"*.wav"}, QDir::Files))
        if (!names_.contains (f.left (f.size () - 4))) QFile::remove (dir.absoluteFilePath (f));
    }

  private:
    QString key_;
    QStringList names_;
  };
}

#endif
