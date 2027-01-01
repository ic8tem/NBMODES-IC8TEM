// NBMODES-IC8TEM — popup di adattamento al computer e popup di chiusura.
// Il popup di chiusura riprende quello di YAEC e YA-NEC (icona, domanda in grassetto,
// ringraziamento in corsivo, barra grigia con Si' e No).
#include "NbmHostDialogs.hpp"
#include "NbmGpu.hpp"
#include <algorithm>
#include <QLocale>
#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#else
#  include <unistd.h>
#endif

#include <QStandardPaths>

#include <QApplication>
#include <QCheckBox>
#include <QDialog>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QGraphicsOpacityEffect>
#include <QPushButton>
#include <QScreen>
#include <QSettings>
#include <QStringList>
#include <QSysInfo>
#include <QThread>
#include <QTimer>
#include <QVBoxLayout>
#include <QIcon>
#include <QStyle>

#if defined(__GNUC__) && (defined(__x86_64__) || defined(__i386__))
#include <cpuid.h>
#include <cstring>
#endif


namespace nbm
{
  namespace
  {
    QString cpuBrand ()
    {
#if defined(__GNUC__) && (defined(__x86_64__) || defined(__i386__))
      unsigned max = __get_cpuid_max (0x80000000u, nullptr);
      if (max >= 0x80000004u)
        {
          char brand[49] {};
          unsigned * p = reinterpret_cast<unsigned *> (brand);
          for (unsigned leaf = 0; leaf < 3; ++leaf)
            __get_cpuid (0x80000002u + leaf, p + 4 * leaf, p + 4 * leaf + 1, p + 4 * leaf + 2, p + 4 * leaf + 3);
          return QString::fromLatin1 (brand).simplified ();
        }
#endif
      return QSysInfo::currentCpuArchitecture ();
    }

    QFrame * greyBar (QWidget * parent, QList<QPushButton *> const& buttons)
    {
      auto bar = new QFrame {parent};
      bar->setObjectName ("nbmGreyBar");
      // IC8TEM-Claude (1/1/2027, foto della 1.19): col tema nero restava chiara: la tavolozza qui e' quella di Qt, non del tema.
      // Una velatura sopra lo sfondo della finestra va bene con tutti i temi
      bar->setStyleSheet ("#nbmGreyBar { background: rgba(128, 128, 128, 40); border-top: 1px solid rgba(128, 128, 128, 140); }");
      auto h = new QHBoxLayout {bar};
      h->setContentsMargins (16, 10, 16, 10);
      h->setSpacing (10);
      h->addStretch ();
      for (auto b : buttons) { b->setMinimumWidth (90); h->addWidget (b); }
      return bar;
    }

    // Trattino non separabile (U+2011): il nome non va mai a capo su "NBMODES-".
    QString nbmName () { return QString::fromUtf8 ("NBMODES\u2011IC8TEM"); }

    // Colore attenuato per il ringraziamento, leggibile su temi chiari e scuri.
    // 1/12 23:44: il colore preso dalla tavolozza era quello scuro di Qt anche col tema Notte (testo grigio
    // scuro su fondo scuro): ora l'etichetta tiene il colore del tema ed e' solo attenuata
    void muted (QLabel * l)
    {
      auto * fx = new QGraphicsOpacityEffect {l};
      fx->setOpacity (0.72);
      l->setGraphicsEffect (fx);
    }

    // Le etichette a capo vanno misurate dopo aver fissato la larghezza, altrimenti Qt taglia l'ultima riga.
    void fitHeight (QDialog & d, int width)
    {
      d.layout ()->setSizeConstraint (QLayout::SetFixedSize);
      for (auto l : d.findChildren<QLabel *> ())
        if (l->wordWrap ()) l->setMinimumWidth (width - 64 - 16 - 40);
      d.adjustSize ();
    }

    QLabel * appIcon (QWidget * parent)
    {
      auto pic = new QLabel {parent};
      // icona NBM (traccia a 8 toni), non il globo di WSJT-X
      QIcon icon {QStringLiteral (":/icon_128x128.png")};
      if (icon.isNull ()) icon = QApplication::windowIcon ();
      if (icon.isNull ()) icon = parent->style ()->standardIcon (QStyle::SP_MessageBoxInformation);
      pic->setPixmap (icon.pixmap (64, 64));
      pic->setFixedSize (64, 64);
      pic->setAlignment (Qt::AlignTop);
      return pic;
    }
  }

  QString HostProfile::key () const
  {
    return QStringList {cpu, QString::number (cores), os, screens, QString::number (ramMB / 512), gpuName ()}.join ('|');   // voce 462: senza sonda OpenGL
  }

