#include "ratesplit.h"
#include <math.h>
/**********************************************************************/
/*                                                                    */
/*                DECtalk Vocal Tract Model                           */
/*                                                                    */
/* Copyright (c)        1984                    by Dennis H. Klatt    */
/* Copyright (c) 1984 Digital Equipment Corporation, Maynard, Mass.   */
/*                                                                    */
/* Edit history:                                                      */
/*                                                                    */
/*   1.  1-Sep-84 DK  Initial creation                                */
/*                                                                    */
/*   2. 17-Jan-85 DK  Add "multi-pulse" excitation                    */
/*                    (currently disabled).                           */
/*                                                                    */
/*   3. 19-Feb-85 DK  New Code: Change meaning of TILT to             */
/*                    "spread glottis".                               */
/*                                                                    */
/*   4. 10-Mar-85 DK  Reorganize to look more like code used on chip. */
/*                                                                    */
/*   5. 16-Apr-85 DK  Set R6PB = -3728, R6PC = -851                   */
/*                    ( F = 4900, BW = 2500 )                         */
/*                                                                    */
/*   6. 30-Apr-85 DK  Boost gain in cascade F1 to better avoid limit  */
/*                    cycles. Try new random number generator.        */
/*                                                                    */
/*   7. 13-Jul-85 DK  Do not modulate breathiness noise, make glottal */
/*                    closure occur at end of a period, --> T0        */
/*                    continuous when NOPEN changes, fix lptilt()     */
/*                    (MAJOR ERROR), also delete spdef par TILToff.   */
/*                                                                    */
/*   8. 15-Jul-85 DK  TEMPORARY CHANGES FOR FIGURE GENERATION.        */
/*                    see SHOW_VOICING.                               */
/*                                                                    */
/*   9. 22-Jul-85 DK  Add print statements for comparison with SPC    */
/*                    code.                                           */
/*                                                                    */
/*  10. 24-Jul-85 DK  Add small constant to output to avoid sign-bit  */
/*                    noise. Use new variable "AVlind" to delay       */
/*                    change in AV.                                   */
/*                                                                    */
/*  11. 29-Jul-85 DK  Make sure R1ca does not overflow alotted bits.  */
/*                                                                    */
/*  12. 10-Oct-92 BH  Clearly separated comments from code and        */
/*                    added a consistent indentation style.           */
/*                    Removed the changes added in 8 (SHOW_VOICING).  */
/*                    Added in-line functions for filtering. The new  */
/*                    functions are:                                  */
/*                    two_zero_filter, two_zero_filter_2 and          */
/*                    two_pole_filter.                                */
/*                    Set f6p and b6p to get the correct values for   */
/*                    r6pb and r6pc.                                  */
/*                                                                    */
/*  13. 14-JUL-92 BH  Made VTM work at sample rates 8K, 10K, and 11K. */
/*  14. 08-OCT-96 EAB Fixed three problems							  */ 
/*						1. initialize lacking the initialization of   */
/*						   filter param one_minus_decay				  */
/*						2. Intialiaze variables when a spdef is loaded*/
/*						   otherwise filters can overload.			  */
/*						3. One packet from last frame stuck so set	  */
/*						   vocal tract gains to zero for the first	  */
/*						   frame following a speaker def			  */
/*						   to make this logiclly a silence packet	  */
/*  15. 01-MAY-97 tek Licensing changes								  */
/*  16. 26-MAY-97 EAB Fixed "poping problem see note in code		  
    17  04-dec-97 EAB ADDED MANUAL TUNE ROUTINE if MANUAL_TUNE is defined
	18  01-28/98 EAB Added fix for bats 491 and 554
	19 23mar98  tek modified for FP_VTM integration	
	20  04/03/98 EAB Added in new functionality with NEW_VTM (sync glotal noise,
		more genrealized fnp freq setttings. fnp as a frame data parameter. glot_speed
		to make more sinusoidal vocal vibrations for german
	21  EAB 4/27/98 Cleaned up code improved it's operation and put everything under the label
		of NEW_VTM and removed NEW_NASAL
	22  MGS 05/22/1998 Moved #endif for FP_VTM lower down
	23  BATS 731 EAB 7/31/98 Glotnoise needs to be initalized-doesn't self reset properly otherwise suspect it came up
		negative.
	24  EAB Modified code for Tom to use much less computes eab 10/12/98
		The ifdef's to use are LOWCOMPUTE, LOWER_YET and LOWEST in that order
	25  K2 needs to be adjusted for lowcompute as well,it was breaking voices 
		having nf >0. 
	26	10/13/98 EAB  added new tilt filter and noise source with improved characterisitics
	27  10/23/98 EAB Move NEW_NOISE TO DECTALKF.H
	28  Modified manual tune ala getmax to look at both values off filter also
	Ifdef out getmax call
	29	tek 28oct98 change getmax to be switched on the fly; add COMPRESSION
      Klatt synthesizer as implimented on the TI SPC                  
      Modified version of synthesizer described in                    
      J. Acoust. Soc. Am., Mar. 1980. -- new voicing source.          */
                                                                    
/**********************************************************************/
/*  Include Files.                                                    */
/**********************************************************************/

#include "dectalkf.h"

#ifdef FP_VTM
#include "vtm_fa.c"
#else




#include "port.h"
#include "ph_def.h"     /* MVP : Now phinst.h includes phdefs.h */
#include "samprate.h"   /*  Constants used by the vocal tract model   */
#if 0
#include "vtm.h"        /*  Variables used by the vocal tract model   */
#endif
/* curve tables at top level */
#include "hscurve.h"
#ifndef HSCURVE
#if defined(RATE8K) && defined(HSCURVE8)
#define HSCURVE HSCURVE8
#elif defined(RATE10K) && defined(HSCURVE10)
#define HSCURVE HSCURVE10
#elif !defined(RATE8K) && !defined(RATE10K) && defined(HSCURVE11)
#define HSCURVE HSCURVE11
#else
#define HSCURVE {0}
#endif
#endif
#include "vtmtable.h"   /*  Tables used by the vocal tract model      */
#include "vtmfunc.h"    /*  Functions used by the vocal tract model   */
#include "tts.h"            /* MVP MI */
#include "vtminst.h"    /* MVP MI */
#ifndef OUT_SF
#define OUT_SF 19	/* spare voice-block word (OUT_FNP, used only with NEW_VTM): pitch-period fraction */
#endif
#if defined(SING_STYLE) || defined(SMOOTHT0) || defined(GLIDEFIX)
static S32 vtm_t0frac = 0, vtm_t0acc = 0, vtm_tot = 0, vtm_prev = 0; static int vtm_glide = 0;
#endif
#include "ttserr.h"


#ifdef COMPRESSION // tek 29oct98
// this table is Q12 (4096 = x1), and is indexed by sample[14:09]; it is
// the maximum scale factor allowed for an input sample of a given
// magnitude. This avoids having to do tedious calculations on the fly to
// figure out the new gain factor when we hit the roof, at the cost of 
// slightly over-compressing. The table is large enough, however, that the
// maximum overcompression is well under 1dB.
#define COMPRESSION_GAIN_TABLE_SIZE (64)
S16 CompGainTable[COMPRESSION_GAIN_TABLE_SIZE] = {
32358,
32358,
28672,
28074,
24444,
21771,
19703,
18047,
16686,
15543,
14568,
13724,
12985,
12333,
11751,
11229,
10758,
10329,
9938,
9579,
9248,
8942,
8658,
8394,
8148,
7917,
7701,
7497,
7306,
7125,
6954,
6792,
6638,
6492,
6352,
6220,
6093,
5972,
5857,
5746,
5640,
5538,
5440,
5346,
5256,
5168,
5085,
5004,
4925,
4850,
4777,
4706,
4638,
4572,
4508,
4446,
4386,
4327,
4271,
4216,
4162,
4110,
4059,
4010
};
S16 CompGainIncrement = 5; // per-sample gain increase
#endif //COMPRESSION




#define  F1_B1_UPGRADE  0

#define MANUAL_TUNE


#ifdef MANUAL_TUNE
#define	MAX_TRIGGER			28000
#else
#define MAX_TRIGGER         17000
#endif

#define	MIN_MAX_TRIGGER		11000

/**********************************************************************/
/*  Function prototypes                                               */
/**********************************************************************/

void speech_waveform_generator(LPTTS_HANDLE_T phTTS);
void read_speaker_definition(LPTTS_HANDLE_T phTTS);
void SetSampleRate( LPTTS_HANDLE_T phTTS, unsigned int uiSampRate );
void InitializeVTM(LPTTS_HANDLE_T phTTS);

void getmax(S16 value,S16 *maxval);		// KSB - Added for testing of max value

void setzeroabc(int f, int bw, int rnpg, short *sacoef,short *sbcoef,short *sccoef);//EAB 3/298 new coef for rnz
void setabc(int f, int bw, short *acoef,short *bcoef,short *ccoef);

#ifdef CLASSIC
/* classic fix: the cascade resonator states saturate instead of wrapping, so an
   overloaded resonator (very small or large head size) clips instead of flipping sign. */
#define SAT16(x) ((S16)((x) > 32767 ? 32767 : ((x) < -32768 ? -32768 : (x))))
#define CASCADE_FILTER( tp_input, tp_delay_1, tp_delay_2, tp_a, tp_b, tp_c ) \
  temp1 = tp_c * (S32)tp_delay_2; \
  tp_delay_2 = tp_delay_1; \
  temp0 = tp_b * (S32)tp_delay_1; \
  temp1 += temp0; \
  temp0 = tp_a * (S32)tp_input; \
  temp1 += temp0; \
  temp1 >>= 12; \
  tp_delay_1 = SAT16( temp1 );
static S32 vtm_limiter_gain = 4096;	/* output peak limiter gain, Q12 */
#ifdef HSFIX_WIDE
/* Head-size fix, done as in the DTC-03 app: every resonator (cascade, nasal, parallel) runs with a
   64-bit accumulator and keeps its full state instead of wrapping or clipping at 16 bits; only the
   output word goes through the peak limiter. While every value fits in 16 bits the results are exactly
   the original ones. */
#undef CASCADE_FILTER
#define CASCADE_FILTER( tp_input, tp_delay_1, tp_delay_2, tp_a, tp_b, tp_c ) \
  { long long acc_ = (long long)tp_c * tp_delay_2 + (long long)tp_b * tp_delay_1 + (long long)tp_a * tp_input; \
    tp_delay_2 = tp_delay_1; acc_ >>= 12; \
    tp_delay_1 = (S32)( acc_ > 0x3fffffffLL ? 0x3fffffffLL : ( acc_ < -0x3fffffffLL ? -0x3fffffffLL : acc_ ) ); }
#define WIDE_FILTER CASCADE_FILTER
#endif
#ifdef HSFIX_WIDE
#define NARROW_OR_WIDE WIDE_FILTER
#else
#define NARROW_OR_WIDE two_pole_filter
#endif
#else
#define CASCADE_FILTER two_pole_filter
#endif

/**********************************************************************/
/**********************************************************************/
/*  speech_waveform_generator                                         */
/**********************************************************************/
/**********************************************************************/

