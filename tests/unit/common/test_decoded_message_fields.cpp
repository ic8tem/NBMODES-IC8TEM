#include <QtTest>

#include "Decoder/decodedtext.h"
#include "Decoder/DecoderAnnotations.hpp"

class TestDecodedMessageFields final : public QObject
{
  Q_OBJECT

private slots:
  void parsesMessage_data();
  void parsesMessage();
  void classifiesReceivedHashedMessages_data();
  void classifiesReceivedHashedMessages();
  void lateMarkerInAnnotationColumn ();
  void fsk441NMarkerInAnnotationColumn ();
};

void TestDecodedMessageFields::parsesMessage_data()
{
  QTest::addColumn<QString> ("message");
  QTest::addColumn<QString> ("destination");
  QTest::addColumn<QString> ("sender");
  QTest::addColumn<QString> ("grid");
  QTest::addColumn<bool> ("cq");

  QTest::newRow ("cq") << "CQ K1ABC FN42" << "CQ" << "K1ABC" << "FN42" << true;
  QTest::newRow ("cq-dx") << "CQ DX K1ABC FN42" << "CQ DX" << "K1ABC" << "FN42" << true;
  QTest::newRow ("compact-cq-dx") << "CQDX K1ABC FN42" << "CQDX" << "K1ABC" << "FN42" << true;
  QTest::newRow ("dx-prefix") << "CQ DX1ABC JO00" << "CQ" << "DX1ABC" << "JO00" << true;
  QTest::newRow ("letter-modifier") << "CQ POTA W1AW FN31" << "CQ POTA" << "W1AW" << "FN31" << true;
  QTest::newRow ("test-modifier") << "CQ TEST KA1GT FN54" << "CQ TEST" << "KA1GT" << "FN54" << true;
  QTest::newRow ("numeric-modifier") << "CQ 123 K1ABC FN42" << "CQ 123" << "K1ABC" << "FN42" << true;
  QTest::newRow ("directed-grid") << "K1ABC W1AW FN31" << "K1ABC" << "W1AW" << "FN31" << false;
  QTest::newRow ("directed-report") << "K1ABC W1AW -10" << "K1ABC" << "W1AW" << "" << false;
  QTest::newRow ("portable-suffix") << "CQ W3SZ/2 FN20" << "CQ" << "W3SZ/2" << "FN20" << true;
  QTest::newRow ("rover-suffix") << "CQ K1ABC/R FN42" << "CQ" << "K1ABC/R" << "FN42" << true;
  QTest::newRow ("portable-marker") << "CQ K1ABC/P FN42" << "CQ" << "K1ABC/P" << "FN42" << true;
  QTest::newRow ("compound-prefix") << "CQ 3DA0RS JJ22" << "CQ" << "3DA0RS" << "JJ22" << true;
  QTest::newRow ("bracketed-call") << "CQ <PJ4/KA1ABC> FK52" << "CQ" << "PJ4/KA1ABC" << "FK52" << true;
  QTest::newRow ("unresolved-destination") << "<...> V5/HB9SHD RR73" << "..." << "V5/HB9SHD" << "" << false;
  QTest::newRow ("unresolved-sender") << "K1ABC <...> RR73" << "K1ABC" << "..." << "" << false;
  QTest::newRow ("unresolved-both-calls") << "<...> <...> 590001 FN20QI" << "..." << "..." << "FN20" << false;
  QTest::newRow ("later-grid") << "K1ABC W1AW R 520001 FN31AA" << "K1ABC" << "W1AW" << "FN31AA" << false;
  QTest::newRow ("incomplete") << "CQ TEST" << "CQ" << "TEST" << "" << true;
  QTest::newRow ("free-text") << "HELLO WORLD" << "HELLO" << "WORLD" << "" << false;
  // voce 844 (IZ7NLJ, 30/12 14:29:30 UTC, 15 m FT8): testo libero «nominativo locatore». Trasmette il nominativo
  QTest::newRow ("call-grid") << "IZ0DZX JN61" << "" << "IZ0DZX" << "JN61" << false;
  QTest::newRow ("call-grid-uncertain") << "IZ0DZX JN61                         ?" << "" << "IZ0DZX" << "JN61" << false;
  QTest::newRow ("portable-call-grid") << "IC8TEM/P JN70" << "" << "IC8TEM/P" << "JN70" << false;
  QTest::newRow ("prefix-call-grid") << "EA8/K1A IL18" << "" << "EA8/K1A" << "IL18" << false;
  QTest::newRow ("japanese-call-grid") << "JN1ABC PM95" << "" << "JN1ABC" << "PM95" << false;
  QTest::newRow ("cq-grid") << "CQ JN61" << "CQ" << "" << "" << true;
  QTest::newRow ("de-grid") << "DE JN61" << "DE" << "" << "" << false;
  QTest::newRow ("word-grid") << "TNX JN61" << "TNX" << "" << "" << false;
  QTest::newRow ("power-grid") << "100W JN61" << "100W" << "" << "" << false;
  QTest::newRow ("call-grid-more") << "I0ABC JN61 73" << "I0ABC" << "" << "" << false;
  QTest::newRow ("call-rr73") << "IZ0DZX RR73" << "IZ0DZX" << "" << "" << false;
  QTest::newRow ("cq-call-grid") << "CQ IZ0DZX JN61" << "CQ" << "IZ0DZX" << "JN61" << true;
  QTest::newRow ("directed-call-grid") << "IZ7NLJ IZ0DZX JN61" << "IZ7NLJ" << "IZ0DZX" << "JN61" << false;
  QTest::newRow ("directed-rr73") << "IZ7NLJ IZ0DZX RR73" << "IZ7NLJ" << "IZ0DZX" << "" << false;
  QTest::newRow ("japanese-sender") << "IZ0DZX JN1ABC" << "IZ0DZX" << "JN1ABC" << "" << false;
  QTest::newRow ("japanese-sender-grid") << "IZ0DZX JN1ABC PM95" << "IZ0DZX" << "JN1ABC" << "PM95" << false;
  QTest::newRow ("japanese-short-sender") << "IZ0DZX JN6A -10" << "IZ0DZX" << "JN6A" << "" << false;
  QTest::newRow ("hashed-sender") << "IZ0DZX <JN1ABC/P> PM95" << "IZ0DZX" << "JN1ABC/P" << "PM95" << false;
  QTest::newRow ("special-call") << "IZ0DZX HB50VC" << "IZ0DZX" << "HB50VC" << "" << false;   // non e' un locatore a 6 lettere
}

