// IC8TEM-Claude (7/12): due serie di colori della scheda Notifiche (chiaro/scuro) e niente testo bianco sul chiaro
#include <QtTest>
#include <cmath>
#include "widgets/NbmDefaults.hpp"
#include "widgets/NbmNotifyColors.hpp"
#include "widgets/NbmTheme.hpp"

using namespace nbm::notifyColors;
using H = DecodeHighlightingModel::Highlight;
using Info = DecodeHighlightingModel::HighlightInfo;

class TestNbmNotifyColors : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void mergeKeepsEnabledAndOrder ()
  {
    Items base {Info {H::DXCC, true, QBrush {}, QBrush {QColor {1, 2, 3}}}, Info {H::Grid, false, QBrush {}, QBrush {}}};
    Items from {Info {H::Grid, true, QBrush {QColor {Qt::black}}, QBrush {QColor {0, 0x96, 0xff}}}};
    auto const m = withColors (base, from);
    QCOMPARE (m.size (), 2);
    QCOMPARE (m[0].background_.color (), QColor (1, 2, 3));   // DXCC non c'e' in «from»: resta
    QCOMPARE (m[1].type_, H::Grid);
    QCOMPARE (m[1].enabled_, false);                         // l'accensione resta quella di base
    QCOMPARE (m[1].background_.color (), QColor (0, 0x96, 0xff));
  }
  void lightHasNoWhiteText ()
  {
    Items items {Info {H::DXCC, true, QBrush {QColor {Qt::white}}, QBrush {QColor {0xff, 0x99, 0x73}}},
                 Info {H::MyCall, true, QBrush {QColor {0, 0x80, 0}}, QBrush {}}};
    auto const out = noWhiteText (items);
    QCOMPARE (out[0].foreground_.style (), Qt::NoBrush);
    QCOMPARE (out[0].background_.color (), QColor (0xff, 0x99, 0x73));
    QCOMPARE (out[1].foreground_.color (), QColor (0, 0x80, 0));
    // il preset chiaro di NBMODES non ha piu' testo bianco
    for (auto const& c : DecodeHighlightingModel::nbm_color_preset (false))
      QVERIFY2 (c.foreground_.style () == Qt::NoBrush || c.foreground_.color () != QColor {Qt::white},
                qPrintable (DecodeHighlightingModel::highlight_name (c.type_)));
  }
  // voce 850: contrasto WCAG fra due colori
  static double contrast (QColor const& a, QColor const& b)
  {
    auto const lum = [] (QColor const& c) {
        auto const lin = [] (double v) {return v <= 0.04045 ? v / 12.92 : std::pow ((v + 0.055) / 1.055, 2.4);};
        return 0.2126 * lin (c.redF ()) + 0.7152 * lin (c.greenF ()) + 0.0722 * lin (c.blueF ());
      };
    double const x = lum (a), y = lum (b);
    return (qMax (x, y) + 0.05) / (qMin (x, y) + 0.05);
  }

  // IC8TEM-Claude (30/12, voce 850, IC8TEM: «correggi il verde del già lavorato nel tema scuro»): sul verde di serie si legge
  // sia il testo dei CQ sia il grigio degli altri messaggi (con «Inverti» il contrasto e' lo stesso), e il verde stacca dal pannello
  // meno di ogni novita' accesa di serie. Il tema chiaro resta com'era
  void darkWorkedGreenReadable ()
  {
    QFile in {QStringLiteral (NBM_SOURCE_DIR "/defaults/nbmodes-defaults.ini")};
    QVERIFY (in.open (QIODevice::ReadOnly | QIODevice::Text));
    QMap<QString, QColor> c;
    for (auto const& e : nbm::defaults::parse (QString::fromUtf8 (in.readAll ())).entries)
      if (e.key.startsWith (QLatin1String ("colore."))) c[e.key] = QColor {e.value};
    QColor const green = c["colore.scuro.Lavorato"];
    QVERIFY (green.isValid ());
    QCOMPARE (c["colore.chiaro.Lavorato"], QColor (0x00, 0xff, 0x00));
    QVERIFY2 (contrast (green, c["colore.scuro.CQ.testo"]) >= 4.5, qPrintable (QString::number (contrast (green, c["colore.scuro.CQ.testo"]))));
    QVERIFY (contrast (green, c["colore.scuro.AltriStandard"]) >= 4.5);
    QVERIFY (green.green () > 2 * green.red () && green.green () > 2 * green.blue ());   // resta un verde
    for (auto const * theme : {"Notte", "Nero", "Scia meteorica"})
      {
        QColor const panel {nbm::themeColor (QString::fromLatin1 (theme), QStringLiteral ("panel"))};
        QVERIFY2 (panel.isValid (), theme);
        QVERIFY2 (contrast (green, panel) >= 1.5, theme);   // si distingue dal fondo
        for (auto const * news : {"DXCC", "DXCCBand", "State", "StateBand", "Grid", "GridBand", "Call"})
          QVERIFY2 (contrast (green, panel) < contrast (c[QStringLiteral ("colore.scuro.%1.sfondo").arg (news)], panel), news);
      }
    QCOMPARE (green, darkWorkedGreen ());
  }

  // IC8TEM-Claude (31/12, voce 879): «Colori di serie» da' i colori della prima installazione, in tutte e due le serie, qualunque
  // colore ci fosse prima; accensioni e ordine restano
  void defaultColoursAreTheFirstInstall ()
  {
    using Model = DecodeHighlightingModel;
    QFile in {QStringLiteral (NBM_SOURCE_DIR "/defaults/nbmodes-defaults.ini")};
    QVERIFY (in.open (QIODevice::ReadOnly | QIODevice::Text));
    auto const text = QString::fromUtf8 (in.readAll ());
    auto const me = QMetaEnum::fromType<Model::Highlight> ();
    for (bool const dark : {false, true})
      {
        Items mine = Model::default_items ();
        for (auto& i : mine) {i.foreground_ = QBrush {QColor {1, 2, 3}}; i.background_ = QBrush {QColor {4, 5, 6}}; i.enabled_ = !i.enabled_;}
        QColor worked, other;
        auto const got = firstInstall (mine, dark, text, &worked, &other);
        QCOMPARE (got.size (), mine.size ());
        for (int k = 0; k < got.size (); ++k)
          {
            QVERIFY (got[k].type_ == mine[k].type_ && got[k].enabled_ == mine[k].enabled_);
            QVERIFY2 (got[k].foreground_ != mine[k].foreground_ && got[k].background_ != mine[k].background_, me.valueToKey (int (got[k].type_)));
          }
        // ogni riga del file, com'e' scritta
        QString const set = dark ? "scuro" : "chiaro";
        int colours = 0;
        for (auto const& e : nbm::defaults::parse (text).entries)
          {
            auto const p = e.key.split ('.');
            if (p[0] != "colore" || p[1] != set) continue;
            ++colours;
            QColor have = p[2] == "Lavorato" ? worked : p[2] == "AltriStandard" ? other : QColor {};
            for (auto const& i : got) if (p.size () == 4 && p[2] == me.valueToKey (int (i.type_))) have = (p[3] == "testo" ? i.foreground_ : i.background_).color ();
            QVERIFY2 (have == QColor {e.value}, qPrintable (e.key));
          }
        QCOMPARE (colours, 19);
        // quello che il file non dice: i colori di NBMODES
        for (auto const& i : got)
          for (auto const& p : Model::nbm_color_preset (dark))
            if (p.type_ == i.type_ && (i.type_ == Model::Highlight::Wanted || i.type_ == Model::Highlight::DXpedition))
              QCOMPARE (i.background_.color (), p.background_.color ());
      }
  }

  // chi aggiorna: il verde vecchio di serie passa al nuovo, uno scelto dall'operatore resta; una volta sola
  void darkWorkedGreenRenewed ()
  {
    QTemporaryDir dir;
    QString const live = QStringLiteral ("NBM/WorkedColor"), dark = setKey (true) + "WorkedColor", light = setKey (false) + "WorkedColor";
    QColor const mine {0x12, 0x80, 0x34};
    auto const run = [&] (char const * name, QVariant const& liveColour, QVariant const& darkColour, char const * series, QColor wantLive, QColor wantDark) {
        QString const file = dir.filePath (QString::fromLatin1 (name));
        {
          QSettings s {file, QSettings::IniFormat};
          s.setValue (QStringLiteral ("NBM/DecodeColors"), QString::fromLatin1 (series));
          s.setValue (live, liveColour);
          s.setValue (dark, darkColour);
          s.setValue (light, oldDarkWorkedGreen ());   // sul chiaro quel verde lo ha scelto l'operatore
        }
        QSettings s {file, QSettings::IniFormat};
        renewDarkWorkedGreen (s, false);
        leaveClassicWorkedGreen (s);
        bool good = s.value (live).value<QColor> () == wantLive && s.value (dark).value<QColor> () == wantDark
          && s.value (light).value<QColor> () == oldDarkWorkedGreen ();
        s.setValue (dark, oldDarkWorkedGreen ());      // rimesso apposta dopo: non si tocca piu'
        return good && 0 == renewDarkWorkedGreen (s, false) && s.value (dark).value<QColor> () == oldDarkWorkedGreen ();
      };
    auto const old = oldDarkWorkedGreen (), fresh = darkWorkedGreen ();
    QColor const lightGreen {0x00, 0xff, 0x00};
    QVERIFY (run ("scuro.ini", old, old, "scuro-v6", fresh, fresh));
    QVERIFY (run ("testo.ini", "#00bf00", "#00BF00", "scuro-v6", fresh, fresh));      // scritto come testo
    QVERIFY (run ("mio.ini", mine, mine, "scuro-v6", mine, mine));
    QVERIFY (run ("chiaro.ini", lightGreen, old, "chiaro-v6", lightGreen, fresh));    // tema chiaro in uso: cambia solo la serie scura
    QVERIFY (run ("chiaro-mio.ini", old, mine, "chiaro-v6", old, mine));
  }

  // chi aggiorna stando in «WSJT-X classico», che tiene i colori del tema di prima: li' non cambia niente, il verde vecchio
  // della serie scura si rinnova quando ne esce
  void darkWorkedGreenFromClassic ()
  {
    QTemporaryDir dir;
    QString const live = QStringLiteral ("NBM/WorkedColor");
    auto const leave = [&] (char const * name, char const * series, QColor const& colour) {
        QSettings s {dir.filePath (QString::fromLatin1 (name)), QSettings::IniFormat};
        s.setValue (QStringLiteral ("NBM/DecodeColors"), QString::fromLatin1 (series));
        s.setValue (live, colour);
        renewDarkWorkedGreen (s, true);
        if (s.value (live).value<QColor> () != colour) return QColor {};   // cambiato gia' nel classico
        renewDarkWorkedGreen (s, true);                                    // un altro avvio nel classico
        leaveClassicWorkedGreen (s);
        auto const got = s.value (live).value<QColor> ();
        s.setValue (live, oldDarkWorkedGreen ());                          // scelto dopo: resta
        leaveClassicWorkedGreen (s);
        return s.value (live).value<QColor> () == oldDarkWorkedGreen () ? got : QColor {};
      };
    QColor const mine {0x12, 0x80, 0x34};
    QCOMPARE (leave ("scuro.ini", "scuro-v6", oldDarkWorkedGreen ()), darkWorkedGreen ());
    QCOMPARE (leave ("mio.ini", "scuro-v6", mine), mine);
    QCOMPARE (leave ("chiaro.ini", "chiaro-v6", oldDarkWorkedGreen ()), oldDarkWorkedGreen ());
  }

  void keysAndDefaults ()
  {
    QCOMPARE (setKey (true), QStringLiteral ("NBM/Notify/Set/dark/"));
    QCOMPARE (setKey (false), QStringLiteral ("NBM/Notify/Set/light/"));
    QVERIFY (defaultWorked (true) != defaultWorked (false));
    QVERIFY (defaultOtherStd (false).isValid ());
  }
};

QTEST_GUILESS_MAIN (TestNbmNotifyColors)
#include "test_nbm_notify_colors.moc"