#include "hscurve.h"
#ifndef HSCURVE
#if defined(RATE8K) && defined(HSCURVE8)
#define HSCURVE HSCURVE8
#elif defined(RATE10K) && defined(HSCURVE10)
#define HSCURVE HSCURVE10
#elif !defined(RATE8K) && !defined(RATE10K) && defined(HSCURVE11)
#define HSCURVE HSCURVE11
#else
#define HSCURVE {0}
#endif
#endif
#ifndef RS_CLARITY
#define RS_CLARITY 1
#endif
#ifdef RATESPLIT
int vtm_rs_nsamp = 0;	/* samples in the frame just made (speed split) */
#define VTM_NSAMP vtm_rs_nsamp
#else
#define VTM_NSAMP pVtm_t->uiNumberOfSamplesPerFrame
#endif
void speech_waveform_generator(LPTTS_HANDLE_T phTTS)
{
  S16 varcatch; /* eab 6/95 */
  S16 *variabpars;
  S32 temp0;       
  S32 temp1;                                                     /* MVP MI moved from vtm.h */
  S16 b2p;       /*  Bandwidth of parallel 2th formant *//* MVP MI moved from vtm.h */
  S16 b3p;       /*  Bandwidth of parallel 3th formant *//* MVP MI moved from vtm.h */
#ifdef CLASSIC
  S32 out;       /*  classic fix: output kept in 32 bits until the limiter */
#else
  S16 out;       /*  Output signal from the vocal tract model*/ 
#endif
  S16 nsr4;      /*  Counter of 4 samples in glottal source loop        */ 
  U32 ns;        /*  Number of samples into current frame            */
  S16 r3pg;      /*  amp of parameter F3 for iir filter                 */
  S16 r2pg;      /*  amp of parameter F2 for iir filter                 */
  S16 ABlin;     /*  AB linear ampl. control                            */
  S16 APlin;     /*  AP linear ampl. control                            */
  S16 voice;     /*  Current sample of voicing waveform                 */ /*BILL*/
  S16 noise;     /*  Output of random number generator                  */
#ifdef NEW_NOISE
  S16 noiseb;	//eab 10/12/98 New noise variables
  S16 noisef;	
#endif
  S16 about;     /*  Output signal from bypass path                     */
#ifdef HSFIX_WIDE
  S32 rnzout;
#else
  S16 rnzout;    /*  Output signal from nasal zero                      */
#endif
  S16 T0inS4;  /*  Voicing fund freq in Hz*10,      500 to 1650         */
#ifdef NEW_VTM
  S16 FNPinHZ;   /*Frequency of moveable nasal formant*/
  S16 Glot_step;	/*step for voicing source to make almost sinusoidal for nasal variants*/
//23  BATS 731 EAB 7/31/98 Init glotnoise
  S16 glotnoise=0; /* eab new way of injecting noise pitch synchronously*/
  S16 noiseac;
#endif
  S16 F1inHZ;  /*  First formant freq in Hz,        200 to 1300         */
  S16 F2inHZ;  /*  Second formant freq in Hz,       550 to 3000         */
  S16 F3inHZ;  /*  Third formant freq in Hz,       1200 to 4800         */
  S16 FZinHZ;  /*  Nasal zero freq in Hz,           248 to  528         */
  S16 B1inHZ;  /*  First formant bw in Hz,           40 to 1000         */
  S16 B2inHZ;  /*  Second formant bw in Hz,          40 to 1000         */
  S16 B3inHZ;  /*  Third formant bw in Hz,           40 to 1000         */
  S16 AVinDB;  /*  Amp of voicing in dB,             0 to   70          */
  S16 APinDB;  /*  Amp of aspiration in dB,          0 to   70          */
  S16 A2inDB;  /*  Amp of F2 frication in dB,        0 to   80          */
  S16 A3inDB;  /*  Amp of F3 frication in dB,        0 to   80          */
  S16 A4inDB;  /*  Amp of F4 frication in dB,        0 to   80          */
  S16 A5inDB;  /*  Amp of F5 frication in dB,        0 to   80          */
  S16 A6inDB;  /*  Amp of F6                         0 to   80          */
  S16 ABinDB;  /*  Amp of bypass fric. in dB,        0 to   80          */
  S16 TILTDB;  /*  Voicing spectral tilt in dB,      0 to   24          */
#ifndef OLD_TILT
  S16 rtltg;    //10/13/98 Parameter for new tilt filter
  S16 Ftilt;
  S16 BWtilt;
#endif
  S16 r2pa;      /*  "a" coef for parallel 2nd formant                  */
  S16 r2pb;      /*  "b" coefficient                                    */
  S16 r2pc;      /*  "c" coefficient                                    */

  S16 r3pa;      /*  "a" coef for parallel 3rd formant                  */
  S16 r3pb;      /*  "b" coefficient                                    */
  S16 r3pc;      /*  "c" coefficient                                    */
  S16 r4pa;      /*  "a" coef for parallel 4th formant                  */
  S16 r5pa;      /*  "a" coef for parallel 5th formant                  */
  S16 r6pa;      /*  "a" coef for parallel 6th formant                  */
  S16 r6pb = -5702;      /*MVP : According to me it is a constant BILL /*  "b" coefficient*/
  S16 r6pc = -1995;      /*MVP : According to me it is a constant BILL      /*  "c" coefficient */

  /* MVP MI */
  PVTM_T pVtm_t = phTTS->pVTMThreadData;
  PKSD_T pKsd_t = phTTS->pKernelShareData;

  /********************************************************************/
  /********************************************************************/
  /*  READ VARIABLE PARAMETERS FOR ONE FRAME (64 SAMPLES) OF SPEECH   */
  /*  Read 18 words of speech frame definition into temp store and    */
  /*  move some parameters into active use immediately (voice-excited */
  /*  ones are updated pitch synchronously to avoid waveform          */
  /*  glitches ).                                                     */
  /********************************************************************/
  /********************************************************************/

  variabpars = &(pVtm_t->parambuff[1]);

  /*EAB If we just loaded a speaker def zero all vocal tract gains
		so that this looks like a silence packet (last packet of previous frame
		stuck here*/

/* EAB 26-MAY-1997 This code is for a problem of occasional popping. The problem was traced to two
unrelated problems creating the same effect. First avlind was initalized but avlin was not. Depending
on exactly when in the glotal phase and the present state of voicing the code was stopped it could 
cause a non-zero value to propagate into the vocal tract during what should have been silence.
The second bug is related to the smoothing variables not all be initalized properly so that it's 
possible to smooth in a non-zero value into the silence packets that of necessity always follows a
speaker definiton packet. To avoid this problem the code below forces the first two frames following
a speaker definition back into being real silence frames(which they are suppose to be) with little 
overhead fixing it here is just as functional as in PH but a lot safer and easier */

 
#ifdef CLASSIC
  /* classic fix: ldspdef counts the two silence frames after a speaker definition */
   if(pVtm_t->ldspdef > 0)
  {
   pVtm_t->ldspdef++;
#else
	  if(pVtm_t->icnt >= 2)
		  pVtm_t->icnt =0;

   if(pVtm_t->ldspdef == 1  || pVtm_t->icnt == 1 )
  {
   pVtm_t->icnt++;
   pVtm_t->ldspdef=0;
#endif
   variabpars[OUT_AV]=0;
   variabpars[OUT_AP]=0;
   variabpars[OUT_A2]=0;
   variabpars[OUT_A3]=0;
   variabpars[OUT_A4]=0;
   variabpars[OUT_A5]=0;
   variabpars[OUT_A6]=0;
   variabpars[OUT_AB]=0;
    pVtm_t->avlin = 0;
#ifdef CLASSIC
   if(pVtm_t->ldspdef >= 3)
	   pVtm_t->ldspdef = -1;
#endif
  }


  /********************************************************************/
  /********************************************************************/
  /*                                                                  */
  /*  Scaling for various sample rates is done in the following       */
  /*  fashion.                                                        */
  /*                                                                  */
  /*  If the sample rate is modified then the formant frequencies,    */
  /*  bandwidths, and the pitch period are all scaled. If the sample  */
  /*  rate is decreased the fifth formant is eliminated, and the gain */
  /*  r2pg is lowered to prevent overload.                            */
  /*                                                                  */
  /********************************************************************/
  /********************************************************************/

  /********************************************************************/
  /* T0inS4 is a time, so it should be scaled if fs != 10K.           */
  /********************************************************************/

  T0inS4 = variabpars[OUT_T0];

  switch( pVtm_t->uiSampleRateChange )
  {
  case SAMPLE_RATE_INCREASE:

#ifdef CLASSIC
    T0inS4 = ( pVtm_t->rate_scale * (S32)T0inS4 + 0x2000 ) >> 14;   /* classic fix: rounded */
#else
    T0inS4 = frac1mul( pVtm_t->rate_scale, T0inS4 ) << 1;
#endif
    break;

  case SAMPLE_RATE_DECREASE:

    T0inS4 = frac1mul( pVtm_t->rate_scale, T0inS4 );
    break;

  case NO_SAMPLE_RATE_CHANGE:

    break;

  default:

    break;
  }
#if defined(SING_STYLE) || defined(SMOOTHT0) || defined(GLIDEFIX)
  /* Experimental singing builds: while singing, OUT_SF carries sixteenths of a quarter sample (at 10 kHz);
   * the period then goes in exactly, the rate change's rounding included. Speech (OUT_SF = 0) is as before. */
  vtm_t0frac = 0; vtm_glide = 0; vtm_prev = vtm_tot; vtm_tot = 16L * T0inS4;	/* (speech and held notes: the period as it is) */
  if ( ( variabpars[OUT_SF] & ~0x400 ) != 0 )	/* 0x400 only marks a sung frame for the speed split */
  {
    S32 tot = 16L * variabpars[OUT_T0] + (variabpars[OUT_SF] & 15);
    if ( pVtm_t->uiSampleRateChange == SAMPLE_RATE_INCREASE ) tot = ( pVtm_t->rate_scale * tot ) >> 14;
    else if ( pVtm_t->uiSampleRateChange == SAMPLE_RATE_DECREASE ) tot = ( pVtm_t->rate_scale * tot ) >> 15;
    T0inS4 = (S16)(tot >> 4);
    vtm_t0frac = tot & 15;
    vtm_tot = tot;
    vtm_glide = (variabpars[OUT_SF] & 0x200) != 0;
  }
#endif

  /********************************************************************/
  /*  Scale F1inHZ, F2inHZ, and F3inHZ up or down in frequency        */
  /*  according to spdef fnscal. Use trick to reduce scaling          */
  /*  performed if F1inHZ or F2inHZ is relatively low.                */
  /********************************************************************/

  F1inHZ = variabpars[OUT_F1];
  F1inHZ = frac4mul( F1inHZ, pVtm_t->fnscal ) + ((4096 - (S32)pVtm_t->fnscal ) >> 4);
  F2inHZ = variabpars[OUT_F2];
  F2inHZ = frac4mul( F2inHZ, pVtm_t->fnscal ) + ((4096 - (S32)pVtm_t->fnscal ) >> 3);
  F3inHZ = variabpars[OUT_F3];
  F3inHZ = frac4mul( F3inHZ, pVtm_t->fnscal );

  /********************************************************************/
  /*  Scale the nasal anti-resonator frequency for the sample rate.   */
  /********************************************************************/

  FZinHZ = variabpars[OUT_FZ];

  switch( pVtm_t->uiSampleRateChange )
  {
  case SAMPLE_RATE_INCREASE:

    FZinHZ = frac1mul( pVtm_t->inv_rate_scale, FZinHZ );
    break;

  case SAMPLE_RATE_DECREASE:

    FZinHZ = frac1mul( pVtm_t->inv_rate_scale, FZinHZ ) << 1;
    break;

  case NO_SAMPLE_RATE_CHANGE:

    break;

  default:

    break;
  }

  B1inHZ = variabpars[OUT_B1];
  B2inHZ = variabpars[OUT_B2];
  B3inHZ = variabpars[OUT_B3];
  AVinDB = variabpars[OUT_AV];
  APinDB = variabpars[OUT_AP];
  A2inDB = variabpars[OUT_A2];
  A3inDB = variabpars[OUT_A3];
  A4inDB = variabpars[OUT_A4];
  A5inDB = variabpars[OUT_A5];
  A6inDB = variabpars[OUT_A6];
  ABinDB = variabpars[OUT_AB];

#ifdef OLD_TILT
  TILTDB = variabpars[OUT_TLT] - 12;  /*  Tilt in dB at 3 kHz         */
#else
  TILTDB = variabpars[OUT_TLT];
#endif

  APlin= amptable[APinDB + 10];      /*  Convert dB to linear        */
  r2pg = amptable[A2inDB + 13];       /*  Convert dB to linear        */
  r3pg = amptable[A3inDB + 10];       /*  Convert dB to linear        */
  r4pa = amptable[A4inDB + 7];        /*  Convert dB to linear        */
  r5pa = amptable[A5inDB + 6];        /*  Convert dB to linear        */
  r6pa = amptable[A6inDB + 5];        /*  Convert dB to linear        */
  ABlin= amptable[ABinDB + 5];       /*  Convert dB to linear        */

  APlin = frac4mul( APlin, pVtm_t->APgain );  /*  Scale asp by spdef GV       */
  r2pg = frac1mul( r2pg, pVtm_t->AFgain );    /*  Scale A2 by spdef GF        */
  r3pg = frac1mul( r3pg, pVtm_t->AFgain );    /*  Scale A3 by spdef GF        */
  r4pa = frac1mul( r4pa, pVtm_t->AFgain );    /*  Scale A4 by spdef GF        */
  r5pa = frac1mul( r5pa, pVtm_t->AFgain );    /*  Scale A5 by spdef GF        */
  r6pa = frac1mul( r6pa, pVtm_t->AFgain );    /*  Scale A6 by spdef GF        */
  ABlin = frac4mul( ABlin, pVtm_t->AFgain );  /*  Scale AB by spdef GF        */
#ifdef NEW_VTM
  FNPinHZ= variabpars[OUT_FNP];
  Glot_step = variabpars[OUT_GS];
#endif

  /********************************************************************/
  /*  Set coeficients of variable parallel resonator R2.              */
  /********************************************************************/

  b2p = 210;
  r2pa = d2pole_pf( pVtm_t,&r2pb, &r2pc, F2inHZ, b2p, r2pg );

  /********************************************************************/
  /*  Set coeficients of variable parallel resonator R3.              */
  /********************************************************************/

  b3p = 280;
  r3pa = d2pole_pf( pVtm_t,&r3pb, &r3pc, F3inHZ, b3p, r3pg );

#ifdef RATESPLIT
  /* Speed split: faster than the phonetics speak (sprate), the frame is shortened so the same speech goes by
     faster with its pitch and formants unchanged (TGSpeechBox / OpenTV). Sung frames keep their length. */
  {
    static S32 rs_acc = 0;
    S32 req = pKsd_t->sprate_req, eff = pKsd_t->sprate;
    vtm_rs_nsamp = pVtm_t->uiNumberOfSamplesPerFrame;
    if ( req > eff && eff > 0 && !( variabpars[OUT_SF] & 0x500 ) )
    {
      /* how long the original took at this rate against 180 (Q12, every 20 wpm from 180 to 600, measured), so a
         rate takes as long as it always did; only how it is said has changed */
      static const S16 rs_dur[22] = { 4096,3963,3590,3341,3069,2927,2769,2636,2478,2339,2223,2063,1949,1826,1692,1563,1434,1323,1196,1093,983,907 };
      S32 q_, i_, f_, num;
      if ( eff == 180 && req > 180 && req <= 600 )
      { i_ = ( req - 180 ) / 20; f_ = ( req - 180 ) % 20; q_ = rs_dur[i_] + ( i_ < 21 ? ( ( rs_dur[i_ + 1] - rs_dur[i_] ) * f_ ) / 20 : 0 ); }
      else if ( eff == 180 && req > 600 ) q_ = ( (S32) rs_dur[21] * 600 ) / req;	/* past 600: on at the same pace */
      else q_ = ( 4096 * eff ) / req;		/* slower than 75: the frames are lengthened */
      if ( q_ > 4096 * 4 ) q_ = 4096 * 4;
      num = ( ( (S32) pVtm_t->uiNumberOfSamplesPerFrame * q_ ) >> 4 ) + rs_acc;
      vtm_rs_nsamp = num >> 8; rs_acc = num & 255;
      if ( vtm_rs_nsamp < 4 ) vtm_rs_nsamp = 4;
      if ( vtm_rs_nsamp > MAXIMUM_FRAME_SIZE ) vtm_rs_nsamp = MAXIMUM_FRAME_SIZE;
      /* clarity (OpenTV): with frames this short a low voice's period would skip most of them, and the
         cascade formants only change where a period starts; so they change with every frame here */
      if ( RS_CLARITY && vtm_rs_nsamp * 4 < (S32) pVtm_t->uiNumberOfSamplesPerFrame * 3 )
      {
        pVtm_t->R3ca = d2pole_cf123( pVtm_t,pKsd_t,&pVtm_t->r3cb, &pVtm_t->r3cc, F3inHZ, B3inHZ, pVtm_t->r3cg );
        pVtm_t->R2ca = d2pole_cf123( pVtm_t,pKsd_t,&pVtm_t->r2cb, &pVtm_t->r2cc, F2inHZ, B2inHZ, pVtm_t->r2cg );
        pVtm_t->R1ca = d2pole_cf123( pVtm_t,pKsd_t,&pVtm_t->r1cb, &pVtm_t->r1cc, F1inHZ, B1inHZ, pVtm_t->r1cg );
        if ( pVtm_t->R1ca > 16383 ) pVtm_t->R1ca = 16383;
        pVtm_t->R1ca = pVtm_t->R1ca << 1;
      }
    }
  }
#endif
  /********************************************************************/
  /********************************************************************/
  /*  MAIN LOOP. Calculate each sample of the current frame.          */
  /********************************************************************/
  /********************************************************************/

  for ( ns = 0; ns < VTM_NSAMP; ns++ )
  {
    /******************************************************************/
    /******************************************************************/
    /*  NOISE GENERATOR                                               */
    /******************************************************************/
    /******************************************************************/
#ifndef ACI_LICENSE		//tscode 01may97 ...tek
#ifdef NEW_NOISE
	  	 noisef = pVtm_t->randomx >> 2;
/*      pVtm_t->randomx = (pVtm_t->randomx * ranmul) + ranadd;*/
	pVtm_t->randomx = (pVtm_t->randomx * 20077) + 12345;
	



	/******************************************************************/
	/*  RANDOM NUMBER FOR FRICATION AND ASPIRATION                    */
	/*  Tilt down aspiration noise spectrum at high freqs by low-pass */
	/*  filtering. noise = 4. * (.25 * input) + 0.75 * last noise                  */
	/******************************************************************/


	noise = noisef + frac1mul( 24576, pVtm_t->noalast);
	pVtm_t->noalast = noisef;
	

	


	/*  Random number for breathiness (first diff preemphasis) */
	noiseb = noise - pVtm_t->noblast;    /* BREATHINESS NOISE */
	pVtm_t->noblast = noise; 

	/******************************************************************/
	/*  Amplitude modulate noise. Reduce noise amplitude during the   */
	/*  second half of the glottal period if "avlin" > 0. "nmod" is   */
	/*  set to 0 if "avlin" is zero, i.e. the glottal source is off.  */
	/******************************************************************/

#ifndef NOISE_MOD_0
	if( pVtm_t->nper < pVtm_t->nmod )
		noise >>= 1;
#endif

#else
    pVtm_t->randomx = pVtm_t->randomx * ranmul + ranadd;
    noise = pVtm_t->randomx >> 2;

    /******************************************************************/
    /*  RANDOM NUMBER FOR FRICATION AND ASPIRATION                    */
    /*  Tilt down aspiration noise spectrum at high freqs by low-pass */
    /*  filtering. noise = noise + 0.75 * last noise                  */
    /******************************************************************/

    noise += frac1mul( 24574, pVtm_t->nolast );
    pVtm_t->nolast = noise;

    /******************************************************************/
    /*                                                                */
    /*  Filter with Pi-rotated antiresonator. (This is the same as an */
    /*  ordinary antiresonator except for the b-coef has it's sign    */
    /*  flipped). Frequency = 3500, Bandwidth = 1600.                 */
    /*                                                                */
    /*  This is a three zero filter, but is implemented as a special  */
    /*  case because one of the multipliers is 1.0. The input and     */
    /*  output variable is "noise".                                   */
    /*                                                                */
    /******************************************************************/

    two_zero_filter_2( noise, pVtm_t->ablas1, pVtm_t->ablas2, pVtm_t->noiseb, noisec );

    /******************************************************************/
    /*  Amplitude modulate noise. Reduce noise amplitude during the   */
    /*  second half of the glottal period if "avlin" > 0. "nmod" is   */
    /*  set to 0 if "avlin" is zero, i.e. the glottal source is off.  */
    /******************************************************************/

#ifndef NOISE_MOD_0  /* noise modulation 0: breathiness/aspiration noise not reduced during the glottal period */
    if ( pVtm_t->nper < pVtm_t->nmod )
	noise >>= 1;
#endif
#endif //new_noise/else

    /******************************************************************/
    /*  PERIODIC VOICING WAVEFORM                                     */
    /*  A period has duration of T0 samples, nper is the counter of   */
    /*  current time. During the first nper = 0 to ( T0 - nopen )     */
    /*  samples, the glottis is closed. The glottis opens at time     */
    /*  ( T0 - nopen ), and closes at time T0.                        */
    /******************************************************************/

#ifndef LOWCOMPUTE
    for ( nsr4 = 0; nsr4 < 4; nsr4++ )
    {
#endif
      /****************************************************************/
      /*  Compute next value of voicing wave. Calculate glottal pulse */
      /*  at 4 times normal sample rate to minimize the quantization  */
      /*  of the glottal period.                                      */
      /****************************************************************/

      /****************************************************************/
      /*  Future upgrade ?                                            */
      /*  When glottis closes, reduce F1 and B1.                      */
      /****************************************************************/

#if   F1_B1_UPGRADE

      f1_b1_down();
#endif

      /****************************************************************/
      /*  voicing has fixed waveshape, at**2 - bt**3                  */
      /****************************************************************/

      if ( pVtm_t->nper > ( pVtm_t->T0 - pVtm_t->nopen ))
      {
		 
		(pVtm_t->a) -= pVtm_t->b;             /*  Fixed waveshape at**2 - bt**3         */
		(pVtm_t->voice0) += pVtm_t->a >> 4;   /*  Differentiated glottal flow.          */
		pVtm_t->avlind = pVtm_t->avlin;     /*  Delay action of "avlin" change.       */
#ifdef NEW_VTM
		if(pVtm_t->avlind > 40 && glotnoise == 0)
		 {
			glotnoise = frac1mul( pVtm_t->aturb1, 16000 );
		 }
#endif
      }
      else
      {
#ifdef NEW_VTM
		  /* EAB 4/26/98 When glot_step is a big number, much greater then 10 it represents a more sinusoidal type of vocaliztion
		  and when it is 10 or less it represents an exponential decay which is similar to instantaneous closure in males
		  but with less high frequency energy as seen in many female voice and some males*/

		  if(Glot_step)
			{
				if(pVtm_t->voice0 <Glot_step)
				{
					if (Glot_step < 4)
					{
						pVtm_t->voice0 -=(pVtm_t->voice0 >>Glot_step);
					}
					else
					{
					pVtm_t->voice0 =pVtm_t->voice0 + Glot_step;
					}
				}else 
					pVtm_t->voice0  = 0;

			/* exponential decay could cause a long dc build up, beside I'm assuming physiologically
				that at some point the cords just collapse trying 2000 for that figure 4/27/98*/

				if(pVtm_t->voice0 > -2000)
				{
					pVtm_t->voice0  = 0;
				}

			}
			else 


				pVtm_t->voice0  = 0;

#ifndef OLD_TILT
	  /* Reset tilt filter at glottal open time (WHY NOT AT CLOSE TIME?) */
		if (pVtm_t->nper == (pVtm_t->topen)) 
			{
		/* BUG: Some kind of obscure overload if TILTDB==0,1 */
				TILTDB -=8; //EAB temp kludge until it's tuned				
				if (TILTDB < 2)    TILTDB = 2;
				if (TILTDB > 41)   TILTDB = 41;
				Ftilt = frac1mul(20000,tiltf[TILTDB]);  /* 0.6 (fold into table)*/
				BWtilt = tiltbw[TILTDB];
			/* need to add new spdef for rltlg*/
				rtltg=1096;      
			 
/*                Make gain approx. constant at f=300 rather than at f=0 */
/*                This results in boost of as much as 8 dB at f=100 fund comp */
				if (TILTDB > 10)   
					rtltg += ((TILTDB-10) * (TILTDB-10) * 4);
				/* eab had to drop correction at high tilts we were overeloading*/
		    /*    Set one-pole low-pass filter that tilts glottal source */

            setabc( Ftilt, BWtilt, &pVtm_t->rtca, &pVtm_t->rtcb, &pVtm_t->rtcc);
			pVtm_t->rtca = d2pole_pf( pVtm_t,&pVtm_t->rtcb, &pVtm_t->rtcc, Ftilt, BWtilt, rtltg);
			} 
#endif

#else
				pVtm_t->voice0  = 0;

#endif /* NEW_VTM */

      }

    


      /****************************************************************/
      /*  Scale the glottal waveform using the speaker dependant      */
      /*  parameter "avgain".                                         */
      /****************************************************************/

      voice = frac4mul( pVtm_t->voice0, pVtm_t->avgain );

      /****************************************************************/
      /*  SOME PARAMETERS ARE UPDATED PITCH SYNCHRONOUSLY             */
      /*  (at sample before glottal close time)                       */
      /****************************************************************/

      if ( pVtm_t->nper == pVtm_t->T0 )
      {
	/**************************************************************/
	/*  Reset period when 'nper' reaches T0, glottis about to     */
	/*  open.                                                     */
	/**************************************************************/

	pVtm_t->nper = 0;

	/**************************************************************/
	/*  'avlin' moved to 'avlind' after half period.              */
	/**************************************************************/

	pVtm_t->avlin = amptable[AVinDB + 4];  /*  Convert from dB to linear. */
#ifdef LOWCOMPUTE
	pVtm_t->T0 = T0inS4>>2;          /*  T0inS4 remembers period in case     */
#else
	pVtm_t->T0 = T0inS4;
#endif
#if defined(SING_STYLE) || defined(SMOOTHT0) || defined(GLIDEFIX)
	if ( vtm_glide && vtm_prev > 0 )
	{	/* glide fix: this pulse's period slides from last frame's to this frame's, then the fraction carries */
		S32 ti = vtm_prev + ( (vtm_tot - vtm_prev) * (S32)ns ) / (S32)VTM_NSAMP, q;
		vtm_t0acc += ti; q = vtm_t0acc >> 4; vtm_t0acc -= q << 4; pVtm_t->T0 = (S16)q;
	}
	else
	{ S32 q; vtm_t0acc += vtm_t0frac; q = vtm_t0acc >> 4; vtm_t0acc -= q << 4; pVtm_t->T0 += (S16)q; }
#endif
			      /*  more than 1 period in cur frame.    */
	pVtm_t->T0 += frac4mul( pVtm_t->t0jitr, pVtm_t->T0 ); /*  Add jitter, if any.        */
	
	pVtm_t->t0jitr = -(pVtm_t->t0jitr);     /*  Change sign for alternating jitter. */

	/**************************************************************/
	/*  aturb1 is the Speaker definition breathiness coeficient   */
	/**************************************************************/

#ifdef CLASSIC
	pVtm_t->aturb1 = pVtm_t->Aturb << 2;	/* classic fix: breathiness range as in 4.41 */
#else
	pVtm_t->aturb1 = pVtm_t->Aturb ;
#endif

	if ( F1inHZ < 250 )
	  F1inHZ = 250;

	/**************************************************************/
	/*  Use a one pole iir filter to tilt the glottal source.     */
	/**************************************************************/

	switch( pVtm_t->uiSampleRateChange )
	{
	case SAMPLE_RATE_INCREASE:

	  pVtm_t->decay = 1094 * (S32)TILTDB;
	  break;

	case SAMPLE_RATE_DECREASE:

	  pVtm_t->decay = 1073 * (S32)TILTDB;
	  break;

	case NO_SAMPLE_RATE_CHANGE:

	  pVtm_t->decay = 1094 * (S32)TILTDB;
	  break;

	default:

	  break;
	}

	if ( pVtm_t->decay >= 0 )
	  pVtm_t->one_minus_decay = 32767 - pVtm_t->decay;
	else
	  pVtm_t->one_minus_decay = 32767;

	/**************************************************************/
	/*  Set to "nmod" during the first half of the period.        */
	/*  Modulate the amplitude of the noise if "avlin" > 0, i.e.  */
	/*  the glottal source is enabled.                            */
	/**************************************************************/

	pVtm_t->nmod = 0;

	if ( pVtm_t->avlin > 0 )
	  pVtm_t->nmod = pVtm_t->T0 >> 1;
#ifdef LOWCOMPUTE
	pVtm_t->nopen = frac1mul( pVtm_t->k1, pVtm_t->T0 ) + (pVtm_t->k2>>1);   /*  in open part of period */
#else
	pVtm_t->nopen = frac1mul( pVtm_t->k1, pVtm_t->T0 ) + pVtm_t->k2;   /*  in open part of period */
#endif


	
#ifndef LOWCOMPUTE
	pVtm_t->nopen += ( TILTDB<<2  );      /*  Longer if TILTDB increases */
	if ( pVtm_t->nopen < 40 )
	  pVtm_t->nopen = 40;        /*  Min is 40                            */
	else
	  if ( pVtm_t->nopen > 263 )
	    pVtm_t->nopen = 263;     /*  Max is 263                           */

	if ( pVtm_t->nopen >= (( pVtm_t->T0 * 3 ) >> 2 ))
	  pVtm_t->nopen = (( pVtm_t->T0 * 3 ) >> 2 );    /*  or 3/4 T0                */
#else
	
	pVtm_t->nopen += ( TILTDB  );      /*  Longer if TILTDB increases */
	if ( pVtm_t->nopen < 10 )
	  pVtm_t->nopen = 10;        /*  Min is 40                            */
	else
	  if ( pVtm_t->nopen > (263>>2) )
	    pVtm_t->nopen = (263>>2);     /*  Max is 263                           */

	if ( pVtm_t->nopen >= (( pVtm_t->T0 * 3 ) >> 2 ))
	  pVtm_t->nopen = (( pVtm_t->T0 * 3 ) >> 2 );    /*  or 3/4 T0                */
#endif
	
#ifndef OLD_TILT
	pVtm_t->topen=  pVtm_t->T0-pVtm_t->nopen;
#endif

	/**************************************************************/
	/*  Reset a & b, which determine shape of glottal waveform.   */
	/*  Let a = (b * nopen) / 3 without doing the divide.         */
	/**************************************************************/
#ifdef LOWCOMPUTE
	pVtm_t->b = B0[(pVtm_t->nopen<<2)-40];
#else
	pVtm_t->b = B0[pVtm_t->nopen-40];
#endif

	pVtm_t->temp = pVtm_t->b +1;
#ifndef LOWCOMPUTE
	if ( pVtm_t->nopen > 95 )
	{
	  pVtm_t->temp = (S32)pVtm_t->temp * pVtm_t->nopen;
	  pVtm_t->a = frac1mul( 10923, pVtm_t->temp );
	}
	else
	{
	  pVtm_t->temp = frac1mul( 10923, pVtm_t->temp );
	  pVtm_t->a = (S32)pVtm_t->temp * pVtm_t->nopen;
	}
#else
	if ( pVtm_t->nopen > (95>>2) )
	{
	  pVtm_t->temp = (S32)pVtm_t->temp * (pVtm_t->nopen<<2);
	  pVtm_t->a = frac1mul( 10923, pVtm_t->temp );
	}
	else
	{
	  pVtm_t->temp = frac1mul( 10923, pVtm_t->temp );
	  pVtm_t->a = (S32)pVtm_t->temp * (pVtm_t->nopen<<2);
	}
#endif

	/**************************************************************/
	/*  Set coeficients of variable cascade resonators.           */
	/**************************************************************/
#ifdef NEW_VTM
    d2pole_pf( pVtm_t,&pVtm_t->rnpb, &pVtm_t->rnpc, FNPinHZ, 120, 0 );
#endif
	pVtm_t->R3ca = d2pole_cf123( pVtm_t,pKsd_t,&pVtm_t->r3cb, &pVtm_t->r3cc, F3inHZ, B3inHZ, pVtm_t->r3cg );
	pVtm_t->R2ca = d2pole_cf123( pVtm_t,pKsd_t,&pVtm_t->r2cb, &pVtm_t->r2cc, F2inHZ, B2inHZ, pVtm_t->r2cg );
	pVtm_t->R1ca = d2pole_cf123( pVtm_t,pKsd_t,&pVtm_t->r1cb, &pVtm_t->r1cc, F1inHZ, B1inHZ, pVtm_t->r1cg );

	/**************************************************************/
	/*  Scale up R1 gain here.                                    */
	/**************************************************************/

	if ( pVtm_t->R1ca > 16383 )
	  pVtm_t->R1ca = 16383;

	pVtm_t->R1ca = pVtm_t->R1ca << 1;
#ifdef COMPRESSION
	// tek 29oct98 if this is a silence phoneme, cut the gain back 
	// to make sure we really end up with silence. 
	if (variabpars[OUT_PH] == 0)
	{
		pVtm_t->R3ca = pVtm_t->R3ca >> 1;
		pVtm_t->R2ca = pVtm_t->R2ca >> 1;
		pVtm_t->R1ca = pVtm_t->R1ca >> 1;
	}
#endif //COMPRESSION

	/**************************************************************/
	/*  Future upgrade ?                                          */
	/*  Set pitch-synchronous changes to F1.                      */
	/**************************************************************/

#if     F1_B1_UPGRADE

	f1_b1_up();
#endif

#ifndef NEW_VTM
	/**************************************************************/
	/*  Set coeficients of nasal zero antiresonator by table      */
	/*  lookup.                                                   */
	/**************************************************************/
	pVtm_t->temp =FZinHZ;

	pVtm_t->temp = ( FZinHZ >> 3 ) - 31;

	if ( pVtm_t->temp > 34 )
	  pVtm_t->temp = 34;

	pVtm_t->rnza = azero_tab[pVtm_t->temp];
	pVtm_t->rnzb = bzero_tab[pVtm_t->temp];
	pVtm_t->rnzc = czero_tab[pVtm_t->temp];
      } 
#else
	  //temporary until I implement new nasal control--just for test*/
	  
	  	setzeroabc( FZinHZ, 120, 100, &pVtm_t->rnza, &pVtm_t->rnzb, &pVtm_t->rnzc);
		}	
#endif /*NEW_VTM*/
		

#ifndef LOWCOMPUTE
		
      /****************************************************************/
      /*  Downsampling low-pass filter.                               */
      /*  Decimate the glottal pulse from a 40 KHz rate to 10 KHz.    */
      /*  The variable 'rlpd1' is the output of downsampling low-pass */
      /*  filter and is copied back to the variable 'voice'. 'nper'   */
      /*  is the 40 KHz sample counter.                               */
      /****************************************************************/

      two_pole_filter( voice, pVtm_t->rlpd1, pVtm_t->rlpd2, pVtm_t->rlpa, pVtm_t->rlpb, pVtm_t->rlpc );

      voice = pVtm_t->rlpd1;

      pVtm_t->nper++;
    }
#else
	
	voice=voice<<1; //eab very crude gain adjust for testing 10/12/98
    pVtm_t->rlpd1 = voice;	// for getmax
	pVtm_t->nper++;
	
#endif

    /******************************************************************/
    /*  Tilt spectrum down by TILTDB dB at 3 kHz,                     */
    /*  use 1-pole iir filter.                                        */
    /******************************************************************/
#else	//ACI_LICENSE

		doit();
#endif

    
#ifdef OLD_TILT
	voice = frac1mul( pVtm_t->one_minus_decay, voice )
		  + frac1mul( pVtm_t->decay, pVtm_t->vlast );
	pVtm_t->vlast = voice;
#else
	
/*    Tilt spectrum of voicing source down by soft low-pass filtering, amount
 *    of tilt determined by TL which determines additional dB down at 3 kHz */

   
two_pole_filter( voice, pVtm_t->rtd1, pVtm_t->rtd2, pVtm_t->rtca, pVtm_t->rtcb, pVtm_t->rtcc );
voice=pVtm_t->rtd1;
   // pVtm_t->iwave[ns] = voice ;
#endif
    /******************************************************************/
    /*  Add breathiness to voicing. Increase noise if Aspiration.     */
    /******************************************************************/
	/* new pitch sync breathiness */

    
#ifdef NEW_VTM
	/* eab 4/14/98 glotnoise nissing clear to zero to reset*/
	 if(glotnoise > 300)
		 glotnoise -= 300;
	else if(glotnoise > 0)/* eab 4/16/98 for debug kater can be just else*/
		glotnoise = 0;
	noiseac = frac1mul( (glotnoise ), noise  );
#ifdef HSFIX_WIDE
	voice = SAT16( (S32)voice + noiseac );
#else
	voice += noiseac;
#endif
#else
	voice += frac1mul( pVtm_t->aturb1, noise );
#endif
#ifdef HSFIX_WIDE
    voice = SAT16( frac4mul( pVtm_t->avlind, voice ) );
    voice = SAT16( (S32)voice + frac1mul( APlin, noise ) );
    temp1 = pVtm_t->rnzc * (S32)pVtm_t->rnzd2 + pVtm_t->rnzb * (S32)pVtm_t->rnzd1 + pVtm_t->rnza * (S32)voice;
    pVtm_t->rnzd2 = pVtm_t->rnzd1; pVtm_t->rnzd1 = voice;
    rnzout = temp1 >> 12;
#else
    voice = frac4mul( pVtm_t->avlind, voice );
    voice += frac1mul( APlin, noise );
    two_zero_filter( voice, rnzout, pVtm_t->rnzd1, pVtm_t->rnzd2, pVtm_t->rnza, pVtm_t->rnzb, pVtm_t->rnzc );
#endif

    /******************************************************************/
    /*  Nasal Resonator of Cascade Vocal Tract                        */
    /*  output is rnpd1.                                              */
    /******************************************************************/

    NARROW_OR_WIDE( rnzout, pVtm_t->rnpd1, pVtm_t->rnpd2, pVtm_t->rnpa, pVtm_t->rnpb, pVtm_t->rnpc );


#ifdef LOWER_YET
		pVtm_t->r4cd1= pVtm_t->rnpd1>>3;
#else
    /******************************************************************/
    /*  Fifth Formant                                                 */
    /*  output is r5cd1.                                              */
    /******************************************************************/

    if ( pKsd_t->uiSampleRate > 9500 )
    {
      CASCADE_FILTER( pVtm_t->rnpd1, pVtm_t->r5cd1, pVtm_t->r5cd2, pVtm_t->R5ca, pVtm_t->R5cb, pVtm_t->R5cc );
    }
    else
    {
#ifdef CLASSIC
      temp1 = ( pVtm_t->R5ca * (S32)pVtm_t->rnpd1 ) >> 13;
      pVtm_t->r5cd1 = SAT16( temp1 );
#else
      pVtm_t->r5cd1 = frac4mul( pVtm_t->R5ca, pVtm_t->rnpd1 ) >> 1;
#endif
    }

    /******************************************************************/
    /*  Fourth Formant                                                */
    /*  output is r4cd1.                                              */
    /******************************************************************/

    CASCADE_FILTER( pVtm_t->r5cd1, pVtm_t->r4cd1, pVtm_t->r4cd2, pVtm_t->R4ca, pVtm_t->R4cb, pVtm_t->R4cc );


#endif
    /******************************************************************/
    /*  Third Formant                                                 */
    /*  output is r3cd1.                                              */
    /******************************************************************/

    CASCADE_FILTER( pVtm_t->r4cd1, pVtm_t->r3cd1, pVtm_t->r3cd2, pVtm_t->R3ca, pVtm_t->r3cb, pVtm_t->r3cc );


    /******************************************************************/
    /*  Second Formant                                                */
    /*  output is r2cd1.                                              */
    /******************************************************************/

    CASCADE_FILTER( pVtm_t->r3cd1, pVtm_t->r2cd1, pVtm_t->r2cd2, pVtm_t->R2ca, pVtm_t->r2cb, pVtm_t->r2cc );

    /******************************************************************/
    /*  First Formant of Cascade Vocal Tract                          */
    /*  output is r1cd1.                                              */
    /******************************************************************/

    CASCADE_FILTER( pVtm_t->r2cd1, pVtm_t->r1cd1, pVtm_t->r1cd2, pVtm_t->R1ca, pVtm_t->r1cb, pVtm_t->r1cc );
    out = pVtm_t->r1cd1;

    /******************************************************************/
    /******************************************************************/
    /*                                                                */
    /*  PARALLEL VOCAL TRACT                                          */
    /*                                                                */
    /*  Excited by frication noise source. Uses formant frequencies   */
    /*  f6p, f5p, f4p, F3inHz, F2inHz and bypass path, outputs added  */
    /*  with alternating sign to prevent overflow.                    */
    /*                                                                */
    /******************************************************************/
    /******************************************************************/

    /******************************************************************/
    /*  Sixth Formant of Parallel Vocal Tract                         */
    /******************************************************************/

#ifdef CLASSIC
    NARROW_OR_WIDE( noise, pVtm_t->r6pd1, pVtm_t->r6pd2, r6pa, pVtm_t->r6pb, pVtm_t->r6pc );
#else
    NARROW_OR_WIDE( noise, pVtm_t->r6pd1, pVtm_t->r6pd2, r6pa,r6pb, r6pc );
#endif

    out = pVtm_t->r6pd1 - out;
#ifndef LOWEST
    /******************************************************************/
    /*  Fifth Formant of Parallel Vocal Tract                         */
    /*  Fifth parallel formant effectively out of circuit if the      */
    /*  sample rate is low enough.                                    */
    /******************************************************************/

    if ( pKsd_t->uiSampleRate > 9600 )
    {
      NARROW_OR_WIDE( noise, pVtm_t->r5pd1, pVtm_t->r5pd2, r5pa, pVtm_t->R5pb, pVtm_t->r5pc );
    }
    else
    {
      pVtm_t->r5pd1 = 0;
    }

    out = pVtm_t->r5pd1 - out;

    /******************************************************************/
    /*  Fourth Formant of Parallel Vocal Tract                        */
    /******************************************************************/

    NARROW_OR_WIDE( noise, pVtm_t->r4pd1, pVtm_t->r4pd2, r4pa, pVtm_t->R4pb, pVtm_t->r4pc );

    out = pVtm_t->r4pd1 - out;
#endif
    /******************************************************************/
    /*  Third Formant of Parallel Vocal Tract                         */
    /******************************************************************/

    NARROW_OR_WIDE( noise, pVtm_t->r3pd1, pVtm_t->r3pd2, r3pa, r3pb, r3pc );

    out = pVtm_t->r3pd1 - out;

    /******************************************************************/
    /*  Second Formant of Parallel Vocal Tract                        */
    /******************************************************************/

    NARROW_OR_WIDE( noise, pVtm_t->r2pd1, pVtm_t->r2pd2, r2pa, r2pb, r2pc );

    out = pVtm_t->r2pd1 - out;

    about = frac1mul( ABlin, noise );  /*  Output of bypass path      */

    out = about - out;

    /******************************************************************/
    /*  Bring the signal level up near +/-32767.                      */
    /*  If the sample rate is 8000 Hz. then the peak signal level is  */
    /*  approximately 8000. This is because of the parameters in file */
    /*  phvdef.c for a sample rate of 8000 Hz.                        */
    /*                                                                */
    /*  Very occasionaly a large impulse will be generated. Clip it.  */
    /*  This allows running the volume level much higher.             */
    /******************************************************************/


/* EAB BATS #491 && 554 1/28/98 The statement that the 8K was tuned to +-8000 was 
probably correct but it wasn't supose to be tuned to those levels it was also
suppose to be +-32767- when the vdef got retuned to hotter levels then the compressor
was clipping too much which when fed into a mu-law compressor further degraded the signal
causing it to sound bad. The follwoing code is a simple compressor to raise the average signal level
by 3 db by simply limiting peak excursions whwen they occur */
#ifdef COMPRESSION
	// tek 29oct98 do a simple bit of compression. 
	// This algorithm uses a look-up table to quickly 
	// find the maximum gain for a sample (to avoid having to 
	// do a calculation for each).
	{
		S16 sabs = out;
		S16 stGain;

		// get absolute value..
		if (sabs<0)
			sabs = -sabs;

		pVtm_t->sGain += CompGainIncrement;


		// get the gain from the lookup table
		// shift by 9 gives us six bits of index,
		// because the sign bit is always 0.
		stGain = CompGainTable[(sabs)>>9];
		if (stGain<pVtm_t->sGain)
		{
			// reduce gain
			pVtm_t->sGain = stGain;
		}
		// scale the sample
		// this is probably frac4mul.. at any rate, it's 
		// Q0*Q12
		sabs = (S16)(((S32)sabs * (S32)pVtm_t->sGain)>>12);
		// put it back, with the correct sign
		if (out<0)
		{
	    pVtm_t->iwave[ns] = -sabs;
		}
		else
		{
	    pVtm_t->iwave[ns] = sabs;
		}
	}
#elif defined(CLASSIC)
	/* classic fix: fade the output to zero over ~0.1 s in silence (no voicing, silence
	   phoneme) so a frame boundary can't leave a step, then a peak limiter in place of the
	   hard clip: above full scale the gain drops just enough and recovers slowly, below full
	   scale the output is the same as the old "clip to +-16383, times 2". */
	if ( pVtm_t->avlind == 0 && (variabpars[OUT_PH] & 0xff) == 0 )
	{
		pVtm_t->fade += 4;
		if ( pVtm_t->fade >= 4096 )
			pVtm_t->fade = 4096;
		out = ( out * (4096 - pVtm_t->fade) ) >> 12;
	}
	else
		pVtm_t->fade = 0;
#ifdef LANG_OUT_GAIN
	/* other languages: their ROM tables are quieter than the US ones; bring the level up (Q12) */
	out = (S32)(((long long)out * LANG_OUT_GAIN) >> 12);
#endif
	{
		S32 mag, g;
		if ( out > 0x3ffff )  out = 0x3ffff;
		if ( out < -0x3ffff ) out = -0x3ffff;
		out += out;
		mag = out < 0 ? -out : out;
		g = vtm_limiter_gain + 2;
		if ( g > 4096 ) g = 4096;
		if ( mag > 0x7ffe )
		{
			S32 q = (S32)( 0x7ffe000UL / (U32)mag );
			if ( q < g ) g = q;
		}
		vtm_limiter_gain = g;
		out = ( out * g ) >> 12;
		pVtm_t->iwave[ns] = SAT16( out );
	}
#else //COMPRESSION
    if ( out > 16383 )
		out = 16383;
     else if ( out < -16384 )
	  out = -16384;
    pVtm_t->iwave[ns] = out << 1;
#endif //COMPRESSION

	// tek 28oct98 move all the tuning pickups here, so that we can turn them on/off
	// with just one if statement
	if (pVtm_t->bDoTuning)
	{
		BOOL bOverloaded = FALSE;
		DWORD dwPhoneme = variabpars[OUT_PH];

		// keep track of the phonemes..
		if (dwPhoneme != pVtm_t->vtdTuneResults.dwThisPhoneme)
		{
			pVtm_t->vtdTuneResults.dwLastPhoneme = pVtm_t->vtdTuneResults.dwThisPhoneme;
			pVtm_t->vtdTuneResults.dwThisPhoneme = dwPhoneme;
		}

		getmax(pVtm_t->rlpd1,&pVtm_t->vtdTuneResults.purevmax);
		getmax(pVtm_t->rnzd1,&pVtm_t->vtdTuneResults.rnzmax);
		getmax(pVtm_t->rnpd1,&pVtm_t->vtdTuneResults.rnpmax);
		getmax(pVtm_t->r5cd1,&pVtm_t->vtdTuneResults.c5max);
		getmax(pVtm_t->r4cd1,&pVtm_t->vtdTuneResults.c4max);
		getmax(pVtm_t->r3cd1,&pVtm_t->vtdTuneResults.c3max);
		getmax(pVtm_t->r2cd1,&pVtm_t->vtdTuneResults.c2max);
		getmax(pVtm_t->r1cd1,&pVtm_t->vtdTuneResults.c1max);
		getmax(pVtm_t->r2pd1,&pVtm_t->vtdTuneResults.r2pd1);
		getmax(pVtm_t->r3pd1,&pVtm_t->vtdTuneResults.r3pd1);
		getmax(pVtm_t->r4pd1,&pVtm_t->vtdTuneResults.r4pd1);
		getmax(pVtm_t->r5pd1,&pVtm_t->vtdTuneResults.r5pd1);

		if (  (pVtm_t->vtdTuneResults.purevmax > MAX_TRIGGER)
			||(pVtm_t->vtdTuneResults.rnzmax > MAX_TRIGGER)
			||(pVtm_t->vtdTuneResults.rnpmax > MAX_TRIGGER)
			||(pVtm_t->vtdTuneResults.c5max > MAX_TRIGGER)
			||(pVtm_t->vtdTuneResults.c4max > MAX_TRIGGER)
			||(pVtm_t->vtdTuneResults.c3max > MAX_TRIGGER)
			||(pVtm_t->vtdTuneResults.c2max > MAX_TRIGGER)
			||(pVtm_t->vtdTuneResults.c1max > MAX_TRIGGER)
			)
		{
			bOverloaded=TRUE;
		}

		
		if (bOverloaded)
		{
			// stop tracing
			pVtm_t->bDoTuning = FALSE;
			pVtm_t->vtdTuneResults.bDidOverload = TRUE;
			pVtm_t->vtdTuneResults.r1cd2 = pVtm_t->r1cd2;
			pVtm_t->vtdTuneResults.r2cd2 = pVtm_t->r2cd2;
			pVtm_t->vtdTuneResults.r3cd2 = pVtm_t->r3cd2;
			pVtm_t->vtdTuneResults.r4cd2 = pVtm_t->r4cd2;
			pVtm_t->vtdTuneResults.r5cd2 = pVtm_t->r5cd2;
			pVtm_t->vtdTuneResults.rnpd2 = pVtm_t->rnpd2;
			pVtm_t->vtdTuneResults.rnzd2 = pVtm_t->rnzd2;
			pVtm_t->vtdTuneResults.rlpd2 = pVtm_t->rlpd2;
		}
	}

	

  }
  return;
}

