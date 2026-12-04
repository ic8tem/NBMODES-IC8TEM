#include "CatAutoDetect.hpp"

#include <cmath>
#include <QByteArray>
#include <QCoreApplication>
#include <QHash>
#include <QThread>
#include <hamlib/rig.h>
#ifndef HAMLIB_PTTPORT
#include <hamlib/port.h>
#endif

#include "Logger.hpp"

namespace CatAutoDetect
{
  namespace
  {
    QString tr (char const * text)
    {
      return QCoreApplication::translate ("CatAutoDetect", text);
    }

    bool same_line (Settings const& a, Settings const& b)
    {
      return a.port == b.port && a.baud == b.baud && a.data_bits == b.data_bits && a.stop_bits == b.stop_bits
        && a.handshake == b.handshake && a.rts == b.rts && a.force_dtr == b.force_dtr && a.dtr_high == b.dtr_high
        && a.ptt_line == b.ptt_line;
    }

    void append_unique (QList<Settings> * list, Settings const& s)
    {
      for (auto const& existing : *list)
        {
          if (same_line (existing, s)) return;
        }
      list->append (s);
    }

    QList<int> bauds_for (Settings const& current)
    {
      QList<int> bauds;
      for (auto b : {current.baud, 38400, 4800, 9600, 19200, 57600, 115200})
        {
          if (b > 0 && !bauds.contains (b)) bauds << b;
        }
      return bauds;
    }

    void set_conf (RIG * rig, char const * name, char const * value)
    {
      auto const token = rig_token_lookup (rig, name);
      if (RIG_CONF_END != token)
        {
          rig_set_conf (rig, token, value);
        }
    }

    // Una prova: apre la porta, chiede la frequenza, chiude e libera tutto (anche in caso di errore, così
    // la porta resta libera per la prova dopo e per il controllo normale della radio).
    int probe (unsigned model, Settings const& s, double * frequency)
    {
      RIG * rig = rig_init (model);
      if (!rig) return -RIG_EINVAL;
      set_conf (rig, "rig_pathname", s.port.toLatin1 ().constData ());
      set_conf (rig, "serial_speed", QByteArray::number (s.baud).constData ());
      if (TransceiverFactory::default_data_bits != s.data_bits)
        {
          set_conf (rig, "data_bits", TransceiverFactory::seven_data_bits == s.data_bits ? "7" : "8");
        }
      if (TransceiverFactory::default_stop_bits != s.stop_bits)
        {
          set_conf (rig, "stop_bits", TransceiverFactory::one_stop_bit == s.stop_bits ? "1" : "2");
        }
      switch (s.handshake)
        {
        case TransceiverFactory::handshake_none: set_conf (rig, "serial_handshake", "None"); break;
        case TransceiverFactory::handshake_XonXoff: set_conf (rig, "serial_handshake", "XONXOFF"); break;
        case TransceiverFactory::handshake_hardware: set_conf (rig, "serial_handshake", "Hardware"); break;
        default: break;
        }
      if (s.force_dtr && PttLine::dtr != s.ptt_line)
        {
          set_conf (rig, "dtr_state", s.dtr_high ? "ON" : "OFF");
        }
      if (Rts::unset != s.rts && TransceiverFactory::handshake_hardware != s.handshake && PttLine::rts != s.ptt_line)
        {
          set_conf (rig, "rts_state", Rts::high == s.rts ? "ON" : "OFF");
        }
      // Il PTT della prova si scrive direttamente nello stato di questa istanza e non con set_conf
      // («ptt_type»), che in Hamlib cambia anche le caratteristiche globali del modello: resterebbe per
      // tutte le istanze successive (prove sulle altre porte e controllo normale della radio).
      // PTT su RTS/DTR della stessa porta: dichiarato, così all'apertura Hamlib porta la linea bassa e la
      // radio non trasmette. Altrimenti nessun PTT: la prova non trasmette mai.
      switch (s.ptt_line)
        {
        case PttLine::rts: HAMLIB_PTTPORT (rig)->type.ptt = RIG_PTT_SERIAL_RTS; break;
        case PttLine::dtr: HAMLIB_PTTPORT (rig)->type.ptt = RIG_PTT_SERIAL_DTR; break;
        default: HAMLIB_PTTPORT (rig)->type.ptt = RIG_PTT_NONE; break;
        }
      if (PttLine::none != s.ptt_line) set_conf (rig, "ptt_share", "1");
      // risposta breve e nessun nuovo tentativo: una radio che non capisce queste impostazioni non
      // risponde affatto, e le prove sono tante
      set_conf (rig, "timeout", "400");
      set_conf (rig, "retry", "0");

      auto rc = rig_open (rig);
      if (RIG_OK == rc)
        {
          freq_t f {0};
          rc = rig_get_freq (rig, RIG_VFO_CURR, &f);
          if (RIG_OK == rc)
            {
              if (std::isfinite (f) && f > 0.)
                {
                  *frequency = f;
                }
              else
                {
                  rc = -RIG_EPROTO;
                }
            }
          rig_close (rig);
        }
      rig_cleanup (rig);
      return rc;
    }
  }

