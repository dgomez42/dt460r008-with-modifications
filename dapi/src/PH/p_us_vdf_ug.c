/*
 * p_us_vdf_ug.c  -  US English speaker definitions.
 *
 * These are the voice settings documented in the DECtalk user guide
 * ("manual" voices).  The 8 kHz and 11/10 kHz sets are identical.
 * Used in place of p_us_vdf.c when building with -DCLASSIC (see ph_vdefi.c).
 * Only the i386 (integer VTM) field layout is provided, which is what the
 * Win32 build uses.
 */

#ifndef i386
#error "p_us_vdf_ug.c expects the integer (i386) vocal tract model"
#endif

/* Perfect Paul (8 kHz) */
short paul_8[SPDEF] =
{
	MALE,  /* SEX: sex (MALE=1, FEMALE=0) */
	3,     /* SM: smoothness / spectral tilt offset, % */
	100,   /* AS: assertiveness, % */
	122,   /* AP: average pitch, Hz */
	100,   /* PR: pitch range, % of Paul */
	0,     /* BR: breathiness, dB */
	70,    /* RI: richness, % */
	0,     /* NF: number of fixed samples of glottal open phase */
	0,     /* LA: laryngealization, % */
	100,   /* HS: head size, % */
	3300,  /* F4: cascade F4, Hz */
	260,   /* B4: cascade B4, Hz */
	3650,  /* F5: cascade F5, Hz */
	330,   /* B5: cascade B5, Hz */
	3350,  /* F7: parallel 4th formant, Hz */
	3850,  /* F8: parallel 5th formant, Hz */
	70,    /* GF: frication gain, dB */
	70,    /* GH: aspiration gain, dB */
	65,    /* GV: voicing gain, dB */
	74,    /* GN: nasal gain, dB */
	68,    /* G1: F1 gain, dB */
	60,    /* G2: F2 gain, dB */
	48,    /* G3: F3 gain, dB */
	64,    /* G4: F4 gain, dB */
	86,    /* LO: loudness, dB */
	75,    /* FT: f0-dependent spectral tilt, % */
	18,    /* BF: baseline fall, Hz */
	0,     /* LX: lax breathiness, % */
	40,    /* QU: quickness, % */
	18,    /* HR: hat rise, Hz */
	32,    /* SR: stress rise, Hz */
	0,     /* GS: glottal speed */
};

/* Beautiful Betty (8 kHz) */
short betty_8[SPDEF] =
{
	FEMALE, /* SEX: sex (MALE=1, FEMALE=0) */
	4,     /* SM: smoothness / spectral tilt offset, % */
	35,    /* AS: assertiveness, % */
	208,   /* AP: average pitch, Hz */
	140,   /* PR: pitch range, % of Paul */
	0,     /* BR: breathiness, dB */
	40,    /* RI: richness, % */
	0,     /* NF: number of fixed samples of glottal open phase */
	0,     /* LA: laryngealization, % */
	100,   /* HS: head size, % */
	4450,  /* F4: cascade F4, Hz */
	260,   /* B4: cascade B4, Hz */
	6000,  /* F5: cascade F5, Hz */
	6000,  /* B5: cascade B5, Hz */
	4100,  /* F7: parallel 4th formant, Hz */
	6000,  /* F8: parallel 5th formant, Hz */
	72,    /* GF: frication gain, dB */
	70,    /* GH: aspiration gain, dB */
	65,    /* GV: voicing gain, dB */
	72,    /* GN: nasal gain, dB */
	69,    /* G1: F1 gain, dB */
	65,    /* G2: F2 gain, dB */
	50,    /* G3: F3 gain, dB */
	56,    /* G4: F4 gain, dB */
	81,    /* LO: loudness, dB */
	75,    /* FT: f0-dependent spectral tilt, % */
	0,     /* BF: baseline fall, Hz */
	80,    /* LX: lax breathiness, % */
	55,    /* QU: quickness, % */
	14,    /* HR: hat rise, Hz */
	20,    /* SR: stress rise, Hz */
	0,     /* GS: glottal speed */
};

