// IC8TEM-Claude (7/12): due serie di colori della scheda Notifiche (chiaro/scuro) e niente testo bianco sul chiaro
#include <QtTest>
#include "widgets/NbmNotifyColors.hpp"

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
