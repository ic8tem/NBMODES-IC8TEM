// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (10/12, voce 201, idea di F4NJU/FT8-Autopilot, GPL-3, codice riscritto): «solo DXCC non confermati
// su LoTW» con le conferme che NBMODES legge gia' dal log. Decisioni pure: nbm::ma::dxccUnconfirmed (coda della
// Multi Answer) e nbm::huntScore (Caccia), salvataggio delle spunte. Solo priorita' o filtro: nessuna TX in piu'.
#include <QtTest/QtTest>

#include <QSettings>
#include <QTemporaryDir>

#include "widgets/NbmHunt.hpp"
#include "widgets/NbmMaLogic.hpp"
#include "widgets/NbmMultiAnswer.hpp"

class TestNbmLotwUnconfirmed : public QObject
{
  Q_OBJECT

private:
  static nbm::HuntCandidate cq (QString const& call)
  {
    nbm::HuntCandidate c;
    c.call = call;
    c.snr = -10;
    c.continent = QStringLiteral ("EU");
    return c;
  }

private Q_SLOTS:
  void unconfirmedFromLog ()
  {
    QSet<QString> const confirmed {QStringLiteral ("ITALY"), QStringLiteral ("GERMANY")};
    QVERIFY (!nbm::ma::dxccUnconfirmed (QStringLiteral ("Germany"), confirmed));   // nomi di cty.dat, maiuscole a parte
    QVERIFY (nbm::ma::dxccUnconfirmed (QStringLiteral ("Japan"), confirmed));
    QVERIFY (!nbm::ma::dxccUnconfirmed (QString {}, confirmed));                   // paese sconosciuto: non si sa
    QVERIFY (!nbm::ma::dxccUnconfirmed (QStringLiteral ("Japan"), {}));            // log senza conferme: non si sa
  }

  void maBonusKeepsGroups ()
  {
    // la spinta resta dentro il punteggio: un DXCC nuovo (3000 + distanza) resta sopra un nuovo quadrato non confermato
    QVERIFY (3000 + nbm::ma::kLotwUnconfirmedBonus > 2000 + nbm::ma::kLotwUnconfirmedBonus + 400);
    // e un non confermato senza novita' passa davanti a chi e' confermato con la stessa novita'
    QVERIFY (0 + nbm::ma::kLotwUnconfirmedBonus > 400);
  }

  void huntOnlyUnconfirmed ()
  {
    nbm::HuntSettings s;
    s.newDxcc = s.newGridBand = true;
    s.lotwUnconfirmed = true;
    // DXCC confermato, quadrato nuovo sulla banda: con il filtro non si chiama
    auto conf = cq (QStringLiteral ("DL1ABC"));
    conf.newGridBand = true;
    conf.lotwKnown = true;
    QCOMPARE (nbm::huntScore (s, conf, nullptr), -1);
    // solo filtro (revisione): DXCC non confermato ma niente di nuovo non si chiama, nessuna TX in piu'
    auto unconf = cq (QStringLiteral ("JA1ABC"));
    unconf.lotwKnown = true;
    unconf.dxccUnconfirmed = true;
    QCOMPARE (nbm::huntScore (s, unconf, nullptr), -1);
    // DXCC non confermato con un quadrato nuovo sulla banda: si chiama
    unconf.newGridBand = true;
    QString reason;
    int const su = nbm::huntScore (s, unconf, &reason);
    QVERIFY (su > 0);
    QCOMPARE (reason, QStringLiteral ("new grid on the band"));
    // DXCC mai lavorato: resta il primo
    auto atno = cq (QStringLiteral ("3Y0J"));
    atno.newDxcc = true;
    atno.lotwKnown = true;
    atno.dxccUnconfirmed = true;
    QVERIFY (nbm::huntScore (s, atno, nullptr) > su);
    // log senza conferme LoTW: il filtro non vale, ordine di prima
    conf.lotwKnown = false;
    QVERIFY (nbm::huntScore (s, conf, nullptr) > 0);
    // filtro spento: come prima, il non confermato senza novita' non si chiama
    s.lotwUnconfirmed = false;
    unconf.newGridBand = false;
    QCOMPARE (nbm::huntScore (s, unconf, nullptr), -1);
    // chi mi chiama dopo il mio CQ non e' filtrato
    s.lotwUnconfirmed = true;
    auto caller = cq (QStringLiteral ("OH2XYZ"));
    caller.callsMe = true;
    caller.lotwKnown = true;
    QVERIFY (nbm::huntScore (s, caller, nullptr) > 0);
  }

  void savedInSettings ()
  {
    QTemporaryDir dir;
    QSettings ini {dir.filePath (QStringLiteral ("t.ini")), QSettings::IniFormat};
    nbm::HuntSettings h;
    nbm::MultiAnswerSettings m;
    QVERIFY (!h.lotwUnconfirmed && !m.lotwUnconfirmed);   // spente di serie
    QVERIFY (h.pathTieBreak && m.pathTieBreak);            // voce 200: spareggio acceso di serie
    h.lotwUnconfirmed = m.lotwUnconfirmed = true;
    h.pathTieBreak = m.pathTieBreak = false;
    h.save (&ini);
    m.save (&ini);
    nbm::HuntSettings h2;
    nbm::MultiAnswerSettings m2;
    h2.load (&ini);
    m2.load (&ini);
    QVERIFY (h2.lotwUnconfirmed && m2.lotwUnconfirmed);
    QVERIFY (!h2.pathTieBreak && !m2.pathTieBreak);
  }
};

QTEST_MAIN (TestNbmLotwUnconfirmed)
#include "test_nbm_lotw_unconfirmed.moc"
