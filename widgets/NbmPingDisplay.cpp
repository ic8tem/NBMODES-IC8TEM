// SPDX-License-Identifier: GPL-3.0-or-later
#include "widgets/NbmAddressedToMe.hpp"
#include "NbmMenuTips.hpp"
#include "NbmPingDisplay.hpp"
#include "NbmMskMobile.hpp"   // voce 828
#include "lib/nbm_pingfeatures.hpp"
#include "NbmFsk441Rx.hpp"   // IC8TEM-Claude (11/12, voce 178): tipo del ping
#include "NbmNetLearn.hpp"
#include "NbmMshvSettings.hpp"   // IC8TEM-Claude (11/12, voce 220)
#include "NbmAppSettings.hpp"   // voce 461 (secondo giro): impostazioni nello stesso .ini del programma
#include "NbmBoldToggle.hpp"   // IC8TEM-Claude (11/12, IZ7NLJ): «Tempo reale» premuto non piu' tagliato
#include "NbmFlowLayout.hpp"   // IC8TEM-Claude (17/12, voce 464): la riga dei comandi in alto va a capo
#include "NbmPingSize.hpp"   // IC8TEM-Claude (17/12, voce 464): misure e passo delle etichette dei secondi
#include "NbmPingOnce.hpp"   // IC8TEM-Claude (17/12, voce 473): ping decodificato una volta sola
#include "Logger.hpp"

#include <algorithm>
#include <cmath>
#include <complex>
#include <vector>
#include <QCheckBox>
#include <QComboBox>
#include <QDataStream>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSpinBox>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QHelpEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QListWidget>
#include <QScrollBar>
#include <QColor>
#include <QPointF>
#include <QMenu>
#include <QPushButton>
#include <QRegularExpression>
#include <QSignalBlocker>
#include <QSettings>
#include <QSlider>
#include <QToolTip>
#include <QTimer>
#include <QVBoxLayout>

namespace nbm
{
  namespace
  {
    // voce 160: famiglia del modo MS per la casella «Anche MSK144» (vuota = niente casella: MSK144, MSKMS, JT6M)
    QString msk144Family (QString const& mode)
    {
      if (mode == "FSK441" || mode == "FSK315") return QStringLiteral ("FSK441");
      if (mode == "JTMS") return mode;
      if (mode.startsWith ("ISCAT")) return QStringLiteral ("ISCAT");
      return {};
    }
  }

  namespace
  {
    void fft (std::vector<std::complex<float>> & a)
    {
      int const n = int (a.size ());
      for (int i = 1, j = 0; i < n; ++i)
        {
          int bit = n >> 1;
          for (; j & bit; bit >>= 1) j ^= bit;
          j ^= bit;
          if (i < j) std::swap (a[i], a[j]);
        }
      for (int len = 2; len <= n; len <<= 1)
        {
          float const ang = -2.f * float (M_PI) / len;
          std::complex<float> const wl {std::cos (ang), std::sin (ang)};
          for (int i = 0; i < n; i += len)
            {
              std::complex<float> w {1.f, 0.f};
              for (int j = 0; j < len / 2; ++j)
                {
                  auto const u = a[i + j], v = a[i + j + len / 2] * w;
                  a[i + j] = u + v;
                  a[i + j + len / 2] = u - v;
                  w *= wl;
                }
            }
        }
    }

    // IC8TEM-Claude (11/12, voce MSHV 234, come le tavolozze di MSHV): 0 = blu del bozzetto (di serie), 1 = grigi (dal nero al
    // bianco), 2 = classica (nero, blu, verde, giallo, rosso). Solo il disegno: la decodifica non cambia
    // IC8TEM-Claude (16/12, voce 447 A2, IC8TEM: «Sì, tutte e sei»): colori come tre interi costanti e non QColor
    // costruiti e letti a ogni pixel (25.600 pixel al secondo in MSK144, anche col display chiuso): stessi conti, stessi
    // pixel di prima (QColor (r, g, b).red () == r)
    struct Rgb3 {int r, g, b;};
    QRgb colour (float v, int palette = 0)   // 0 = rumore, 1 = segnale forte
    {
      v = std::max (0.f, std::min (1.f, v));
      auto mix = [] (Rgb3 const& x, Rgb3 const& y, float t) {
          return qRgb (int (x.r + (y.r - x.r) * t), int (x.g + (y.g - x.g) * t), int (x.b + (y.b - x.b) * t));
        };
      if (palette == 1)
        {
          int const g = int (v * 255.f + 0.5f);
          return qRgb (g, g, g);
        }
      if (palette == 2)
        {
          static Rgb3 const k[] {{0x00, 0x00, 0x00}, {0x10, 0x30, 0xc0}, {0x10, 0xb0, 0x40}, {0xf0, 0xe0, 0x20}, {0xf0, 0x30, 0x20}};
          float const s = v * 4.f;
          int const i = std::min (3, int (s));
          return mix (k[i], k[i + 1], s - i);
        }
      static Rgb3 const a {0x22, 0x34, 0xa8}, b {0x5c, 0xb8, 0x7a}, c {0xf6, 0xe0, 0x5a};   // blu del bozzetto, verde, giallo
      return v < 0.5f ? mix (a, b, v * 2) : mix (b, c, (v - 0.5f) * 2);
    }

    // voce 447 A2: nero e scala di Tono/Contrasto (voce 67), calcolati una volta per colonna o per immagine e non per
    // pixel (std::pow a ogni pixel). Stessi float di prima, quindi stessi colori
    struct ColourScale
    {
      float offset, scale;
      int palette;
      ColourScale (int tone, int contrast, int pal)
        : offset {3.f - (tone - 50) * 0.3f}, scale {22.f * std::pow (2.f, (50 - contrast) / 25.f)}, palette {pal} {}
      QRgb operator () (float rel) const {return colour ((rel - offset) / scale, palette);}
    };

    // IC8TEM-Claude (10/12, voce 160, IC8TEM: «una nuova ottimizzazione delle risorse cpu e ram»): le colonne di
    // pingSegments si calcolano una volta sola, quando arrivano i campioni. Prima runLive, updateSegs, runAuto e
    // accountPeriod rifacevano la FFT di tutto il periodo (circa 3000 colonne) piu' volte al secondo: 17-21% della CPU
    // in MSK144 nella misura del 10/12 e blocchi della finestra da 150-500 ms a fine periodo sui PC vecchi.
    // Stessa funzione della libreria (pingColumn): segmenti identici bit per bit (test_nbm_ping_columns)
    void ensureColumns (PingPeriod & p)
    {
      int const want = pingColumnCount (p.samples.size ());
      int const have = p.pingCols.size ();
      if (have > want) p.pingCols = QVector<PingColumn> {};   // campioni ricominciati: si riparte da zero
      if (p.pingCols.size () == want) return;
      if (p.pingCols.capacity () < want)   // tutto il periodo in una volta: niente riallocazioni mentre cresce
        p.pingCols.reserve (std::max (want, pingColumnCount (int (p.trPeriod * 12000))));
      for (int k = p.pingCols.size (); k < want; ++k) p.pingCols.append (pingColumn (p.samples.constData () + k * kPingColumnHop));
    }

    std::vector<PingSegment> periodSegments (PingPeriod & p, double minDb)
    {
      ensureColumns (p);
      return pingSegmentsFromColumns (p.pingCols.constData (), p.pingCols.size (), minDb);
    }
  }

  void PingPeriod::clear ()
  {
    samples.clear ();
    waterfall = QImage {};
    power.clear ();
    rel.clear ();
    columns = 0;
    decodes.clear ();
    noiseDb = 0.f;
    segs.clear ();
    segColumns = -1;
    // voce 160: assegnazione e non clear (): dopo previous_ = current_ i dati sono condivisi e clear () li copierebbe
    pingCols = QVector<PingColumn> {};
    // IC8TEM-Claude (11/12, voce 160, revisione): le zone della rete N1 restavano del periodo prima: con «Auto» il pannello
    // del periodo nuovo le mostrava finche' runAuto di fine periodo non le rifaceva
    autoZones = QList<Auto> {};
  }

  // ---------------------------------------------------------------- riga a una linea che si accorcia con «…»
  // IC8TEM-Claude (17/12, voce 464, IC8TEM: «rimpicciolire questa schermata almeno del 33% mantenendo inalterata la
  // grandezza delle scritte»): la frase «clic sinistro: finestra stretta · clic destro: finestra doppia» sotto il titolo
  // di ciascuna cascata chiedeva circa 330 px e con altri 230 del titolo fissava la finestra a oltre 600 px di larghezza.
  // Ora, se non c'e' posto, si accorcia con «…» e la frase intera sta nel fumetto; il carattere resta quello del tema.
  // Pezzi colorati (verde = finestra stretta, azzurro = doppia) come prima, disegnati qui perche' il testo ricco non si
  // puo' accorciare. Larghezza minima: tre «…».
  class ElidedLabel final : public QLabel
  {
  public:
    struct Seg {QString text; QColor colour;};   // colore non valido = quello del testo del tema
    ElidedLabel (QList<Seg> segs, QWidget * parent)
      : QLabel {parent}
      , segs_ {std::move (segs)}
    {
      setSizePolicy (QSizePolicy::Preferred, QSizePolicy::Fixed);
      setAccessibleName (fullText ());
    }
    QString fullText () const
    {
      QString s;
      for (auto const& g : segs_) s += g.text;
      return s;
    }
    QSize sizeHint () const override
    {
      return {fontMetrics ().horizontalAdvance (fullText ()) + 2, fontMetrics ().height () + 2};
    }
    QSize minimumSizeHint () const override
    {
      return {fontMetrics ().horizontalAdvance (QChar {0x2026}) * 3, fontMetrics ().height () + 2};
    }
    bool elided () const {return fontMetrics ().horizontalAdvance (fullText ()) + 2 > width ();}

  protected:
    bool event (QEvent * e) override
    {
      if (e->type () == QEvent::ToolTip)
        {
          if (elided ()) QToolTip::showText (static_cast<QHelpEvent *> (e)->globalPos (), fullText (), this);
          else QToolTip::hideText ();
          return true;
        }
      return QLabel::event (e);
    }
    void paintEvent (QPaintEvent *) override
    {
      QPainter p {this};
      auto const fm = fontMetrics ();
      QString const full = fullText ();
      QString const shown = elided () ? fm.elidedText (full, Qt::ElideRight, width ()) : full;
      bool const cut = shown != full;
      int const keep = cut ? std::max (0, int (shown.size ()) - 1) : int (shown.size ());   // senza il «…» finale
      QColor const fore = palette ().color (foregroundRole ());
      int x = 0, used = 0;
      for (auto const& g : segs_)
        {
          if (used >= keep) break;
          QString const part = g.text.left (keep - used);
          p.setPen (g.colour.isValid () ? g.colour : fore);
          p.drawText (QPoint {x, fm.ascent () + 1}, part);
          x += fm.horizontalAdvance (part);
          used += int (part.size ());
        }
      if (cut)
        {
          p.setPen (fore);
          p.drawText (QPoint {x, fm.ascent () + 1}, QString {QChar {0x2026}});
        }
    }

  private:
    QList<Seg> segs_;
  };

  // ---------------------------------------------------------------- pannello (ingrandimento o periodo intero)
  class PingPanel final : public QWidget
  {
  public:
    PingPanel (PingDisplay * owner, bool zoom, bool prev = false)
      : QWidget {owner}
      , owner_ {owner}
      , zoom_ {zoom}
      , prev_ {prev}
    {
      // IC8TEM-Claude (17/12, voce 464, IC8TEM: «rimpicciolire questa schermata almeno del 33% mantenendo inalterata la
      // grandezza delle scritte»): era 190 per ciascun pannello, la finestra a parte non scendeva sotto i 620 px di altezza
      setMinimumHeight (pingsize::kPanelMinHeight);
      setMouseTracking (true);
      setCursor (zoom ? Qt::ArrowCursor : Qt::CrossCursor);
      // IC8TEM-Claude (10/12, voce 160): paintEvent riempie sempre tutto il rettangolo: Qt non ridisegna il fondo sotto
      setAttribute (Qt::WA_OpaquePaintEvent);
      setObjectName (zoom ? QStringLiteral ("nbmPingZoom") : prev ? QStringLiteral ("nbmPingPrev") : QStringLiteral ("nbmPingFull"));
    }

    // IC8TEM-Claude (10/12, voce 160, IC8TEM: «una nuova ottimizzazione delle risorse cpu e ram»): il pannello del periodo
    // corrente si ridisegnava tutto a ogni blocco audio (Velocita' 9: circa 7 volte al secondo), testo compreso: nella
    // misura del 10/12 PingPanel::paintEvent era il 37% della CPU di MSK144 a riposo. Quando arrivano colonne nuove si
    // ridisegna solo la loro striscia. Margine in pixel (non in colonne: una colonna e' meno di mezzo pixel) che copre la
    // fine della curva bianca e del riempimento del giro prima e l'arrotondamento della cascata.
    static constexpr int kStripMargin = 3;
    // IC8TEM-Claude (11/12, IZ7NLJ: schermata della 1.9.0 in MSK144, vista MSHV; IC8TEM: «devi togliere tutti gli spazi
    // vuoti»): sotto la cascata la fascia nera della curva bianca prendeva il 42% dell'altezza, quasi tutta vuota (la
    // curva sta in basso, i ping sono righe sottili). Ora la cascata prende il 75% e la fascia della curva il 25%
    static constexpr double kWaterfallShare = 0.75;
    QRect stripRect (int fromCol, int toCol) const
    {
      auto const& per = prev_ ? owner_->previous_ : owner_->shown ();
      double const T = per.trPeriod > 0 ? per.trPeriod : 30.0;
      int const left = pingsize::kPanelLeft, right = width () - pingsize::kPanelRight, wfTop = 20;   // voce 464: margini
      auto X = [&] (double t) {return left + t / T * (right - left);};
      int const x0 = int (std::floor (X ((fromCol - 1) / 100.0))) - kStripMargin;
      int const x1 = int (std::ceil (X (toCol / 100.0))) + kStripMargin;
      return QRect {x0, wfTop, x1 - x0 + 1, height () - wfTop};
    }
    // fascia della curva bianca, su tutta la larghezza: la sua scala dipende dal rumore (aggiornato ogni secondo), la
    // cascata no. 3 pixel sopra per il tratto della curva (largo 1,2) e l'arrotondamento.
    QRect curveRect () const
    {
      int const wfTop = 20, pwTop = wfTop + int ((height () - wfTop) * kWaterfallShare);
      return QRect {0, pwTop - 3, width (), height () - pwTop + 3};
    }

