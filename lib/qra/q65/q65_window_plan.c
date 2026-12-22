/* IC8TEM-Claude (22/12, voce 564): la tabella di q65_window_plan.h per il Fortran (lib/qra/q65/q65_windows.f90) */
#include "q65_window_plan.h"

void q65_window_plan_c (int period_seconds, int submode, int *half_hz, int *step_hz)
{
  *half_hz = q65_window_half_hz (period_seconds, submode);
  *step_hz = q65_window_step_hz (*half_hz);
}
