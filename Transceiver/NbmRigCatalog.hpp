// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 41, IC8TEM: «Elenco radio = WSJT-X + JTDX + MSHV»): elenco radio unico.
//
// Le chiavi dell'elenco (TransceiverFactory) restano quelle di sempre, perche' il nome della radio
// e' scritto cosi' nel .ini («Rig=Icom IC-7300»): le configurazioni gia' salvate si leggono uguali.
// Qui ci sono solo:
//  - il motore di ogni voce (Hamlib, nativo, Icom LAN, TCI, OmniRig, DX Lab, HRD), mostrato accanto al nome;
//  - i nomi di JTDX (Hamlib 4.x/5 di JTDX 159-160), delle vecchie versioni di Hamlib e di MSHV che
//    nell'elenco di NBMODES hanno un altro nome: si portano sulla voce giusta senza aggiungere doppioni.
// Gli alias non sono presi dal numero del modello Hamlib: in JTDX 160 il 1051 e' «Guohe Q900», nel nostro
// Hamlib e' «Yaesu FTX-1» (radio diversa). Si confrontano i nomi e i driver (macro RIG_MODEL_) uno a uno.
#ifndef NBM_RIG_CATALOG_HPP__
#define NBM_RIG_CATALOG_HPP__

#include <QString>
#include <QStringList>

namespace nbm
{
  namespace rigs
  {
    enum class Engine {None, Hamlib, Native, IcomLan, Tci, OmniRig, DxLab, Hrd};

    Engine engineOf (QString const& key);

    // coppie «nome altrove» -> «nome nell'elenco di NBMODES»
    struct Alias {char const * from; char const * to;};
    Alias const * aliases (int * count);

    // nome salvato o importato -> chiave dell'elenco (vuoto se non c'e'). In ordine: uguale (anche
    // senza maiuscole), alias della tabella; solo se si passa «how» anche uguale togliendo spazi e
    // trattini (una sola voce deve combaciare). In *how il tipo di corrispondenza trovata: l'importazione
    // spunta da sola solo Exact; all'avvio (read_settings) si usa senza «how», cioe' niente approssimato.
    enum class Match {Exact, Alias, Squeezed};
    QString resolve (QString const& name, QStringList const& keys, Match * how = nullptr);
  }
}

#endif