/**********************************************************************/
/**********************************************************************/
/*  Function: read_speaker_definition                                 */
/*  Read a 22 words speaker definition packet.                        */
/**********************************************************************/
/**********************************************************************/

void read_speaker_definition(LPTTS_HANDLE_T phTTS) 
{
  S16 *spdeftochip;
  S16 f4c;       /*  Frequency of fixed cascade 4th formant *//* MVP : Moved from vtm.h*/
  S16 b4c;       /*  Bandwidth of fixed cascade 4th formant *//* MVP : Moved from vtm.h*/
  S16 f5c;       /*  Frequency of fixed cascade 5th formant *//* MVP : Moved from vtm.h*/
  S16 b5c;       /*  Bandwidth of fixed cascade 5th formant *//* MVP : Moved from vtm.h*/
  S16 f4p;       /*  Frequency of fixed parallel 4th formant*//* MVP : Moved from vtm.h*/
  S16 b4p;       /*  Bandwidth of fixed parallel 4th formant*/
  S16 f5p;       /*  Frequency of fixed parallel 5th formant            */
  S16 b5p;       /*  Bandwidth of fixed parallel 5th formant            */
  S16 fnp;       /*  Frequency of fixed nasal formant                   */
  S16 bnp;       /*  Bandwidth of fixed nasal formant                   */
  S16 flp;       /*  Frequency of fixed glottal decimating filter       */
  S16 blp;       /*  Bandwidth of fixed glottal decimating filter       */
  S16 rlpg;      /*  Gain of down-sampling low-pass resonator           */
  S16 avg;       /*  Gain factor for voicing                            */
  S16 apg;       /*  Gain factor for aspiration                         */
  S16 afg;       /*  Gain factor for frication                          */
  S16 rnpg;      /*  Gain factor for nasal pole resonator               */
  S16 a5gain;    /*  Gain in dB for the 5th cascade resonator.          */
  S16 a4gain;    /*  Gain in dB for the 4th cascade resonator.          */
  S16 a3gain;    /*  Gain in dB for the 3rd cascade resonator.          */
  S16 a2gain;    /*  Gain in dB for the 2nd cascade resonator.          */
  S16 a1gain;    /*  Gain in dB for the 1st cascade resonator.          */

  PVTM_T pVtm_t = phTTS->pVTMThreadData;

    /********************************************************************/
  /*  Zero Vocal-Tract-Model parameters.                              */
  /********************************************************************/
	pVtm_t->ldspdef=1;	 /* flag that we loaded a speaker def eab 10/96*/
#ifdef CLASSIC
	pVtm_t->fade = 0;
#endif
	pVtm_t->r2pd1 = 0;    /*  Last output sample from parallel 2nd formant        */
	pVtm_t->r2pd2 = 0;    /*  Second-previous output sample                       */

	pVtm_t->r3pd1 = 0;    /*  Last output sample from parallel 3rd formant        */
	pVtm_t->r3pd2 = 0;    /*  Second-previous output sample                       */

	pVtm_t->r4pd1 = 0;    /*  Last output sample from parallel 4th formant        */
	pVtm_t->r4pd2 = 0;    /*  Second-previous output sample                       */
	
	pVtm_t->r5pd1 = 0;    /*  Last output sample from parallel 5th formant        */
	pVtm_t->r5pd2 = 0;    /*  Second-previous output sample                       */

	pVtm_t->r6pd1 = 0;    /*  Last output sample from parallel 6th formant        */
	pVtm_t->r6pd2 = 0;    /*  Second-previous output sample                       */

	pVtm_t->r1cd1 = 0;    /*  Last output sample from cascade 1st formant         */
	pVtm_t->r1cd2 = 0;    /*  Second-previous output sample                       */

	pVtm_t->r2cd1 = 0;    /*  Last output sample from cascade 2nd formant         */
	pVtm_t->r2cd2 = 0;    /*  Second-previous output sample                       */

	pVtm_t->r3cd1 = 0;    /*  Last output sample from cascade 3rd formant         */
	pVtm_t->r3cd2 = 0;    /*  Second-previous output sample                       */

	pVtm_t->r4cd1 = 0;    /*  Last output sample from cascade 4th formant         */
	pVtm_t->r4cd2 = 0;    /*  Second-previous output sample                       */

	pVtm_t->r5cd1 = 0;    /*  Last output sample from cascade 5th formant         */
	pVtm_t->r5cd2 = 0;    /*  Second-previous output sample                       */

	pVtm_t->rnpd1 = 0;    /*  Last output sample from cascade nasal pole          */
	pVtm_t->rnpd2 = 0;    /*  Second-previous output sample                       */

	pVtm_t->rnzd1 = 0;    /*  Last output sample from cascade nasal zero          */
	pVtm_t->rnzd2 = 0;    /*  Second-previous output sample                       */

	pVtm_t->rlpd1 = 0;    /*  Last output sample from low-pass filter             */
	pVtm_t->rlpd2 = 0;    /*  Second-previous output sample                       */

	pVtm_t->ablas1 = 0;   /*  Last output sample from nasal anti-resonator        */
	pVtm_t->ablas2 = 0;   /*  Second-previous output sample                       */

	pVtm_t->vlast = 0;    /*  Last output sample of the tilt filter.              */

	/* Second sample of the tilt filter. 
	   10/96 eab this filter parameter needs to be zeroed also */
	pVtm_t->one_minus_decay = 0;

	pVtm_t->avlind = 0;		// tek 08oct96
	pVtm_t->voice0 = 0;		// tek 08oct96

  pVtm_t->vtdTuneResults.purevmax = 0;    /*maximum value within filter of casade rnz*/
  pVtm_t->vtdTuneResults.rnzmax = 0;       /* maximum value within filter of casade rnz */
  pVtm_t->vtdTuneResults.rnpmax = 0;       /* maximum value within filter of casade rnp */
  pVtm_t->vtdTuneResults.c4max = 0;        /* maximum value within filter of casade 4 */
  pVtm_t->vtdTuneResults.c3max = 0;        /* maximum value within filter of casade 3 */
  pVtm_t->vtdTuneResults.c2max = 0;        /* maximum value within filter of casade 3 */
  pVtm_t->vtdTuneResults.c1max = 0;        /* maximum value within filter of casade 3 */


  spdeftochip = &(pVtm_t->parambuff[1]);
#ifdef HSKLATT
  {   /* head-size factor against the voice's own head size (Paul Betty Harry Frank Dennis Kit Ursula Rita Wendy Val) */
    static const short hk_own[10] = { 100, 100, 115, 90, 105, 80, 95, 95, 100, 100 };
    int sp_ = ((SP_CHIP *)spdeftochip)->speaker, fn_ = ((SP_CHIP *)spdeftochip)->fnscale;
    if ( sp_ < 0 || sp_ > 9 ) sp_ = 0;
    hk_ratio = fn_ > 0 ? (double) fn_ / ( ( 200 - hk_own[sp_] ) * 41 ) : 1.0;
  }
#endif

  /********************************************************************/
  /*  Constants used in random number generation.                     */
  /********************************************************************/
  /*
  ranmul = 20077;
  ranadd = 12345;
  */
#ifdef CLASSIC
  ranmul = 20077;
  ranadd = 12345;
#endif
  /********************************************************************/
  /*  Constants used to filter the noise.                             */
  /********************************************************************/

  switch( pVtm_t->uiSampleRateChange )
  {
  case SAMPLE_RATE_INCREASE:

    pVtm_t->noiseb = -2913;
    /*noisec = 1499; */
#ifdef CLASSIC
    noisec = 1499;
#endif
    break;

  case SAMPLE_RATE_DECREASE:

    pVtm_t->noiseb = -1873;
    /*noisec = 1499;*/
#ifdef CLASSIC
    noisec = 1499;
#endif
    break;

  case NO_SAMPLE_RATE_CHANGE:

    pVtm_t->noiseb = -2913;
    /*noisec = 1499;*/
#ifdef CLASSIC
    noisec = 1499;
#endif
    break;

  default:

    break;
  }

  /********************************************************************/
  /*  Parallel 6th formant                                            */
  /*  Resonator constant "r6pa" is set elsewhere from A6inDB.         */
  /********************************************************************/

  /*pVtm_t->r6pb = -5702;*/     /* MVP : moved as a local constant */
#ifdef CLASSIC
  pVtm_t->r6pb = -5702;
  pVtm_t->r6pc = -1995;
#endif
  /*r6pc = -1995;                */     /* MVP : moved as a local constant */

  /********************************************************************/
  /*  Coefficients for fixed nasal formant.                           */
  /*  Gain parameter "rnpa" is set below by speaker definition        */
  /*  parameter "rnpg". Note possible future change, this could vary  */
  /*  from speaker to speaker.                                        */
  /********************************************************************/

  fnp = 290;

  bnp = 70;
  d2pole_pf( pVtm_t,&pVtm_t->rnpb, &pVtm_t->rnpc, fnp, bnp, 0 );

  /********************************************************************/
  /*  Coefficients for fixed downsampling low-pass filter             */
  /********************************************************************/

  switch( pVtm_t->uiSampleRateChange )
  {
  case SAMPLE_RATE_INCREASE:

    flp = 948;
    blp = 615;
    rlpg = 2400;
    break;

  case SAMPLE_RATE_DECREASE:

    flp = 698;
    blp = 453;
    rlpg = 2400;
    break;

  case NO_SAMPLE_RATE_CHANGE:

    flp = 860;
    blp = 558;
    rlpg = 2400;
    break;

  default:

    break;
  }

  pVtm_t->rlpa = d2pole_pf( pVtm_t,&pVtm_t->rlpb, &pVtm_t->rlpc, flp, blp, rlpg );

  /********************************************************************/
  /*  Begin set coeficients of speaker-def controlled resonators.     */
  /*  Cascade fourth formant                                          */
  /********************************************************************/

  f4c = ((SP_CHIP *)spdeftochip)->r4cb;   /*  1                       */
  b4c = ((SP_CHIP *)spdeftochip)->r4cc;   /*  2                       */

  d2pole_cf45( pVtm_t,&pVtm_t->R4cb, &pVtm_t->R4cc, f4c, b4c, 0 );

  /********************************************************************/
  /*  Cascade fifth formant                                           */
  /********************************************************************/

  f5c = ((SP_CHIP *)spdeftochip)->r5cb;   /*  3                       */
  b5c = ((SP_CHIP *)spdeftochip)->r5cc;   /*  4                       */
#ifdef HSFIX_WIDE
  /* F4/F5 zap as in the DTC-03 app: besides the zap above 4500 (in 10 kHz units), F5 is also switched
     off above 4300 when it is within 500 Hz of F4, since the two together peak near 5 kHz (the head-size
     whistle). No standard voice reaches it. */
  {
    S32 f4u = f4c, f5u = f5c;
    if ( pVtm_t->uiSampleRateChange == SAMPLE_RATE_INCREASE )
    { f4u = frac1mul( pVtm_t->inv_rate_scale, f4u ); f5u = frac1mul( pVtm_t->inv_rate_scale, f5u ); }
    else if ( pVtm_t->uiSampleRateChange == SAMPLE_RATE_DECREASE )
    { f4u = frac1mul( pVtm_t->inv_rate_scale, f4u ) << 1; f5u = frac1mul( pVtm_t->inv_rate_scale, f5u ) << 1; }
    S32 lim = ( pVtm_t->uiSampleRateChange == NO_SAMPLE_RATE_CHANGE ) ? 4701 : 4500;   /* zap limit, as in d2pole_cf45 */
    if ( f5u > 4300 && f5u < lim && f4u < lim && f5u - f4u < 500 )
      f5c = 6000;   /* above the zap limit at any rate */
  }
#endif

  d2pole_cf45(pVtm_t,&pVtm_t->R5cb, &pVtm_t->R5cc, f5c, b5c, 0 );

  /********************************************************************/
  /*  Parallel fourth formant                                         */
  /********************************************************************/

  f4p = ((SP_CHIP *)spdeftochip)->r4pb;   /*  5                       */
  b4p = 400;

  d2pole_pf( pVtm_t,&pVtm_t->R4pb, &pVtm_t->r4pc, f4p, b4p, 0 );

  /********************************************************************/
  /*  Parallel fifth formant                                          */
  /********************************************************************/

  f5p = ((SP_CHIP *)spdeftochip)->r5pb;    /*  6                      */
  b5p = 500;

  d2pole_pf( pVtm_t,&pVtm_t->R5pb, &pVtm_t->r5pc, f5p, b5p, 0 );

  /********************************************************************/
  /*  End of set coeficients of speaker definition controlled         */
  /*  resonators.                                                     */
  /********************************************************************/

  /********************************************************************/
  /*  The following parameter deleted 12-JUL-85                       */
  /*  TLToff = ((SP_CHIP *)spdeftochip)->tltoff;      7               */
  /********************************************************************/

  /********************************************************************/
  /*  Jitter parameter has it's sign flipped from the current value.  */
  /*  t0jitr is a time, so it should be scaled if fs != 10K.          */
  /********************************************************************/

  if ( pVtm_t->t0jitr < 0 )
    pVtm_t->t0jitr = -((SP_CHIP *)spdeftochip)->t0jit;    /*  8               */
  else
    pVtm_t->t0jitr = ((SP_CHIP *)spdeftochip)->t0jit;

  switch( pVtm_t->uiSampleRateChange )
  {
  case SAMPLE_RATE_INCREASE:

    pVtm_t->t0jitr = frac1mul( pVtm_t->rate_scale, pVtm_t->t0jitr ) << 1;
    break;

  case SAMPLE_RATE_DECREASE:

    pVtm_t->t0jitr = frac1mul( pVtm_t->rate_scale, pVtm_t->t0jitr );
    break;

  case NO_SAMPLE_RATE_CHANGE:

    break;

  default:

    break;
  }

  /********************************************************************/
  /*  Gains of cascade resonators (used to keep signal in high order  */
  /*  bits).                                                          */
  /********************************************************************/

  a5gain = ((SP_CHIP *)spdeftochip)->r5ca;    /*  9                   */
  pVtm_t->R5ca = amptable[a5gain];
  a4gain = ((SP_CHIP *)spdeftochip)->r4ca;    /*  10                  */
  pVtm_t->R4ca = amptable[a4gain];
  a3gain = ((SP_CHIP *)spdeftochip)->r3ca;    /*  11                  */
  pVtm_t->r3cg = amptable[a3gain];
  a2gain = ((SP_CHIP *)spdeftochip)->r2ca;    /*  12                  */
  pVtm_t->r2cg = amptable[a2gain];
  a1gain = ((SP_CHIP *)spdeftochip)->r1ca;    /*  13                  */
  pVtm_t->r1cg = amptable[a1gain];
#ifdef HSFIX_WIDE
  /* Head size, smooth like Eloquence: each voice keeps the loudness it has at its own head size over the whole
     range 65-145 (measured per voice at every head size, in tenths of a dB); the cascade input gain
     is scaled by that amount, the rest going on the second resonator if it would pass full scale. At the voice's
     own head size the table is 0, so standard voices are untouched. */
  {
    static const short hs_curve[10][81] = HSCURVE;
    int fn_ = ((SP_CHIP *)spdeftochip)->fnscale, sp_ = ((SP_CHIP *)spdeftochip)->speaker;
    if ( fn_ > 0 )
    {
      int hs_ = 200 - ( fn_ + 20 ) / 41, c10;	/* head size (whole steps; every one has its own entry) */
      if ( sp_ < 0 || sp_ > 9 ) sp_ = 0;
      if ( hs_ < 65 ) hs_ = 65; if ( hs_ > 145 ) hs_ = 145;
      c10 = hs_curve[sp_][hs_ - 65];
      if ( c10 != 0 )
      {
        double g_ = pow ( 10.0, -c10 / 200.0 ), v_ = pVtm_t->r1cg * g_;
        if ( v_ > 32767.0 ) { double r_ = v_ / 32767.0; v_ = 32767.0; pVtm_t->r2cg = (S16) ( pVtm_t->r2cg * r_ > 32767.0 ? 32767.0 : pVtm_t->r2cg * r_ ); }
        pVtm_t->r1cg = (S16) ( v_ + 0.5 );
      }
    }
  }
#endif

  /********************************************************************/
  /*  Constants that determine the duration of the open phase of the  */
  /*  glottal period.                                                 */
  /********************************************************************/

  pVtm_t->k1 = ((SP_CHIP *)spdeftochip)->nopen1;      /* 14                   */
  pVtm_t->k2 = ((SP_CHIP *)spdeftochip)->nopen2;      /* 15                   */

  /********************************************************************/
  /*  Breathiness coefficient.                                        */
  /********************************************************************/

  pVtm_t->Aturb = ((SP_CHIP *)spdeftochip)->aturb;    /*  16                  */
  pVtm_t->Aturb = amptable[pVtm_t->Aturb];

  /********************************************************************/
  /*  T0range = ((SP_CHIP *)spdeftochip)->f0scale;  17  (Not used)    */
  /********************************************************************/

  /********************************************************************/
  /*  Scale factor for variable formants F1inHZ, F2inHZ, and F3inHZ.  */
  /********************************************************************/

  pVtm_t->fnscal = ((SP_CHIP *)spdeftochip)->fnscale;     /*  18              */

  /********************************************************************/
  /*  Overall gain of frication source re other sources               */
  /********************************************************************/

  afg = ((SP_CHIP *)spdeftochip)->afgain;     /*  19                  */
  pVtm_t->AFgain = amptable[afg];

  /********************************************************************/
  /*  Gain of the nasal pole resonator of cascade filter section.     */
  /********************************************************************/

  rnpg = ((SP_CHIP *)spdeftochip)->rnpgain;   /*  20                  */
  pVtm_t->rnpa = amptable[rnpg];

  /********************************************************************/
  /*  Overall gain of voicing source relative to other sources        */
  /********************************************************************/

#if defined(CLASSIC) && !defined(DTUSB_LIBGAIN)
  avg = ((SP_CHIP *)spdeftochip)->azgain;       /*  21  classic fix: GV as given */
#else
  avg = ((SP_CHIP *)spdeftochip)->azgain-2;     /*  21                  */
  if (avg<0) avg=0;
#endif
  pVtm_t->avgain = amptable[avg];

  /********************************************************************/
  /*  Overall gain of aspiration source relative to other sources     */
  /********************************************************************/

  apg = ((SP_CHIP *)spdeftochip)->apgain;     /*  22                  */
  pVtm_t->APgain = amptable[apg];

#ifdef CLASSIC
  pVtm_t->osgain = ((SP_CHIP *)spdeftochip)->osgain;
#endif
  phTTS->pKernelShareData->uiCurrentSpeaker = (DWORD)((SP_CHIP *)spdeftochip)->speaker;
#ifdef COMPRESSION
  // set the initial gain fairly low, it will quickly set itself.
  pVtm_t->sGain = CompGainTable[COMPRESSION_GAIN_TABLE_SIZE/2];
#endif //COMPRESSION

}