/* Huge Harry (8 kHz) */
short harry_8[SPDEF] =
{
	MALE,  /* SEX: sex (MALE=1, FEMALE=0) */
	12,    /* SM: smoothness / spectral tilt offset, % */
	100,   /* AS: assertiveness, % */
	89,    /* AP: average pitch, Hz */
	80,    /* PR: pitch range, % of Paul */
	0,     /* BR: breathiness, dB */
	86,    /* RI: richness, % */
	10,    /* NF: number of fixed samples of glottal open phase */
	0,     /* LA: laryngealization, % */
	115,   /* HS: head size, % */
	3300,  /* F4: cascade F4, Hz */
	200,   /* B4: cascade B4, Hz */
	3850,  /* F5: cascade F5, Hz */
	240,   /* B5: cascade B5, Hz */
	3200,  /* F7: parallel 4th formant, Hz */
	4000,  /* F8: parallel 5th formant, Hz */
	70,    /* GF: frication gain, dB */
	70,    /* GH: aspiration gain, dB */
	65,    /* GV: voicing gain, dB */
	73,    /* GN: nasal gain, dB */
	71,    /* G1: F1 gain, dB */
	60,    /* G2: F2 gain, dB */
	52,    /* G3: F3 gain, dB */
	62,    /* G4: F4 gain, dB */
	81,    /* LO: loudness, dB */
	60,    /* FT: f0-dependent spectral tilt, % */
	9,     /* BF: baseline fall, Hz */
	0,     /* LX: lax breathiness, % */
	10,    /* QU: quickness, % */
	20,    /* HR: hat rise, Hz */
	30,    /* SR: stress rise, Hz */
	0,     /* GS: glottal speed */
};

/* Frail Frank (8 kHz) */
short frank_8[SPDEF] =
{
	MALE,  /* SEX: sex (MALE=1, FEMALE=0) */
	46,    /* SM: smoothness / spectral tilt offset, % */
	65,    /* AS: assertiveness, % */
	155,   /* AP: average pitch, Hz */
	90,    /* PR: pitch range, % of Paul */
	50,    /* BR: breathiness, dB */
	40,    /* RI: richness, % */
	0,     /* NF: number of fixed samples of glottal open phase */
	5,     /* LA: laryngealization, % */
	90,    /* HS: head size, % */
	3650,  /* F4: cascade F4, Hz */
	280,   /* B4: cascade B4, Hz */
	4200,  /* F5: cascade F5, Hz */
	300,   /* B5: cascade B5, Hz */
	3500,  /* F7: parallel 4th formant, Hz */
	4050,  /* F8: parallel 5th formant, Hz */
	68,    /* GF: frication gain, dB */
	68,    /* GH: aspiration gain, dB */
	63,    /* GV: voicing gain, dB */
	75,    /* GN: nasal gain, dB */
	63,    /* G1: F1 gain, dB */
	58,    /* G2: F2 gain, dB */
	56,    /* G3: F3 gain, dB */
	66,    /* G4: F4 gain, dB */
	86,    /* LO: loudness, dB */
	100,   /* FT: f0-dependent spectral tilt, % */
	9,     /* BF: baseline fall, Hz */
	50,    /* LX: lax breathiness, % */
	0,     /* QU: quickness, % */
	20,    /* HR: hat rise, Hz */
	22,    /* SR: stress rise, Hz */
	0,     /* GS: glottal speed */
};