  QString describe (Settings const& s)
  {
    QString handshake;
    switch (s.handshake)
      {
      case TransceiverFactory::handshake_none: handshake = tr ("handshake None"); break;
      case TransceiverFactory::handshake_XonXoff: handshake = tr ("handshake XON/XOFF"); break;
      case TransceiverFactory::handshake_hardware: handshake = tr ("handshake Hardware"); break;
      default: handshake = tr ("handshake Default"); break;
      }
    QString text {QString {"%1, %2 baud, %3"}.arg (s.port).arg (s.baud).arg (handshake)};
    if (Rts::high == s.rts) text += tr (", RTS forced High");
    else if (Rts::low == s.rts) text += tr (", RTS forced Low");
    if (TransceiverFactory::two_stop_bits == s.stop_bits) text += tr (", 2 stop bits");
    else if (TransceiverFactory::one_stop_bit == s.stop_bits) text += tr (", 1 stop bit");
    return text;
  }

  QList<Settings> candidates_on_port (Settings const& current, PttLine ptt_line)
  {
    QList<Settings> result;
    if (current.port.isEmpty () || current.port == "None") return result;

    Settings line {current};
    line.ptt_line = ptt_line;
    QList<Settings> lines;
    if (PttLine::rts == ptt_line)
      {
        // la RTS è il PTT: mai RTS forzata, mai handshake hardware, e nemmeno «Default», che per molte
        // radio (FTDX-10 compreso) in Hamlib vuol dire hardware e quindi RTS alta
        line.rts = Rts::unset;
        if (TransceiverFactory::handshake_XonXoff != line.handshake) line.handshake = TransceiverFactory::handshake_none;
        lines << line;
        Settings l {line};
        l.handshake = TransceiverFactory::handshake_none; lines << l;
      }
    else
      {
        if (PttLine::dtr == ptt_line) line.force_dtr = false;   // la DTR la tiene bassa Hamlib (PTT)
        lines << line;
        Settings l {line};
        l.handshake = TransceiverFactory::handshake_none; l.rts = Rts::high; lines << l;
        l.handshake = TransceiverFactory::handshake_hardware; l.rts = Rts::unset; lines << l;
        l.handshake = TransceiverFactory::handshake_none; l.rts = Rts::low; lines << l;
        l.handshake = TransceiverFactory::handshake_default; l.rts = Rts::unset; lines << l;
        l.handshake = TransceiverFactory::handshake_none; lines << l;
      }

    for (auto baud : bauds_for (current))
      {
        for (auto s : lines)
          {
            s.baud = baud;
            append_unique (&result, s);
          }
      }
    return result;
  }

  QList<Settings> candidates_other_ports (Settings const& current, QStringList const& ports,
                                          QString const& ptt_port_reserved)
  {
    // le altre porte: RTS e DTR sempre basse, perché quella porta potrebbe essere il PTT di qualcosa
    QList<Settings> result;
    for (auto const& port : ports)
      {
        if (port.isEmpty () || port == current.port || port == "None") continue;
        if (!ptt_port_reserved.isEmpty () && port == ptt_port_reserved) continue;
        for (auto baud : bauds_for (current))
          {
            Settings s {current};
            s.port = port;
            s.baud = baud;
            s.handshake = TransceiverFactory::handshake_none;
            s.rts = Rts::low;
            s.force_dtr = true;
            s.dtr_high = false;
            s.ptt_line = PttLine::none;
            append_unique (&result, s);
          }
      }
    return result;
  }

  Result run (unsigned hamlib_model, QList<Settings> const& candidates, std::atomic<bool> const& cancel,
              std::function<void (int, int, QString const&)> const& progress)
  {
    Result result;
    QStringList skip_ports;     // porte che non si aprono: inutile riprovarle a ogni velocità
    QHash<QString, int> eio_count;
    int done {0};
    for (auto const& s : candidates)
      {
        if (cancel.load ())
          {
            result.cancelled = true;
            break;
          }
        ++done;
        if (skip_ports.contains (s.port)) continue;
        if (progress) progress (done, candidates.size (), describe (s));
        ++result.tried;
        double frequency {0.};
        auto rc = probe (hamlib_model, s, &frequency);
        for (int wait = 0; -RIG_EACCESS == rc && 1 == result.tried && wait < 3 && !cancel.load (); ++wait)
          {
            // la porta può essere ancora in chiusura dal controllo normale della radio: un po' di pazienza
            QThread::msleep (1000);
            rc = probe (hamlib_model, s, &frequency);
          }
        LOG_INFO ("CAT auto-detect: " << describe (s).toStdString () << " -> "
                  << (RIG_OK == rc ? "OK" : rigerror (rc)) << " freq=" << frequency);
        if (RIG_OK == rc)
          {
            result.found = true;
            result.settings = s;
            result.frequency_hz = frequency;
            break;
          }
        if (-RIG_EACCESS == rc)
          {
            skip_ports << s.port;
            if (!result.busy_ports.contains (s.port)) result.busy_ports << s.port;
          }
        else if (-RIG_EIO == rc)
          {
            // porta che non si apre affatto (sparita o non seriale): le altre velocità non cambiano niente.
            // Hamlib dà lo stesso errore anche per un guasto durante lo scambio, quindi si salta la porta
            // solo dopo tre errori di I/O di fila su di essa.
            if (++eio_count[s.port] >= 3) skip_ports << s.port;
          }
        else
          {
            eio_count[s.port] = 0;
          }
      }
    return result;
  }
}