/**********************************************************************/
/**********************************************************************/
/*                                                                    */
/*  Function: InitializeVTM                                           */
/*  Author: Bill Hallahan                                             */
/*  Date: September 27, 1993                                          */
/*                                                                    */
/*  Vocal Tract Model Initialization                                  */
/*                                                                    */
/**********************************************************************/
/**********************************************************************/

void InitializeVTM(LPTTS_HANDLE_T phTTS)
{
	PVTM_T pVtm_t =phTTS->pVTMThreadData;

  /********************************************************************/
  /*  Zero Vocal-Tract-Model parameters.                              */
  /********************************************************************/

	pVtm_t->r2pd1 = 0;    /*  Last output sample from parallel 2nd formant        */
	pVtm_t->r2pd2 = 0;    /*  Second-previous output sample                       */

	pVtm_t->r3pd1 = 0;    /*  Last output sample from parallel 3rd formant        */
	pVtm_t->r3pd2 = 0;    /*  Second-previous output sample                       */

	pVtm_t->r4pd1 = 0;    /*  Last output sample from parallel 4th formant        */
	pVtm_t->r4pd2 = 0;    /*  Second-previous output sample                       */
	
	pVtm_t->r5pd1 = 0;    /*  Last output sample from parallel 5th formant        */
	pVtm_t->r5pd2 = 0;    /*  Second-previous output sample                       */

	pVtm_t->r6pd1 = 0;    /*  Last output sample from parallel 6th formant        */
	pVtm_t->r6pd2 = 0;    /*  Second-previous output sample                       */

	pVtm_t->r1cd1 = 0;    /*  Last output sample from cascade 1st formant         */
	pVtm_t->r1cd2 = 0;    /*  Second-previous output sample                       */

	pVtm_t->r2cd1 = 0;    /*  Last output sample from cascade 2nd formant         */
	pVtm_t->r2cd2 = 0;    /*  Second-previous output sample                       */

	pVtm_t->r3cd1 = 0;    /*  Last output sample from cascade 3rd formant         */
	pVtm_t->r3cd2 = 0;    /*  Second-previous output sample                       */

	pVtm_t->r4cd1 = 0;    /*  Last output sample from cascade 4th formant         */
	pVtm_t->r4cd2 = 0;    /*  Second-previous output sample                       */

	pVtm_t->r5cd1 = 0;    /*  Last output sample from cascade 5th formant         */
	pVtm_t->r5cd2 = 0;    /*  Second-previous output sample                       */

	pVtm_t->rnpd1 = 0;    /*  Last output sample from cascade nasal pole          */
	pVtm_t->rnpd2 = 0;    /*  Second-previous output sample                       */

	pVtm_t->rnzd1 = 0;    /*  Last output sample from cascade nasal zero          */
	pVtm_t->rnzd2 = 0;    /*  Second-previous output sample                       */

	pVtm_t->rlpd1 = 0;    /*  Last output sample from low-pass filter             */
	pVtm_t->rlpd2 = 0;    /*  Second-previous output sample                       */

	pVtm_t->ablas1 = 0;   /*  Last output sample from nasal anti-resonator        */
	pVtm_t->ablas2 = 0;   /*  Second-previous output sample                       */

	pVtm_t->vlast = 0;    /*  Last output sample of the tilt filter.              */

	pVtm_t->one_minus_decay = 0;    /* Second sample of the tilt filter.          */
}

