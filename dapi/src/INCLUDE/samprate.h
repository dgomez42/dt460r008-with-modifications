/**********************************************************************/
/*                                                                    */
/*  Include File: samprate.h                                          */
/*                                                                    */
/*  This include file declares the default sample rates for DECtalk.  */
/*                                                                    */
/**********************************************************************/

#ifdef RATE10K
#define  PC_SAMPLE_RATE     10000	/* 10 kHz build: audio device and wave files at the rate the engine runs at */
#else
#define  PC_SAMPLE_RATE     11025
#endif
#define  MULAW_SAMPLE_RATE   8000