  qint64 totalRamMB ()
  {
    static qint64 const mb = [] () -> qint64 {
#ifdef _WIN32
      MEMORYSTATUSEX m;
      m.dwLength = sizeof m;
      if (GlobalMemoryStatusEx (&m)) return qint64 (m.ullTotalPhys / (1024 * 1024));
      return 0;
#else
      long const pages = sysconf (_SC_PHYS_PAGES);
      long const size = sysconf (_SC_PAGE_SIZE);
      return pages > 0 && size > 0 ? qint64 (pages) * size / (1024 * 1024) : 0;
#endif
    } ();
    return mb;
  }

  int autoFt8Threads ()
  {
    auto const ram = totalRamMB ();
    int const cores = std::max (1, QThread::idealThreadCount ());
    if (ram > 0 && ram <= 4700) return std::min (2, cores);
    if (ram > 0 && ram <= 8700) return std::min (4, cores);
    return 0;
  }

  HostProfile detectHost ()
  {
    HostProfile h;
    h.ramMB = totalRamMB ();
    h.cpu = cpuBrand ();
    h.cores = QThread::idealThreadCount ();
    h.os = QSysInfo::prettyProductName ();
    h.kernel = QSysInfo::kernelType () + ' ' + QSysInfo::kernelVersion ();
    QStringList s;
    auto const screens = QGuiApplication::screens ();
    for (int i = 0; i < screens.size (); ++i)
      {
        auto const sc = screens[i];
        auto const dpr = sc->devicePixelRatio ();
        auto const px = sc->geometry ().size () * dpr;
        int const scale = qRound (100.0 * dpr * sc->logicalDotsPerInch () / 96.0);
        s << QObject::tr ("Monitor %1: %2×%3 pixels, system scale %4%")
          .arg (i + 1).arg (px.width ()).arg (px.height ()).arg (scale);
      }
    h.screens = s.join ('\n');
    return h;
  }

  bool interactiveSession ()
  {
    if (qEnvironmentVariableIsSet ("NBM_NO_EXIT_PROMPT")) return false;
    if (QStandardPaths::isTestModeEnabled ()) return false;   // --test-mode e prove automatiche: niente finestre modali
    auto const platform = QGuiApplication::platformName ();
    return platform != "offscreen" && platform != "minimal";
  }