/**********************************************************************/
/**********************************************************************/
/*                                                                    */
/*  Function: f1_b1_up()                                              */
/*                                                                    */
/*  PROPOSED NEW CODE FOR DECTALK III                                 */
/*  Set pitch-synchronous changes to F1 (5% increase when glottis     */
/*  open), and B1 (add amount = f1/2 when glottis open).              */
/*                                                                    */
/**********************************************************************/
/**********************************************************************/

/*
f1_b1_up()
{
  delr1b = frac4mul( F1inHZ, F1inHZ ) >> 1;
  r1cc += (F1inHZ);
  r1cb -= (delr1b + (F1inHZ));
}
*/

/**********************************************************************/
/**********************************************************************/
/*                                                                    */
/*  Function: f1_b1_down()                                            */
/*                                                                    */
/*  PROPOSED NEW CODE FOR DECTALK III                                 */
/*  Glottis closes at this sample, reduce F1 and B1.                  */
/*                                                                    */
/**********************************************************************/
/**********************************************************************/

/*
f1_b1_down()
{
  if ( nper == nopen )
{
  r1cc -= (F1inHZ);
  r1cb += (delr1b + (F1inHZ));
}
*/

/**********************************************************************/
/**********************************************************************/
/*  Function to Set the Sample Rate the vocal tract model outputs.    */
/*  Currently this will only accept sample rates of 8000 Hz and       */
/*  11025 Hz.                                                         */
/**********************************************************************/
/**********************************************************************/