  protected:
    void paintEvent (QPaintEvent * e) override
    {
      QRect const er = e->rect ();
      QPainter p {this};
      p.fillRect (rect (), QColor {0x0c, 0x10, 0x1c});
      auto const& per = prev_ ? owner_->previous_ : owner_->shown ();
      double const T = per.trPeriod > 0 ? per.trPeriod : 30.0;
      double a = 0, b = T;
      if (zoom_)
        {
          if (owner_->selT0_ < 0) {a = 0; b = std::min (3.0, T);}
          else
            {
              double const c = (owner_->selT0_ + owner_->selT1_) / 2, half = std::max (1.5, (owner_->selT1_ - owner_->selT0_) / 2 + 0.6);
              a = std::max (0.0, c - half);
              b = std::min (T, c + half);
            }
        }
      // IC8TEM-Claude (17/12, voce 464, IC8TEM: «rimpicciolire questa schermata almeno del 33% mantenendo inalterata la
      // grandezza delle scritte»): a sinistra c'erano 44 px di fondo scuro senza niente (il «0» della scala sta sul bordo
      // della cascata), ora 14 come a destra: la cascata guadagna 30 px di larghezza
      int const left = pingsize::kPanelLeft, right = width () - pingsize::kPanelRight, axisH = 18, wfTop = axisH + 2;
      int const wfH = int ((height () - wfTop) * kWaterfallShare), pwTop = wfTop + wfH, pwH = height () - pwTop - 4;
      auto X = [&] (double t) {return left + (t - a) / (b - a) * (right - left);};
      // asse dei tempi
      p.setPen (QColor {0xc8, 0xd0, 0xe0});
      QFont f = font ();
      f.setPointSizeF (f.pointSizeF () * 0.85);
      p.setFont (f);
      double const step = (b - a) > 10 ? 1.0 : (b - a) > 4 ? 0.5 : 1.0;
      // IC8TEM-Claude (17/12, voce 464, IC8TEM: «rimpicciolire questa schermata almeno del 33% mantenendo inalterata la
      // grandezza delle scritte»): con la cascata piu' stretta le etichette dei secondi non si rimpiccioliscono, si
      // diradano (ogni 2 o 5 s) invece di sovrapporsi; i trattini restano uno al secondo. L'ingrandimento (nascosto) come prima
      double const labelStep = zoom_ ? 0.0 : pingsize::axisLabelStep (b - a, right - left, QFontMetrics {f}.horizontalAdvance (QString::number (int (std::ceil (b)))));
      for (double t = std::ceil (a / step) * step; t <= b + 1e-6; t += step)
        {
          int const x = int (X (t));
          p.drawLine (x, axisH - 5, x, axisH);
          // voce 160: le scritte fuori dalla zona da ridisegnare non si preparano nemmeno (testo GDI costoso)
          if ((zoom_ || pingsize::axisLabelAt (t, labelStep)) && er.intersects (QRect {x - 40, 0, 80, axisH}))
            p.drawText (QRect {x - 20, 0, 40, axisH - 5}, Qt::AlignCenter, QString::number (t, 'g', 3));
        }
      QRect const wf {left, wfTop, right - left, wfH};
      p.fillRect (wf, QColor::fromRgb (colour (0.f, owner_->palette_)));   // voce MSHV 234: fondo della tavolozza scelta
      if (per.columns > 0 && !per.waterfall.isNull ())
        {
          int const c0 = std::max (0, int (a * 100)), c1 = std::min (per.columns, int (b * 100));
          // voce 160: l'immagine si disegna sempre per tutto l'intervallo, anche le colonne non ancora arrivate (gia' del
          // colore del fondo): la scala resta la stessa a ogni giro e i pixel gia' disegnati non cambiano, cosi' la striscia
          // nuova combacia con il resto
          int const c1img = std::min (per.waterfall.width (), int (b * 100));
          if (c1 > c0 && c1img > c0)
            {
              // voce 67: righe della banda scelta (Inizio, Banda); di serie 0-3000 Hz come prima
              double const binHz = 12000.0 / PingDisplay::kFft;
              int const rows = per.waterfall.height ();
              int const lo = std::max (0, std::min (rows - 1, int (owner_->startHz_ / binHz)));
              int const hi = std::max (lo + 1, std::min (rows, int (std::ceil ((owner_->startHz_ + owner_->bandHz_) / binHz))));
              // voce 160: ingrandimento «al pixel piu' vicino» fatto qui: ogni pixel del dispositivo prende la colonna e la
              // riga sorgente dalla sua sola posizione. drawImage scalato e ritagliato a una striscia partiva dal bordo del
              // ritaglio e sbagliava di una colonna l'1-2% dei pixel rispetto al disegno completo (test_nbm_ping_display).
              // Si fa per ciascun rettangolo della zona da ridisegnare (striscia nuova e fascia della curva).
              double const dpr = devicePixelRatioF ();
              double const dx0 = X (c0 / 100.0), dx1 = X (c1img / 100.0);
              for (QRect const& rr : e->region ())
                {
                  // 2 pixel in piu' per lato: il ritaglio di Qt in pixel del dispositivo (scala 1,75) arrotonda verso
                  // l'esterno; i pixel in piu' sono uguali a quelli del disegno completo e fuori dal ritaglio non si vedono
                  int const ix0 = std::max (int (std::ceil (dx0 * dpr - 0.5)), int (std::floor (rr.left () * dpr)) - 2);
                  int const ix1 = std::min (int (std::ceil (dx1 * dpr - 0.5)), int (std::ceil ((rr.right () + 1) * dpr)) + 2);
                  int const iy0 = std::max (int (std::ceil (wfTop * dpr - 0.5)), int (std::floor (rr.top () * dpr)) - 2);
                  int const iy1 = std::min (int (std::ceil ((wfTop + wfH) * dpr - 0.5)), int (std::ceil ((rr.bottom () + 1) * dpr)) + 2);
                  if (ix1 <= ix0 || iy1 <= iy0 || dx1 <= dx0) continue;
                  int const nc = c1img - c0, nr = hi - lo;
                  std::vector<int> col (ix1 - ix0);
                  for (int ix = ix0; ix < ix1; ++ix)
                    col[ix - ix0] = c0 + std::min (nc - 1, std::max (0, int (std::floor (((ix + 0.5) / dpr - dx0) / (dx1 - dx0) * nc))));
                  QImage strip {ix1 - ix0, iy1 - iy0, QImage::Format_RGB32};
                  for (int iy = iy0; iy < iy1; ++iy)
                    {
                      int const r = rows - hi + std::min (nr - 1, std::max (0, int (std::floor (((iy + 0.5) / dpr - wfTop) / wfH * nr))));
                      auto const * s = reinterpret_cast<QRgb const *> (per.waterfall.constScanLine (r));
                      auto * d = reinterpret_cast<QRgb *> (strip.scanLine (iy - iy0));
                      for (int i = 0; i < ix1 - ix0; ++i) d[i] = s[col[i]];
                    }
                  // in pixel del dispositivo: la trasformazione 1/dpr annulla la scala HiDPI e Qt copia la striscia pixel per
                  // pixel. Con l'immagine a dpr frazionario (1,5; 1,75) la metteva un pixel prima o la ricampionava.
                  p.save ();
                  p.setWorldTransform (QTransform::fromScale (1.0 / dpr, 1.0 / dpr));
                  p.drawImage (QPoint {ix0, iy0}, strip);
                  p.restore ();
                }
            }
          // curva di potenza
          QRect const pw {left, pwTop, right - left, pwH};
          p.fillRect (pw, Qt::black);
          QPainterPath path;
          QPainterPath fill;
          float const lo = per.noiseDb - 2.f - float (owner_->curveLevelDb_), hi = per.noiseDb + 24.f - float (owner_->curveLevelDb_);
          bool first = true;
          // voce 160: la curva si costruisce solo per le colonne della zona da ridisegnare, piu' un margine: i suoi bordi
          // (estremi del tratto e chiusura del riempimento) restano fuori dalla zona
          int ca = c0, cb = c1;
          if (right > left)
            {
              double const perPx = (b - a) * 100.0 / (right - left);
              ca = std::max (c0, int (std::floor (a * 100 + (er.left () - 2 - left) * perPx)) - 1);
              cb = std::min (c1, int (std::ceil (a * 100 + (er.right () + 3 - left) * perPx)) + 2);
            }
          for (int c = ca; c < cb; ++c)
            {
              double const y = pwTop + pwH - (std::max (lo, std::min (hi, per.power[c])) - lo) / (hi - lo) * (pwH - 4);
              double const x = X (c / 100.0);
              if (first) {path.moveTo (x, y); fill.moveTo (x, pwTop + pwH); first = false;}
              path.lineTo (x, y);
              fill.lineTo (x, y);
            }
          if (!first)
            {
              fill.lineTo (X ((cb - 1) / 100.0), pwTop + pwH);
              fill.closeSubpath ();
              p.fillPath (fill, QColor {0x1e, 0x3a, 0x8a, 200});
              p.setPen (QPen {Qt::white, 1.2});
              p.drawPath (path);
            }
        }
      // IC8TEM-Claude (11/12, voce MSHV 234, come il marcatore RX di MSHV): riga orizzontale verde della frequenza Rx (centro
      // della finestra F Tol) dentro la banda mostrata; si spegne col pulsante «Rx» della colonna a destra. Revisione: niente
      // riga Tx (nei modi MS veloci la TX e' fissa a 1000 Hz, la riga copriva la Rx senza dire nulla); stessa scala delle
      // righe della cascata (lo..hi bin, tagliata a 6000 Hz)
      if (owner_->rxTxLines_ && wfH > 4 && owner_->rxHz_ >= 0)
        {
          double const binHz = 12000.0 / PingDisplay::kFft;
          int const lo = std::max (0, std::min (PingDisplay::kBinsAll - 1, int (owner_->startHz_ / binHz)));
          int const hi = std::max (lo + 1, std::min (PingDisplay::kBinsAll, int (std::ceil ((owner_->startHz_ + owner_->bandHz_) / binHz))));
          double const top = hi * binHz, bottom = lo * binHz;
          int const hz = owner_->rxHz_;
          if (hz >= bottom && hz <= top)
            {
              p.setPen (QPen {QColor {0x3c, 0xd0, 0x6e}, 1, Qt::DashLine});
              int const y = int (wfTop + (top - hz) / (top - bottom) * wfH + 0.5);
              p.drawLine (left, y, right, y);
            }
        }
      // decodifiche: linee rosse tratteggiate e "Dec N"
      for (auto const& d : per.decodes)
        {
          if (d.t < a || d.t > b) continue;
          int const x = int (X (d.t));
          p.setPen (QPen {QColor {0xff, 0x4d, 0x4d}, 1, Qt::DashLine});
          p.drawLine (x, wfTop, x, height () - 4);
          p.setPen (Qt::white);
          QFont bf = f;
          bf.setBold (true);
          p.setFont (bf);
          p.drawText (x + 3, wfTop + 12, QString {"Dec %1"}.arg (d.number));
          p.setFont (f);
        }
      // N1: zone trovate dalla rete (arancio: meteora, viola: aereo)
      for (auto const& z : per.autoZones)
        {
          if (z.t1 < a || z.t0 > b) continue;
          p.setPen (QPen {z.cls == Meteor ? QColor {0xff, 0x9f, 0x1c} : QColor {0xc0, 0x84, 0xfc}, 1, Qt::DotLine});
          p.setBrush (Qt::NoBrush);
          p.drawRect (QRectF {X (z.t0), double (wfTop) + 2, std::max (3.0, X (z.t1) - X (z.t0)), double (wfH) - 4});
          if (!zoom_)
            p.drawText (QPointF {X (z.t0), double (wfTop + wfH - 4)},
                        QString {"%1 %2"}.arg (z.cls == Meteor ? QObject::tr ("met.") : QObject::tr ("air.")).arg (z.p, 0, 'f', 2));
        }
      // finestra scelta: verde = stretta (clic sinistro), azzurra tratteggiata = doppia (clic destro)
      double const s0 = prev_ ? owner_->prevSelT0_ : owner_->selT0_, s1 = prev_ ? owner_->prevSelT1_ : owner_->selT1_;
      bool const sw = prev_ ? owner_->prevSelWide_ : owner_->selWide_;
      if (!zoom_ && s0 >= 0)
        {
          QRectF const r {X (s0), double (wfTop), X (s1) - X (s0), double (height () - wfTop - 3)};
          p.setPen (sw ? QPen {QColor {0xb4, 0xc8, 0xff}, 2, Qt::DashLine} : QPen {QColor {0x3c, 0xd0, 0x6e}, 2});
          p.setBrush (Qt::NoBrush);
          p.drawRect (r);
        }
      // IC8TEM-Claude (9/12, voce 97): periodo escluso dalla ricezione (scelta «RX solo 1o/2o»): si vede, velato di
      // grigio e con la scritta; il clic decodifica lo stesso (richiesta esplicita dell'operatore)
      if (per.columns > 0 && owner_->rxExcluded && owner_->rxExcluded (per.utc))
        {
          p.fillRect (QRect {left, wfTop, right - left, height () - wfTop - 2}, QColor {0x80, 0x80, 0x80, 150});
          QFont bf = p.font ();
          bf.setBold (true);
          bf.setPointSizeF (bf.pointSizeF () * (zoom_ ? 1.1 : 1.4));
          p.setFont (bf);
          p.setPen (QColor {0xff, 0xff, 0xff});
          p.drawText (QRect {left, wfTop, right - left, height () - wfTop - 2}, Qt::AlignCenter,
                      QObject::tr ("RX excluded") + (zoom_ ? QString {} : QString {QLatin1Char ('\n')} + QObject::tr ("click to decode anyway")));
        }
      if (per.columns == 0)
        {
          p.setPen (QColor {0xc8, 0xd0, 0xe0});
          p.drawText (wf, Qt::AlignCenter, prev_ ? QObject::tr ("no previous period yet")
                                                 : QObject::tr ("waiting for audio (MSK144, monitor on)"));
        }
    }

    void mousePressEvent (QMouseEvent * e) override
    {
      if (zoom_) return;
      auto const& per = prev_ ? owner_->previous_ : owner_->shown ();
      if (per.columns == 0) return;
      int const left = pingsize::kPanelLeft, right = width () - pingsize::kPanelRight;   // voce 464: gli stessi margini del disegno
      double const T = per.trPeriod > 0 ? per.trPeriod : 30.0;
      double const t = (e->pos ().x () - left) / double (right - left) * T;
      if (t < 0 || t > T) return;
      bool const wide = e->button () == Qt::RightButton;
      double const half = wide ? 2.4 : 0.6;   // stretta ~1,2 s, doppia ~4,8 s come nel bozzetto
      double const t0 = std::max (0.0, t - half * (wide ? 0.3 : 0.4)), t1 = std::min (T, t + half * (wide ? 1.7 : 1.6));
      if (prev_) owner_->selectPrevious (t0, t1, wide);
      else owner_->select (t0, t1, wide);
    }

  private:
    PingDisplay * owner_;
    bool zoom_;
    bool prev_;
  };

