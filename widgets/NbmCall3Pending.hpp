#ifndef NBM_CALL3_PENDING_HPP_
#define NBM_CALL3_PENDING_HPP_
// IC8TEM-Claude (18/12, voce 492, IC8TEM: «File a parte»): locatori imparati che alla chiusura non sono ancora entrati in
// CALL3.TXT. Le voci 486 e 487 hanno trovato il caso: la chiusura aspetta al massimo 30 s (main.cpp) il salvataggio
// orario o l'aggiornamento quotidiano in corso e poi aggiunge i locatori della sessione; su un PC lento le due cose
// insieme possono superare i 30 s e gli ultimi locatori andavano persi (CALL3.TXT restava intatto).
// Ora alla chiusura i locatori ancora da scrivere vanno subito in CALL3-in-attesa.txt, accanto a CALL3.TXT (pochi kB,
// nel thread della finestra, con QSaveFile); quando la scrittura di chiusura riesce il file si toglie. Se il processo
// esce prima, al prossimo avvio G7Locator li riprende, li scrive in CALL3.TXT in sottofondo (stesso salvataggio di
// ogni ora, quando l'indice e' pronto e nessun altro sta scrivendo CALL3.TXT) e poi cancella il file.
// Qui solo le decisioni, senza file: le prova test_nbm_call3_lookup.
#include <QByteArray>
#include <QHash>
#include <QList>
#include <QString>
#include <algorithm>

namespace nbm
{
  namespace call3pending
  {
    inline QString fileName () {return QStringLiteral ("CALL3-in-attesa.txt");}

    // nominativo come lo tengono learned_ e CALL3.TXT: maiuscole, cifre e '/', niente virgole ne' spazi
    inline bool callOk (QString const& c)
    {
      if (c.size () < 3 || c.size () > 20) return false;
      for (auto const ch : c)
        if (!((ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '/')) return false;
      return true;
    }

    // valore di learned_: locatore a 4 o 6 caratteri (regole di valid_grid), con '!' davanti se sostituisce quello di
    // CALL3.TXT (stazione spostata confermata in aria, correzione dal cluster)
    inline bool valueOk (QString const& v0)
    {
      auto const v = v0.startsWith ('!') ? v0.mid (1) : v0;
      if (v.size () != 4 && v.size () != 6) return false;
      auto in = [] (QChar c, char a, char b) {return c >= QLatin1Char (a) && c <= QLatin1Char (b);};
      if (!in (v[0], 'A', 'R') || !in (v[1], 'A', 'R') || !in (v[2], '0', '9') || !in (v[3], '0', '9')) return false;
      return v.size () == 4 || (in (v[4], 'A', 'X') && in (v[5], 'A', 'X'));
    }

    // Lettura tollerante. Il file si scrive con QSaveFile (o quello vecchio o quello nuovo), ma dopo uno spegnimento di
    // colpo puo' esserci di tutto (righe tagliate, zeri di NTFS, un file scritto a mano): valgono solo le righe chiuse
    // da '\n' e nella forma giusta, il resto si salta senza errori. Con due righe per lo stesso nominativo vince l'ultima
    inline QHash<QString, QString> parse (QByteArray const& bytes)
    {
      QHash<QString, QString> r;
      int start = 0;
      for (int nl; (nl = bytes.indexOf ('\n', start)) >= 0; start = nl + 1)
        {
          auto const line = QString::fromLatin1 (bytes.constData () + start, nl - start).trimmed ();
          if (line.isEmpty () || line.startsWith ("//")) continue;
          int const comma = line.indexOf (',');
          if (comma <= 0 || line.indexOf (',', comma + 1) >= 0) continue;
          auto const call = line.left (comma).trimmed ();
          auto const value = line.mid (comma + 1).trimmed ();
          if (callOk (call) && valueOk (value)) r.insert (call, value);
        }
      return r;
    }

    // testo del file: intestazione e una riga per nominativo, in ordine (stesso contenuto = stessi byte)
    inline QByteArray text (QHash<QString, QString> const& entries)
    {
      QByteArray out {"// NBMODES-IC8TEM: locatori imparati non ancora scritti in CALL3.TXT alla chiusura (nominativo,locatore;"
                      " ! = sostituisce quello di CALL3.TXT). Al prossimo avvio entrano in CALL3.TXT e il file si cancella.\n"};
      auto keys = entries.keys ();
      std::sort (keys.begin (), keys.end ());
      for (auto const& k : keys) out += (k + ',' + entries.value (k) + '\n').toLatin1 ();
      return out;
    }

    // alla chiusura: quello che c'e' gia' nel file (una chiusura di prima non ancora finita, nello stesso processo dopo un
    // cambio di configurazione) piu' il lotto da scrivere; per lo stesso nominativo vince il lotto, che e' piu' nuovo
    inline QHash<QString, QString> merge (QHash<QString, QString> file, QHash<QString, QString> const& batch)
    {
      for (auto it = batch.cbegin (); it != batch.cend (); ++it) file.insert (it.key (), it.value ());
      return file;
    }

    // dopo una scrittura riuscita di CALL3.TXT: dal file si tolgono solo i nominativi scritti con lo stesso locatore che il
    // file ha. Revisione avversaria: guardare solo il nominativo toglieva un locatore piu' nuovo messo dalla chiusura
    // mentre un salvataggio orario scriveva quello vecchio (e se poi la chiusura non finiva, tornava il vecchio).
    // 'resumed' = locatori ripresi dal file all'avvio: in learned_ un locatore piu' nuovo li puo' aver sostituiti, e il
    // lotto scritto ha quello nuovo; anche quella voce del file non serve piu' (rimetterla al prossimo avvio riporterebbe
    // indietro il locatore). Vuoto = il file si cancella
    inline QHash<QString, QString> remainder (QHash<QString, QString> file, QHash<QString, QString> const& written,
                                              QHash<QString, QString> const& resumed = {})
    {
      for (auto it = written.cbegin (); it != written.cend (); ++it)
        {
          auto const f = file.constFind (it.key ());
          if (f == file.cend ()) continue;
          auto const r = resumed.constFind (it.key ());
          if (f.value () == it.value () || (r != resumed.cend () && f.value () == r.value ())) file.remove (it.key ());
        }
      return file;
    }

    // all'avvio, locatori ripresi dal file: si scrivono in CALL3.TXT solo con l'indice pronto (cosi' si corregge sul
    // posto invece di rileggere 20 MB una seconda volta), senza un salvataggio gia' in corso, senza l'aggiornamento
    // quotidiano che riscrive CALL3.TXT e senza la scrittura di chiusura della finestra di prima (cambio di
    // configurazione): due scritture insieme perderebbero i locatori della prima
    enum class Step {Nothing, Wait, Write};
    inline Step startStep (bool leftovers, bool indexReady, bool writing, bool updateBusy, bool closeWriteRunning)
    {
      if (!leftovers) return Step::Nothing;
      if (!indexReady || writing || updateBusy || closeWriteRunning) return Step::Wait;
      return Step::Write;
    }
    // ogni quanto si riprova finche' aspetta (oltre al segnale dell'indice pronto, che arriva anche dopo l'aggiornamento)
    constexpr int kRetryMs = 15 * 1000;
  }
}
#endif
