// IC8TEM-Claude (8/12): confronto dei locatori per l'Attivita' del mercoledi' (decodifiche, ON4KST, PSKReporter, DM4X)
#include <QtTest>
#include "widgets/NbmLocatorVote.hpp"

using nbm::LocatorVote;

class TestNbmLocatorVote : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void priorityAndPrecision ()
  {
    LocatorVote v;
    QString d;
    QCOMPARE (v.resolve ("IK0PET", "JN61", &d), QStringLiteral ("JN61"));   // nessuna fonte: il campo Locatore
    v.note (LocatorVote::Dm4x, "IK0PET-1", "JN62AA");
    QCOMPARE (v.resolve ("IK0PET", "JN61"), QStringLiteral ("JN62AA"));     // una fonte batte il campo
    v.note (LocatorVote::Psk, "IK0PET", "JN61FV");
    QCOMPARE (v.resolve ("IK0PET", ""), QStringLiteral ("JN61FV"));         // PSKReporter prima di DM4X
    v.note (LocatorVote::Decode, "IK0PET", "JN61");
    QCOMPARE (v.resolve ("IK0PET", "", &d), QStringLiteral ("JN61FV"));     // decodifica JN61, piu' preciso dallo stesso quadrato
    QVERIFY (d.contains ("DM4X"));                                           // DM4X dice un altro quadrato: si vede nel confronto
    v.note (LocatorVote::Kst, "IK0PET", "JN61GW");
    QCOMPARE (v.resolve ("IK0PET", ""), QStringLiteral ("JN61GW"));         // ON4KST prima di PSKReporter
    v.note (LocatorVote::Decode, "<IK0PET>", "JN52");
    QCOMPARE (v.resolve ("IK0PET", ""), QStringLiteral ("JN52"));           // la decodifica vince anche su un altro quadrato
  }
  void paddingAndSsid ()
  {
    LocatorVote v;
    v.note (LocatorVote::Psk, "IZ7NLJ-SDR", "JN80LL");                       // centro del quadrato: vale come 4 caratteri
    QCOMPARE (v.resolve ("IZ7NLJ", ""), QStringLiteral ("JN80"));
    v.note (LocatorVote::Psk, "IZ7NLJ", "JN80");
    v.note (LocatorVote::Psk, "IZ7NLJ", "JN80ON");
    v.note (LocatorVote::Psk, "IZ7NLJ", "JN80");                             // il 4 dopo il 6 dello stesso quadrato non lo toglie
    QCOMPARE (v.resolve ("IZ7NLJ", ""), QStringLiteral ("JN80ON"));
    v.note (LocatorVote::Decode, "IZ7NLJ", "RR73");                          // non e' un locatore
    QCOMPARE (v.resolve ("IZ7NLJ", ""), QStringLiteral ("JN80ON"));
  }
};

QTEST_GUILESS_MAIN (TestNbmLocatorVote)
#include "test_nbm_locator_vote.moc"
