// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_CORES_HPP___
#define NBM_CORES_HPP___

namespace nbm
{
  // IC8TEM-Claude (23/12, voce 742): core veri del processore, senza Hyper-Threading; i thread se non si riesce a leggerli
  int physicalCores ();
}

#endif