  void showHostAdaptation (QWidget * parent, QSettings * settings, bool force)
  {
    if (!interactiveSession () && !force) return;
    auto const h = detectHost ();
    // voce 757: fino alla 1.13 la chiave aveva anche avx2/sse2 (superldpc): si toglie, se no chi aggiorna rivede la finestra
    auto const saved = QString {settings ? settings->value ("NBM/HostProfile").toString () : QString {}}.remove (QLatin1String ("|avx2")).remove (QLatin1String ("|sse2"));
#ifdef Q_OS_MACOS
    // IC8TEM-Claude (22/12, voce 551): sul Mac l'ultimo campo (la scheda grafica) non e' piu' quello della 1.12.0
    // (gpuName () senza sonda): non si confronta, altrimenti la finestra ricompariva a tutti dopo l'aggiornamento
    if (!force && !saved.isEmpty () && saved.section ('|', 0, -2) == h.key ().section ('|', 0, -2)) return;
#else
    if (!force && saved == h.key ()) return;
#endif
    if (settings) settings->setValue ("NBM/HostProfile", h.key ());

    QDialog d {parent};
    d.setWindowTitle (QObject::tr ("%1 adapts to this computer").arg (QStringLiteral ("NBMODES-IC8TEM")));
    d.setModal (true);
    auto v = new QVBoxLayout {&d};
    v->setContentsMargins (0, 0, 0, 0);
    v->setSpacing (0);
    auto top = new QWidget {&d};
    auto th = new QHBoxLayout {top};
    th->setContentsMargins (20, 20, 20, 16);
    th->setSpacing (16);
    th->addWidget (appIcon (&d), 0, Qt::AlignTop);
    auto text = new QVBoxLayout;
    auto title = new QLabel {QObject::tr ("%1 has adjusted itself to this computer").arg (nbmName ()), top};
    auto f = title->font (); f.setBold (true); f.setPointSizeF (f.pointSizeF () * 1.25); title->setFont (f);
    title->setWordWrap (true);
    text->addWidget (title);

    QStringList found;
    found << QObject::tr ("Processor: %1, %2 threads").arg (h.cpu).arg (h.cores)
          << QObject::tr ("System: %1 (%2)").arg (h.os, h.kernel)
          << QObject::tr ("Memory: %1 GB").arg (QLocale {}.toString (h.ramMB / 1024., 'f', 1));
#ifdef Q_OS_MACOS
    // IC8TEM-Claude (20/12, voce 551): sul Mac la sonda OpenGL gira nel programma: solo se la GPU l'ha scelta l'operatore
    if (gpuWaterfallSetting (settings) == GpuWaterfall::On)
#endif
    {
      auto const& g = detectGpu ();
      QString gpu = g.name.isEmpty () ? QObject::tr ("not detected") : g.name;
      if (g.dedicatedMB > 0) gpu += QObject::tr (", %1 MB dedicated").arg (g.dedicatedMB);
      if (g.sharedMB > 0) gpu += QObject::tr (", %1 MB shared").arg (g.sharedMB);
      auto const load = gpuLoadPercent ();
      if (load >= 0) gpu += QObject::tr (", current load %1%").arg (load);
      found << QObject::tr ("Graphics card: %1").arg (gpu);
    }
    found << h.screens.split ('\n');
    QStringList set;
    set << (autoFt8Threads () > 0
            ? QObject::tr ("Multithread FT8 decoder: %1 of %2 threads, to avoid using too much memory").arg (autoFt8Threads ()).arg (h.cores)
            : QObject::tr ("Multithread FT8 decoder: all %1 available threads").arg (h.cores))
        << QObject::tr ("Memory: audio buffers allocated only when needed; chat, aircraft and satellites loaded only when you open their window")
        << QObject::tr ("Interface: operating system scale for each monitor");
    {
      QString why;
      gpuWaterfallWanted (settings, &why);
      set << QObject::tr ("Waterfall and spectrum: %1").arg (why);
#ifndef Q_OS_MACOS   // voce 551: sul Mac conta la pressione della memoria, non i 500 MB liberi
      set << QObject::tr ("If free RAM drops below 500 MB: first the waterfall goes back to the CPU, then fewer FT8 threads, then G7VRD pauses");
#endif
    }
    if (h.os.contains ("Windows 7") || h.os.contains ("Windows 8"))
      set << QObject::tr ("On %1 some recent network functions may not be available").arg (h.os);

    auto html = [] (QStringList const& lines) {
      QStringList out;
      for (auto const& l : lines) out << l.toHtmlEscaped ();
      return out.join ("<br>");
    };
    auto body = new QLabel {top};
    body->setTextFormat (Qt::RichText);
    body->setWordWrap (true);
    body->setTextInteractionFlags (Qt::TextSelectableByMouse);
    body->setText (QString {"<p><b>%1</b><br>%2</p><p><b>%3</b><br>%4</p><p><i>%5</i></p>"}
                   .arg (QObject::tr ("What I found").toHtmlEscaped (), html (found),
                         QObject::tr ("How I adjusted").toHtmlEscaped (), html (set),
                         QObject::tr ("You can change these choices in Configuration: your choices always take precedence. This notice reappears only if the computer or the monitors change.").toHtmlEscaped ()));
    text->addWidget (body);
    th->addLayout (text, 1);
    v->addWidget (top);
    auto ok = new QPushButton {QObject::tr ("OK"), &d};
    ok->setDefault (true);
    QObject::connect (ok, &QPushButton::clicked, &d, &QDialog::accept);
    v->addWidget (greyBar (&d, {ok}));
    fitHeight (d, 580);
    d.exec ();
  }

