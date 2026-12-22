// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 557, IK0NHT, IC-7610): comandi CI-V e campioni I/Q della porta [USB 2] (Audio/NbmIcomIq.hpp)
// contro gli esempi della guida Icom A7380-10EX (pagg. 5-8). Niente radio, niente DLL.
#include "Audio/NbmIcomIq.hpp"

#include <QtTest>

using namespace nbm::icomiq;

class TestNbmIcomIq : public QObject
{
  Q_OBJECT

private slots:
  void framesArePaddedToFourBytes ()
  {
    QCOMPARE (frame ({0x1a, 0x0b, 0x01}), (Bytes {0xfe, 0xfe, 0x98, 0xe0, 0x1a, 0x0b, 0x01, 0xfd}));       // gia' 8 byte
    QCOMPARE (frame ({0x1a, 0x0b}), (Bytes {0xfe, 0xfe, 0x98, 0xe0, 0x1a, 0x0b, 0xfd, 0xff}));
    QCOMPARE (frame ({0x07, 0xd2, 0x00, 0x01}).size (), size_t (12));
  }

  void repliesOfTheGuide ()
  {
    Bytes const ok {0xfe, 0xfe, 0xe0, 0x98, 0xfb, 0xfd, 0xff, 0xff}, ng {0xfe, 0xfe, 0xe0, 0x98, 0xfa, 0xfd, 0xff, 0xff};
    QCOMPARE (parseReply (ok.data (), ok.size ()), Reply::Ok);
    QCOMPARE (parseReply (ng.data (), ng.size ()), Reply::Ng);
    Bytes const state {0xfe, 0xfe, 0xe0, 0x98, 0x1a, 0x0b, 0x01, 0xfd};
    Bytes data;
    QCOMPARE (parseReply (state.data (), state.size (), &data), Reply::Data);
    QCOMPARE (data, (Bytes {0x1a, 0x0b, 0x01}));
  }

  void repliesInTheMiddleOfOtherBytes ()
  {
    // eco del comando (verso la radio) e riempimento prima della risposta: si salta tutto e si legge quella giusta
    Bytes b = frame ({0x1a, 0x0b, 0x01});
    Bytes const ng {0xff, 0xff, 0xfe, 0xfe, 0xe0, 0x98, 0xfa, 0xfd};
    b.insert (b.end (), ng.begin (), ng.end ());
    QCOMPARE (parseReply (b.data (), b.size ()), Reply::Ng);
    // risposta tronca o assente
    QCOMPARE (parseReply (ng.data (), 7), Reply::None);
    QCOMPARE (parseReply (nullptr, 0), Reply::None);
    Bytes const pad (16, 0xff);
    QCOMPARE (parseReply (pad.data (), pad.size ()), Reply::None);
  }

  void samplesAreLittleEndianIThenQ ()
  {
    unsigned char const raw[] {0x00, 0x40, 0x00, 0xc0, 0xff, 0x7f, 0x00, 0x80};   // 16384, -16384, 32767, -32768
    std::vector<std::complex<float>> out;
    Unpacker u;
    u.process (raw, sizeof raw, out);
    QCOMPARE (out.size (), size_t (2));
    QCOMPARE (out[0], std::complex<float> (0.5f, -0.5f));
    QCOMPARE (out[1], std::complex<float> (32767.f / 32768.f, -1.f));
  }

  void brokenReadsNeverSwapIAndQ ()
  {
    std::vector<unsigned char> raw;
    for (int i = 0; i < 1000; ++i) for (int v : {i, -i}) {raw.push_back (v & 0xff); raw.push_back ((v >> 8) & 0xff);}
    for (size_t step : {1u, 2u, 3u, 5u, 7u, 1021u})
      {
        Unpacker u;
        std::vector<std::complex<float>> all, part;
        for (size_t p = 0; p < raw.size (); p += step)
          {
            u.process (raw.data () + p, std::min (step, raw.size () - p), part);
            all.insert (all.end (), part.begin (), part.end ());
          }
        QCOMPARE (all.size (), size_t (1000));
        for (int i = 0; i < 1000; ++i) QCOMPARE (all[i], std::complex<float> (i / 32768.f, -i / 32768.f));
      }
  }
};

QTEST_APPLESS_MAIN (TestNbmIcomIq)
#include "test_nbm_icom_iq.moc"
