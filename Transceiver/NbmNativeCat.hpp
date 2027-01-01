// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 41, IC8TEM: «Elenco radio = WSJT-X + JTDX + MSHV; driver nativi MSHV / Icom LAN»):
// driver CAT nativi, senza Hamlib, per le tre famiglie che MSHV (LZ2HV) pilota da se' sulla seriale:
// Icom CI-V, Kenwood/Elecraft (comandi ASCII con ';') e Yaesu NEWCAT. I sorgenti CAT di MSHV non sono
// nel progetto (in mshv/ ci sono solo decodificatori e generatori): questi driver sono scritti di nuovo
// dai manuali CAT pubblici delle radio, sullo stesso modello del CI-V della voce 68 (IcomLanTransceiver).
//
// Qui c'e' solo il protocollo, senza Qt Widgets ne' porte vere: parla con un Link astratto, cosi' la
// prova (tests/unit/common/test_nbm_native_cat.cpp) usa una radio finta. Il PTT si manda SOLO con
// setPtt(): identify(), frequency(), mode(), setFrequency() e setMode() non trasmettono mai.
#ifndef NBM_NATIVE_CAT_HPP__
#define NBM_NATIVE_CAT_HPP__

#include <memory>
#include <stdexcept>

#include <QByteArray>
#include <QString>

namespace nbm
{
  namespace nativecat
  {
    enum class Family {IcomCiv, Kenwood, Yaesu};

    // modi come Transceiver::MODE (l'adattatore li traduce uno a uno)
    enum class Mode {Unknown, CW, CWR, USB, LSB, FSK, FSKR, DataU, DataL, AM, FM, DataFM};

    struct Error : std::runtime_error
    {
      explicit Error (QString const& what) : std::runtime_error {what.toStdString ()} {}
    };

    // canale di byte verso la radio (seriale vera o radio finta delle prove)
    class Link
    {
    public:
      virtual ~Link () {}
      virtual void write (QByteArray const&) = 0;
      // i byte arrivati entro timeoutMs (vuoto = niente)
      virtual QByteArray read (int timeoutMs) = 0;
      // butta quello che e' arrivato e non e' stato letto
      virtual void clear () = 0;
    };

    class Driver
    {
    public:
      virtual ~Driver () {}
      static std::unique_ptr<Driver> make (Family, Link *);

      // riconosce la radio (Icom: indirizzo CI-V; Kenwood/Yaesu: comando ID) e prepara il driver;
      // rende il nome del modello. Eccezione Error se la radio non risponde.
      virtual QString identify () = 0;
      virtual quint64 frequency () = 0;
      virtual void setFrequency (quint64 hz) = 0;
      virtual Mode mode () = 0;
      virtual void setMode (Mode) = 0;
      // rear = audio dal connettore dati/posteriore dove il comando lo permette (Kenwood TX1).
      // Spegnendo, si rilegge lo stato dalla radio (fino a 3 volte): se resta in TX, eccezione Error.
      virtual void setPtt (bool on, bool rear) = 0;
      // la radio sta trasmettendo? (Icom 1C 00, Kenwood/Elecraft IF;, Yaesu TX;) - non trasmette mai.
      // Una Icom vecchia senza 1C 00 rende false; Kenwood/Yaesu senza risposta: eccezione.
      virtual bool pttOn () = 0;
      // IC8TEM-Claude (1/1/2027, voce 926): i byte del solo PTT spento e la risposta attesa (vuota = la radio non risponde), per
      // il guardiano del PTT. Vuoti finche' identify non ha trovato la radio
      virtual QByteArray releaseCommand () const = 0;
      virtual QByteArray releaseReply () const {return {};}
      // IC8TEM-Claude (16/12, voce 413, IZ0BTV): accensione e spegnimento via CAT.
      // powerOn: prima di identify; rende false se la famiglia non sa farlo (Icom: l'indirizzo CI-V
      // si scopre solo a radio accesa). powerOff: dopo identify; eccezione Error se la radio rifiuta.
      virtual bool powerOn () {return false;}
      virtual void powerOff () = 0;
      // IC8TEM-Claude (22/12, voce 557, IK0NHT, IC-7610): split acceso sulla radio (tasto SPLIT, altro programma). Con lo
      // split la TX esce sull'altra banda o VFO. Solo Icom (0F); le altre famiglie rendono false. splitOff: false = rifiuto
      virtual bool splitOn () {return false;}
      virtual bool splitOff () {return true;}
      // IC8TEM-Claude (22/12, voce 660, IC8TEM: QO-100 e RS-44): modalita' satellite, solo IC-9700, IC-9100 e IC-910H. Main =
      // ricezione, Sub = trasmissione; un rifiuto e' un'eccezione Error
      virtual bool satellite () const {return false;}
      virtual bool satelliteOn () {return false;}
      virtual void setSatellite (bool) {}
      virtual void selectBand (bool /*sub*/) {}
      virtual void setBandFrequency (bool /*sub*/, quint64 /*hz*/) {}
      // false = la radio non ha i modi dati: DataU e DataL diventano USB e LSB (TS-2000, IC-910H)
      virtual bool dataModes () const {return true;}
      // IC8TEM-Claude (23/12, voce 712, IC8TEM): IC-9700, IC-9100 e IC-910H rifiutano una banda che e' gia' sull'altro
      // ricevitore: si scambiano Main e Sub e si riprova. Falso in trasmissione
      bool exchangeBands {true};

      QString model () const {return model_;}
      Family family () const {return family_;}

      int replyTimeoutMs {1000};

    protected:
      Driver (Family f, Link * link) : family_ {f}, link_ {link} {}
      Family family_;
      Link * link_;
      QString model_;
    };

    // nome del modello Icom dall'indirizzo CI-V di serie (vuoto se sconosciuto)
    QString icomModelFromAddress (int civ);
    // nome del modello dal codice del comando ID; (vuoto se sconosciuto)
    QString kenwoodModelFromId (QString const& id);
    QString yaesuModelFromId (QString const& id);

    // BCD Icom: cifre meno significative per prime
    QByteArray icomBcd (quint64 hz, int bytes);
    quint64 icomFromBcd (QByteArray const&, int offset, int bytes);
  }
}

#endif