  ExitAnswer confirmExit (QWidget * parent, ExitQuestion const& question, bool * extraAnswer)
  {
    QDialog d {parent};
    d.setObjectName (QStringLiteral ("nbmConfirmExit"));   // la trova nbmAcceptExitPrompt (Windows che si spegne)
    d.setWindowTitle (QObject::tr ("Closing the program"));
    d.setModal (true);
    auto v = new QVBoxLayout {&d};
    v->setContentsMargins (0, 0, 0, 0);
    v->setSpacing (0);
    auto top = new QWidget {&d};
    auto th = new QHBoxLayout {top};
    th->setContentsMargins (20, 20, 20, 16);
    th->setSpacing (16);
    th->addWidget (appIcon (&d), 0, Qt::AlignTop);
    auto text = new QVBoxLayout;
    auto q = new QLabel {QObject::tr ("Do you want to close %1?").arg (nbmName ()), top};
    auto fq = q->font (); fq.setBold (true); fq.setPointSizeF (fq.pointSizeF () * 1.3); q->setFont (fq);
    q->setWordWrap (true);
    auto grazie = new QLabel {QObject::tr ("Thank you for using me: I hope I was useful."), top};
    auto fg = grazie->font (); fg.setItalic (true); fg.setPointSizeF (fg.pointSizeF () * 1.1); grazie->setFont (fg);
    grazie->setWordWrap (true);
    muted (grazie);
    auto now = new QLabel {top};   // voce 935
    now->setObjectName (QStringLiteral ("nbmExitNow"));
    auto fn = now->font (); fn.setBold (true); now->setFont (fn);
    now->setTextFormat (Qt::PlainText);
    now->setWordWrap (true);
    text->addWidget (q);
    text->addSpacing (8);
    text->addWidget (now);
    text->addSpacing (8);
    text->addWidget (grazie);
    QCheckBox * extra {nullptr};
    if (!question.extraQuestion.isEmpty ())
      {
        text->addSpacing (10);
        extra = new QCheckBox {question.extraQuestion, top};
        extra->setChecked (true);
        text->addWidget (extra);
      }
    text->addStretch ();
    th->addLayout (text, 1);
    v->addWidget (top);
    auto si = new QPushButton {QObject::tr ("Yes"), &d};
    auto no = new QPushButton {QObject::tr ("No"), &d};
    // voce 935
    constexpr int kAtQsoEnd = 2;   // Accepted resta «Si'»: e' quello che da' nbmAcceptExitPrompt (Windows che si spegne)
    auto atEnd = new QPushButton {QObject::tr ("Close at end of QSO"), &d};
    atEnd->setObjectName (QStringLiteral ("nbmExitAtEnd"));
    auto halt = new QPushButton {QObject::tr ("Halt Tx"), &d};
    halt->setObjectName (QStringLiteral ("nbmExitHalt"));
    QObject::connect (atEnd, &QPushButton::clicked, &d, [&d] {d.done (kAtQsoEnd);});
    QObject::connect (si, &QPushButton::clicked, &d, &QDialog::accept);
    QObject::connect (no, &QPushButton::clicked, &d, &QDialog::reject);   // Esc = No (QDialog)
    v->addWidget (greyBar (&d, {halt, atEnd, si, no}));
    int offered = -1;
    auto const refresh = [&] {
        auto const s = question.state ? question.state () : ExitState {};
        now->setText (!s.calls.isEmpty () ? QObject::tr ("QSO in progress with %1.").arg (s.calls.join (QStringLiteral (", ")))
                      : s.onAir ? QObject::tr ("A transmission is in progress.") : QString {});
        now->setVisible (!now->text ().isEmpty ());
        halt->setVisible (s.txOn && question.haltTx);
        bool const wait = !s.calls.isEmpty () && s.canWait;
        if (offered == int (wait)) return;   // il fuoco si sposta solo quando il pulsante compare o sparisce
        offered = wait;
        atEnd->setVisible (wait);
        auto * const enter = wait ? atEnd : si;   // Invio = Si', a QSO in corso «Chiudi a fine QSO»
        enter->setDefault (true);
        enter->setFocus ();
      };
    QObject::connect (halt, &QPushButton::clicked, &d, [&] {question.haltTx (); refresh ();});
    refresh ();
    fitHeight (d, 480);
    QTimer again;
    QObject::connect (&again, &QTimer::timeout, &d, refresh);
    if (question.state) again.start (500);
    int const answer = d.exec ();
    if (extraAnswer) *extraAnswer = answer != QDialog::Rejected && extra && extra->isChecked ();
    return answer == QDialog::Accepted ? ExitAnswer::Yes : answer == kAtQsoEnd ? ExitAnswer::AtQsoEnd : ExitAnswer::No;
  }

  QDialog * exitPendingWindow (QWidget * parent, QStringList const& calls, QString const& latest, std::function<void ()> onCancel)
  {
    auto * d = new QDialog {parent, Qt::Tool | Qt::CustomizeWindowHint | Qt::WindowTitleHint | Qt::WindowCloseButtonHint};
    d->setObjectName (QStringLiteral ("nbmExitPending"));
    d->setAttribute (Qt::WA_DeleteOnClose);
    d->setAttribute (Qt::WA_ShowWithoutActivating);   // la tastiera resta alla finestra principale
    d->setWindowTitle (QObject::tr ("Closing the program"));
    auto v = new QVBoxLayout {d};
    auto text = new QLabel {QObject::tr ("NBMODES closes at the end of the QSO with %1, at %2 at the latest.")
                            .arg (calls.join (QStringLiteral (", ")), latest), d};
    text->setTextFormat (Qt::PlainText);
    text->setWordWrap (true);
    text->setMinimumWidth (300);
    auto stay = new QPushButton {QObject::tr ("Do not close"), d};
    stay->setAutoDefault (false);
    v->addWidget (text);
    v->addWidget (stay, 0, Qt::AlignRight);
    v->setSizeConstraint (QLayout::SetFixedSize);
    QObject::connect (stay, &QPushButton::clicked, d, &QDialog::reject);
    QObject::connect (d, &QDialog::rejected, d, [onCancel] {if (onCancel) onCancel ();});
    d->show ();
    return d;
  }
}
