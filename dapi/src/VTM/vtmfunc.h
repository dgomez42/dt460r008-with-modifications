/**********************************************************************/
/*                                                                    */
/*  Include File: vtmfunc.h                                           */
/*                                                                    */
/*  This include declares functions used by the DECtalk vocal tract   */
/*  model vtm.c                                                       */
/*                                                                    */
/**********************************************************************/

/**********************************************************************/
/*  Function two_zero_filter.                                         */
/**********************************************************************/
#include "kernel.h"		   /* For PKSD_T MVP MI */
#include "vtminst.h"	   /* MVP MI */

#define  two_zero_filter( tz_input, \
                          tz_output, \
                          tz_delay_1, \
                          tz_delay_2, \
                          tz_a, \
                          tz_b, \
                          tz_c ) \
  temp1 = tz_c * (S32)tz_delay_2; \
  temp1 += tz_b * (S32)tz_delay_1; \
  temp1 += tz_a * (S32)tz_input; \
  tz_delay_2 = tz_delay_1; \
  tz_delay_1 = tz_input; \
  tz_output = (S16)( temp1 >> 12 );

/**********************************************************************/
/*  Function two_zero_filter_2.                                       */
/*  This is a three zero filter, but is implemented as a special case */
/*  because one of the multipliers is 4096 (4096 = 1.0 in Q12 format. */
/*  The input and output variable is "tz_input".                      */
/**********************************************************************/

#define  two_zero_filter_2( tz_input, \
                            tz_delay_1, \
                            tz_delay_2, \
                            tz_b, \
                            tz_c ) \
  temp0 = tz_c * (S32)tz_delay_2; \
  temp0 += tz_b * (S32)tz_delay_1; \
  tz_delay_2 = tz_delay_1; \
  tz_delay_1 = tz_input; \
  tz_input += (S16)( temp0 >> 12 );

/**********************************************************************/
/*  Function two_pole_filter                                          */
/**********************************************************************/

#define  two_pole_filter( tp_input, \
                          tp_delay_1, \
                          tp_delay_2, \
                          tp_a, \
                          tp_b, \
                          tp_c ) \
  temp1 = tp_c * (S32)tp_delay_2; \
  tp_delay_2 = tp_delay_1; \
  temp0 = tp_b * (S32)tp_delay_1; \
  temp1 += temp0; \
  temp0 = tp_a * (S32)tp_input; \
  temp1 += temp0; \
  tp_delay_1 = (S16)( temp1 >> 12 );

#ifdef HSKLATT
/* Head size as Klattara does it: every resonance moves by the same factor as the formants, and its bandwidth
   moves with it, so the shape of the spectrum stays the same; and a formant that the head size pushes towards
   the top of the band is widened until its peak is no higher than at the voice's own head size (a resonator's
   peak grows as it nears Nyquist: that is what blew up the small female heads at 8 kHz). hk_ratio is the
   head-size factor against the voice's own head size (1.0 there, so standard voices are untouched). */
#include <math.h>
static double hk_ratio = 1.0;
static double hk_peak ( double f, double bw )
{
  double r = exp ( -3.14159265358979 * bw / 10000.0 ), th = 2.0 * 3.14159265358979 * f / 10000.0;
  double b = 2.0 * r * cos ( th ), c = -r * r, a = 1.0 - b - c;
  double re = 1.0 - b * cos ( th ) - c * cos ( 2.0 * th ), im = b * sin ( th ) + c * sin ( 2.0 * th );
  return fabs ( a ) / sqrt ( re * re + im * im );
}
static void hk_adjust ( S16 *freq, S16 *bw )
{
  double f = *freq, b0 = *bw, b, fd, ref, lo, hi; int i;
  if ( hk_ratio == 1.0 || f <= 0 || f >= 4500 || b0 <= 0 ) return;
  b = b0 * hk_ratio;
  fd = f / hk_ratio;
  if ( fd > 0 && fd < 4500 )
  {
    ref = hk_peak ( fd, b0 );
    if ( hk_peak ( f, b ) > ref )
    {
      lo = b; hi = 9000.0;
      for ( i = 0; i < 30; i++ ) { double m = ( lo + hi ) / 2; if ( hk_peak ( f, m ) > ref ) lo = m; else hi = m; }
      b = hi;
    }
  }
  if ( b > 9000.0 ) b = 9000.0; if ( b < 8 ) b = 8;
  *bw = (S16) ( b + 0.5 );
}
#endif
/**********************************************************************/
/*                                                                    */
/*  Function: d2pole_cf45                                             */
/*                                                                    */
/*  Convert formant bandwidth into resonator difference equation      */
/*  constants "acoef, bcoef, and ccoef".                              */
/*                                                                    */
/*  If the filter response extends to over Fs/2 then this function    */
/*  will make the filter an all pass filter with unity gain. This is  */
/*  used only for the cascade filters for formants 4 and 5.           */
/*                                                                    */
/**********************************************************************/