/* Kit the Kid (8 kHz) */
short kit_8[SPDEF] =
{
	FEMALE, /* SEX: sex (MALE=1, FEMALE=0) */
	5,     /* SM: smoothness / spectral tilt offset, % */
	65,    /* AS: assertiveness, % */
	306,   /* AP: average pitch, Hz */
	210,   /* PR: pitch range, % of Paul */
	47,    /* BR: breathiness, dB */
	40,    /* RI: richness, % */
	0,     /* NF: number of fixed samples of glottal open phase */
	0,     /* LA: laryngealization, % */
	80,    /* HS: head size, % */
	6000,  /* F4: cascade F4, Hz */
	6000,  /* B4: cascade B4, Hz */
	6000,  /* F5: cascade F5, Hz */
	6000,  /* B5: cascade B5, Hz */
	4450,  /* F7: parallel 4th formant, Hz */
	6000,  /* F8: parallel 5th formant, Hz */
	72,    /* GF: frication gain, dB */
	70,    /* GH: aspiration gain, dB */
	65,    /* GV: voicing gain, dB */
	71,    /* GN: nasal gain, dB */
	69,    /* G1: F1 gain, dB */
	69,    /* G2: F2 gain, dB */
	52,    /* G3: F3 gain, dB */
	50,    /* G4: F4 gain, dB */
	73,    /* LO: loudness, dB */
	75,    /* FT: f0-dependent spectral tilt, % */
	0,     /* BF: baseline fall, Hz */
	75,    /* LX: lax breathiness, % */
	50,    /* QU: quickness, % */
	20,    /* HR: hat rise, Hz */
	22,    /* SR: stress rise, Hz */
	0,     /* GS: glottal speed */
};

/* Uppity Ursula (8 kHz) */
short ursula_8[SPDEF] =
{
	FEMALE, /* SEX: sex (MALE=1, FEMALE=0) */
	60,    /* SM: smoothness / spectral tilt offset, % */
	100,   /* AS: assertiveness, % */
	240,   /* AP: average pitch, Hz */
	135,   /* PR: pitch range, % of Paul */
	0,     /* BR: breathiness, dB */
	100,   /* RI: richness, % */
	10,    /* NF: number of fixed samples of glottal open phase */
	0,     /* LA: laryngealization, % */
	95,    /* HS: head size, % */
	4450,  /* F4: cascade F4, Hz */
	260,   /* B4: cascade B4, Hz */
	6000,  /* F5: cascade F5, Hz */
	6000,  /* B5: cascade B5, Hz */
	4300,  /* F7: parallel 4th formant, Hz */
	6000,  /* F8: parallel 5th formant, Hz */
	70,    /* GF: frication gain, dB */
	70,    /* GH: aspiration gain, dB */
	65,    /* GV: voicing gain, dB */
	74,    /* GN: nasal gain, dB */
	67,    /* G1: F1 gain, dB */
	65,    /* G2: F2 gain, dB */
	51,    /* G3: F3 gain, dB */
	58,    /* G4: F4 gain, dB */
	80,    /* LO: loudness, dB */
	100,   /* FT: f0-dependent spectral tilt, % */
	8,     /* BF: baseline fall, Hz */
	50,    /* LX: lax breathiness, % */
	30,    /* QU: quickness, % */
	20,    /* HR: hat rise, Hz */
	32,    /* SR: stress rise, Hz */
	0,     /* GS: glottal speed */
};