  // ---------------------------------------------------------------- finestra
  PingDisplay::PingDisplay (QWidget * parent, Channel channel)
    : QWidget {parent, Qt::Window}
    , channel_ {channel}
  {
    // IC8TEM-Claude (18/12, voce 491): il secondo display, al primo avvio col gruppo suo, parte dai valori del primo
    if (channel_ == Channel::Second)
      {
        auto const st = nbm::appSettings ();
        st->beginGroup (pingkeys::group (Channel::First));
        auto const first = st->allKeys ();
        st->endGroup ();
        st->beginGroup (pingkeys::group (Channel::Second));
        auto const copy = pingkeys::keysToCopy (first, st->allKeys ());
        st->endGroup ();
        for (auto const& k : copy) st->setValue (pkey (k), st->value (pingkeys::key (Channel::First, k)));
        if (!st->contains (pkey (pingkeys::copiedMarker ())))
          {
            st->setValue (pkey (pingkeys::copiedMarker ()), true);
            LOG_INFO ("Display MS del secondo canale: " << copy.size () << " scelte copiate dal primo display");
          }
      }
    setWindowTitle (tr ("Meteor scatter display"));
    // IC8TEM-Claude (6/12, IC8TEM: «la finestra dei ping, pure con la schermata scura, rimane a sfondo chiaro»):
    // una QWidget finestra non e' QDialog/QMainWindow, il tema la riconosce da questa proprieta'
    setProperty ("nbmWindow", true);
    // IC8TEM-Claude (6/12, tema scuro): finestra a se' (QWidget, non QDialog): senza nome e fondo con stile
    // restava grigio chiaro di sistema con le scritte chiare del tema scuro (illeggibili); ora prende @back@
    setObjectName ("nbmPingDisplay");
    setAttribute (Qt::WA_StyledBackground);
    // IC8TEM-Claude (17/12, voce 464, richiesta della sessione generale: «se l'operatore la stringe o la allarga, riparte
    // dalla sua misura»): la misura e la posizione della finestra a parte si salvano mezzo secondo dopo l'ultimo spostamento
    // o ridimensionamento fatto dall'operatore (persistGeometry, scritta dalla finestra principale), alla chiusura e all'uscita
    geomTimer_ = new QTimer {this};
    geomTimer_->setSingleShot (true);
    geomTimer_->setInterval (500);
    connect (geomTimer_, &QTimer::timeout, this, &PingDisplay::flushGeometry);
    // IC8TEM-Claude (17/12, voce 464, IC8TEM: «rimpicciolire questa schermata almeno del 33% mantenendo inalterata la
    // grandezza delle scritte»): partenza 820x570 invece di 1240x880 (-34% e -35%) e margini e spazi piu' stretti (8 -> 4 px,
    // bordo 6x4); chi ha una misura salvata (NBM/PingDisplayGeometry) la tiene: la rimette la finestra principale
    resize (pingsize::kDefaultWidth, pingsize::kDefaultHeight);
    auto * v = new QVBoxLayout {this};
    v->setSpacing (4);
    v->setContentsMargins (6, 4, 6, 4);
    v_ = v;
    // la riga in alto (titolo, modi, pulizie, periodo, finestra principale) sta in un widget: nella disposizione MSHV
    // (voce 67) si nasconde tutta insieme
    head_ = new QWidget {this};
    // IC8TEM-Claude (17/12, voce 464, IC8TEM: «rimpicciolire questa schermata almeno del 33% mantenendo inalterata la
    // grandezza delle scritte»): la riga era un'unica fila di titolo, 6 modi, nota, ZAP, NB2, Auto, Periodo precedente e
    // Finestra principale (circa 1450 px: la finestra non scendeva sotto). Ora va a capo quando la finestra e' stretta
    // (stessa FlowLayout della fascia dei modi); i caratteri sono gli stessi
    auto * head = new nbm::FlowLayout {head_, 6, 4};
    head->setContentsMargins (0, 0, 0, 0);
    auto * title = new QLabel {tr ("Meteor scatter display"), this};
    title->setObjectName ("nbmCardTitle");
    head->addWidget (title);
    for (auto const m : {"MSK144", "MSKMS", "FSK441", "JTMS", "ISCAT", "JT6M"})
      {
        // IC8TEM-Claude (11/12, IZ7NLJ, revisione): tutti i pulsanti premibili del display MS sono BoldToggle (il tema li
        // mette in grassetto da premuti: NbmBoldToggle.hpp)
        auto * b = new BoldToggle {m, this};
        b->setObjectName (QString {"nbmPingMode_"} + m);
        b->setCheckable (true);
        b->setChecked (QString {m} == "MSK144");
        b->setAutoExclusive (true);
        bool const mshv = QString {m} != "MSK144";
        if (mshv) b->setToolTip (tr ("Reception and transmission with the MSHV decoder and generator (LZ2HV); the radio stays on the MSK144 frequency settings"));
        connect (b, &QPushButton::toggled, this, [this, m] (bool on) {
            if (!on) return;
            msMode_ = QString {m} == "ISCAT" ? QString {"ISCAT-B"} : QString {m};
            if (modeLab_) modeLab_->setText (msMode_);
            updateFskBox ();
            updateMskAlso ();
            Q_EMIT msModeChanged (msMode_);
          });
        // IC8TEM-Claude (6/12): pillole dei modi con i colori del tema (come la striscia dei modi), non piu' blu fisso
        b->setProperty ("nbmPill", true);
        head->addWidget (b);
      }
    auto * note = new QLabel {tr ("same view for all MS modes, as in MSHV"), this};
    note->setObjectName ("nbmMuted");
    head->addWidget (note);
    head->addStretch (1);
    zap_ = new QCheckBox {tr ("ZAP carriers"), this};
    zap_->setToolTip (tr ("Fixed carriers (birdies, spurs) inside the audio band are found from the average spectrum "
                          "and removed with narrow notches before the decoder (MSK144)."));
    nb_ = new QCheckBox {tr ("NB2 (spares the pings)"), this};
    nb_->setToolTip (tr ("Only short impulses (up to about 8 ms) far above the noise are blanked; "
                         "a longer rise like a ping is left untouched (MSK144)."));
    for (auto * c : {zap_, nb_})
      {
        head->addWidget (c);
        connect (c, &QCheckBox::toggled, this, [this] {Q_EMIT cleaningChanged (zap_->isChecked (), nb_->isChecked ());});
      }
    auto_ = new QCheckBox {tr ("Auto (neural network)"), this};
    auto_->setToolTip (tr ("N1: at the end of each period a small neural network finds meteor and aircraft pings "
                           "(not sparks or carriers) and decodes those areas by itself, as with a left click."));
    head->addWidget (auto_);
    // voce 908: ping non letti; lo stesso pulsante c'e' nella riga sotto il display (disposizione MSHV)
    auto lostButton = [this] {
        auto * b = new QPushButton {this};
        auto * menu = new QMenu {b};
        menu->setToolTipsVisible (true);
        connect (menu, &QMenu::aboutToShow, this, [this, menu] {fillLostMenu (menu);});
        b->setMenu (menu);
        b->setToolTip (tr ("The last %1 pings that no decoder has read, with their audio: choose one to read it again with the "
                           "mode and the settings of now. The answer appears in Band Activity and here; it never moves the sequence.").arg (kLostMax));
        return b;
      };
    if (channel_ == Channel::First)
      {
        lostHead_ = lostButton ();
        lostHead_->setObjectName ("nbmPingLost");
        head->addWidget (lostHead_);
        lostRow_ = lostButton ();
        lostRow_->setObjectName ("nbmPingLostRow");
        refreshLost ();
      }
    connect (auto_, &QCheckBox::toggled, this, [this] (bool on) {
        if (decodeAll_ && decodeAll_->isChecked () != on) {QSignalBlocker b {decodeAll_}; decodeAll_->setChecked (on);}
        Q_EMIT autoChanged (on);
      });
    periodBtn_ = new BoldToggle {tr ("Previous period"), this};
    periodBtn_->setCheckable (true);
    connect (periodBtn_, &QPushButton::toggled, this, [this] (bool on) {
        showPrevious_ = on;
        stripCols_ = -1;   // voce 160
        selT0_ = selT1_ = -1;
        refreshList ();
        update ();
      });
    head->addTrailing (periodBtn_);   // voce 464: i due pulsanti restano a destra come prima
    auto * mainBtn = new QPushButton {tr ("Main window"), this};
    connect (mainBtn, &QPushButton::clicked, this, &PingDisplay::mainWindowRequested);
    head->addTrailing (mainBtn);
    v->addWidget (head_);

    // pannelli del periodo intero e del precedente; a destra (solo nella disposizione MSHV) Tono/Contrasto, 2D/1D, D1/D2
    auto * display = new QWidget {this};
    display_ = display;
    auto * dh = new QHBoxLayout {display};
    dh->setContentsMargins (0, 0, 0, 0);
    dh->setSpacing (6);
    auto * panels = new QWidget {display};
    panelsW_ = panels;
    auto * pv = new QVBoxLayout {panels};
    pv->setContentsMargins (0, 0, 0, 0);
    pv->setSpacing (v->spacing ());
    auto section = [this, pv] (QLabel *& titleOut, QList<ElidedLabel::Seg> const& right) {
        auto * row = new QWidget {this};
        auto * h = new QHBoxLayout {row};
        h->setContentsMargins (0, 0, 0, 0);
        titleOut = new QLabel {row};
        titleOut->setTextFormat (Qt::RichText);
        h->addWidget (titleOut);
        h->addStretch (1);
        auto * r = new ElidedLabel {right, row};   // voce 464: se non c'e' posto si accorcia con «…» e ha il fumetto
        r->setObjectName ("nbmMuted");
        h->addWidget (r);
        pv->addWidget (row);
        return row;
      };
    // IC8TEM-Claude (8/12, IC8TEM: «lo spettrogramma del ping selezionato non lo voglio vedere»): l'ingrandimento resta
    // come oggetto (titolo e aggiornamenti) ma non si mostra; al suo posto il livello della riga bianca
    zoomTitle_ = new QLabel {this};
    zoomTitle_->hide ();
    zoom_ = new PingPanel {this, true};
    zoom_->hide ();
    {
      levelW_ = new QWidget {this};
      auto * lv = new QHBoxLayout {levelW_};
      lv->setContentsMargins (0, 0, 0, 0);
      auto * ll = new QLabel {QString {"<b>%1</b>"}.arg (tr ("White line level")), levelW_};
      ll->setToolTip (tr ("Raises or lowers only the drawing of the white power curve; decoding does not change. The «0 dB» button resets it."));
      lv->addWidget (ll);
      auto * sl = new QSlider {Qt::Horizontal, levelW_};
      sl->setRange (-20, 20);
      sl->setPageStep (2);
      sl->setFixedWidth (260);
      sl->setToolTip (ll->toolTip ());
      sl->setObjectName ("nbmPingCurveLevel");
      curveLevelDb_ = nbm::appSettings ()->value (pkey ("CurveLevelDb"), 0).toInt ();
      sl->setValue (int (curveLevelDb_));
      auto * val = new QLabel {levelW_};
      val->setMinimumWidth (54);
      connect (sl, &QSlider::sliderReleased, this, [this, sl] {nbm::appSettings ()->setValue (pkey ("CurveLevelDb"), sl->value ());});
      levelLabel_ = ll;
      levelSlider_ = sl;
      levelVal_ = val;
      connect (sl, &QSlider::valueChanged, this, [this, sl] (int db) {
          curveLevelDb_ = db;
          showLevel (db);
          // voce 461 (secondo giro): trascinando non si riscrive l'.ini a ogni passo, si salva al rilascio
          if (!sl->isSliderDown ()) nbm::appSettings ()->setValue (pkey ("CurveLevelDb"), db);
          if (full_) full_->update ();
          if (prev_) prev_->update ();
        });
      auto * zero = new QPushButton {QStringLiteral ("0 dB"), levelW_};
      zero->setToolTip (tr ("Back to 0 dB"));
      connect (zero, &QPushButton::clicked, sl, [sl] {sl->setValue (0);});
      levelZero_ = zero;
      showLevel (sl->value ());
      lv->addWidget (sl);
      lv->addWidget (val);
      lv->addWidget (zero);
      lv->addStretch (1);
      v->addWidget (levelW_);
    }
    // verde = finestra stretta (clic sinistro), azzurro = doppia (clic destro)
    QList<ElidedLabel::Seg> const clickHint {{QStringLiteral ("▭ ") + tr ("left click: narrow window"), QColor {0x3c, 0xd0, 0x6e}},
                                             {QStringLiteral (" · "), QColor {}},
                                             {QStringLiteral ("⬚ ") + tr ("right click: double window"), QColor {0x7f, 0x9c, 0xf5}}};
    fullRow_ = section (fullTitle_, clickHint);
    full_ = new PingPanel {this, false};
    pv->addWidget (full_, 1);
    // IC8TEM-Claude (7/12, IC8TEM: «oltre al periodo corrente anche lo spettrogramma del periodo precedente, cosi' posso
    // verificare pure sul periodo precedente se ci siano delle decodifiche»): sempre visibile, clic come sopra
    prevRow_ = section (prevTitle_, clickHint);
    prev_ = new PingPanel {this, false, true};
    pv->addWidget (prev_, 1);
    dh->addWidget (panels, 1);

    // ---- voce 67: colonna a destra del display (come «TUNE DISP» di MSHV)
    {
      auto const st = nbm::appSettings ();   // voce 461: QSettings {} non salvava niente
      tone_ = qBound (0, st->value (pkey ("Tone"), 50).toInt (), 100);
      contrast_ = qBound (0, st->value (pkey ("Contrast"), 50).toInt (), 100);
      startHz_ = qBound (0, st->value (pkey ("StartHz"), 0).toInt (), 3000);
      bandHz_ = qBound (2000, st->value (pkey ("BandHz"), 3000).toInt (), 5000);
      speed_ = qBound (1, st->value (pkey ("Speed"), 9).toInt (), 9);
      liveOn_ = st->value (pkey ("Live"), true).toBool ();
      side_ = new QWidget {display};
      side_->setObjectName ("nbmPingSide");
      side_->setAttribute (Qt::WA_StyledBackground);
      side_->setFixedWidth (86);   // IC8TEM-Claude (9/12, voce 95): era 112, colonna quasi vuota (foto di IC8FAX)
      auto * sv = new QVBoxLayout {side_};
      sv->setContentsMargins (3, 4, 3, 4);
      sv->setSpacing (4);
      auto * tl = new QLabel {tr ("Tone · Contrast"), side_};
      tl->setObjectName ("nbmMuted");
      tl->setAlignment (Qt::AlignCenter);
      tl->setWordWrap (true);   // voce 95: «Tono · Contrasto» su due righe nella colonna stretta
      sv->addWidget (tl);
      auto * sliders = new QHBoxLayout;
      sliders->setSpacing (8);
      auto slider = [this, sliders] (int value, QString const& tip, QString const& key, int * target) {
          auto * s = new QSlider {Qt::Vertical, side_};
          s->setRange (0, 100);
          s->setValue (value);
          s->setToolTip (tip);
          s->setMinimumHeight (24);   // voce 406: la colonna si abbassa sulle finestre basse (voce 819: 40 copriva i pulsanti sotto)
          connect (s, &QSlider::valueChanged, this, [this, s, key, target] (int x) {
              *target = x;
              // voce 461 (secondo giro): trascinando non si riscrive l'.ini a ogni passo, si salva al rilascio
              if (!s->isSliderDown ()) nbm::appSettings ()->setValue (key, x);
              rebuildImage (current_);
              rebuildImage (previous_);
              full_->update ();
              prev_->update ();
            });
          connect (s, &QSlider::sliderReleased, this, [s, key] {nbm::appSettings ()->setValue (key, s->value ());});
          sliders->addWidget (s, 0, Qt::AlignHCenter);
          return s;
        };
      slider (tone_, tr ("Tone: brighter or darker waterfall (drawing only, decoding does not change)"),
              pkey ("Tone"), &tone_);
      slider (contrast_, tr ("Contrast: how quickly weak signals turn yellow (drawing only, decoding does not change)"),
              pkey ("Contrast"), &contrast_);
      sv->addLayout (sliders, 1);
      auto pair = [this, sv] (QString const& a, QString const& b, QPushButton *& outA, QPushButton *& outB) {
          auto * h = new QHBoxLayout;
          h->setSpacing (4);
          outA = new BoldToggle {a, side_};
          outB = new BoldToggle {b, side_};
          for (auto * x : {outA, outB})
            {
              x->setCheckable (true);
              x->setAutoExclusive (true);
              x->setObjectName ("nbmPingSideBtn");
              x->setMinimumWidth (36);
              h->addWidget (x);
            }
          sv->addLayout (h);
        };
      pair (QStringLiteral ("2D"), QStringLiteral ("1D"), b2D_, b1D_);
      pair (QStringLiteral ("D1"), QStringLiteral ("D2"), bD1_, bD2_);
      b2D_->setToolTip (tr ("2D: current period and previous period one under the other"));
      b1D_->setToolTip (tr ("1D: one display only, twice as tall (D1 or D2)"));
      bD1_->setToolTip (tr ("D1: with one display, show the current period"));
      bD2_->setToolTip (tr ("D2: with one display, show the previous period"));
      bool const one = st->value (pkey ("OneDisplay"), false).toBool ();
      bool const second = st->value (pkey ("SecondDisplay"), false).toBool ();
      (one ? b1D_ : b2D_)->setChecked (true);
      (second ? bD2_ : bD1_)->setChecked (true);
      for (auto * x : {b2D_, b1D_, bD1_, bD2_})
        connect (x, &QPushButton::toggled, this, [this] (bool on) {
            if (!on) return;
            auto const st = nbm::appSettings ();   // una scrittura per le due chiavi
            st->setValue (pkey ("OneDisplay"), b1D_->isChecked ());
            st->setValue (pkey ("SecondDisplay"), bD2_->isChecked ());
            applyPanels ();
          });
      // IC8TEM-Claude (11/12, voce MSHV 234, come «Palette» e i marcatori RX/TX di MSHV): tavolozza del display e righe della
      // frequenza Rx/Tx (solo disegno)
      palette_ = qBound (0, st->value (pkey ("Palette"), 0).toInt (), 2);
      rxTxLines_ = st->value (pkey ("RxTxLines"), true).toBool ();
      {
        auto * pal = new QComboBox {side_};
        pal->setObjectName ("nbmPingPalette");
        pal->addItems ({tr ("Blue"), tr ("Grey"), tr ("Classic")});
        pal->setCurrentIndex (palette_);
        pal->setToolTip (tr ("Colours of the meteor scatter display (drawing only, decoding does not change)"));
        connect (pal, QOverload<int>::of (&QComboBox::currentIndexChanged), this, [this] (int i) {
            palette_ = qBound (0, i, 2);
            nbm::appSettings ()->setValue (pkey ("Palette"), palette_);
            rebuildImage (current_);
            rebuildImage (previous_);
            full_->update ();
            prev_->update ();
            if (zoom_) zoom_->update ();
          });
        sv->addWidget (pal);
        auto * lines = new BoldToggle {tr ("Rx"), side_};
        lines->setObjectName ("nbmPingSideBtn");
        lines->setCheckable (true);
        lines->setChecked (rxTxLines_);
        lines->setToolTip (tr ("Green line of the Rx audio frequency (centre of the F Tol window) on the display"));
        connect (lines, &QPushButton::toggled, this, [this] (bool on) {
            rxTxLines_ = on;
            nbm::appSettings ()->setValue (pkey ("RxTxLines"), on);
            full_->update ();
            prev_->update ();
          });
        sv->addWidget (lines);
      }
      side_->setStyleSheet (QStringLiteral ("QPushButton#nbmPingSideBtn {padding: 2px 4px;}"
                                            "QPushButton#nbmPingSideBtn:checked {background: #1f7a2e; color: #e9ffe9; border: 1px solid #2fa443;}"));
      side_->hide ();
      dh->addWidget (side_, 0);
    }
    v->addWidget (display, 1);

    auto * lh = new QHBoxLayout;
    auto * lt = new QLabel {QString {"<b>%1</b>"}.arg (tr ("Ping decodes")), this};
    lh->addWidget (lt);
    lh->addStretch (1);
    auto * cols = new QLabel {tr ("Dec · UTC · t (s) · dB · ms · DF · Message"), this};
    cols->setObjectName ("nbmMuted");
    lh->addWidget (cols);
    v->addLayout (lh);
    // IC8TEM-Claude (6/12, voce 9d): elenco di tutti i ping del periodo, decodificati e no. Doppio clic = decodifica
    // la zona (finestra stretta), tasto destro = finestra stretta o doppia; sulle righe decodificate il doppio
    // clic ingrandisce il ping
    list_ = new QListWidget {this};
    list_->setFont (QFontDatabase::systemFont (QFontDatabase::FixedFont));
    list_->setMaximumHeight (150);
    list_->setToolTip (tr ("Double click: decode this ping (narrow window) · right click: narrow or double window"));
    list_->setContextMenuPolicy (Qt::CustomContextMenu);
    connect (list_, &QListWidget::itemDoubleClicked, this, [this] (QListWidgetItem * it) {listPick (it, false, false);});
    connect (list_, &QWidget::customContextMenuRequested, this, [this] (QPoint const& pos) {
        auto * it = list_->itemAt (pos);
        if (!it || it->data (Qt::UserRole).isNull ()) return;
        QMenu m {this};
        auto * narrow = nbm::named (m.addAction (tr ("Decode this ping (narrow window)")), "nbmActPingNarrow");
        auto * wide = nbm::named (m.addAction (tr ("Decode this ping (double window)")), "nbmActPingWide");
        auto * chosen = m.exec (list_->viewport ()->mapToGlobal (pos));
        if (chosen == narrow) listPick (it, false, true);
        else if (chosen == wide) listPick (it, true, true);
      });
    v->addWidget (list_);
    // IC8TEM-Claude (8/12, IC8TEM: «il pannello decodifiche dei ping non mi serve più»): titolo ed elenco nascosti (l'elenco
    // resta come oggetto: lo usano la decodifica automatica e i conteggi); resta la riga della statistica di sessione
    lt->hide ();
    cols->hide ();
    list_->hide ();
    stats_ = new QLabel {this};
    stats_->setObjectName ("nbmMuted");
    stats_->setWordWrap (true);
    v->addWidget (stats_);

    // ---- voce 67: riga sotto il display (Velocita', Inizio, Banda, Salva 1/2; il livello della riga bianca, ZAP e NB2
    // ci entrano nella disposizione MSHV)
    {
      controls_ = new QWidget {this};
      controls_->setObjectName ("nbmPingControls");
      auto * h = new QHBoxLayout {controls_};
      h->setContentsMargins (0, 0, 0, 0);
      h->setSpacing (6);
      controlsL_ = h;
      auto spin = [this, h] (QString const& label, int lo, int hi, int step, int value, QString const& suffix, QString const& tip) {
          auto * l = new QLabel {label, controls_};
          l->setObjectName ("nbmMuted");
          h->addWidget (l);
          if (!speedLab_) speedLab_ = l;   // il primo e' «Velocita'» (fitControls)
          auto * s = new QSpinBox {controls_};
          s->setRange (lo, hi);
          s->setSingleStep (step);
          s->setValue (value);
          s->setSuffix (suffix);
          s->setToolTip (tip);
          l->setToolTip (tip);
          h->addWidget (s);
          return s;
        };
      auto * speed = spin (tr ("Speed"), 1, 9, 1, speed_, QString {},
                           tr ("How often the display is redrawn while the period comes in: 9 = at every audio block, 1 = slowest (less CPU)"));
      connect (speed, QOverload<int>::of (&QSpinBox::valueChanged), this, [this] (int x) {
          speed_ = x;
          nbm::appSettings ()->setValue (pkey ("Speed"), x);
        });
      auto * start = spin (tr ("Start"), 0, 3000, 100, startHz_, QStringLiteral (" Hz"),
                           tr ("Lowest audio frequency shown on the display"));
      auto * band = spin (tr ("Width"), 2000, 5000, 100, bandHz_, QStringLiteral (" Hz"),
                          tr ("Audio bandwidth shown on the display (up to 6000 Hz in all)"));
      connect (start, QOverload<int>::of (&QSpinBox::valueChanged), this, [this] (int x) {
          startHz_ = x;
          nbm::appSettings ()->setValue (pkey ("StartHz"), x);
          full_->update ();
          prev_->update ();
        });
      connect (band, QOverload<int>::of (&QSpinBox::valueChanged), this, [this] (int x) {
          bandHz_ = x;
          nbm::appSettings ()->setValue (pkey ("BandHz"), x);
          full_->update ();
          prev_->update ();
        });
      save1_ = new QPushButton {tr ("Save 1"), controls_};
      save1_->setToolTip (tr ("Save the current period (display 1) as a WAV file in the Save folder"));
      save2_ = new QPushButton {tr ("Save 2"), controls_};
      save2_->setToolTip (tr ("Save the previous period (display 2) as a WAV file in the Save folder"));
      connect (save1_, &QPushButton::clicked, this, [this] {savePeriod (current_, save1_);});
      connect (save2_, &QPushButton::clicked, this, [this] {savePeriod (previous_, save2_);});
      h->addWidget (save1_);
      h->addWidget (save2_);
      if (lostRow_) h->addWidget (lostRow_);   // voce 908
      h->addSpacing (8);
      h->addStretch (1);   // il livello della riga bianca, ZAP e NB2 entrano prima di qui (setEmbedded)
      controls_->hide ();
      controls_->installEventFilter (this);
      v->addWidget (controls_);
    }
    // ---- voce 67: riga del modo (come MSHV: modo, Decodifica tutto, Tempo reale, testo TX, livello)
    {
      status_ = new QWidget {this};
      status_->setObjectName ("nbmPingStatus");
      auto * h = new QHBoxLayout {status_};
      h->setContentsMargins (0, 0, 0, 0);
      h->setSpacing (8);
      modeLab_ = new QLabel {msMode_, status_};
      modeLab_->setObjectName ("nbmPingModeBox");
      modeLab_->setToolTip (tr ("Meteor scatter mode in reception (choose it with the mode pills)"));
      h->addWidget (modeLab_);
      // IC8TEM-Claude (10/12, voce 110, IC8TEM: «Soglia di rilevamento dei ping bassa», «anche il testo parziale»)
      fskBox_ = new QWidget {status_};
      {
        auto * fh = new QHBoxLayout {fskBox_};
        fh->setContentsMargins (0, 0, 0, 0);
        fh->setSpacing (4);
        auto * l = new QLabel {tr ("Threshold"), fskBox_};
        fskThresholdLab_ = l;
        l->setObjectName ("nbmMuted");
        fskThreshold_ = new QSpinBox {fskBox_};
        fskThreshold_->setObjectName ("nbmFskThreshold");
        fskThreshold_->setRange (nbm::fsk441rx::kThresholdAuto, nbm::fsk441rx::kThresholdMax);
        fskThreshold_->setSpecialValueText (tr ("Auto", "FSK441 threshold following the noise"));   // voce 906: sotto -2 dB
        fskThreshold_->setValue (nbm::fsk441rx::kThresholdDefault);
        fskThreshold_->setSuffix (QStringLiteral (" dB"));
        auto const tip = tr ("FSK441: minimum ping strength above the noise for decoding (MSHV «S dB»: MSHV uses +1 dB, NBMODES -1 dB). "
                             "Lower it (down to -2 dB) for weak pings: more pings are decoded, and also more false lines "
                             "(shown grey with ? or ⚠, they do not drive the auto-sequence). Raise it if noise gives too many lines. "
                             "Auto (below -2 dB): -1 dB with steady noise, higher by itself in the periods when the noise goes up and down");
        fskThreshold_->setToolTip (tip);
        l->setToolTip (tip);
        fskPartial_ = new BoldToggle {tr ("Partial"), fskBox_};
        fskPartial_->setObjectName ("nbmPingToggle");
        fskPartial_->setCheckable (true);
        fskPartial_->setChecked (true);
        fskPartial_->setToolTip (tr ("FSK441: short pings (up to 120 ms) also show the piece of message they carry, "
                                     "instead of being discarded"));
        fh->addWidget (l);
        fh->addWidget (fskThreshold_);
        fh->addWidget (fskPartial_);
        auto const changed = [this] {Q_EMIT fskRxChanged (fskThreshold_->value (), fskPartial_->isChecked ());};
        connect (fskThreshold_, QOverload<int>::of (&QSpinBox::valueChanged), this, changed);
        connect (fskPartial_, &QPushButton::toggled, this, changed);
        // IC8TEM-Claude (11/12, voce 210, IC8TEM: «magari questo motore lo chiami in altro modo mettendo una lettera nelle
        // parentesi»): secondo motore FSK441 accanto a quello di MSHV; le righe trovate solo da lui portano «(N)».
        // Solo FSK441; acceso di serie dalla voce 898 (30/12)
        // 11/12, IC8TEM: «mettimi un tickbox per secondo decoder opzionale per FSK441»: casella (non piu' il pulsante
        // «N»), stessa chiave della casella in Impostazioni › Generale (NBM/Fsk441MotoreN)
        fskEngineN_ = new QCheckBox {tr ("2nd decoder (N)"), fskBox_};
        fskEngineN_->setObjectName ("nbmFskEngineN");
        fskEngineN_->setChecked (false);
        fskEngineN_->setToolTip (tr ("Second FSK441 decoder (N), on by default. It runs after MSHV on the same audio and looks for pings on the 4 tones only, with the noise of the quietest second of the period; wideband clicks are discarded. CPU: about 20 ms per 30 s period on a recent PC, a few times more on an old one. Lines found only by it are marked (N): they are shown and logged. They advance the auto-sequence only when the line is a whole message from the DX to you, with both callsigns right."));
        fh->addWidget (fskEngineN_);
        connect (fskEngineN_, &QCheckBox::toggled, this, [this] (bool on) {Q_EMIT fskEngineNChanged (on);});
        // IC8TEM-Claude (11/12, voce 178, proposta 8, IC8TEM: «Sked: 1st/2nd fissati per tutto lo sked; fine sked a tempo»)
        skedBtn_ = new BoldToggle {tr ("Sked"), fskBox_};
        skedBtn_->setObjectName ("nbmPingToggle");
        skedBtn_->setCheckable (true);
        skedBtn_->setMinimumWidth (QFontMetrics {skedBtn_->font ()}.horizontalAdvance (tr ("Sked %1'").arg (240)) + 24);
        skedBtn_->setToolTip (tr ("Sked: the Tx period (1st/2nd) stays the one chosen now for the whole sked, and after the "
                                  "minutes on the right the sked ends by itself with Tx disabled. The give-up of random "
                                  "QSOs does not apply during a sked"));
        skedMin_ = new QSpinBox {fskBox_};
        skedMin_->setRange (5, 240);
        skedMin_->setSingleStep (5);
        skedMin_->setValue (60);
        skedMin_->setSuffix (QStringLiteral (" min"));
        skedMin_->setToolTip (tr ("Length of the sked: Tx is disabled when it ends"));
        fh->addWidget (skedBtn_);
        fh->addWidget (skedMin_);
        connect (skedBtn_, &QPushButton::toggled, this, [this] (bool on) {Q_EMIT skedChanged (on, skedMin_->value ());});
        // IC8TEM-Claude (11/12, voce 210, IC8TEM: «idea interessante, manda a compilare»): scarto degli impulsi corti a
        // larga banda (termostato del vicino, guida RTL-SDR di M1GEO) nei due motori FSK441
        fskNoClicks_ = new BoldToggle {tr ("No clicks"), fskBox_};
        fskNoClicks_->setObjectName ("nbmPingToggle");
        fskNoClicks_->setCheckable (true);
        fskNoClicks_->setToolTip (tr ("FSK441: pings shorter than about 25 ms with the same energy over the whole band and "
                                      "without the 4 FSK441 tones (wideband clicks, e.g. a thermostat) are discarded before "
                                      "decoding, in MSHV and in «N». A click with the mouse always decodes. Each one is "
                                      "written in the verbose log as IMPULSO SCARTATO"));
        fh->addWidget (fskNoClicks_);
        connect (fskNoClicks_, &QPushButton::toggled, this, [this] (bool on) {Q_EMIT fskNoClicksChanged (on);});
      }
      h->addWidget (fskBox_);
      // IC8TEM-Claude (11/12, voce 220, «S Limit» di MSHV): soglia del ping per JTMS, ISCAT («Sync») e JT6M. In FSK441 c'e'
      // gia' «Soglia» qui sopra; in MSK144 MSHV non la usa
      sLimitBox_ = new QWidget {status_};
      {
        auto * sh = new QHBoxLayout {sLimitBox_};
        sh->setContentsMargins (0, 0, 0, 0);
        sh->setSpacing (4);
        sLimitLab_ = new QLabel {sLimitBox_};
        sLimitLab_->setObjectName ("nbmMuted");
        sLimitSpin_ = new QSpinBox {sLimitBox_};
        sLimitSpin_->setObjectName ("nbmMsSLimit");
        sLimitSpin_->setSuffix (QStringLiteral (" dB"));
        auto const tip = tr ("Minimum ping strength for decoding in this mode (MSHV «S Limit»; ISCAT: «Sync»). "
                             "Lower it for weak pings (more decodes and more false lines), raise it if noise gives too many lines. "
                             "Saved separately for JTMS, ISCAT and JT6M");
        sLimitSpin_->setToolTip (tip);
        sLimitLab_->setToolTip (tip);
        sh->addWidget (sLimitLab_);
        sh->addWidget (sLimitSpin_);
        connect (sLimitSpin_, QOverload<int>::of (&QSpinBox::valueChanged), this, [this] (int db) {
            auto const key = nbm::mshvset::sLimitKey (msMode_);
            if (key.isEmpty ()) return;
            nbm::appSettings ()->setValue (key, db);
            Q_EMIT sLimitChanged (msMode_, db);
          });
      }
      h->addWidget (sLimitBox_);
      updateFskBox ();
      // IC8TEM-Claude (11/12, voce 160, IC8TEM: «in JT6M mi serve solo JT6M. in FSK441 mi metti opzionale con tickbox
      // sulla GUI il decoder MSK144», «anche per JTMS ISCAT»): con il display MS in un modo di MSHV la radio resta in
      // MSK144 e il decoder MSK144 di WSJT-X girava sempre sullo stesso audio (in JT6M circa 85 dei 110 punti di CPU
      // della misura del 10/12). Ora a scelta, per modo; in JT6M mai
      mskAlso_ = new QCheckBox {tr ("Also MSK144"), status_};
      mskAlso_->setObjectName ("nbmPingMsk144Also");
      mskAlso_->setToolTip (tr ("Also run the WSJT-X MSK144 decoder on the same audio while receiving this mode "
                                "(MSK144 lines in Band Activity). Off: less CPU, only this mode is decoded. "
                                "Saved for each mode; in JT6M it never runs"));
      connect (mskAlso_, &QCheckBox::toggled, this, [this] (bool on) {
          auto const fam = msk144Family (msMode_);
          if (!fam.isEmpty ()) nbm::appSettings ()->setValue (pkey ("Msk144Also/" + fam), on);
        });
      h->addWidget (mskAlso_);
      updateMskAlso ();
      auto toggle = [this, h] (QString const& text, QString const& tip, bool on) {
          // IC8TEM-Claude (11/12, IZ7NLJ, schermata 1.9.0 MSK144: «empo reale»): premuto il tema lo mette in grassetto,
          // e il QPushButton normale restava largo quanto il testo normale (NbmBoldToggle.hpp)
          auto * b = new BoldToggle {text, status_};
          b->setCheckable (true);
          b->setChecked (on);
          b->setToolTip (tip);
          b->setObjectName ("nbmPingToggle");
          h->addWidget (b);
          return b;
        };
      decodeAll_ = toggle (tr ("Decode all"),
                           tr ("At the end of each period the meteor and aircraft pings found on the display are decoded by themselves, "
                               "as with a left click (N1 neural network; same switch as «Auto» in the meteor scatter window)"),
                           auto_->isChecked ());
      connect (decodeAll_, &QPushButton::toggled, this, [this] (bool on) {if (auto_->isChecked () != on) auto_->setChecked (on);});
      live_ = toggle (tr ("Real time"),
                      tr ("Each ping above the noise is decoded as soon as it ends, without waiting for the end of the period (MSK144)"),
                      liveOn_);
      // IC8TEM-Claude (19/12, voce 531, IT9SVJ): la riga «MS display: Real time» della linguetta «CPU LOAD» trova questo pulsante
      // con la proprieta' (l'objectName nbmPingToggle e' di tutti i pulsanti della barra e serve allo stile)
      live_->setProperty ("nbmCpuLoadId", QStringLiteral ("ms_live"));
      connect (live_, &QPushButton::toggled, this, [this] (bool on) {
          liveOn_ = on;
          nbm::appSettings ()->setValue (pkey ("Live"), on);
          Q_EMIT liveChanged (on);
        });
      auto * txl = new QLabel {QStringLiteral ("TX:"), status_};
      txl->setObjectName ("nbmMuted");
      h->addWidget (txl);
      txLab_ = new QLabel {status_};
      txLab_->setObjectName ("nbmPingTxBox");
      txLab_->setTextFormat (Qt::PlainText);
      txLab_->setToolTip (tr ("Message being sent or about to be sent"));
      txFullW_ = QFontMetrics {txLab_->font ()}.horizontalAdvance (QStringLiteral ("JL2TAW/P IC8TEM R-15")) + 20;
      txLab_->setMinimumWidth (txFullW_);
      h->addWidget (txLab_);
      h->addStretch (1);
      levelLab_ = new QLabel {status_};
      levelLab_->setTextFormat (Qt::RichText);
      h->addWidget (levelLab_);
      status_->setStyleSheet (QStringLiteral (
          "QLabel#nbmPingModeBox, QLabel#nbmPingTxBox {border: 1px solid #5a6478; border-radius: 4px; padding: 2px 10px;}"
          "QLabel#nbmPingTxBox {font-family: \"Courier New\", \"Liberation Mono\", monospace; font-weight: 700;}"
          "QPushButton#nbmPingToggle {padding: 3px 10px;}"
          "QPushButton#nbmPingToggle:checked {background: #1f7a2e; color: #e9ffe9; border: 1px solid #2fa443;}"));
      status_->hide ();
      status_->installEventFilter (this);
      v->addWidget (status_);
    }
    refreshList ();
  }

