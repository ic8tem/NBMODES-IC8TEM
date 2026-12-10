// NBMODES (voce 106): il conto dell'offset del transverter mostrato nelle Impostazioni
// (offset = radio - mostrata) deve essere lo stesso che FrequencyAdapter usa davvero verso la radio.
#include <QtTest>
#include "FrequencyAdapter.hpp"
#include "models/TransverterOffset.hpp"

namespace
{
  constexpr Radio::Frequency MHz (Radio::Frequency f) {return f * 1000000u;}
}

class TestTransverterOffset : public QObject
{
  Q_OBJECT

private:
  Q_SLOT void offsetIsRigMinusDisplayed_data ()
  {
    QTest::addColumn<qulonglong> ("radio");
    QTest::addColumn<qulonglong> ("shown");
    QTest::addColumn<qlonglong> ("offset");
    // l'esempio dell'aiuto: radio a 144 MHz per mostrare 10368 MHz
    QTest::newRow ("3cm da 144") << qulonglong (MHz (144)) << qulonglong (MHz (10368)) << qlonglong (-10224000000LL);
    // QO-100: radio a 432 MHz per mostrare 2400 MHz
    QTest::newRow ("QO-100 da 432") << qulonglong (MHz (432)) << qulonglong (MHz (2400)) << qlonglong (-1968000000LL);
    // transverter 28 -> 144 (radio HF a 28 MHz per mostrare 144 MHz)
    QTest::newRow ("2m da 28") << qulonglong (MHz (28)) << qulonglong (MHz (144)) << qlonglong (-116000000LL);
    // convertitore in giù (radio più alta della mostrata): offset positivo
    QTest::newRow ("136 kHz da 28") << qulonglong (28136000u) << qulonglong (136000u) << qlonglong (28000000LL);
    QTest::newRow ("senza transverter") << qulonglong (MHz (50)) << qulonglong (MHz (50)) << qlonglong (0);
  }

  Q_SLOT void offsetIsRigMinusDisplayed ()
  {
    QFETCH (qulonglong, radio);
    QFETCH (qulonglong, shown);
    QFETCH (qlonglong, offset);
    QCOMPARE (qlonglong (TransverterOffset::offset_for (radio, shown)), offset);
    QCOMPARE (qulonglong (TransverterOffset::radio_frequency (shown, offset)), radio);
    QCOMPARE (qulonglong (TransverterOffset::shown_frequency (radio, offset)), shown);

    // stesso conto della strada vera verso la radio (senza taratura)
    FrequencyAdapter::Projection projection;
    projection.offset = offset;
    projection.calibrated = false;
    QCOMPARE (qulonglong (projection.encode (shown)), radio);
    QCOMPARE (qulonglong (projection.decode (radio)), shown);
  }

  Q_SLOT void previewKeepsHertz ()
  {
    // 10368,200 MHz con offset -10224 MHz -> la radio va a 144,200 MHz
    QCOMPARE (TransverterOffset::radio_frequency (10368200000u, -10224000000LL), Radio::Frequency {144200000u});
  }

  Q_SLOT void wrongSignIsZero ()
  {
    // segno sbagliato: +10224 al posto di -10224 dà una radio a 20592 MHz, il contrario porta sotto zero
    QCOMPARE (TransverterOffset::radio_frequency (MHz (10368), 10224000000LL), MHz (20592));
    QCOMPARE (TransverterOffset::radio_frequency (MHz (144), -10224000000LL), Radio::Frequency {0});
    QCOMPARE (TransverterOffset::shown_frequency (MHz (10368), 10224000000LL + MHz (1000)), Radio::Frequency {0});
    QCOMPARE (TransverterOffset::radio_frequency (MHz (10224), -10224000000LL), Radio::Frequency {0});
    // frequenza non nota resta non nota
    QCOMPARE (TransverterOffset::radio_frequency (0, -10224000000LL), Radio::Frequency {0});
    QCOMPARE (TransverterOffset::shown_frequency (0, 5), Radio::Frequency {0});
  }
};

QTEST_APPLESS_MAIN (TestTransverterOffset)
#include "test_transverter_offset.moc"
