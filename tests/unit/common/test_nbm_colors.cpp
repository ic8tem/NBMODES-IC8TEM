// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM: gruppi di bande, prefisso WPX, CQ diretti, risposta PSKReporter.
#include <QtTest>

#include "logbook/BandGroups.hpp"
#include "logbook/DirectedCq.hpp"
#include "models/DecodeHighlightingModel.hpp"
#include "widgets/NbmPskHeard.hpp"

class TestNbmColors : public QObject
{
  Q_OBJECT
private slots:
  void bandGroups ()
  {
    QCOMPARE (nbm::bandGroup ("60m"), nbm::BandGroup::HF);
    QCOMPARE (nbm::bandGroup ("10m"), nbm::BandGroup::HF);
    QCOMPARE (nbm::bandGroup ("8m"), nbm::BandGroup::VHF);
    QCOMPARE (nbm::bandGroup ("4m"), nbm::BandGroup::VHF);
    QCOMPARE (nbm::bandGroup ("2m"), nbm::BandGroup::VHF);
    QCOMPARE (nbm::bandGroup ("70cm"), nbm::BandGroup::UHF);
    QCOMPARE (nbm::bandGroup ("23cm"), nbm::BandGroup::UHF);
    QCOMPARE (nbm::bandGroup ("13cm"), nbm::BandGroup::Up);
    QCOMPARE (nbm::bandGroup ("3cm"), nbm::BandGroup::Up);
    QCOMPARE (nbm::bandGroup ("630m"), nbm::BandGroup::None);
  }

  void wpx ()
  {
    QCOMPARE (nbm::wpxPrefix ("IC8TEM"), QString {"IC8"});
    QCOMPARE (nbm::wpxPrefix ("3DA0XX"), QString {"3DA0"});
    QCOMPARE (nbm::wpxPrefix ("9A1AA"), QString {"9A1"});
    QCOMPARE (nbm::wpxPrefix ("IC8TEM/P"), QString {"IC8"});
    QCOMPARE (nbm::wpxPrefix ("F/IC8TEM"), QString {"F0"});
    QCOMPARE (nbm::wpxPrefix ("W1AW/4"), QString {"W4"});
    QCOMPARE (nbm::wpxPrefix ("<IK0ABC>"), QString {"IK0"});
    QCOMPARE (nbm::wpxPrefix (""), QString {});
  }

  void directedCq ()
  {
    QCOMPARE (nbm::directedCq ("CQ EU IC8TEM JN70"), QString {"EU"});
    QCOMPARE (nbm::directedCq ("CQ DX K1ABC FN42"), QString {"DX"});
    QCOMPARE (nbm::directedCq ("CQ POTA W1AW FN31"), QString {"POTA"});
    QCOMPARE (nbm::directedCq ("CQ IC8TEM JN70"), QString {});
    QCOMPARE (nbm::directedCq ("IC8TEM K1ABC -10"), QString {});
    using C = AD1CCty::Continent;
    QVERIFY (nbm::cqIsForMe ("EU", C::EU, C::NA));
    QVERIFY (!nbm::cqIsForMe ("NA", C::EU, C::NA));
    QVERIFY (!nbm::cqIsForMe ("DX", C::EU, C::EU));
    QVERIFY (nbm::cqIsForMe ("DX", C::EU, C::NA));
    QVERIFY (nbm::cqIsForMe ("POTA", C::EU, C::NA));
    QVERIFY (nbm::isActivityCq ("SOTA"));
    QVERIFY (nbm::isContestCq ("TEST"));
  }

  void completeItemsAddsNewRules ()
  {
    using H = DecodeHighlightingModel::Highlight;
    DecodeHighlightingModel::HighlightItems old;
    for (auto const& i : DecodeHighlightingModel::default_items ())
      if (i.type_ != H::NewPrefix && i.type_ != H::DXCCGroup && i.type_ != H::GridGroup && i.type_ != H::CallGroup)
        old << i;
    auto const full = DecodeHighlightingModel::complete_items (old);
    QCOMPARE (full.size (), DecodeHighlightingModel::default_items ().size ());
    auto index = [&full] (H t) {
      for (int i = 0; i < full.size (); ++i) if (full.at (i).type_ == t) return i;
      return -1;
    };
    QVERIFY (index (H::DXCCGroup) >= 0 && index (H::DXCCGroup) < index (H::DXCCBand));
    QVERIFY (index (H::NewPrefix) > index (H::CallBand));
    QVERIFY (index (H::CQ) > index (H::NewPrefix));
  }

  void pskReceivers ()
  {
    QByteArray const xml {
      "<receptionReports><activeReceiver callsign=\"X\"/>"
      "<receptionReport receiverCallsign=\"dl1abc\" senderCallsign=\"IC8TEM\"/>"
      "<receptionReport receiverCallsign=\"G4XYZ\" senderCallsign=\"IC8TEM\"/>"
      "<receptionReport receiverCallsign=\"G4XYZ\" senderCallsign=\"IC8TEM\"/>"
      "</receptionReports>"};
    auto const r = nbm::parsePskReceivers (xml);
    QCOMPARE (r.size (), 2);
    QVERIFY (r.contains ("DL1ABC"));
    QVERIFY (r.contains ("G4XYZ"));
  }
};

QTEST_GUILESS_MAIN (TestNbmColors)
#include "test_nbm_colors.moc"