  void PingDisplay::setCleaningShown (bool on)
  {
    zap_->setVisible (on);
    nb_->setVisible (on);
  }

  void PingDisplay::applyFskNoClicks (bool on)
  {
    if (fskNoClicks_) fskNoClicks_->setChecked (on);
  }

  void PingDisplay::setCleaning (bool zap, bool nb)
  {
    QSignalBlocker b1 {zap_}, b2 {nb_};
    zap_->setChecked (zap);
    nb_->setChecked (nb);
  }

  void PingDisplay::setAuto (bool on)
  {
    QSignalBlocker b {auto_};
    auto_->setChecked (on);
    if (decodeAll_) {QSignalBlocker b2 {decodeAll_}; decodeAll_->setChecked (on);}
  }

  bool PingDisplay::autoOn () const {return auto_->isChecked ();}

  void PingDisplay::runAuto (PingPeriod & p)
  {
    // N1 (30/11 sera): la prima rete dice che cos'e' ogni zona (meteora, aereo, scintilla, portante),
    // la seconda quanto e' probabile che si decodifichi; si provano le 4 zone piu' promettenti.
    // Misura su 60 periodi simulati con ZAP+NB2: 48/60 decodificati come il periodo intero in Deep
    // (prima 44/60 con la sola classe), in 30 s di CPU invece di 686 s.
    p.autoZones.clear ();
    // IC8TEM-Claude (11/12, voce 11, IC8TEM: «tutte le reti insieme al massimo il 5% sui PC vecchi; oltre il limite si
    // spengono da sole»): N1 sotto il tetto comune; spenta non propone zone (la decodifica del periodo resta com'e').
    // «Le reti imparano anche IN LOCALE»: la seconda rete ha una correzione appresa sulle zone provate (n1Calib), che
    // decide l'ordine; una zona si scarta solo se la danno per persa sia la rete di serie sia quella corretta
    // (si misura solo il calcolo delle reti, non le decodifiche delle zone che partono dopo)
    struct Cand {double q; PingSegment seg; int cls; float prob; double z;};
    QVector<Cand> cands;
    {   // IC8TEM-Claude (11/12, unione 1.8.0): tetto CPU delle reti (voce 11) con le colonne calcolate una volta (voce 160)
    nbm::NetBudget::Scope n1Cpu {nbm::Net::N1};
    if (!n1Cpu.on ()) return;
    auto const& calib = nbm::n1Calib ();
    for (auto const& seg : periodSegments (p, 1.5))
      {
        float prob[kPingClasses];
        pingClassify (seg, prob);
        int best = 0;
        for (int i = 1; i < kPingClasses; ++i) if (prob[i] > prob[best]) best = i;
        float const qBase = pingDecodability (seg, prob);
        double const z = nbm::logit (qBase);
        double const q = calib.pInUse (z);
        if (qBase < 0.05f && q < 0.05) continue;
        cands << Cand {q, seg, best, prob[best], z};
      }
    std::sort (cands.begin (), cands.end (), [] (Cand const& a, Cand const& b) {return a.q > b.q;});
    }
    autoPeriod_ = &p;
    int picks = 0;
    for (auto const& c : cands)
      {
        if (picks >= 4) break;
        p.autoZones << PingPeriod::Auto {c.seg.t0, c.seg.t1, c.cls, c.prob, c.z, false};
        bool decoded = false;
        for (auto const& d : p.decodes) decoded = decoded || (!d.mobile && d.t > c.seg.t0 - 0.5 && d.t < c.seg.t1 + 0.5);   // mobile: voce 828
        if (decoded) continue;
        p.autoZones.last ().picked = true;
        ++picks;
        Q_EMIT pick (std::max (0.0, c.seg.t0 - 0.1), std::min (p.trPeriod, c.seg.t1 + 0.1), false);
      }
    autoPeriod_ = nullptr;
  }

