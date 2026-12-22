#include "HamlibMode.hpp"

namespace HamlibMode
{
  auto from_hamlib (rmode_t mode) -> Transceiver::MODE
  {
    switch (mode)
      {
      case RIG_MODE_AM:
      case RIG_MODE_SAM:
      case RIG_MODE_AMS:
      case RIG_MODE_DSB:
        return Transceiver::AM;

      case RIG_MODE_CW:
        return Transceiver::CW;

      case RIG_MODE_CWR:
        return Transceiver::CW_R;

      case RIG_MODE_USB:
      case RIG_MODE_ECSSUSB:
      case RIG_MODE_SAH:
      case RIG_MODE_FAX:
        return Transceiver::USB;

      case RIG_MODE_LSB:
      case RIG_MODE_ECSSLSB:
      case RIG_MODE_SAL:
        return Transceiver::LSB;

      case RIG_MODE_RTTY:
        return Transceiver::FSK;

      case RIG_MODE_RTTYR:
        return Transceiver::FSK_R;

      case RIG_MODE_PKTLSB:
      case RIG_MODE_LSBD1:
      case RIG_MODE_LSBD2:
      case RIG_MODE_LSBD3:
        return Transceiver::DIG_L;

      case RIG_MODE_PKTUSB:
      case RIG_MODE_USBD1:
      case RIG_MODE_USBD2:
      case RIG_MODE_USBD3:
        return Transceiver::DIG_U;

      case RIG_MODE_FM:
      case RIG_MODE_WFM:
        return Transceiver::FM;

      case RIG_MODE_PKTFM:
        return Transceiver::DIG_FM;

      default:
        return Transceiver::UNK;
      }
  }

  rmode_t to_hamlib (Transceiver::MODE mode)
  {
    switch (mode)
      {
      case Transceiver::AM: return RIG_MODE_AM;
      case Transceiver::CW: return RIG_MODE_CW;
      case Transceiver::CW_R: return RIG_MODE_CWR;
      case Transceiver::USB: return RIG_MODE_USB;
      case Transceiver::LSB: return RIG_MODE_LSB;
      case Transceiver::FSK: return RIG_MODE_RTTY;
      case Transceiver::FSK_R: return RIG_MODE_RTTYR;
      case Transceiver::DIG_L: return RIG_MODE_PKTLSB;
      case Transceiver::DIG_U: return RIG_MODE_PKTUSB;
      case Transceiver::FM: return RIG_MODE_FM;
      case Transceiver::DIG_FM: return RIG_MODE_PKTFM;
      default: break;
      }
    return RIG_MODE_USB;
  }

  bool satisfies_request (rmode_t requested, rmode_t current)
  {
    if (requested == current)
      {
        return true;
      }

    if (RIG_MODE_PKTUSB == requested)
      {
        return RIG_MODE_USBD1 == current || RIG_MODE_USBD2 == current
          || RIG_MODE_USBD3 == current;
      }

    if (RIG_MODE_PKTLSB == requested)
      {
        return RIG_MODE_LSBD1 == current || RIG_MODE_LSBD2 == current
          || RIG_MODE_LSBD3 == current;
      }

    return false;
  }

  bool change_required (Transceiver::MODE requested, rmode_t current)
  {
    return Transceiver::UNK != requested
      && !satisfies_request (to_hamlib (requested), current);
  }

  // Con NOCHANGE Hamlib rimanda all'IC-7610 il numero del filtro del modo di prima (comando 26): dal CW con FIL2 o FIL3
  // si arrivava in USB-D con FIL2 o FIL3, stretti di fabbrica, e gli FT8 fuori filtro sparivano. Per le Icom 1, 2 e 3 sono
  // i numeri del filtro (icom_set_mode): venendo da un modo non SSB si chiede FIL1. Solo IC-7610: le altre come prima
  pbwidth_t data_width (rig_model_t model, rmode_t requested, rmode_t current)
  {
    rmode_t const data = RIG_MODE_PKTUSB | RIG_MODE_PKTLSB;
    rmode_t const ssb = RIG_MODE_USB | RIG_MODE_LSB | data | RIG_MODE_USBD1 | RIG_MODE_USBD2 | RIG_MODE_USBD3
      | RIG_MODE_LSBD1 | RIG_MODE_LSBD2 | RIG_MODE_LSBD3;
    return RIG_MODEL_IC7610 == model && (requested & data) && current && !(current & ssb) ? 1 : RIG_PASSBAND_NOCHANGE;
  }

  // DATA-L delle Yaesu (DATA-REV sulle meno recenti) e LSB-D delle Icom in Hamlib sono lo stesso RIG_MODE_PKTLSB
  rmode_t data_modes (Transceiver::MODE mode)
  {
    if (Transceiver::DIG_U == mode) return RIG_MODE_PKTUSB | RIG_MODE_USBD1 | RIG_MODE_USBD2 | RIG_MODE_USBD3;
    if (Transceiver::DIG_L == mode) return RIG_MODE_PKTLSB | RIG_MODE_LSBD1 | RIG_MODE_LSBD2 | RIG_MODE_LSBD3;
    return 0;
  }

  // FT-817, 818, 857 e 897: il modo DIG e' in USB o in LSB secondo un menu, uno per i due VFO (nell'FT-817 Hamlib lo scrive
  // nella EEPROM a ogni cambio): un VFO in DIG-U e l'altro in DIG-L non si puo'
  bool one_digital_sideband (rig_model_t model)
  {
    return RIG_MODEL_FT817 == model || RIG_MODEL_FT818 == model || RIG_MODEL_FT857 == model
      || RIG_MODEL_FT897 == model || RIG_MODEL_FT897D == model;
  }

  int get_uncached_mode (RIG * rig, vfo_t vfo, rmode_t * mode, pbwidth_t * width)
  {
#if HAVE_HAMLIB_CACHING || HAVE_HAMLIB_OLD_CACHING
#if HAVE_HAMLIB_OLD_CACHING
    auto const cache_selection = CACHE_ALL;
#else
    auto const cache_selection = HAMLIB_CACHE_ALL;
#endif
    // A frequency change can recall a different mode without invalidating Hamlib's cache.
    auto const timeout = rig_get_cache_timeout_ms (rig, cache_selection);
    auto const rc = rig_set_cache_timeout_ms (rig, cache_selection, 0);
    if (RIG_OK != rc)
      {
        return rc;
      }
    auto const result = rig_get_mode (rig, vfo, mode, width);
    rig_set_cache_timeout_ms (rig, cache_selection, timeout);
    return result;
#else
    return rig_get_mode (rig, vfo, mode, width);
#endif
  }
}
