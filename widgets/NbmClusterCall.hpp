// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (25/12, voce 792, segnalazione di IC8FAX; IC8TEM: «riuniamo tutto e l'operatore che carica il profilo leggero
// compare sul cluster»). L'unico posto che decide con quale nominativo si entra nel DX cluster: quello del profilo in uso, piu'
// l'SSID se l'operatore l'ha scritto. Prima il nominativo salvato nella finestra del cluster vinceva per sempre su quello del
// profilo, e gli spot uscivano a nome dell'operatore sbagliato. Si prova con test_nbm_cluster_call.
#ifndef NBM_CLUSTER_CALL_HPP
#define NBM_CLUSTER_CALL_HPP

#include <QRegularExpression>
#include <QSettings>
#include <QString>
#include <QStringList>

#include "NbmTelnet.hpp"

namespace nbm
{
  namespace clustercall
  {
    constexpr char const * kSsid = "NBM/Cluster/Ssid";      // solo il numero, «2» per IC8TEM-2; vuoto = nessuno
    constexpr char const * kOldCall = "NBM/Cluster/Call";   // fino alla 1.16.0: nominativo intero, anche con l'SSID

    // SSID scritto dall'operatore: da 1 a 99, anche con il trattino davanti; tutto il resto vale come nessun SSID
    inline QString cleanSsid (QString const& text)
    {
      static QRegularExpression const re {QStringLiteral ("^-?0?([1-9][0-9]?)$")};
      auto const m = re.match (text.trimmed ());
      return m.hasMatch () ? m.captured (1) : QString {};
    }

    // l'SSID in fondo a un nominativo intero: «IC8TEM-2» -> «2»
    inline QString ssidOf (QString const& call)
    {
      int const at = call.lastIndexOf (QLatin1Char {'-'});
      return at > 0 ? cleanSsid (call.mid (at + 1)) : QString {};
    }

    // nominativo con cui si entra nel cluster
    inline QString login (QString const& myCall, QString const& ssid)
    {
      auto const call = myCall.trimmed ().toUpper ();
      auto const n = cleanSsid (ssid);
      return call.isEmpty () || n.isEmpty () ? call : call + QLatin1Char {'-'} + n;
    }

    constexpr char const * kStartupCall = "NBM/Cluster/StartupCall";   // chi ha scritto i comandi all'avvio, senza SSID

    inline QString withoutSsid (QString const& call)
    {
      auto const c = call.trimmed ().toUpper ();
      return ssidOf (c).isEmpty () ? c : c.left (c.lastIndexOf (QLatin1Char {'-'}));
    }

    // comandi all'avvio per questo nominativo: password e dati personali (nome, QTH, locatore, posta) restano a chi li ha
    // scritti, se no il nodo li salverebbe nella scheda di un altro operatore. Gli altri comandi valgono per tutti
    inline QStringList startupFor (QStringList const& commands, QString const& owner, QString const& myCall)
    {
      static QRegularExpression const personal {QStringLiteral ("^\\s*set/(?:name|qth|qra|loc\\w*|email|address|home\\w*)\\b"),
                                                QRegularExpression::CaseInsensitiveOption};
      if (withoutSsid (owner) == withoutSsid (myCall)) return commands;
      QStringList r;
      for (auto const& c : commands) if (!telnet::carriesPassword (c) && !personal.match (c).hasMatch ()) r << c;
      return r;
    }

    // SSID salvato. La chiave vecchia si legge una volta sola: ne resta l'SSID, il nominativo lo da' il profilo
    inline QString loadSsid (QSettings& s)
    {
      if (s.contains (kOldCall))
        {
          s.setValue (kSsid, ssidOf (s.value (kOldCall).toString ()));
          s.setValue (kStartupCall, withoutSsid (s.value (kOldCall).toString ()));
          s.remove (kOldCall);
        }
      return cleanSsid (s.value (kSsid).toString ());
    }
  }
}

#endif