void TestDecodedMessageFields::parsesMessage()
{
  QFETCH (QString, message);
  QFETCH (QString, destination);
  QFETCH (QString, sender);
  QFETCH (QString, grid);
  QFETCH (bool, cq);

  auto const fields = parseDecodedMessage (message);
  QCOMPARE (fields.destination, destination);
  QCOMPARE (fields.sender, sender);
  QCOMPARE (fields.grid, grid);
  QCOMPARE (fields.cq, cq);

  // voce 844: colori, filtri e paese leggono da deCallAndGrid: stesso mittente, in FT8, FT4 e MSK144
  for (auto const * marker : {"~", "+", "&"})
    {
      QString call, wanted;
      DecodedText {QString {"142930  -9  0.5 2635 %1  %2"}.arg (marker, message)}.deCallAndGrid (call, wanted);
      QCOMPARE (call, sender);
      if (sender.isEmpty ()) QCOMPARE (wanted, QString {});
    }
}

void TestDecodedMessageFields::classifiesReceivedHashedMessages_data()
{
  QTest::addColumn<QString> ("payload");
  QTest::addColumn<bool> ("standard");
  QTest::addColumn<QString> ("destination");
  QTest::addColumn<QString> ("sender");
  QTest::addColumn<QString> ("exchange");

  QTest::newRow ("namibia-type4") << "<...> V5/HB9SHD RR73" << true << "..." << "V5/HB9SHD" << "RR73";
  QTest::newRow ("type4-unresolved-sender") << "V5/HB9SHD <...> RR73" << true << "V5/HB9SHD" << "..." << "RR73";
  QTest::newRow ("type12-unresolved-destination") << "<...> W1AW RR73" << true << "..." << "W1AW" << "RR73";
  QTest::newRow ("type12-unresolved-sender") << "K1ABC <...> R-10" << true << "K1ABC" << "..." << "R-10";
  QTest::newRow ("type5-unresolved-destination") << "<...> <K1JT/P> 590001 FN20QI" << true << "..." << "K1JT/P" << "590001";
  QTest::newRow ("type5-unresolved-sender") << "<W3CCX> <...> R 590001 FN20QI" << true << "W3CCX" << "..." << "R";
  QTest::newRow ("type5-both-unresolved") << "<...> <...> 590001 FN20QI" << true << "..." << "..." << "590001";
  QTest::newRow ("dxpedition-unresolved-sender") << "K1ABC RR73; W2XX <...> -10" << true << "W2XX" << "..." << "-10";
  QTest::newRow ("dxpedition-unresolved-signoff-recipient") << "<...> RR73; K1ABC <W1AW> -10" << true << "K1ABC" << "W1AW" << "-10";
  QTest::newRow ("dxpedition-unresolved-report-recipient") << "K1ABC RR73; <...> <W1AW> -10" << true << "..." << "W1AW" << "-10";
  QTest::newRow ("dxpedition-hashed-signoff-recipient") << "<W2XX> RR73; K1ABC <...> -10" << true << "K1ABC" << "..." << "-10";
  QTest::newRow ("extra-type4-field") << "<...> V5/HB9SHD RR73 X" << false << "" << "" << "";
  QTest::newRow ("invalid-type4-tail") << "<...> V5/HB9SHD HELLO" << false << "" << "" << "";
  QTest::newRow ("extra-type12-field") << "<...> W1AW RR73 X" << false << "" << "" << "";
  QTest::newRow ("invalid-type12-report") << "<...> W1AW R-99" << false << "" << "" << "";
  QTest::newRow ("invalid-type5-serial") << "<...> <K1JT/P> 590000 FN20QI" << false << "" << "" << "";
  QTest::newRow ("invalid-type5-grid") << "<...> <K1JT/P> 590001 ZZ20QI" << false << "" << "" << "";
  QTest::newRow ("extra-dxpedition-field") << "K1ABC RR73; W2XX <...> -10 X" << false << "" << "" << "";
  QTest::newRow ("invalid-dxpedition-report") << "K1ABC RR73; W2XX <...> R-10" << false << "" << "" << "";
  QTest::newRow ("unclosed-placeholder") << "<... W1AW RR73" << false << "" << "" << "";
  QTest::newRow ("extra-bracket") << "<<...>> W1AW RR73" << false << "" << "" << "";
  QTest::newRow ("wrong-placeholder") << "<..> W1AW RR73" << false << "" << "" << "";
  QTest::newRow ("free-text-signoff") << "TNX QSO 73" << false << "" << "" << "";
}