/* Rough Rita (8 kHz) */
short rita_8[SPDEF] =
{
	FEMALE, /* SEX: sex (MALE=1, FEMALE=0) */
	24,    /* SM: smoothness / spectral tilt offset, % */
	65,    /* AS: assertiveness, % */
	106,   /* AP: average pitch, Hz */
	80,    /* PR: pitch range, % of Paul */
	46,    /* BR: breathiness, dB */
	20,    /* RI: richness, % */
	0,     /* NF: number of fixed samples of glottal open phase */
	4,     /* LA: laryngealization, % */
	95,    /* HS: head size, % */
	4000,  /* F4: cascade F4, Hz */
	250,   /* B4: cascade B4, Hz */
	6000,  /* F5: cascade F5, Hz */
	6000,  /* B5: cascade B5, Hz */
	4100,  /* F7: parallel 4th formant, Hz */
	6000,  /* F8: parallel 5th formant, Hz */
	72,    /* GF: frication gain, dB */
	70,    /* GH: aspiration gain, dB */
	65,    /* GV: voicing gain, dB */
	73,    /* GN: nasal gain, dB */
	69,    /* G1: F1 gain, dB */
	72,    /* G2: F2 gain, dB */
	48,    /* G3: F3 gain, dB */
	54,    /* G4: F4 gain, dB */
	83,    /* LO: loudness, dB */
	0,     /* FT: f0-dependent spectral tilt, % */
	0,     /* BF: baseline fall, Hz */
	0,     /* LX: lax breathiness, % */
	30,    /* QU: quickness, % */
	20,    /* HR: hat rise, Hz */
	32,    /* SR: stress rise, Hz */
	0,     /* GS: glottal speed */
};

/* Whispering Wendy (8 kHz) */
short wendy_8[SPDEF] =
{
	FEMALE, /* SEX: sex (MALE=1, FEMALE=0) */
	100,   /* SM: smoothness / spectral tilt offset, % */
	50,    /* AS: assertiveness, % */
	200,   /* AP: average pitch, Hz */
	175,   /* PR: pitch range, % of Paul */
	55,    /* BR: breathiness, dB */
	0,     /* RI: richness, % */
	10,    /* NF: number of fixed samples of glottal open phase */
	0,     /* LA: laryngealization, % */
	100,   /* HS: head size, % */
	4500,  /* F4: cascade F4, Hz */
	400,   /* B4: cascade B4, Hz */
	6000,  /* F5: cascade F5, Hz */
	6000,  /* B5: cascade B5, Hz */
	4100,  /* F7: parallel 4th formant, Hz */
	6000,  /* F8: parallel 5th formant, Hz */
	70,    /* GF: frication gain, dB */
	68,    /* GH: aspiration gain, dB */
	51,    /* GV: voicing gain, dB */
	75,    /* GN: nasal gain, dB */
	69,    /* G1: F1 gain, dB */
	62,    /* G2: F2 gain, dB */
	53,    /* G3: F3 gain, dB */
	55,    /* G4: F4 gain, dB */
	83,    /* LO: loudness, dB */
	100,   /* FT: f0-dependent spectral tilt, % */
	0,     /* BF: baseline fall, Hz */
	80,    /* LX: lax breathiness, % */
	10,    /* QU: quickness, % */
	20,    /* HR: hat rise, Hz */
	22,    /* SR: stress rise, Hz */
	0,     /* GS: glottal speed */
};

/* Doctor Dennis (8 kHz) */
short dennis_8[SPDEF] =
{
	MALE,  /* SEX: sex (MALE=1, FEMALE=0) */
	100,   /* SM: smoothness / spectral tilt offset, % */
	100,   /* AS: assertiveness, % */
	110,   /* AP: average pitch, Hz */
	135,   /* PR: pitch range, % of Paul */
	38,    /* BR: breathiness, dB */
	0,     /* RI: richness, % */
	10,    /* NF: number of fixed samples of glottal open phase */
	0,     /* LA: laryngealization, % */
	105,   /* HS: head size, % */
	3200,  /* F4: cascade F4, Hz */
	240,   /* B4: cascade B4, Hz */
	3600,  /* F5: cascade F5, Hz */
	280,   /* B5: cascade B5, Hz */
	4100,  /* F7: parallel 4th formant, Hz */
	6000,  /* F8: parallel 5th formant, Hz */
	68,    /* GF: frication gain, dB */
	68,    /* GH: aspiration gain, dB */
	63,    /* GV: voicing gain, dB */
	76,    /* GN: nasal gain, dB */
	75,    /* G1: F1 gain, dB */
	60,    /* G2: F2 gain, dB */
	52,    /* G3: F3 gain, dB */
	61,    /* G4: F4 gain, dB */
	84,    /* LO: loudness, dB */
	100,   /* FT: f0-dependent spectral tilt, % */
	9,     /* BF: baseline fall, Hz */
	70,    /* LX: lax breathiness, % */
	50,    /* QU: quickness, % */
	20,    /* HR: hat rise, Hz */
	22,    /* SR: stress rise, Hz */
	0,     /* GS: glottal speed */
};