S16 radius;    /*  Radius of pole locations                           */

S16 d2pole_cf45( PVTM_T pVtm_t,
				 S16 * bcoef,
                 S16 * ccoef,
                 S16 frequency,
                 S16 bandwidth,
                 S16 gain )
{
  S16 acoef;

  /********************************************************************/
  /*  Scale the frequency and bandwidth if the sample rate is not     */
  /*  10 KHz.                                                         */
  /********************************************************************/

  if ( pVtm_t->uiSampleRateChange == SAMPLE_RATE_DECREASE )
  {
    frequency = frac1mul( pVtm_t->inv_rate_scale, frequency ) << 1;
    bandwidth = frac1mul( pVtm_t->inv_rate_scale, bandwidth ) << 1;
  }
  else
  {
    if ( pVtm_t->uiSampleRateChange == SAMPLE_RATE_INCREASE )
    {
      frequency = frac1mul( pVtm_t->inv_rate_scale, frequency );
      bandwidth = frac1mul( pVtm_t->inv_rate_scale, bandwidth );
    }
  }

#ifdef HSKLATT
  hk_adjust ( &frequency, &bandwidth );
#endif
  /********************************************************************/
  /*  Zap resonator if center frequency above maximum frequency.      */ 
  /********************************************************************/

#ifdef HSFIX_WIDE
  /* At 10 kHz (the DTC-03's rate) F4/F5 are handled as on the hardware: the firmware's own zap
     resonator (F 2500 / B 2048) only above 4700 Hz, as in the DTC-03 app. The software's zap at 4500
     (a flat pass-through) made Wendy, Ursula and Frank 6-10 dB too loud at 10 kHz, because their
     F4/F5 near 4500 Hz are real resonances on the hardware. 11 kHz is unchanged. */
  if ( pVtm_t->uiSampleRateChange == NO_SAMPLE_RATE_CHANGE && frequency > 4700 )
  {
    frequency = 2500;
    bandwidth = 2048;
  }
  if ( pVtm_t->uiSampleRateChange != NO_SAMPLE_RATE_CHANGE && frequency >= 4500 )
  {
    *bcoef = 0;
    *ccoef = 0;
  }
  else
  {
#else
  if ( frequency >= 4500 )
  {
    *bcoef = 0;
    *ccoef = 0;
  }
  else
  {
#endif
    /******************************************************************/
    /*  calculate radius = exp( -pi * T * bandwidth ).                */
    /******************************************************************/

    radius = radius_table[bandwidth >> 3];

    /******************************************************************/
    /*  bcoef = radius * 2 * cos( 2* pi * T * frequency )             */
    /******************************************************************/

    *bcoef = frac4mul( radius, cosine_table[ frequency >> 3 ] );

    /******************************************************************/
    /*  Let ccoef = - r^2                                             */
    /******************************************************************/

    *ccoef = - frac4mul( radius, radius );
  }

  /********************************************************************/
  /*  Let acoef = 1.0 - bcoef - ccoef                                 */
  /********************************************************************/

  pVtm_t->temp = 4096 - *bcoef - *ccoef;
  
  /********************************************************************/
  /*  Adjust "acoef" by the gain term to keep output signal of the    */
  /*  resonator in the high-order bits.                               */
  /********************************************************************/

  acoef = frac4mul( gain, pVtm_t->temp ) << 1;

  return( acoef );
}

/**********************************************************************/
/*                                                                    */
/*  Function: d2pole_cf123                                            */
/*                                                                    */
/*  Convert formant bandwidth into resonator difference equation      */
/*  constants "acoef, bcoef, and ccoef".                              */
/*                                                                    */
/*  If the filter response extends to over Fs/2 then this function    */
/*  will set the filter center frequency to Fs/2 and make the         */
/*  bandwidth Fs/4. This is used for cascade formants 1, 2, and 3.    */
/*  If the formant frequency move over Fs/2, this function will cause */
/*  the filter to be effectively removed (over a short filter decay   */
/*  time) without causing an abrupt gain change.                      */
/*                                                                    */
/**********************************************************************/

S16 d2pole_cf123( PVTM_T pVtm_t,
				  PKSD_T pKsd_t,
				  S16 * bcoef,
                  S16 * ccoef,
                  S16 frequency,
                  S16 bandwidth,
                  S16 gain )
{
  S16 acoef;

  /********************************************************************/
  /*  Scale the frequency and bandwidth if the sample rate is not     */
  /*  10 KHz.                                                         */
  /********************************************************************/

  if ( pVtm_t->uiSampleRateChange == SAMPLE_RATE_DECREASE )
  {
    frequency = frac1mul( pVtm_t->inv_rate_scale, frequency ) << 1;
    bandwidth = frac1mul( pVtm_t->inv_rate_scale, bandwidth ) << 1;
  }
  else
  {
    if ( pVtm_t->uiSampleRateChange == SAMPLE_RATE_INCREASE )
    {
      frequency = frac1mul( pVtm_t->inv_rate_scale, frequency );
      bandwidth = frac1mul( pVtm_t->inv_rate_scale, bandwidth );
    }
  }

#ifdef HSKLATT
  hk_adjust ( &frequency, &bandwidth );
#endif
  /********************************************************************/
  /*  Zap resonator if center frequency above maximum frequency.      */ 
  /********************************************************************/

  if ( frequency >= 4500 )
  {
#ifdef CLASSIC
    /* classic fix: the tables are in 10 kHz units, so zap to 5000/2500 at any rate
       (uiSampleRate/2 ran past the end of cosine_table at 11025 Hz) */
    frequency = 5000;
    bandwidth = 2500;
#else
    frequency = pKsd_t->uiSampleRate >> 1;
    bandwidth = pKsd_t->uiSampleRate >> 2;
#endif
  }

  /********************************************************************/
  /*  calculate radius = exp( -pi * T * bandwidth ).                  */
  /********************************************************************/

  radius = radius_table[bandwidth >> 3];

  /********************************************************************/
  /*  bcoef = radius * 2 * cos( 2* pi * T * frequency )               */
  /********************************************************************/

  *bcoef = frac4mul( radius, cosine_table[ frequency >> 3 ] );

  /********************************************************************/
  /*  Let ccoef = - r^2                                               */
  /********************************************************************/

  *ccoef = - frac4mul( radius, radius );

  /********************************************************************/
  /*  Let acoef = 1.0 - bcoef - ccoef                                 */
  /********************************************************************/

  pVtm_t->temp = 4096 - *bcoef - *ccoef;
  
  /********************************************************************/
  /*  Adjust "acoef" by the gain term to keep output signal of the    */
  /*  resonator in the high-order bits.                               */
  /********************************************************************/

  acoef = frac4mul( gain, pVtm_t->temp ) << 1;

  return( acoef );
}

/**********************************************************************/
/*                                                                    */
/*  Function: d2pole_pf                                               */
/*                                                                    */
/*  Convert formant bandwidth into resonator difference equation      */
/*  constants "acoef, bcoef, and ccoef".                              */
/*                                                                    */
/*  If the filter response extends to over Fs/2 then this function    */
/*  will set the filter gain to zero to remove the filter. This is    */
/*  used for the parallel filters (Except P6 which is used to         */
/*  to generate the 'S' sound.)                                       */
/*                                                                    */
/**********************************************************************/

S16 d2pole_pf( PVTM_T pVtm_t,
			   S16 * bcoef,
               S16 * ccoef,
               S16 frequency,
               S16 bandwidth,
               S16 gain )
{
  S16 acoef;

  /********************************************************************/
  /*  Scale the frequency and bandwidth if the sample rate is not     */
  /*  10 KHz.                                                         */
  /********************************************************************/

  if ( pVtm_t->uiSampleRateChange == SAMPLE_RATE_DECREASE )
  {
    frequency = frac1mul( pVtm_t->inv_rate_scale, frequency ) << 1;
    bandwidth = frac1mul( pVtm_t->inv_rate_scale, bandwidth ) << 1;
  }
  else
  {
    if ( pVtm_t->uiSampleRateChange == SAMPLE_RATE_INCREASE )
    {
      frequency = frac1mul( pVtm_t->inv_rate_scale, frequency );
      bandwidth = frac1mul( pVtm_t->inv_rate_scale, bandwidth );
    }
  }

#ifdef HSKLATT
  hk_adjust ( &frequency, &bandwidth );
#endif
  /********************************************************************/
  /*  Zap resonator if center frequency above maximum frequency.      */ 
  /********************************************************************/

  if ( frequency >= 4500 )
  {
    *bcoef = 0;
    *ccoef = 0;
    acoef = 0;
  }
  else
  {
    /******************************************************************/
    /*  calculate radius = exp( -pi * T * bandwidth ).                */
    /******************************************************************/

    radius = radius_table[bandwidth >> 3];

    /******************************************************************/
    /*  bcoef = radius * 2 * cos( 2* pi * T * frequency )             */
    /******************************************************************/

    *bcoef = frac4mul( radius, cosine_table[ frequency >> 3 ] );

    /******************************************************************/
    /*  Let ccoef = - r^2                                             */
    /******************************************************************/

    *ccoef = - frac4mul( radius, radius );

    /******************************************************************/
    /*  Let acoef = 1.0 - bcoef - ccoef                               */
    /******************************************************************/

    pVtm_t->temp = 4096 - *bcoef - *ccoef;
  
    /******************************************************************/
    /*  Adjust "acoef" by the gain term to keep output signal of the  */
    /*  resonator in the high-order bits.                             */
    /******************************************************************/

    acoef = frac4mul( gain, pVtm_t->temp ) << 1;
  }
  return( acoef );
}