/*extern short last_voice;*/     /*MVP MI */


void SetSampleRate( LPTTS_HANDLE_T phTTS, unsigned int uiSampRate )
{
  /********************************************************************/
  /*  Set the global sample rate dependant parameters.                */
  /*  Some day these should be moved into the TTS handle.             */
  /********************************************************************/
  PKSD_T pKsd_t = phTTS->pKernelShareData;
  PVTM_T pVtm_t = phTTS->pVTMThreadData;

  pKsd_t->uiSampleRate = uiSampRate;
  pVtm_t->SampleRate = (double)pKsd_t->uiSampleRate;
   //pVtm_t->SampleRate = 8000; /* for 8khz tune eab 1/15/98 */
  //pKsd_t->uiSampleRate = 8000; 
  pKsd_t->SamplePeriod = 1.0 / pVtm_t->SampleRate;

  /********************************************************************/
  /*  Setup for either 8, 10, or 11.025 kHz.                          */
  /********************************************************************/

  if ( pKsd_t->uiSampleRate == PC_SAMPLE_RATE )
  {
    pVtm_t->bEightKHz = FALSE;

    /******************************************************************/
    /*  Set the vocal tract model to 11 KHz.                          */
    /******************************************************************/

#ifdef RATE10K
    /*  10 kHz build: the vocal tract model runs at its native 10 kHz, as on the hardware (64 samples = 6.4 ms frame). */
    pVtm_t->uiSampleRateChange = NO_SAMPLE_RATE_CHANGE;
    pVtm_t->rate_scale = 16384;
    pVtm_t->inv_rate_scale = 32767;
    pVtm_t->uiNumberOfSamplesPerFrame = 64;
#else
    pVtm_t->uiSampleRateChange = SAMPLE_RATE_INCREASE;
    pVtm_t->rate_scale = 18063;   /*  Equals 1.1 in Q14 format for 11 KHz.    */
    pVtm_t->inv_rate_scale = 29722;    /*  Equals 0.909 in Q15 format.        */
    pVtm_t->uiNumberOfSamplesPerFrame = 71;
#endif
  }
  else
  {
    if ( pKsd_t->uiSampleRate == MULAW_SAMPLE_RATE )
   {
      pVtm_t->bEightKHz = TRUE;

      /****************************************************************/
      /*  Set the vocal tract model to 8 KHz.                         */
      /****************************************************************/

      pVtm_t->uiSampleRateChange = SAMPLE_RATE_DECREASE;
      pVtm_t->rate_scale = 26214;    /*  Equals 0.8 in Q15 format for 8 KHz */
      pVtm_t->inv_rate_scale = 20480;    /*  Equals 1.25 in Q14 format.     */
      pVtm_t->uiNumberOfSamplesPerFrame = 51;
    }
    else
    {
      pVtm_t->uiSampleRateChange = NO_SAMPLE_RATE_CHANGE;
    }
  }

  /********************************************************************/
  /*  Update the speaker definition for the new sample rate.          */
  /********************************************************************/

  pKsd_t->async_voice = pKsd_t->last_voice ;
  pKsd_t->async_change |= ASYNC_voice;

  return;
}

