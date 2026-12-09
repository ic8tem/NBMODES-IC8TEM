// IC8TEM-Claude (9/12, voce 36): prove della logica pura del collegamento TCI (Transceiver/NbmTciLink.hpp):
// comandi spezzati in piu' messaggi, tempi della riconnessione ogni 5 s, TX ferma dopo una caduta in TX.

#include <QtTest>
#include "Transceiver/NbmTciLink.hpp"

namespace
{
  bool known (QString const& head)
  {
    static QStringList const names {"vfo", "trx", "ready", "start", "stop", "protocol", "device",
                                    "modulation", "split_enable", "audio_start", "rx_enable"};
    return names.contains (head);
  }
}

class TestNbmTciLink : public QObject
{
  Q_OBJECT

private:
  Q_SLOT void complete_messages_pass_at_once ()
  {
    nbm::TciMessageBuffer b;
    QCOMPARE (b.feed ("vfo:0,0,14074000;trx:0,false;", known),
              (QStringList {"vfo:0,0,14074000", "trx:0,false"}));
    QVERIFY (!b.hasPending ());
  }

  Q_SLOT void split_command_is_joined ()
  {
    nbm::TciMessageBuffer b;
    QCOMPARE (b.feed ("trx:0,false;vfo:0,0,14", known), (QStringList {"trx:0,false"}));
    QVERIFY (b.hasPending ());
    QCOMPARE (b.feed ("074000;", known), (QStringList {"vfo:0,0,14074000"}));
    QVERIFY (!b.hasPending ());
    // spezzato a meta' del nome
    QCOMPARE (b.feed ("vf", known), QStringList {});
    QCOMPARE (b.feed ("o:0,1,7074000;ready;", known), (QStringList {"vfo:0,1,7074000", "ready"}));
  }

  Q_SLOT void unterminated_message_followed_by_new_command ()
  {
    nbm::TciMessageBuffer b;
    // server che non mette il «;» finale: il pezzo passa appena arriva il comando dopo
    QCOMPARE (b.feed ("split_enable:0,false", known), QStringList {});
    QCOMPARE (b.feed ("ready", known), (QStringList {"split_enable:0,false"}));
    QCOMPARE (b.flush (), (QStringList {"ready"}));
    QCOMPARE (b.flush (), QStringList {});
  }

  Q_SLOT void head_of_command ()
  {
    QCOMPARE (nbm::TciMessageBuffer::head ("VFO:0,0,1;"), QString {"vfo"});
    QCOMPARE (nbm::TciMessageBuffer::head ("ready;"), QString {"ready"});
    QCOMPARE (nbm::TciMessageBuffer::head ("074000;"), QString {"074000"});
  }

  Q_SLOT void reconnect_every_five_seconds ()
  {
    nbm::TciReconnect r;
    QVERIFY (!r.retrying ());
    r.lost (1000, false);
    QVERIFY (r.retrying ());
    QVERIFY (!r.due (5999));
    QCOMPARE (r.secondsToNext (1000), 5);
    QVERIFY (r.due (6000));
    QCOMPARE (r.attempt (6000), 1);
    QVERIFY (!r.due (10999));
    r.lost (8000, false);                 // nuove cadute durante la serie non rimandano il tentativo
    QVERIFY (r.due (11000));
    QCOMPARE (r.attempt (11000), 2);
    QVERIFY (r.restored (12500));
    QCOMPARE (r.lastDownMs (), qint64 {11500});
    QVERIFY (!r.restored (13000));
    QVERIFY (!r.due (99999));
  }

  Q_SLOT void never_during_transmission ()
  {
    nbm::TciReconnect r;
    r.lost (0, false);
    QVERIFY (!r.due (6000, true));
    QVERIFY (r.due (6000, false));
  }

  Q_SLOT void loss_in_tx_is_reported_once ()
  {
    nbm::TciReconnect r;
    r.lost (0, true);
    QVERIFY (r.takeTxStopped ());
    QVERIFY (!r.takeTxStopped ());
    r.reset ();
    QVERIFY (!r.retrying ());
  }

  Q_SLOT void log_first_five_then_every_minute ()
  {
    QVERIFY (nbm::TciReconnect::shouldLog (1));
    QVERIFY (nbm::TciReconnect::shouldLog (5));
    QVERIFY (!nbm::TciReconnect::shouldLog (6));
    QVERIFY (nbm::TciReconnect::shouldLog (12));
    QVERIFY (!nbm::TciReconnect::shouldLog (13));
    QVERIFY (nbm::TciReconnect::shouldLog (24));
  }
};

QTEST_GUILESS_MAIN (TestNbmTciLink)
#include "test_nbm_tci_link.moc"