/* Perfect Paul */
short paul[SPDEF] =
{
	MALE,  /* SEX: sex (MALE=1, FEMALE=0) */
	3,     /* SM: smoothness / spectral tilt offset, % */
	100,   /* AS: assertiveness, % */
	122,   /* AP: average pitch, Hz */
	100,   /* PR: pitch range, % of Paul */
	0,     /* BR: breathiness, dB */
	70,    /* RI: richness, % */
	0,     /* NF: number of fixed samples of glottal open phase */
	0,     /* LA: laryngealization, % */
	100,   /* HS: head size, % */
	3300,  /* F4: cascade F4, Hz */
	260,   /* B4: cascade B4, Hz */
	3650,  /* F5: cascade F5, Hz */
	330,   /* B5: cascade B5, Hz */
	3350,  /* F7: parallel 4th formant, Hz */
	3850,  /* F8: parallel 5th formant, Hz */
	70,    /* GF: frication gain, dB */
	70,    /* GH: aspiration gain, dB */
	65,    /* GV: voicing gain, dB */
	74,    /* GN: nasal gain, dB */
	68,    /* G1: F1 gain, dB */
	60,    /* G2: F2 gain, dB */
	48,    /* G3: F3 gain, dB */
	64,    /* G4: F4 gain, dB */
	86,    /* LO: loudness, dB */
	75,    /* FT: f0-dependent spectral tilt, % */
	18,    /* BF: baseline fall, Hz */
	0,     /* LX: lax breathiness, % */
	40,    /* QU: quickness, % */
	18,    /* HR: hat rise, Hz */
	32,    /* SR: stress rise, Hz */
	0,     /* GS: glottal speed */
};

/* Beautiful Betty */
short betty[SPDEF] =
{
	FEMALE, /* SEX: sex (MALE=1, FEMALE=0) */
	4,     /* SM: smoothness / spectral tilt offset, % */
	35,    /* AS: assertiveness, % */
	208,   /* AP: average pitch, Hz */
	140,   /* PR: pitch range, % of Paul */
	0,     /* BR: breathiness, dB */
	40,    /* RI: richness, % */
	0,     /* NF: number of fixed samples of glottal open phase */
	0,     /* LA: laryngealization, % */
	100,   /* HS: head size, % */
	4450,  /* F4: cascade F4, Hz */
	260,   /* B4: cascade B4, Hz */
	6000,  /* F5: cascade F5, Hz */
	6000,  /* B5: cascade B5, Hz */
	4100,  /* F7: parallel 4th formant, Hz */
	6000,  /* F8: parallel 5th formant, Hz */
	72,    /* GF: frication gain, dB */
	70,    /* GH: aspiration gain, dB */
	65,    /* GV: voicing gain, dB */
	72,    /* GN: nasal gain, dB */
	69,    /* G1: F1 gain, dB */
	65,    /* G2: F2 gain, dB */
	50,    /* G3: F3 gain, dB */
	56,    /* G4: F4 gain, dB */
	81,    /* LO: loudness, dB */
	75,    /* FT: f0-dependent spectral tilt, % */
	0,     /* BF: baseline fall, Hz */
	80,    /* LX: lax breathiness, % */
	55,    /* QU: quickness, % */
	14,    /* HR: hat rise, Hz */
	20,    /* SR: stress rise, Hz */
	0,     /* GS: glottal speed */
};

