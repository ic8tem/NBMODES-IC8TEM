// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 409): parti pure della finestra «Telnet cluster». Pulizia del testo del server (comandi
// telnet IAC, colori ANSI, caratteri di controllo) e oscuramento delle password nei comandi, prima che arrivino a
// schermo, negli appunti o nel registro. Niente finestre qui: si prova con test_nbm_telnet_airdata.
#ifndef NBM_TELNET_HPP
#define NBM_TELNET_HPP

#include <QString>
#include <QStringList>

namespace nbm
{
  namespace telnet
  {
    // toglie le sequenze telnet (IAC = 0xFF letto in Latin-1 come «ÿ»), i colori ANSI (ESC [ ... lettera) e i
    // caratteri di controllo tranne il tabulatore; testo semplice, mai HTML
    QString clean (QString text);

    // vero se il comando porta una password: «set/password ...», «set/pass ...», «password ...», «pass ...»
    bool carriesPassword (QString const& command);
    // vero se il testo del server chiede una password («password:», «Enter old password:», «Password?»)
    bool asksPassword (QString const& text);
    // il comando com'e' da mostrare: se porta una password resta il primo pezzo e il resto diventa «hidden»
    // (secretNext: il server ha appena chiesto una password, quindi tutta la riga e' segreta)
    QString shown (QString const& command, bool secretNext, QString const& hidden);

    // vero se il pezzo senza a capo sembra un invito a scrivere («login:», «Password?», «IC8TEM de DB0ABC >»):
    // solo questi si mostrano subito, il resto aspetta l'a capo
    bool looksLikePrompt (QString const& fragment);

    // storia dei comandi per le frecce su e giu': al massimo max voci, senza doppioni di fila, mai i comandi segreti
    class History
    {
    public:
      explicit History (int max = 50) : max_ {max} {}
      void add (QString const& command);
      QString older (QString const& current);   // freccia su
      QString newer (QString const& current);  // freccia giu'
      int size () const {return items_.size ();}
    private:
      QStringList items_;
      int pos_ {-1};          // -1 = riga nuova
      QString draft_;         // la riga che si stava scrivendo prima della freccia su
      int max_;
    };
  }
}

#endif