  // IC8TEM-Claude (11/12, voce 11, revisione): la finestra principale non ha decodificato la zona chiesta dalla N1
  void PingDisplay::pickRefused (double t0, double t1)
  {
    if (!autoPeriod_) return;
    for (auto& z : const_cast<PingPeriod *> (autoPeriod_)->autoZones)   // punta a current_ o previous_, non costanti
      if (z.picked && std::fabs (std::max (0.0, z.t0 - 0.1) - t0) < 1e-6 && std::fabs (std::min (autoPeriod_->trPeriod, z.t1 + 0.1) - t1) < 1e-6)
        z.picked = false;
  }

  PingPeriod const& PingDisplay::shown () const {return showPrevious_ ? previous_ : current_;}

  void PingDisplay::addDecode (PingDecode d)
  {
    auto & per = (current_.utc == d.utc || previous_.utc != d.utc) ? current_ : previous_;
    int const at = mskmobile::place (per.decodes, d);   // voce 828: prende il posto di una riga della fase mobile
    if (at == -2) return;
    d.number = at >= 0 ? per.decodes[at].number : per.decodes.size () + 1;
    if (!d.durationMs) d.durationMs = pingDurationMs (per, d.t);
    if (at >= 0) per.decodes[at] = d; else per.decodes << d;
    refreshList ();
    zoom_->update ();
    full_->update ();
    prev_->update ();
  }

  // IC8TEM-Claude (16/12, voce 447 A3, IC8TEM: «Sì, tutte e sei»): il display del secondo canale chiuso teneva i due periodi
  // (circa 14 MB a 30 s: immagine, rel, campioni). Si liberano davvero (assegnazione: clear () dei QVector tiene la
  // memoria) e si riparte come a un periodo nuovo: alla riapertura feed ricostruisce il periodo in corso dal buffer del
  // secondo canale. I due periodi escono come al cambio di periodo (statistica della sessione): prima, alla riapertura,
  // il periodo fermo diventava il precedente e ci entrava lo stesso
  void PingDisplay::releasePeriods ()
  {
    accountPeriod (previous_);
    accountPeriod (current_);
    current_ = PingPeriod {};
    previous_ = PingPeriod {};
    lastK_ = 0;
    completedSent_ = false;
    liveTried_.clear ();
    liveCols_ = 0;
    stripCols_ = -1;
    feedN_ = 0;
    selT0_ = selT1_ = -1;
    prevSelT0_ = prevSelT1_ = -1;
    refreshList ();
  }

  void PingDisplay::setFskRx (int thresholdDb, bool partial)
  {
    if (!fskThreshold_ || !fskPartial_) return;
    QSignalBlocker b1 {fskThreshold_}, b2 {fskPartial_};
    fskThreshold_->setValue (thresholdDb);
    fskPartial_->setChecked (partial);
  }

  void PingDisplay::setFskEngineN (bool on)
  {
    if (!fskEngineN_) return;
    QSignalBlocker b {fskEngineN_};
    fskEngineN_->setChecked (on);
  }

  // IC8TEM-Claude (11/12, voce MSHV 234): si ridisegna solo se cambia (la finestra principale lo chiama a ogni giro)
  void PingDisplay::setRxTxHz (int rxHz, int txHz)
  {
    if (rxHz == rxHz_ && txHz == txHz_) return;
    rxHz_ = rxHz;
    txHz_ = txHz;
    if (full_) full_->update ();
    if (prev_) prev_->update ();
    if (zoom_) zoom_->update ();
  }

  void PingDisplay::setSked (bool on, int minutes, int minutesLeft)
  {
    if (!skedBtn_ || !skedMin_) return;
    QSignalBlocker b1 {skedBtn_}, b2 {skedMin_};
    skedBtn_->setChecked (on);
    if (minutes > 0) skedMin_->setValue (minutes);
    skedMin_->setEnabled (!on);
    skedBtn_->setText (on ? tr ("Sked %1'").arg (minutesLeft) : tr ("Sked"));
  }

  void PingDisplay::updateMskAlso ()
  {
    if (!mskAlso_) return;
    auto const fam = msk144Family (msMode_);
    QSignalBlocker block {mskAlso_};
    mskAlso_->setChecked (!fam.isEmpty () && nbm::appSettings ()->value (pkey ("Msk144Also/" + fam), false).toBool ());
    mskAlso_->setVisible (!fam.isEmpty ());
  }

  bool PingDisplay::msk144Also () const
  {
    if (msMode_ == "MSK144" || msMode_ == "MSKMS") return true;
    if (msk144Family (msMode_).isEmpty ()) return false;   // JT6M
    return mskAlso_ && mskAlso_->isChecked ();
  }

  // voce 210: dalla casella in Impostazioni: se cambia, passa per fskEngineNChanged come un clic (chiave e motore)
  void PingDisplay::applyFskEngineN (bool on)
  {
    if (fskEngineN_ && fskEngineN_->isChecked () != on) fskEngineN_->setChecked (on);
  }

  void PingDisplay::setFskNoClicks (bool on)
  {
    if (!fskNoClicks_) return;
    QSignalBlocker b {fskNoClicks_};
    fskNoClicks_->setChecked (on);
  }

  void PingDisplay::updateFskBox ()
  {
    if (fskBox_) fskBox_->setVisible (msMode_ == "FSK441" || msMode_ == "FSK315");
    if (fskEngineN_) fskEngineN_->setVisible (msMode_ == "FSK441");   // voce 210: il motore N e' solo FSK441
    if (fskNoClicks_) fskNoClicks_->setVisible (msMode_ == "FSK441");   // voce 210: lo scarto impulsi e' solo FSK441
    // voce 220: «S Limit» del modo, coi limiti e il valore salvato di quel modo
    if (sLimitBox_ && sLimitSpin_ && sLimitLab_)
      {
        auto const s = nbm::mshvset::sLimitSpec (msMode_);
        sLimitBox_->setVisible (s.valid);
        if (s.valid)
          {
            QSignalBlocker b {sLimitSpin_};
            sLimitLab_->setText (s.sync ? tr ("Sync") : tr ("S Limit"));
            sLimitSpin_->setRange (s.min, s.max);
            sLimitSpin_->setValue (nbm::mshvset::clampSLimit (msMode_, nbm::appSettings ()->value (nbm::mshvset::sLimitKey (msMode_), s.def).toInt ()));
          }
      }
  }