/* Huge Harry */
short harry[SPDEF] =
{
	MALE,  /* SEX: sex (MALE=1, FEMALE=0) */
	12,    /* SM: smoothness / spectral tilt offset, % */
	100,   /* AS: assertiveness, % */
	89,    /* AP: average pitch, Hz */
	80,    /* PR: pitch range, % of Paul */
	0,     /* BR: breathiness, dB */
	86,    /* RI: richness, % */
	10,    /* NF: number of fixed samples of glottal open phase */
	0,     /* LA: laryngealization, % */
	115,   /* HS: head size, % */
	3300,  /* F4: cascade F4, Hz */
	200,   /* B4: cascade B4, Hz */
	3850,  /* F5: cascade F5, Hz */
	240,   /* B5: cascade B5, Hz */
	3200,  /* F7: parallel 4th formant, Hz */
	4000,  /* F8: parallel 5th formant, Hz */
	70,    /* GF: frication gain, dB */
	70,    /* GH: aspiration gain, dB */
	65,    /* GV: voicing gain, dB */
	73,    /* GN: nasal gain, dB */
	71,    /* G1: F1 gain, dB */
	60,    /* G2: F2 gain, dB */
	52,    /* G3: F3 gain, dB */
	62,    /* G4: F4 gain, dB */
	81,    /* LO: loudness, dB */
	60,    /* FT: f0-dependent spectral tilt, % */
	9,     /* BF: baseline fall, Hz */
	0,     /* LX: lax breathiness, % */
	10,    /* QU: quickness, % */
	20,    /* HR: hat rise, Hz */
	30,    /* SR: stress rise, Hz */
	0,     /* GS: glottal speed */
};

/* Frail Frank */
short frank[SPDEF] =
{
	MALE,  /* SEX: sex (MALE=1, FEMALE=0) */
	46,    /* SM: smoothness / spectral tilt offset, % */
	65,    /* AS: assertiveness, % */
	155,   /* AP: average pitch, Hz */
	90,    /* PR: pitch range, % of Paul */
	50,    /* BR: breathiness, dB */
	40,    /* RI: richness, % */
	0,     /* NF: number of fixed samples of glottal open phase */
	5,     /* LA: laryngealization, % */
	90,    /* HS: head size, % */
	3650,  /* F4: cascade F4, Hz */
	280,   /* B4: cascade B4, Hz */
	4200,  /* F5: cascade F5, Hz */
	300,   /* B5: cascade B5, Hz */
	3500,  /* F7: parallel 4th formant, Hz */
	4050,  /* F8: parallel 5th formant, Hz */
	68,    /* GF: frication gain, dB */
	68,    /* GH: aspiration gain, dB */
	63,    /* GV: voicing gain, dB */
	75,    /* GN: nasal gain, dB */
	63,    /* G1: F1 gain, dB */
	58,    /* G2: F2 gain, dB */
	56,    /* G3: F3 gain, dB */
	66,    /* G4: F4 gain, dB */
	86,    /* LO: loudness, dB */
	100,   /* FT: f0-dependent spectral tilt, % */
	9,     /* BF: baseline fall, Hz */
	50,    /* LX: lax breathiness, % */
	0,     /* QU: quickness, % */
	20,    /* HR: hat rise, Hz */
	22,    /* SR: stress rise, Hz */
	0,     /* GS: glottal speed */
};

