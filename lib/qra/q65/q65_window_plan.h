/* IC8TEM-Claude (22/12, voce 564): finestre strette multiple del Q65.
   Mezza larghezza (l'F Tol di ogni finestra) e passo fra i centri, in Hz: una tabella sola per il decoder Fortran
   (q65_window_plan.c) e per la grafica (tratteggi sulla cascata, scritte, registro).

   Come sono scelti: la finestra deve contenere il picco di sincronismo con la sua incertezza, cioe' almeno 3 passi di
   frequenza (1 passo = 12000/campioni per simbolo = velocita' di simbolo) e almeno una volta e mezza la distanza fra
   i toni (velocita' x 2^sottomodo), che il sottomodo sceglie in base all'allargamento Doppler; mai sotto 5 Hz (deriva
   della radio e del Doppler nel periodo). Poi si arrotonda al gradino di F Tol che l'operatore conosce. */
#ifndef Q65_WINDOW_PLAN_H
#define Q65_WINDOW_PLAN_H

#ifdef __cplusplus
extern "C" {
#endif

/* 0 se il periodo o il sottomodo non esistono */
static inline int q65_window_half_hz (int period_seconds, int submode)
{
  static const int periods[5] = {15, 30, 60, 120, 300};
  /*                                A    B    C    D    E    F */
  static const int half[5][6] = {{ 20,  20,  50, 100, 200, 200},   /*  15 s: passo 6,67 Hz */
                                 { 10,  10,  20,  50, 100, 200},   /*  30 s: 3,33 Hz */
                                 {  5,   5,  10,  20,  50, 100},   /*  60 s: 1,67 Hz */
                                 {  5,   5,   5,  10,  20,  50},   /* 120 s: 0,75 Hz */
                                 {  5,   5,   5,   5,  10,  20}};  /* 300 s: 0,29 Hz */
  int i;
  if (submode < 0 || submode > 5) return 0;
  for (i = 0; i < 5; ++i)
    if (periods[i] == period_seconds) return half[i][submode];
  return 0;
}

/* Le finestre si sovrappongono per un quinto della larghezza: un segnale sul bordo sta intero in una delle due */
static inline int q65_window_step_hz (int half_hz)
{
  return half_hz > 0 ? (half_hz * 8) / 5 : 0;
}

void q65_window_plan_c (int period_seconds, int submode, int *half_hz, int *step_hz);

#ifdef __cplusplus
}
#endif

#endif
