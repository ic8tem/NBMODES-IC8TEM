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

  // IC8TEM-Claude (12/12, voce 397 D6, IC8TEM: «Meno RAM»): un nominativo che nessuna fonte riporta da piu' di 24 ore
  // viene dimenticato; per i piu' giovani resolve () e il «detail» restano identici; tetto di 50000 nominativi
  void forgetsAfter24Hours ()
  {
    qint64 const hour = 3600 * 1000LL;
    qint64 const t0 = 5 * hour;
    LocatorVote v;
    LocatorVote young;                                                       // riferimento: solo voci giovani
    auto both = [&] (int s, QString const& c, QString const& g, qint64 t) {v.note (s, c, g, t); young.note (s, c, g, t);};
    v.note (LocatorVote::Psk, "IK0PET", "JN61FV", t0);
    v.note (LocatorVote::Dm4x, "IK0PET", "JN62", t0);
    v.note (LocatorVote::Decode, "W1AW", "FN31", t0);
    both (LocatorVote::Decode, "IZ7NLJ", "JN80", t0 + 2 * hour);
    v.note (LocatorVote::Dm4x, "DL5EAG", "JO62", t0 + 3 * hour);
    both (LocatorVote::Kst, "IZ7NLJ", "JN80ON", t0 + 20 * hour);
    both (LocatorVote::Dm4x, "IZ7NLJ", "JN71", t0 + 20 * hour);
    both (LocatorVote::Psk, "DL5EAG", "JO62QM", t0 + 23 * hour);            // altra fonte: DL5EAG resta, con la vecchia DM4X
    v.note (LocatorVote::Dm4x, "W1AW", "FN31", t0 + 24 * hour);             // esattamente 24 ore dopo: resta
    QString before;
    QCOMPARE (v.resolve ("IZ7NLJ", "JN99", &before), QStringLiteral ("JN80ON"));
    QCOMPARE (v.size (), 4);
    v.note (LocatorVote::Psk, "IW2DNI", "JN45", t0 + 24 * hour + 11 * 60000);   // pulizia: IK0PET ha piu' di 24 ore
    QCOMPARE (v.size (), 4);
    QString d;
    QCOMPARE (v.resolve ("IK0PET", "JN61", &d), QStringLiteral ("JN61"));   // dimenticato: torna il campo Locatore
    QVERIFY (d.contains ("campo Locatore/CALL3"));
    QCOMPARE (v.resolve ("IZ7NLJ", "JN99", &d), QStringLiteral ("JN80ON"));
    QCOMPARE (d, before);                                                    // stesso testo di prima della pulizia
    QString dy;
    QCOMPARE (young.resolve ("IZ7NLJ", "JN99", &dy), QStringLiteral ("JN80ON"));
    QCOMPARE (d, dy);
    QCOMPARE (v.resolve ("DL5EAG", "", &d), QStringLiteral ("JO62QM"));
    QVERIFY (d.contains ("DM4X JO62"));                                      // la fonte vecchia della voce viva resta
    QCOMPARE (v.resolve ("W1AW", ""), QStringLiteral ("FN31"));

    // voce ferma da piu' di 24 ore ma pulizia non ancora passata (ultima 2 minuti prima): conta come dimenticata
    v.note (LocatorVote::Psk, "IZ7NLJ", "JN80ON", t0 + 47 * hour);
    v.note (LocatorVote::Decode, "W1AW", "FN31", t0 + 47 * hour);
    v.note (LocatorVote::Psk, "IW2DNI", "JN45", t0 + 48 * hour + 1);       // pulizia: DL5EAG via, IZ7NLJ e W1AW restano
    QCOMPARE (v.resolve ("DL5EAG", "JO62"), QStringLiteral ("JO62"));
    v.note (LocatorVote::Psk, "IW2DNI", "JN45", t0 + 71 * hour - 60000);   // pulizia: IZ7NLJ ha 24 ore meno 1 minuto
    QCOMPARE (v.resolve ("IZ7NLJ", ""), QStringLiteral ("JN80ON"));
    v.note (LocatorVote::Psk, "IZ7NLJ", "JN80", t0 + 71 * hour + 3 * 60000);   // niente pulizia, ma IZ7NLJ e' vecchio
    QCOMPARE (v.resolve ("IZ7NLJ", ""), QStringLiteral ("JN80"));           // il 6 caratteri vecchio non c'e' piu'
    QCOMPARE (v.resolve ("W1AW", ""), QStringLiteral ("FN31"));             // ancora visibile fino alla prossima pulizia
    v.note (LocatorVote::Psk, "IW2DNI", "JN45", t0 + 72 * hour);           // pulizia
    QCOMPARE (v.resolve ("W1AW", "FN20"), QStringLiteral ("FN20"));
  }

  void entryCap ()
  {
    LocatorVote v;
    qint64 const t0 = 3600 * 1000LL;
    auto call = [] (int i) {return QStringLiteral ("T%1").arg (i, 5, 10, QLatin1Char ('0'));};
    int const n = LocatorVote::maxEntries + 1;
    for (int i = 0; i < n; ++i) v.note (LocatorVote::Psk, call (i), "JN61", t0 + i);
    int const kept = LocatorVote::maxEntries * 9 / 10;                     // superato il tetto si torna al 90%
    QCOMPARE (v.size (), kept);
    QCOMPARE (v.resolve (call (0), ""), QString {});
    QCOMPARE (v.resolve (call (n - kept - 1), ""), QString {});
    QCOMPARE (v.resolve (call (n - kept), ""), QStringLiteral ("JN61"));
    QCOMPARE (v.resolve (call (n - 1), ""), QStringLiteral ("JN61"));
  }
};

QTEST_GUILESS_MAIN (TestNbmLocatorVote)
#include "test_nbm_locator_vote.moc"