/* Kit the Kid */
short kit[SPDEF] =
{
	FEMALE, /* SEX: sex (MALE=1, FEMALE=0) */
	5,     /* SM: smoothness / spectral tilt offset, % */
	65,    /* AS: assertiveness, % */
	306,   /* AP: average pitch, Hz */
	210,   /* PR: pitch range, % of Paul */
	47,    /* BR: breathiness, dB */
	40,    /* RI: richness, % */
	0,     /* NF: number of fixed samples of glottal open phase */
	0,     /* LA: laryngealization, % */
	80,    /* HS: head size, % */
	6000,  /* F4: cascade F4, Hz */
	6000,  /* B4: cascade B4, Hz */
	6000,  /* F5: cascade F5, Hz */
	6000,  /* B5: cascade B5, Hz */
	4450,  /* F7: parallel 4th formant, Hz */
	6000,  /* F8: parallel 5th formant, Hz */
	72,    /* GF: frication gain, dB */
	70,    /* GH: aspiration gain, dB */
	65,    /* GV: voicing gain, dB */
	71,    /* GN: nasal gain, dB */
	69,    /* G1: F1 gain, dB */
	69,    /* G2: F2 gain, dB */
	52,    /* G3: F3 gain, dB */
	50,    /* G4: F4 gain, dB */
	73,    /* LO: loudness, dB */
	75,    /* FT: f0-dependent spectral tilt, % */
	0,     /* BF: baseline fall, Hz */
	75,    /* LX: lax breathiness, % */
	50,    /* QU: quickness, % */
	20,    /* HR: hat rise, Hz */
	22,    /* SR: stress rise, Hz */
	0,     /* GS: glottal speed */
};

/* Uppity Ursula */
short ursula[SPDEF] =
{
	FEMALE, /* SEX: sex (MALE=1, FEMALE=0) */
	60,    /* SM: smoothness / spectral tilt offset, % */
	100,   /* AS: assertiveness, % */
	240,   /* AP: average pitch, Hz */
	135,   /* PR: pitch range, % of Paul */
	0,     /* BR: breathiness, dB */
	100,   /* RI: richness, % */
	10,    /* NF: number of fixed samples of glottal open phase */
	0,     /* LA: laryngealization, % */
	95,    /* HS: head size, % */
	4450,  /* F4: cascade F4, Hz */
	260,   /* B4: cascade B4, Hz */
	6000,  /* F5: cascade F5, Hz */
	6000,  /* B5: cascade B5, Hz */
	4300,  /* F7: parallel 4th formant, Hz */
	6000,  /* F8: parallel 5th formant, Hz */
	70,    /* GF: frication gain, dB */
	70,    /* GH: aspiration gain, dB */
	65,    /* GV: voicing gain, dB */
	74,    /* GN: nasal gain, dB */
	67,    /* G1: F1 gain, dB */
	65,    /* G2: F2 gain, dB */
	51,    /* G3: F3 gain, dB */
	58,    /* G4: F4 gain, dB */
	80,    /* LO: loudness, dB */
	100,   /* FT: f0-dependent spectral tilt, % */
	8,     /* BF: baseline fall, Hz */
	50,    /* LX: lax breathiness, % */
	30,    /* QU: quickness, % */
	20,    /* HR: hat rise, Hz */
	32,    /* SR: stress rise, Hz */
	0,     /* GS: glottal speed */
};

/* Rough Rita */
short rita[SPDEF] =
{
	FEMALE, /* SEX: sex (MALE=1, FEMALE=0) */
	24,    /* SM: smoothness / spectral tilt offset, % */
	65,    /* AS: assertiveness, % */
	106,   /* AP: average pitch, Hz */
	80,    /* PR: pitch range, % of Paul */
	46,    /* BR: breathiness, dB */
	20,    /* RI: richness, % */
	0,     /* NF: number of fixed samples of glottal open phase */
	4,     /* LA: laryngealization, % */
	95,    /* HS: head size, % */
	4000,  /* F4: cascade F4, Hz */
	250,   /* B4: cascade B4, Hz */
	6000,  /* F5: cascade F5, Hz */
	6000,  /* B5: cascade B5, Hz */
	4100,  /* F7: parallel 4th formant, Hz */
	6000,  /* F8: parallel 5th formant, Hz */
	72,    /* GF: frication gain, dB */
	70,    /* GH: aspiration gain, dB */
	65,    /* GV: voicing gain, dB */
	73,    /* GN: nasal gain, dB */
	69,    /* G1: F1 gain, dB */
	72,    /* G2: F2 gain, dB */
	48,    /* G3: F3 gain, dB */
	54,    /* G4: F4 gain, dB */
	83,    /* LO: loudness, dB */
	0,     /* FT: f0-dependent spectral tilt, % */
	0,     /* BF: baseline fall, Hz */
	0,     /* LX: lax breathiness, % */
	30,    /* QU: quickness, % */
	20,    /* HR: hat rise, Hz */
	32,    /* SR: stress rise, Hz */
	0,     /* GS: glottal speed */
};