void TestDecodedMessageFields::classifiesReceivedHashedMessages()
{
  QFETCH (QString, payload);
  QFETCH (bool, standard);
  QFETCH (QString, destination);
  QFETCH (QString, sender);
  QFETCH (QString, exchange);
  DecodedText const message {QString {"0605 -10  0.3 1500 ~  %1"}.arg (payload)};

  QCOMPARE (message.isStandardMessage (), standard);
  if (standard) {
    auto const words = message.messageWords ();
    QVERIFY (words.size () > 4);
    QCOMPARE (words.at (1), payload.contains ("RR73;")
              ? payload.section (' ', 0, 0).remove ('<').remove ('>') : QString {});
    QCOMPARE (words.at (2), destination);
    QCOMPARE (words.at (3), sender);
    QCOMPARE (words.at (4), exchange);
  }
}

// IC8TEM-Claude (6/12, IC8TEM: «metti (L) dove wsjtx mette a1 a3 a9 ... non riesco a cliccare sulle decodifiche
// tardive»): la marca della fase tardiva sta nella colonna delle sigle a priori e il messaggio resta standard
void TestDecodedMessageFields::lateMarkerInAnnotationColumn ()
{
  QString const raw {"074815 -22  0.1 2797 ~  DJ9WH JI1CNA -10"};
  auto const late = DecoderAnnotations::late_marked (raw);
  QCOMPARE (late.indexOf ("(L)"), 22 + 2 + 38);   // dove WSJT-X mette a1
  QCOMPARE (late.left (raw.size ()), raw);
  DecodedText const d {late};
  QVERIFY (d.isStandardMessage ());
  QCOMPARE (d.message (), QString {"DJ9WH JI1CNA -10"});
  QCOMPARE (d.messageWords ().value (2), QString {"DJ9WH"});
  QCOMPARE (d.messageWords ().value (3), QString {"JI1CNA"});
  // com'era prima: la "L" attaccata rendeva il messaggio non standard (doppio clic senza effetto)
  QVERIFY (!DecodedText {raw + " L"}.isStandardMessage ());
  // riga con sigla a priori: "(L)" subito dopo la sigla
  QString const ap {"074315 -25  0.2 2137 ~  SP4MPH JH0WSL RR73                    a7"};
  auto const lateAp = DecoderAnnotations::late_marked (ap);
  QCOMPARE (lateAp, ap + " (L)");
  DecodedText const da {lateAp};
  QVERIFY (da.isStandardMessage ());
  QCOMPARE (da.message (), QString {"SP4MPH JH0WSL RR73"});
  QCOMPARE (DecoderAnnotations::normalized_message ("SP4MPH JH0WSL RR73 a7 (L)"), QString {"SP4MPH JH0WSL RR73"});
  QCOMPARE (DecoderAnnotations::normalized_message ("DJ9WH JI1CNA -10                      (L)"), QString {"DJ9WH JI1CNA -10"});
  // FT4/ora senza secondi (hhmm): colonna 22 + 38
  auto const short4 = DecoderAnnotations::late_marked ("0605 -10  0.3 1500 +  CQ K1ABC FN42");
  QCOMPARE (short4.indexOf ("(L)"), 22 + 38);
  QVERIFY (DecodedText {short4}.isStandardMessage ());
  // voce 541: riga del drift trovata con un aiuto a priori («a3 d»): messaggio standard, sigle tolte tutte e due
  QString const driftAp {"074315 -24  0.2 1500 ~  IC8TEM K1ABC -15                      a3 d"};
  DecodedText const dd {driftAp};
  QVERIFY (dd.isStandardMessage ());
  QCOMPARE (dd.message (), QString {"IC8TEM K1ABC -15"});
  QCOMPARE (DecoderAnnotations::normalized_message ("IC8TEM K1ABC -15 a3 d"), QString {"IC8TEM K1ABC -15"});
  QCOMPARE (DecoderAnnotations::late_marked (driftAp), driftAp + " (L)");
  // voce 716: riga Q65 letta con la metrica di Bessel: il messaggio resta standard e pulito
  for (auto const * tag : {"q0 (B)", "q1 (B)", "q02 (B)", "q0# (B)"})
    {
      DecodedText const b {QString {"0605 -27  2.5 1500 :  IC8TEM K1ABC -15                      "} + tag};
      QVERIFY2 (b.isStandardMessage (), tag);
      QCOMPARE (b.message (), QString {"IC8TEM K1ABC -15"});
      QCOMPARE (DecoderAnnotations::late_marked (b.string ()), b.string () + " (L)");
    }
  QCOMPARE (DecoderAnnotations::normalized_message ("IC8TEM K1ABC -15 q0 (B)"), QString {"IC8TEM K1ABC -15"});
}

