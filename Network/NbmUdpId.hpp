#ifndef NBM_UDP_ID_HPP__
#define NBM_UDP_ID_HPP__

#include <QString>

// IC8TEM-Claude (11/12, IW1DQS: «flusso di dati su porta 2237 con messa a log automatica non giunge a easylog»):
// il nome del client UDP e' il nome dell'applicazione, «NBMODES-IC8TEM» piu' l'eventuale « - <rig>» (--rig-name) e
// « - test» (--test-mode). Alcuni programmi di log accettano solo i messaggi di «WSJT-X» e scartano gli altri: con
// l'opzione accesa si manda «WSJT-X» con lo stesso suffisso, cioe' proprio il nome che userebbe WSJT-X avviato con
// lo stesso --rig-name, cosi' due istanze restano distinte anche lato server.
namespace nbm
{
  inline QString udpClientId (QString const& application_name, bool as_wsjtx)
  {
    if (!as_wsjtx) return application_name;
    auto const separator = application_name.indexOf (QStringLiteral (" - "));
    return QStringLiteral ("WSJT-X") + (separator < 0 ? QString {} : application_name.mid (separator));
  }
}

#endif