void getmax(S16 value,S16 *maxval)	// KSB - Added for testing of max value
	{
	if (value <0)
		value = -value;

	if (value > *maxval)	*maxval=value;
	return;
}


#ifdef ACI_LICENSE
#ifndef DECVOC

doit()
{
/*insert function from decvoc.c */
}

#endif


 
#endif //ACI_LICENSE

void setzeroabc(int f,int bw,int rnzg, short *sacoef,short *sbcoef,short *sccoef)
{
int acoef;
int bcoef;
int ccoef;

int r;


/*    First compute ordinary resonator coefficients */
/*    Let r  =  exp(-pi bw t) */
/*    To get rid of transcendentals for chip implementation, see above: */

		r = radius_table[bw >> 3];
		

    


/*    Let c  =  -r**2 */

	 ccoef = -frac4mul(r,r);
		

/*    Let b = r * 2*cos(2 pi f t) */
/*    To get rid of transcendentals for chip implementation, see above: */

		 bcoef = frac4mul( r, cosine_table[ f >> 3 ] );

/*    Let a = 1.0 - b - c */

	 acoef = 4096 - bcoef - ccoef;

/* Now convert to antiresonator coefficients (a'=1/a, b'=-b/a, c'=-c/a) */
/* It would be desirable to turn these divides into tables for chip impl. */
	  
	*sacoef = ( (4096*rnzg )/acoef);
	*sbcoef = -((bcoef*rnzg)/acoef);
	*sccoef = -((ccoef*rnzg)/acoef);

	
	
	/*    Debugging printout *
      printf("fz=%3d bw=%3d acoef=%8.5f bcoef=%8.5f ccoef=%8.5f\n",
	  f, bw, *acoef, *bcoef, *ccoef);
*/
}
void setabc(int f,int bw,  short *acoef,short *bcoef,short *ccoef)
{

int r;
double exp(),cos();


/*    First compute ordinary resonator coefficients */
/*    Let r  =  exp(-pi bw t) */
/*    To get rid of transcendentals for chip implementation, see above: */

		r = radius_table[bw >> 3];
		

    


/*    Let c  =  -r**2 */

	 *ccoef = -frac4mul(r,r);
		

/*    Let b = r * 2*cos(2 pi f t) */
/*    To get rid of transcendentals for chip implementation, see above: */

		 *bcoef = frac4mul( r, cosine_table[ f >> 3 ] );

/*    Let a = 1.0 - b - c */

	 *acoef = 4096 - *bcoef -*ccoef;
}

/* moved #endif to here as setzeroabc and setabc are not used by the fvtm */ 
#endif //FP_VTM

