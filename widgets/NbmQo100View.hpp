// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, QO-100): finestra «Vista larga QO-100 (dall'SDR)» (bozzetto QO100-proposta, parte 3).
// Spettro e cascata degli ultimi 60 s del trasponder a banda stretta, beacon e segmento digitale marcati,
// stato dell'aggancio al beacon PSK. Clic nel segmento digitale = sposta il dial RX; rotella = zoom; trascina = scorri.
#ifndef NBM_QO100_VIEW_HPP
#define NBM_QO100_VIEW_HPP

#include <QImage>
#include <QVector>
#include <QWidget>

class QCheckBox;
class QLabel;
class QPushButton;

namespace nbm
{
  class Qo100Plot;

  class Qo100View final : public QWidget
  {
    Q_OBJECT
  public:
    explicit Qo100View (QWidget * parent = nullptr);
    // dallo SdrAudioInput::qo100Update
    void showFix (QVector<float> const& spectrumDb, double freq0Rf, double binHz, bool found, double offsetHz,
                 double snrDb, bool locked, bool inBand, double driftApplied);
    void setDial (qint64 rxHz);
    void setTrack (bool on);
    Q_SIGNAL void dialRequested (qint64 rxHz);
    Q_SIGNAL void resetDrift ();
    Q_SIGNAL void trackToggled (bool on);
    Q_SIGNAL void visibilityChanged (bool visible);

  protected:
    void showEvent (QShowEvent *) override;
    void hideEvent (QHideEvent *) override;

  private:
    Qo100Plot * plot_;
    QLabel * pill_;
    QLabel * offset_;
    QLabel * snr_;
    QLabel * updated_;
    QCheckBox * track_;
    QList<QPushButton *> spans_;
  };

  // spettro (sopra) e cascata (sotto) in frequenza di discesa vera
  class Qo100Plot final : public QWidget
  {
    Q_OBJECT
  public:
    explicit Qo100Plot (QWidget * parent = nullptr);
    void push (QVector<float> const& db, double freq0Rf, double binHz, double drift, double beaconMeasuredRf, bool found);
    void setDial (qint64 hz) {dial_ = hz; QWidget::update ();}
    void setSpan (double lowHz, double highHz);
    Q_SIGNAL void clicked (qint64 rxHz);

  protected:
    void paintEvent (QPaintEvent *) override;
    void resizeEvent (QResizeEvent *) override;
    void wheelEvent (QWheelEvent *) override;
    void mousePressEvent (QMouseEvent *) override;
    void mouseMoveEvent (QMouseEvent *) override;
    void mouseReleaseEvent (QMouseEvent *) override;

  private:
    double xToHz (double x) const;
    double hzToX (double hz) const;
    QRectF specRect () const;
    QRectF fallRect () const;
    void addFallLine ();
    QVector<float> db_;
    double f0_ {0};         // frequenza vera del bin 0
    double bin_ {1};
    double low_;            // finestra mostrata
    double high_;
    qint64 dial_ {0};
    double beaconRf_ {0};
    bool found_ {false};
    QImage fall_;           // cascata: una riga ~ogni 250 ms, 240 righe = 60 s
    QVector<QVector<float>> rows_;
    QVector<double> rowsF0_;
    QVector<double> rowsBin_;
    bool dragging_ {false};
    bool moved_ {false};
    double dragX_ {0};
  };
}

#endif