  void PingDisplay::setMode (QString const& mode)
  {
    if (auto * b = findChild<QPushButton *> ("nbmPingMode_MSK144")) b->setChecked (mode == "MSK144");
    if (modeLab_) modeLab_->setText (msMode_);
  }

  void PingDisplay::finishPeriod ()
  {
    if (current_.columns <= 0 || completedSent_) return;
    completedSent_ = true;
    if (auto_->isChecked ()) {runAuto (current_); full_->update ();}   // voce 160: zone della rete, senza aspettare feed
    Q_EMIT periodCompleted (current_);
  }

  void PingDisplay::feed (short const * d2, int k, QString const& utc, double trPeriod)
  {
    if (!d2 || k <= 0) return;
    if (k < lastK_ || utc != current_.utc)
      {
        if (current_.columns > 0)
          {
            if (!completedSent_)
              {
                if (auto_->isChecked ()) runAuto (current_);
                Q_EMIT periodCompleted (current_);
              }
            // IC8TEM-Claude (6/12, voce 9d): il periodo che esce del tutto (le righe della doppia passata e dei
            // clic arrivano anche dopo la sua fine) entra nella statistica della sessione
            accountPeriod (previous_);
            // IC8TEM-Claude (16/12, voce 447 A3, IC8TEM: «Sì, tutte e sei»): spostamento e non copia. Con la copia i dati
            // restavano condivisi e current_.clear () qui sotto li ricopiava (circa 3,8 MB a 30 s: campioni, rel, potenza)
            // solo per svuotarli, a ogni cambio di periodo e in tutti e due i display
            previous_ = std::move (current_);
            // stato pulito subito, col periodo nuovo: refreshList qui sotto legge current_ (un oggetto spostato no)
            current_ = PingPeriod {};
            current_.utc = utc;
            current_.trPeriod = trPeriod;
            if (!showPrevious_) selT0_ = selT1_ = -1;
            prevSelT0_ = prevSelT1_ = -1;
            prev_->update ();
            refreshList ();
          }
        current_.clear ();
        stripCols_ = -1;   // voce 160: periodo nuovo, ridisegno completo
        completedSent_ = false;
        liveTried_.clear ();
        liveCols_ = 0;
        current_.utc = utc;
        current_.trPeriod = trPeriod;
        current_.samples.reserve (int (trPeriod * 12000));   // voce 447 A3: il periodo intero, niente riallocazioni
        lastK_ = 0;
      }
    int const n = std::min (k, int (trPeriod * 12000));
    if (current_.samples.size () < n)
      {
        int const from = current_.samples.size ();
        current_.samples.resize (n);
        std::copy (d2 + from, d2 + n, current_.samples.begin () + from);
      }
    lastK_ = k;
    compute (current_, n);
    // voce 67: Velocita' 9 = ridisegno a ogni blocco audio (come prima), 1 = ogni 9 blocchi
    // voce 160: solo la striscia delle colonne nuove (updateCurrentPanel); con Velocita' < 9 la striscia va dall'ultimo
    // ridisegno chiesto, non dall'ultimo blocco
    if (!showPrevious_ && isVisible () && ++feedN_ % std::max (1, 10 - speed_) == 0) {zoom_->update (); updateCurrentPanel ();}
    // IC8TEM-Claude (6/12, voce 9d): i ping nuovi del periodo compaiono nell'elenco (al piu' una volta al secondo)
    if (isVisible () && current_.columns - current_.segColumns >= 100) refreshList ();
    // IC8TEM-Claude (7/12): ogni secondo, i ping appena finiti si decodificano subito come col clic
    // voce 67: «Tempo reale» spento = niente decodifica del ping appena finito (resta quella di fine periodo e del clic)
    if (current_.columns - liveCols_ >= 100) {liveCols_ = current_.columns; if (liveOn_) runLive ();}
  }

  // IC8TEM-Claude (10/12, voce 160): ridisegno del pannello del periodo corrente. Tutto quando cambia qualcosa che non e'
  // solo la fine del periodo: periodo nuovo, velo «RX escluso» (la scelta RX solo 1o/2o e la sequenza possono cambiarlo
  // in qualsiasi momento), prima colonna (sparisce «in attesa dell'audio»). Se no solo la striscia delle colonne arrivate
  // dall'ultimo ridisegno chiesto, piu' la fascia della curva bianca quando cambia il rumore (la sua scala). Gli altri cambiamenti (clic, decodifiche, Tono,
  // Contrasto, Inizio, Banda, livello della riga bianca) chiamano gia' update () su tutto il pannello.
  void PingDisplay::updateCurrentPanel ()
  {
    auto const& p = current_;
    bool const excluded = p.columns > 0 && rxExcluded && rxExcluded (p.utc);
    if (stripCols_ <= 0 || p.columns < stripCols_ || p.utc != stripUtc_ || excluded != stripExcluded_)
      full_->update ();
    else
      {
        // il rumore (una volta al secondo) cambia solo la scala della curva: fascia della curva intera, piu' la striscia
        if (p.noiseDb != stripNoise_) full_->update (full_->curveRect ());
        if (p.columns > stripCols_) full_->update (full_->stripRect (stripCols_, p.columns));
      }
    stripCols_ = p.columns;
    stripNoise_ = p.noiseDb;
    stripExcluded_ = excluded;
    stripUtc_ = p.utc;
  }

  // IC8TEM-Claude (7/12, IC8TEM: «in msk144 i ping che rilevi col metodo wsjt-x li voglio vedere subito»; dal registro
  // del 7/12: il ping a 6,1 s del periodo 194730 l'ha trovato solo il clic destro alle 19:47:43, il decoder in tempo
  // reale no, e le righe di fine periodo sono arrivate alle 19:48:01). Un ping sopra il rumore, appena finito, si
  // decodifica col metodo del clic (WSJT-X, msk144 sul tratto): prima la finestra stretta del clic sinistro, poi, se
  // non e' uscito niente, la finestra doppia del clic destro appena l'audio la copre. Al piu' 12 ping per periodo.
  void PingDisplay::runLive ()
  {
    auto & p = current_;
    if (msMode_ != "MSK144" || p.samples.size () < 7168) return;
    double const now = p.samples.size () / 12000.0;
    double const T = p.trPeriod > 0 ? p.trPeriod : 30.0;
    auto const segs = periodSegments (p, 4.0);
    for (auto const& g : segs)
      {
        if (g.t1 > now - 0.3) continue;   // ping ancora in corso
        bool decoded = false;
        for (auto const& d : p.decodes) decoded = decoded || (!d.mobile && d.t > g.t0 - 0.5 && d.t < g.t1 + 0.5);   // mobile: voce 828
        if (decoded) continue;
        LiveTry * lt = nullptr;
        for (auto & l : liveTried_) if (std::fabs (l.t0 - g.t0) < 0.3) lt = &l;
        if (!lt)
          {
            if (liveTried_.size () >= 12) continue;
            liveTried_ << LiveTry {g.t0, 0};
            lt = &liveTried_.last ();
          }
        double t0 = 0, t1 = 0;
        bool wide = false;
        if (lt->stage == 0)
          {
            t0 = std::max (0.0, g.t0 - 0.24);
            t1 = std::min (T, std::max (g.t1 + 0.1, g.t0 + 0.96));
          }
        else if (lt->stage == 1 && now >= std::min (T, g.t0 + 4.08))
          {
            t0 = std::max (0.0, g.t0 - 0.72);
            t1 = std::min (T, g.t0 + 4.08);
            wide = true;
          }
        else continue;
        if (t1 > now) t1 = now;
        // IC8TEM-Claude (17/12, voce 473, IC8TEM: «sì, decodifica il ping una volta sola in MSK144»): la decodifica
        // automatica parte solo se mskrtd (tempo reale) non ha gia' una riga nel tratto da decodificare; il ping si
        // giudica dopo che mskrtd ha visto l'audio oltre la sua fine (regola e misure in NbmPingOnce.hpp). Contano solo
        // le righe di mskrtd: con «solo MSHV» mskrtd non gira e la decodifica automatica resta come prima
        std::vector<double> seen;
        for (auto const& d : p.decodes) if (d.realTime) seen.push_back (d.t);
        double busyEnd = g.t1;   // fine dell'ultimo ping che tocca il tratto (la riga di mskrtd arriva a ping finito)
        for (auto const& o : segs) if (o.t0 < t1 && o.t1 > t0) busyEnd = std::max (busyEnd, o.t1);
        auto const once = nbm::pingonce::choose (false, t0, t1, busyEnd, now, T, seen);
        if (once == nbm::pingonce::Choice::Wait) continue;
        ++lt->stage;
        if (once == nbm::pingonce::Choice::Skip)
          {
            LOG_INFO ("Display MS: decodifica automatica " << (wide ? "doppia " : "stretta ") << t0 << "-" << t1
                      << " s, periodo " << p.utc.toStdString () << ": saltata, riga del tempo reale gia' nel tratto");
            continue;
          }
        autoPeriod_ = &p;
        livePicking_ = true;
        Q_EMIT pick (t0, t1, wide);
        livePicking_ = false;
        autoPeriod_ = nullptr;
      }
  }

  void PingDisplay::compute (PingPeriod & p, int upTo)
  {
    int const total = int (p.trPeriod * 100);
    if (p.waterfall.isNull ())
      {
        p.waterfall = QImage {total, kBinsAll, QImage::Format_RGB32};
        p.waterfall.fill (colour (0.f, palette_));
        p.power.fill (-200.f, total);
        p.rel.fill (-100.f, total * kBinsAll);
      }
    // voce 447 A2: buf e col riusati (prima due allocazioni a ogni blocco audio). compute gira solo nel thread grafico,
    // una chiamata alla volta anche coi due display (principale e secondo canale)
    static std::vector<std::complex<float>> buf (kFft);
    static std::vector<float> window;
    if (window.empty ())
      for (int i = 0; i < kFft; ++i) window.push_back (0.5f - 0.5f * std::cos (2 * float (M_PI) * i / (kFft - 1)));
    static std::vector<float> col (kBinsAll);
    if (p.columns >= total || p.columns * kHop + kFft > upTo) {ensureColumns (p); return;}
    ColourScale const toColour {tone_, contrast_, palette_};
    // voce 447 A2: scrittura diretta nella riga dell'immagine (RGB32, come setPixel: qRgb ha gia' l'alfa 0xff);
    // bits () stacca l'immagine una volta sola se e' condivisa
    auto * const bits = reinterpret_cast<QRgb *> (p.waterfall.bits ());
    int const stride = p.waterfall.bytesPerLine () / int (sizeof (QRgb));
    while (p.columns < total && p.columns * kHop + kFft <= upTo)
      {
        int const s0 = p.columns * kHop;
        for (int i = 0; i < kFft; ++i) buf[i] = {p.samples[s0 + i] * window[i], 0.f};
        fft (buf);
        double sum = 0;
        for (int b = 0; b < kBinsAll; ++b)
          {
            float const pw = std::norm (buf[b]) + 1e-3f;
            col[b] = 10.f * std::log10 (pw);
            if (b >= 9 && b <= 119) sum += pw;   // 200-2800 Hz
          }
        p.power[p.columns] = float (10.0 * std::log10 (sum + 1e-3));
        // rumore: mediana delle colonne e dei bin gia' calcolati (aggiornata ogni secondo)
        if (p.columns % 100 == 0 || p.noiseDb == 0.f)
          {
            std::vector<float> pv (p.power.begin (), p.power.begin () + p.columns + 1);
            std::nth_element (pv.begin (), pv.begin () + pv.size () / 2, pv.end ());
            p.noiseDb = pv[pv.size () / 2];
          }
        float const binNoise = p.noiseDb - 10.f * std::log10 (111.f);
        float * rel = p.rel.data () + p.columns * kBinsAll;
        for (int b = 0; b < kBinsAll; ++b)
          {
            rel[b] = col[b] - binNoise;
            bits[(kBinsAll - 1 - b) * stride + p.columns] = toColour (rel[b]);
          }
        ++p.columns;
      }
    ensureColumns (p);   // voce 160: le colonne della ricerca dei ping, man mano (circa 100 FFT al secondo)
  }

  // voce 67: Tono sposta il nero (+/-15 dB), Contrasto cambia la scala (22 dB di serie, da 88 a 5,5 dB).
  // A 50/50 il colore e' quello di prima: (rel - 3) / 22
  void PingDisplay::rebuildImage (PingPeriod & p) const
  {
    if (p.waterfall.isNull () || p.rel.size () < p.columns * kBinsAll) return;
    for (int b = 0; b < kBinsAll; ++b)
      {
        auto * line = reinterpret_cast<QRgb *> (p.waterfall.scanLine (kBinsAll - 1 - b));
        ColourScale const toColour {tone_, contrast_, palette_};   // voce 447 A2: niente pow per pixel (768.000 a scatto)
        for (int c = 0; c < p.columns; ++c) line[c] = toColour (p.rel[c * kBinsAll + b]);
        // voce MSHV 234 (revisione): le colonne non ancora arrivate prendono il fondo della tavolozza scelta
        QRgb const bg = colour (0.f, palette_);
        for (int c = p.columns; c < p.waterfall.width (); ++c) line[c] = bg;
      }
  }

  // IC8TEM-Claude (17/12, voce 464, IC8TEM: «rimpicciolire questa schermata almeno del 33% mantenendo inalterata la
  // grandezza delle scritte»): la riga dei comandi in alto va a capo e la riga di riepilogo in basso pure, quindi quanta
  // altezza serve dipende dalla larghezza (a finestra stretta piu' righe). Qt fissa il minimo della finestra a parte solo
  // sulla larghezza di quel momento: restringendola le righe in fondo si schiacciavano. Qui il minimo in altezza segue la
  // larghezza di ogni ridimensionamento (non dentro la finestra principale, dove l'altezza la decide la vista MSHV)
  // Revisione: setMinimumHeight () rende esplicita anche la larghezza minima (Qt: ogni asse diverso da 0), che da li' non
  // seguirebbe piu' il layout (casella FSK441 che compare, altra lingua): si impostano insieme, larghezza dal layout e
  // altezza dalla larghezza, a ogni ridimensionamento e a ogni richiesta del layout
  void PingDisplay::followLayoutMinimum ()
  {
    if (embedded_ || !isWindow () || !layout ()) return;
    QSize const hint = QWidget::minimumSizeHint ();
    int const w = hint.width ();
    int const h = std::max (hint.height (), layout ()->minimumHeightForWidth (width ()));
    if (w > 0 && h > 0 && (w != minimumWidth () || h != minimumHeight ())) setMinimumSize (w, h);
  }

  void PingDisplay::resizeEvent (QResizeEvent * e)
  {
    QWidget::resizeEvent (e);
    followLayoutMinimum ();
    userMovedOrResized (e->spontaneous ());
  }

  // Solo gli spostamenti e i ridimensionamenti del sistema (l'operatore che trascina) e non nel secondo e mezzo dopo la
  // comparsa (misura e posizione di partenza, minimi del layout): la misura di partenza non si salva come se fosse scelta
  void PingDisplay::userMovedOrResized (bool spontaneous)
  {
    if (!persistGeometry || !spontaneous || embedded_ || !isWindow () || !isVisible ()) return;
    if (!shownAt_.isValid () || shownAt_.elapsed () < 1500) return;
    geometryTouched_ = true;
    geomTimer_->start ();
  }

  void PingDisplay::moveEvent (QMoveEvent * e)
  {
    QWidget::moveEvent (e);
    userMovedOrResized (e->spontaneous ());
  }

  void PingDisplay::showEvent (QShowEvent * e)
  {
    QWidget::showEvent (e);
    shownAt_.start ();
  }