// IC8TEM-Claude (11/12, voce 210): riga FSK441 del secondo motore con «(N)» nella stessa colonna di «(L)»; il testo resta
// quello del messaggio (doppio clic, normalizzazione per UDP)
void TestDecodedMessageFields::fsk441NMarkerInAnnotationColumn ()
{
  QString const raw = QString::asprintf ("%06d%4d%5.1f%5d &  ", 120030, 4, 12.3, -40) + QString {"IC8TEM OH5K 26"}.leftJustified (37);
  auto const n = DecoderAnnotations::column_marked (raw, "(N)");
  QCOMPARE (n.indexOf ("(N)"), 22 + 2 + 38);
  DecodedText const d {n};
  QCOMPARE (d.message (), QString {"IC8TEM OH5K 26"});
  QCOMPARE (DecoderAnnotations::normalized_message ("IC8TEM OH5K 26                       (N)"), QString {"IC8TEM OH5K 26"});
  QCOMPARE (DecoderAnnotations::late_marked ("0605 -10  0.3 1500 +  CQ K1ABC FN42"),
            DecoderAnnotations::column_marked ("0605 -10  0.3 1500 +  CQ K1ABC FN42", "(L)"));
}

QTEST_GUILESS_MAIN (TestDecodedMessageFields)

#include "test_decoded_message_fields.moc"
