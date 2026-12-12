#ifndef NBM_FONT_ENGINE_HPP
#define NBM_FONT_ENGINE_HPP

// IC8TEM-Claude (12/12, voce 390 B1, IC8TEM: «studia se è ancora possibile ottenere ottimizzazioni dell'uso di CPU e
// RAM, senza distruggere le prestazioni dell'intero programma»; scelto «A1 A2 B1 B5»): su Windows il motore dei
// caratteri GDI di Qt 5 chiede a Windows il contorno di ogni carattere a ogni misura e disegno (GetGlyphOutline, senza
// cache): 58-79% dei campioni della GUI nelle misure della 1.10.0. Il motore FreeType (già nel pacchetto: qwindows.dll
// usa libfreetype-6.dll) li tiene in memoria: -60% dei campioni attivi della GUI, testo un po' più chiaro e circa il
// 2% più largo. Di serie FreeType; si torna a GDI dal menu Vista (vale al prossimo avvio) o con NBM_FONT_ENGINE=gdi.
// La scelta vale per tutte le istanze del PC: un file piccolo letto prima di QApplication, quando le impostazioni
// dell'istanza non si possono ancora leggere.

#include <QByteArray>
#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QString>

namespace nbm { namespace fontengine {

inline QString settingsFile (bool testMode)
{
  auto const base = qEnvironmentVariable ("LOCALAPPDATA");   // in Unicode anche prima di QCoreApplication
  if (base.isEmpty ()) return {};
  return QDir::fromNativeSeparators (base) + (testMode ? QStringLiteral ("/qttest") : QString {})
    + QStringLiteral ("/NBMODES-IC8TEM/font-engine.ini");
}

// true = FreeType (di serie), false = GDI
inline bool wantFreeType (bool testMode)
{
  auto const env = qgetenv ("NBM_FONT_ENGINE").trimmed ().toLower ();
  if (env == "gdi" || env == "native") return false;
  if (env == "freetype") return true;
  auto const f = settingsFile (testMode);
  if (f.isEmpty ()) return true;
  QSettings const s {f, QSettings::IniFormat};
  return s.value (QStringLiteral ("engine"), QStringLiteral ("freetype")).toString () != QLatin1String ("gdi");
}

inline void setFreeType (bool testMode, bool on)
{
  auto const f = settingsFile (testMode);
  if (f.isEmpty ()) return;
  QDir {}.mkpath (QFileInfo {f}.absolutePath ());
  QSettings s {f, QSettings::IniFormat};
  s.setValue (QStringLiteral ("engine"), on ? QStringLiteral ("freetype") : QStringLiteral ("gdi"));
}

}} // namespace nbm::fontengine

#endif