  void PingDisplay::closeEvent (QCloseEvent * e)
  {
    flushGeometry ();
    QWidget::closeEvent (e);
  }

  void PingDisplay::flushGeometry ()
  {
    geomTimer_->stop ();
    if (!persistGeometry || !geometryTouched_ || embedded_ || !isWindow () || !isVisible ()) return;
    geometryTouched_ = false;
    persistGeometry (saveGeometry ());
  }

  bool PingDisplay::event (QEvent * e)
  {
    bool const done = QWidget::event (e);
    if (e->type () == QEvent::LayoutRequest) followLayoutMinimum ();   // il layout ha appena ricalcolato (nuovi comandi, lingua)
    return done;
  }

  // IC8TEM-Claude (1/1, foto della 1.19, FSK441 nella vista MSHV): la riga del modo (Soglia, Parziali, 2° decoder, Sked, No
  // impulsi, Anche MSK144, ..., livello e Watchdog) non entrava in 1366 punti e Qt stringeva i comandi uno sull'altro: «2° de»,
  // «No impu», «60 r». Quando non entra si accorciano, in quest'ordine, le scritte che si capiscono anche corte (il suggerimento
  // resta intero): «(N)», «+MSK144», la parola «Soglia», il riquadro del messaggio TX. Torna lo spazio, tornano intere.
  int PingDisplay::statusSaved (int level) const
  {
    int const gap = 4;   // spazio fra i comandi di fskBox_
    int w = 0;
    auto const cut = [] (QWidget const * x, QString const& full, QString const& brief) {
        QFontMetrics const fm {x->font ()};
        return std::max (0, fm.horizontalAdvance (full) - fm.horizontalAdvance (brief));
      };
    bool const fsk = !fskBox_->isHidden ();
    if (level >= 1 && fsk && !fskEngineN_->isHidden ()) w += cut (fskEngineN_, tr ("2nd decoder (N)"), QStringLiteral ("(N)"));
    if (level >= 2 && !mskAlso_->isHidden ()) w += cut (mskAlso_, tr ("Also MSK144"), QStringLiteral ("+MSK144"));
    if (level >= 3 && fsk) w += fskThresholdLab_->sizeHint ().width () + gap;
    if (level >= 4) w += std::max (0, txFullW_ - 140);
    return w;
  }

  void PingDisplay::setStatusLevel (int level)
  {
    if (level == statusLevel_) return;
    statusLevel_ = level;
    fskEngineN_->setText (level >= 1 ? QStringLiteral ("(N)") : tr ("2nd decoder (N)"));
    mskAlso_->setText (level >= 2 ? QStringLiteral ("+MSK144") : tr ("Also MSK144"));
    fskThresholdLab_->setVisible (level < 3);
    txLab_->setMinimumWidth (level >= 4 ? std::min (140, txFullW_) : txFullW_);
  }

  void PingDisplay::fitStatus ()
  {
    if (!embedded_ || !status_->layout ()) return;
    int const have = status_->width ();
    int const full = status_->layout ()->minimumSize ().width () + statusSaved (statusLevel_);   // quanto vorrebbe tutta intera
    int level = 0;
    while (level < 4 && full - statusSaved (level) > have) ++level;
    // per riallungare ci vuole un po' di spazio in piu': senza, sul filo la riga cambierebbe a ogni giro
    if (level < statusLevel_)
      while (level < statusLevel_ && full - statusSaved (level) + 12 > have) ++level;
    setStatusLevel (level);
  }

  // IC8TEM-Claude (1/1/2027, prova completa della 1.19, vista MSHV in tedesco a 800x640 in MSK144: il cursore del livello
  // copriva «0 dB», che usciva dalla riga): col pulsante dei ping non letti (voce 908) la riga sotto il display non ci sta
  // piu'. Prima sparisce la scritta «Livello della riga bianca», poi «Velocita'»: il fumetto dei comandi dice cosa fanno.
  int PingDisplay::controlsSaved (int level) const
  {
    int w = 0;
    if (level >= 1) w += levelLabel_->sizeHint ().width () + std::max (0, levelW_->layout ()->spacing ());
    if (level >= 2) w += speedLab_->sizeHint ().width () + std::max (0, controlsL_->spacing ());
    return w;
  }

  void PingDisplay::setControlsLevel (int level)
  {
    if (level == controlsLevel_) return;
    controlsLevel_ = level;
    levelLabel_->setVisible (level < 1);
    speedLab_->setVisible (level < 2);
    levelW_->layout ()->invalidate ();   // la misura nuova vale subito, non al giro dopo
    levelW_->updateGeometry ();
  }

  void PingDisplay::fitControls ()
  {
    if (!embedded_ || !levelLabel_ || !speedLab_) return;
    int const have = controls_->width ();
    int const full = controlsL_->minimumSize ().width () + controlsSaved (controlsLevel_);
    int level = 0;
    while (level < 2 && full - controlsSaved (level) > have) ++level;
    if (level < controlsLevel_)   // come in fitStatus: per riallungare ci vuole un po' di spazio in piu'
      while (level < controlsLevel_ && full - controlsSaved (level) + 12 > have) ++level;
    setControlsLevel (level);
  }

  bool PingDisplay::eventFilter (QObject * o, QEvent * e)
  {
    if (e->type () == QEvent::Resize || e->type () == QEvent::LayoutRequest || e->type () == QEvent::Show)
      {
        if (o == status_) fitStatus ();
        else if (o == controls_) fitControls ();
      }
    return QWidget::eventFilter (o, e);
  }

  void PingDisplay::setEmbedded (bool on)
  {
    if (embedded_ == on) return;
    embedded_ = on;
    if (!on) setStatusLevel (0);   // le altre viste copiano queste scritte (voce 815)
    if (!on) setControlsLevel (0);
    if (on) setMinimumSize (0, 0);   // voce 464: dentro la finestra principale i minimi non sono piu' della finestra a parte
    head_->setVisible (!on);
    stats_->setVisible (!on);
    side_->setVisible (on);
    controls_->setVisible (on);
    status_->setVisible (on);
    // livello della riga bianca, ZAP e NB2: nella riga sotto il display; fuori tornano al loro posto
    auto * headL = static_cast<nbm::FlowLayout *> (head_->layout ());   // voce 464: la riga in alto e' una FlowLayout
    if (on)
      {
        v_->removeWidget (levelW_);
        headL->removeWidget (zap_);
        headL->removeWidget (nb_);
        int at = controlsL_->count () - 1;   // prima del riempitivo finale
        controlsL_->insertWidget (at++, levelW_, 1);
        controlsL_->insertWidget (at++, zap_);
        controlsL_->insertWidget (at, nb_);
      }
    else
      {
        controlsL_->removeWidget (levelW_);
        controlsL_->removeWidget (zap_);
        controlsL_->removeWidget (nb_);
        v_->insertWidget (1, levelW_);
        int const at = headL->indexOf (auto_);
        headL->insertWidget (at, nb_);
        headL->insertWidget (at, zap_);
      }
    for (auto * w : {levelW_, static_cast<QWidget *> (zap_), static_cast<QWidget *> (nb_)}) w->show ();
    setLevelCompact (on);
    if (on && periodBtn_->isChecked ()) periodBtn_->setChecked (false);   // D1/D2 al posto di «Periodo precedente»
    applyPanels ();
  }

  // IC8TEM-Claude (12/12, sessione generale, foto della vista MSHV a 1024x768 in tedesco e in inglese: «Pegel» col cursore
  // minuscolo e la casella con la sola «d», «White lin» tagliato e «) dB»): nella riga sotto il display (Velocita',
  // Inizio, Banda, Salva 1/2, livello, ZAP, NB2) il gruppo del livello chiedeva circa 470 px (etichetta, cursore fisso di
  // 260, valore di 54 e pulsante) e la riga intera circa 1200: a 1024 Qt lo schiacciava sotto il suo minimo. Nella riga:
  // etichetta su due righe, cursore che si allarga da 50 a 260 px con lo spazio che avanza, il valore scritto sul
  // pulsante (che come prima torna a 0 dB al clic). Fuori dalla riga (display in finestra a se') tutto come prima.
  void PingDisplay::setLevelCompact (bool on)
  {
    if (!levelLabel_ || !levelSlider_ || !levelVal_ || !levelZero_) return;
    // etichetta su due righe esatte, spezzata allo spazio piu' vicino a meta' (con l'a capo automatico di Qt si stringeva
    // fino alla parola piu' lunga: «Pegel / der / weissen / Linie» su quattro righe e la riga alta 60 px)
    QString const text = tr ("White line level");
    QString shown = text.toHtmlEscaped ();
    if (on)
      {
        int best = -1;
        for (int i = 0; i < text.size (); ++i)
          if (text[i] == QLatin1Char (' ') && (best < 0 || qAbs (i - text.size () / 2) < qAbs (best - text.size () / 2))) best = i;
        if (best > 0) shown = text.left (best).toHtmlEscaped () + QStringLiteral ("<br>") + text.mid (best + 1).toHtmlEscaped ();
      }
    levelLabel_->setText (QStringLiteral ("<b>%1</b>").arg (shown));
    // lo spazio che avanza nella riga va al cursore (fino a 260 px), non ai riempitivi in coda
    if (auto * lv = qobject_cast<QHBoxLayout *> (levelW_->layout ()))
      {
        int const at = lv->indexOf (levelSlider_);
        if (at >= 0) lv->setStretch (at, on ? 1 : 0);
        if (lv->count () > 0 && lv->itemAt (lv->count () - 1)->spacerItem ()) lv->setStretch (lv->count () - 1, on ? 0 : 1);
      }
    if (on)
      {
        levelSlider_->setMinimumWidth (50);
        levelSlider_->setMaximumWidth (260);
        levelSlider_->setSizePolicy (QSizePolicy::Expanding, levelSlider_->sizePolicy ().verticalPolicy ());
      }
    else
      {
        levelSlider_->setSizePolicy (QSizePolicy::Preferred, levelSlider_->sizePolicy ().verticalPolicy ());
        levelSlider_->setFixedWidth (260);
      }
    levelCompact_ = on;
    levelVal_->setVisible (!on);
    // il pulsante tiene la larghezza di «+20 dB»: muovendo il cursore la riga non salta
    levelZero_->setMinimumWidth (0);
    if (on)
      {
        levelZero_->setText (QStringLiteral ("+20 dB"));
        levelZero_->setMinimumWidth (levelZero_->sizeHint ().width ());
      }
    // il gruppo non va oltre la sua misura col cursore a 260 px: a 1366 lo spazio in piu' finiva fra «0 dB» e ZAP
    // (resta in coda alla riga); 20 px di margine per un carattere un po' piu' largo
    levelW_->setMaximumWidth (QWIDGETSIZE_MAX);
    if (on)
      if (auto * lv = levelW_->layout ())
        {
          int w = lv->contentsMargins ().left () + lv->contentsMargins ().right () + 260 + 20, n = 0;
          for (QWidget * x : {static_cast<QWidget *> (levelLabel_), static_cast<QWidget *> (levelZero_)})
            {
              w += x->sizeHint ().width ();
              ++n;
            }
          levelW_->setMaximumWidth (w + n * std::max (0, lv->spacing ()));
        }
    showLevel (levelSlider_->value ());
  }

  void PingDisplay::showLevel (int db)
  {
    QString const t = QString {"%1%2 dB"}.arg (db > 0 ? "+" : "").arg (db);
    if (levelVal_) levelVal_->setText (t);
    // nella riga sotto il display il pulsante mostra il livello (il clic torna a 0 dB come prima)
    if (levelZero_) levelZero_->setText (levelCompact_ ? t : QStringLiteral ("0 dB"));
  }

  // voce 67: 2D = periodo corrente e precedente uno sotto l'altro; 1D = un display solo, alto il doppio, D1 corrente o
  // D2 precedente (come MSHV). Fuori dalla disposizione MSHV sempre i due pannelli di prima
  void PingDisplay::applyPanels ()
  {
    bool const one = embedded_ && b1D_->isChecked ();
    bool const second = one && bD2_->isChecked ();
    fullRow_->setVisible (!second);
    full_->setVisible (!second);
    prevRow_->setVisible (!one || second);
    prev_->setVisible (!one || second);
    bD1_->setEnabled (one);
    bD2_->setEnabled (one);
    for (auto * pn : {full_, prev_})
      if (embedded_)
        pn->setFixedHeight (one ? 2 * embeddedPanelH_ + 12 : embeddedPanelH_);
      else
        {
          pn->setMinimumHeight (pingsize::kPanelMinHeight);   // voce 464: era 190
          pn->setMaximumHeight (QWIDGETSIZE_MAX);
        }
  }

  void PingDisplay::setEmbeddedPanelHeight (int h)
  {
    h = qBound (minEmbeddedPanelHeight, h, 400);
    if (h == embeddedPanelH_) return;
    embeddedPanelH_ = h;
    if (embedded_) applyPanels ();
  }

  int PingDisplay::embeddedHeightFor (int panelH) const
  {
    if (!embedded_ || !display_ || !panelsW_ || !side_) return minimumSizeHint ().height ();
    bool const one = b1D_->isChecked ();
    int const now = one ? 2 * embeddedPanelH_ + 12 : 2 * embeddedPanelH_;
    int const want = one ? 2 * panelH + 12 : 2 * panelH;
    int const around = minimumSizeHint ().height () - display_->minimumSizeHint ().height ();   // righe sotto
    int const headers = panelsW_->minimumSizeHint ().height () - now;
    return around + std::max (side_->minimumSizeHint ().height (), headers + want);
  }

  void PingDisplay::setStatusInfo (QString const& txMessage, QString const& levelHtml, QString const& levelTip)
  {
    if (!embedded_) return;
    if (txLab_->text () != txMessage) txLab_->setText (txMessage);
    if (levelLab_->text () != levelHtml) levelLab_->setText (levelHtml);
    if (levelLab_->toolTip () != levelTip) levelLab_->setToolTip (levelTip);
  }

  // voce 67: «Salva 1/2» come «SAVE DISPLAY 1/2» di MSHV: il periodo del display in un file WAV (12000 Hz, 16 bit, mono)
  void PingDisplay::savePeriod (PingPeriod const& p, QPushButton * button)
  {
    QString const path = savePath && !p.samples.isEmpty () ? savePath (p) : QString {};
    if (path.isEmpty ())
      {
        button->setToolTip (tr ("Nothing to save yet: the display is empty"));
        Q_EMIT saved (QString {}, false);
        return;
      }
    QDir {}.mkpath (QFileInfo {path}.absolutePath ());
    QFile f {path};
    bool ok = f.open (QIODevice::WriteOnly);
    if (ok)
      {
        quint32 const n = quint32 (p.samples.size ());
        QDataStream ds {&f};
        ds.setByteOrder (QDataStream::LittleEndian);
        ds.writeRawData ("RIFF", 4);
        ds << quint32 (36 + n * 2);
        ds.writeRawData ("WAVEfmt ", 8);
        ds << quint32 (16) << quint16 (1) << quint16 (1) << quint32 (12000) << quint32 (24000) << quint16 (2) << quint16 (16);
        ds.writeRawData ("data", 4);
        ds << quint32 (n * 2);
        for (short x : p.samples) ds << qint16 (x);
        ok = ds.status () == QDataStream::Ok;
        f.close ();
      }
    button->setToolTip ((ok ? tr ("Saved: %1") : tr ("Could not save: %1")).arg (QDir::toNativeSeparators (path)));
    Q_EMIT saved (path, ok);
  }