/* Whispering Wendy */
short wendy[SPDEF] =
{
	FEMALE, /* SEX: sex (MALE=1, FEMALE=0) */
	100,   /* SM: smoothness / spectral tilt offset, % */
	50,    /* AS: assertiveness, % */
	200,   /* AP: average pitch, Hz */
	175,   /* PR: pitch range, % of Paul */
	55,    /* BR: breathiness, dB */
	0,     /* RI: richness, % */
	10,    /* NF: number of fixed samples of glottal open phase */
	0,     /* LA: laryngealization, % */
	100,   /* HS: head size, % */
	4500,  /* F4: cascade F4, Hz */
	400,   /* B4: cascade B4, Hz */
	6000,  /* F5: cascade F5, Hz */
	6000,  /* B5: cascade B5, Hz */
	4100,  /* F7: parallel 4th formant, Hz */
	6000,  /* F8: parallel 5th formant, Hz */
	70,    /* GF: frication gain, dB */
	68,    /* GH: aspiration gain, dB */
	51,    /* GV: voicing gain, dB */
	75,    /* GN: nasal gain, dB */
	69,    /* G1: F1 gain, dB */
	62,    /* G2: F2 gain, dB */
	53,    /* G3: F3 gain, dB */
	55,    /* G4: F4 gain, dB */
	83,    /* LO: loudness, dB */
	100,   /* FT: f0-dependent spectral tilt, % */
	0,     /* BF: baseline fall, Hz */
	80,    /* LX: lax breathiness, % */
	10,    /* QU: quickness, % */
	20,    /* HR: hat rise, Hz */
	22,    /* SR: stress rise, Hz */
	0,     /* GS: glottal speed */
};

/* Doctor Dennis */
short dennis[SPDEF] =
{
	MALE,  /* SEX: sex (MALE=1, FEMALE=0) */
	100,   /* SM: smoothness / spectral tilt offset, % */
	100,   /* AS: assertiveness, % */
	110,   /* AP: average pitch, Hz */
	135,   /* PR: pitch range, % of Paul */
	38,    /* BR: breathiness, dB */
	0,     /* RI: richness, % */
	10,    /* NF: number of fixed samples of glottal open phase */
	0,     /* LA: laryngealization, % */
	105,   /* HS: head size, % */
	3200,  /* F4: cascade F4, Hz */
	240,   /* B4: cascade B4, Hz */
	3600,  /* F5: cascade F5, Hz */
	280,   /* B5: cascade B5, Hz */
	4100,  /* F7: parallel 4th formant, Hz */
	6000,  /* F8: parallel 5th formant, Hz */
	68,    /* GF: frication gain, dB */
	68,    /* GH: aspiration gain, dB */
	63,    /* GV: voicing gain, dB */
	76,    /* GN: nasal gain, dB */
	75,    /* G1: F1 gain, dB */
	60,    /* G2: F2 gain, dB */
	52,    /* G3: F3 gain, dB */
	61,    /* G4: F4 gain, dB */
	84,    /* LO: loudness, dB */
	100,   /* FT: f0-dependent spectral tilt, % */
	9,     /* BF: baseline fall, Hz */
	70,    /* LX: lax breathiness, % */
	50,    /* QU: quickness, % */
	20,    /* HR: hat rise, Hz */
	22,    /* SR: stress rise, Hz */
	0,     /* GS: glottal speed */
};