  int PingDisplay::pingDurationMs (PingPeriod const& p, double t) const
  {
    if (p.columns == 0) return 0;
    int c = std::max (0, std::min (p.columns - 1, int (t * 100)));
    // il picco vicino al tempo della decodifica, poi quanto resta sopra il rumore + 3 dB
    int best = c;
    for (int i = std::max (0, c - 30); i < std::min (p.columns, c + 60); ++i) if (p.power[i] > p.power[best]) best = i;
    float const thr = p.noiseDb + 3.f;
    if (p.power[best] < thr) return 0;
    int a = best, b = best;
    while (a > 0 && p.power[a - 1] >= thr) --a;
    while (b < p.columns - 1 && p.power[b + 1] >= thr) ++b;
    return (b - a + 1) * 10;
  }

  void PingDisplay::addDecodeLine (QString const& line, bool picked, bool realTime, bool mobile)
  {
    // (i6,i4,f5.1,i5,a4,a37): utc, dB, t, DF, simbolo, messaggio
    QString const l = QString {line}.remove (QChar {0}).replace ('\n', ' ');
    if (l.size () < 28) return;
    PingDecode d;
    d.utc = l.left (6).trimmed ();
    d.snr = l.mid (6, 4).trimmed ().toInt ();
    d.t = l.mid (10, 5).trimmed ().toDouble ();
    d.df = l.mid (15, 5).trimmed ().toInt ();
    d.message = l.mid (24).trimmed ();
    d.picked = picked;
    d.realTime = realTime && !mobile;   // voce 828: per la regola della voce 473 contano solo le righe del decoder di oggi
    d.mobile = mobile;
    if (d.message.isEmpty ()) return;
    auto & per = (current_.utc == d.utc || previous_.utc != d.utc) ? current_ : previous_;
    int const at = mskmobile::place (per.decodes, d);   // voce 828: una riga di oggi prende il posto di quella mobile
    if (at == -2) return;
    d.number = at >= 0 ? per.decodes[at].number : per.decodes.size () + 1;
    d.durationMs = pingDurationMs (per, d.t);
    if (at >= 0) per.decodes[at] = d; else per.decodes << d;
    refreshList ();
    zoom_->update ();
    full_->update ();
    prev_->update ();
  }

  // IC8TEM-Claude (7/12): clic sullo spettrogramma del periodo precedente: si decodifica quel periodo, la vista sopra resta
  void PingDisplay::selectPrevious (double t0, double t1, bool wide)
  {
    if (previous_.columns == 0) return;
    prevSelT0_ = t0;
    prevSelT1_ = t1;
    prevSelWide_ = wide;
    prev_->update ();
    autoPeriod_ = &previous_;
    manualPick_ = true;   // voce 97: clic dell'operatore
    Q_EMIT pick (t0, t1, wide);
    manualPick_ = false;
    autoPeriod_ = nullptr;
    prev_->update ();
  }

  void PingDisplay::select (double t0, double t1, bool wide)
  {
    selT0_ = t0;
    selT1_ = t1;
    selWide_ = wide;
    refreshList ();
    zoom_->update ();
    full_->update ();
    prev_->update ();
    manualPick_ = true;   // voce 97: clic dell'operatore (spettrogramma o elenco)
    Q_EMIT pick (t0, t1, wide);
    manualPick_ = false;
  }

  void PingDisplay::refreshList ()
  {
    auto const& per = shown ();
    double const T = per.trPeriod > 0 ? per.trPeriod : 30.0;
    if (selT0_ >= 0)
      zoomTitle_->setText (QString {"<b>%1</b> · %2"}.arg (tr ("Selected ping"),
                             tr ("zoom of the area clicked below (%1–%2 s)").arg (selT0_, 0, 'f', 1).arg (selT1_, 0, 'f', 1)));
    else
      zoomTitle_->setText (QString {"<b>%1</b> · %2"}.arg (tr ("Selected ping"), tr ("click on a ping below")));
    // voce 97: «RX escluso» accanto all'ora del periodo che non si decodifica
    auto const excl = [this] (QString const& utc) {
        return !utc.isEmpty () && rxExcluded && rxExcluded (utc) ? QString {" · <span style=\"color:#9aa0a6\"><b>%1</b></span>"}.arg (tr ("RX excluded")) : QString {};
      };
    prevTitle_->setText (QString {"<b>%1</b> · %2%3"}.arg (tr ("Previous period"), previous_.utc.isEmpty () ? "—" : previous_.utc, excl (previous_.utc)));
    fullTitle_->setText (QString {"<b>%1</b> · %2 · 0–%3 s%4"}.arg (tr ("Whole period"), per.utc.isEmpty () ? "—" : per.utc)
                         .arg (T, 0, 'f', 0).arg ((showPrevious_ ? QString {" · "} + tr ("previous") : QString {}) + excl (per.utc)));
    // IC8TEM-Claude (6/12, voce 9d): righe in ordine di tempo, decodifiche e ping non decodificati insieme
    updateSegs (const_cast<PingPeriod &> (per));
    struct Row {double t; QString text; double t0; double t1; bool decoded; bool toMe;};
    QVector<Row> rows;
    QVector<double> times;
    for (auto const& d : per.decodes) times << d.t;
    // IC8TEM-Claude (11/12, voce 178, proposta 9, IC8TEM: «durata in ms e tipo di ping»): dopo i ms la lettera del tipo,
    // C = corto (sotto 1 s, scia sottodensa), L = lungo («burst», da 1 s)
    auto const msKind = [this] (int ms) {
        return QStringLiteral ("%1 %2").arg (ms, 5).arg (ms <= 0 ? QStringLiteral (" ")
                                                         : nbm::fsk441rx::longPing (ms) ? tr ("L", "long ping (burst, 1 s or more)")
                                                                                         : tr ("S", "short ping (under 1 s)"));
      };
    for (auto const& d : per.decodes)
      rows << Row {d.t, QString {"%1  %2  %3  %4  %5  %6  %7%8"}.arg (d.number, -2).arg (d.utc).arg (d.t, 5, 'f', 1)
                         .arg (QString::asprintf ("%+d", d.snr), 4).arg (msKind (d.durationMs)).arg (d.df, 5).arg (d.message)
                         .arg (d.picked ? QString {"   ← "} + tr ("click") : QString {}),
                   std::max (0.0, d.t - 0.6), std::min (T, d.t + 1.2), true,
                   myCall && nbm::addressedToMe (d.message, myCall ())};
    for (auto const& g : per.segs)
      if (!pingDecoded (g, times))
        rows << Row {g.t0, QString {"%1  %2  %3  %4  %5  %6  %7"}.arg (QStringLiteral ("—"), -2).arg (per.utc)
                             .arg (g.t0, 5, 'f', 1).arg (QString::asprintf ("%+.0f", g.peakDb), 4)
                             .arg (msKind (int ((g.t1 - g.t0) * 1000.0 + 0.5))).arg (int (g.freqHz + 0.5), 5)
                             .arg (tr ("(not decoded) · double click to decode")),
                     std::max (0.0, g.t0 - 0.1), std::min (T, g.t1 + 0.1), false, false};
    std::stable_sort (rows.begin (), rows.end (), [] (Row const& a, Row const& b) {return a.t < b.t;});
    // si rifa' l'elenco solo se cambia (si aggiorna ogni secondo: non deve perdere la riga scelta)
    QString sig;
    for (auto const& r : rows) sig += r.text + '\n';
    if (sig == listSig_) {refreshStats (); return;}
    listSig_ = sig;
    int const keep = list_->verticalScrollBar () ? list_->verticalScrollBar ()->value () : 0;
    list_->clear ();
    for (auto const& r : rows)
      {
        auto * it = new QListWidgetItem {r.text, list_};
        it->setData (Qt::UserRole, QPointF {r.t0, r.t1});
        it->setData (Qt::UserRole + 1, r.decoded);
        if (!r.decoded) it->setForeground (QColor {0x9a, 0xa4, 0xb4});
        if (r.toMe) {it->setBackground (nbm::toMeBackground ()); it->setForeground (Qt::black);}
      }
    auto * hint = new QListWidgetItem {tr ("the Dec number matches the red line on the spectrum; the ms column is the ping length, S = short ping, L = long ping (1 s or more); — = ping not decoded"), list_};
    hint->setForeground (QColor {0x9a, 0xa4, 0xb4});
    if (list_->verticalScrollBar ()) list_->verticalScrollBar ()->setValue (keep);
    refreshStats ();
  }

  // IC8TEM-Claude (6/12, voce 9d): ping del periodo sopra il rumore (stessa ricerca della rete N1, soglia 4 dB);
  // mentre il periodo cresce si rifa' al piu' una volta al secondo (100 colonne da 10 ms)
  void PingDisplay::updateSegs (PingPeriod & p) const
  {
    if (p.samples.isEmpty ()) {p.segs.clear (); return;}
    if (p.segColumns >= 0 && p.columns - p.segColumns < 100) return;
    p.segs.clear ();
    for (auto const& g : periodSegments (p, 4.0))
      p.segs << PingSeg {g.t0, g.t1, g.peakDb, g.freqHz};
    p.segColumns = p.columns;
  }

  void PingDisplay::accountPeriod (PingPeriod & p)
  {
    if (p.samples.isEmpty ()) return;
    p.segColumns = -1;   // il periodo e' completo: ricerca definitiva
    updateSegs (p);
    QVector<double> times;
    for (auto const& d : p.decodes) times << d.t;
    session_.addPeriod (p.segs, times);
    // voce 908: i ping rimasti senza riga; un periodo escluso dalla ricezione non conta
    if (channel_ == Channel::First && !(rxExcluded && rxExcluded (p.utc)))
      {
        QVector<PingSeg> unread;   // voce 903
        for (auto const& s : p.segs)
          if (!pingDecoded (s, times))
            {
              unread << s;
              LostPing l;
              l.seg = s;
              l.utc = p.utc;
              l.mode = msMode_;
              l.trPeriod = p.trPeriod;
              l.samples = p.samples;
              lost_.prepend (l);
            }
        while (lost_.size () > kLostMax) lost_.removeLast ();
        refreshLost ();
        if (!unread.isEmpty ()) Q_EMIT unreadPings (unread, p.samples, p.utc, p.trPeriod);
      }
    // IC8TEM-Claude (11/12, voce 11): esito delle zone che la N1 ha fatto provare (il periodo esce del tutto: le
    // righe della doppia passata e dei clic sono gia' arrivate)
    if (!p.autoZones.isEmpty ())
      {
        // la rete impara da quello che legge il decoder di oggi: le righe della fase mobile non contano (voce 828)
        times.clear ();
        for (auto const& d : p.decodes) if (!d.mobile) times << d.t;
        QList<nbm::N1Zone> zones;
        for (auto& z : p.autoZones)
          {
            zones << nbm::N1Zone {z.t0, z.t1, z.z, z.picked};
            z.picked = false;    // una volta sola
          }
        nbm::n1Learn (nbm::n1Calib (), zones, QList<double> (times.cbegin (), times.cend ()));
      }
  }

  // ---- voce 908
  void PingDisplay::refreshLost ()
  {
    for (auto * b : {lostHead_, lostRow_})
      if (b)
        {
          b->setText (tr ("Unread: %1").arg (lost_.size ()));
          b->setEnabled (!lost_.isEmpty ());
        }
  }

  void PingDisplay::fillLostMenu (QMenu * menu)
  {
    menu->clear ();
    for (int i = 0; i < lost_.size (); ++i)
      {
        auto const& l = lost_.at (i);
        QString text = QStringLiteral ("%1 · %2 s · %3 dB · %4 ms · %5 Hz · %6").arg (l.utc).arg (l.seg.t0, 0, 'f', 1)
          .arg (QString::asprintf ("%+.0f", l.seg.peakDb)).arg (int ((l.seg.t1 - l.seg.t0) * 1000 + 0.5)).arg (int (l.seg.freqHz + 0.5)).arg (l.mode);
        if (!l.read.isEmpty ()) text += QStringLiteral (" → ") + l.read;
        else if (l.tried) text += QStringLiteral (" → ") + tr ("nothing read");
        auto * a = menu->addAction (text.replace (QLatin1Char ('&'), QStringLiteral ("&&")));
        connect (a, &QAction::triggered, this, [this, utc = l.utc, t0 = l.seg.t0] {
            // l'elenco puo' essersi spostato mentre il menu era aperto
            for (int k = 0; k < lost_.size (); ++k)
              if (lost_.at (k).utc == utc && lost_.at (k).seg.t0 == t0) {rereadLost (k); return;}
          });
      }
  }

  void PingDisplay::rereadLost (int index)
  {
    if (index < 0 || index >= lost_.size ()) return;
    auto & l = lost_[index];
    l.tried = true;
    PingPeriod p;
    p.samples = l.samples;
    p.utc = l.utc;
    p.trPeriod = l.trPeriod;
    double const t0 = std::max (0.0, l.seg.t0 - 0.1), t1 = std::min (l.trPeriod, l.seg.t1 + 0.1);
    autoPeriod_ = &p;       // chi riceve pick copia l'audio prima di tornare
    manualPick_ = true;     // clic dell'operatore
    Q_EMIT pick (t0, t1, false);
    manualPick_ = false;
    autoPeriod_ = nullptr;
  }

  bool PingDisplay::takeLost (QString const& utc, double t, QString const& message)
  {
    if (holdsPeriod (utc)) return false;
    int at = -1;
    double best = 1e9;
    for (int i = 0; i < lost_.size (); ++i)
      {
        auto const& l = lost_.at (i);
        if (l.utc != utc || !l.tried) continue;
        double const off = t < l.seg.t0 ? l.seg.t0 - t : t > l.seg.t1 ? t - l.seg.t1 : 0.0;
        if (off < best) {best = off; at = i;}
      }
    if (at < 0) return false;
    auto const text = message.trimmed ();
    auto & read = lost_[at].read;
    if (!text.isEmpty () && !read.split (QStringLiteral (" | ")).contains (text)) read += (read.isEmpty () ? QString {} : QStringLiteral (" | ")) + text;
    return true;
  }

  void PingDisplay::listPick (QListWidgetItem * it, bool wide, bool force)
  {
    if (!it) return;
    auto const v = it->data (Qt::UserRole);
    if (v.isNull ()) return;
    QPointF const r = v.toPointF ();
    // sulle righe gia' decodificate il doppio clic ingrandisce soltanto; il menu del tasto destro decodifica sempre
    if (it->data (Qt::UserRole + 1).toBool () && !force)
      {
        selT0_ = r.x ();
        selT1_ = r.y ();
        selWide_ = false;
        refreshList ();
        zoom_->update ();
        full_->update ();
        prev_->update ();
        return;
      }
    select (r.x (), r.y (), wide);
  }

  void PingDisplay::refreshStats ()
  {
    if (!stats_) return;
    // la sessione chiusa piu' il periodo mostrato sotto (ancora aperto)
    PingSessionStats st = session_;
    {
      auto & cur = const_cast<PingPeriod &> (current_);
      updateSegs (cur);
      QVector<double> times;
      for (auto const& d : cur.decodes) times << d.t;
      st.addPeriod (cur.segs, times);
    }
    {
      auto & prev = const_cast<PingPeriod &> (previous_);
      updateSegs (prev);
      QVector<double> times;
      for (auto const& d : prev.decodes) times << d.t;
      st.addPeriod (prev.segs, times);
    }
    stats_->setText (tr ("Session: %1 periods with pings · %2 pings, %3 decoded (%4%) · %5 lines · average %6 ms, longest %7 ms · best +%8 dB")
                     .arg (st.periods).arg (st.pings).arg (st.decodedPings).arg (st.percentDecoded ())
                     .arg (st.decodes).arg (st.averageMs ()).arg (st.longestMs).arg (st.bestDb, 0, 'f', 0));
  }
}
