/*
 * dt460front.c - start-up and speak entry points of DECtalk.dll (linked with dectalk460.def; see build_dt460.sh)
 *
 *   - start-up finds DTALK_US.DIC (DTALK_NWS_US.DIC in the NWS build) in the current folder, or else next to the DLL
 *   - the audio device stays open between utterances (no click/beep), unless the caller
 *     asks for DO_NOT_USE_AUDIO_DEVICE
 *   - [:spf n] commands sent by later programs (a command 4.60 doesn't have) are dropped instead of spoken
 *   - text normalization before the engine sees the text: Canadian (CANADA, canada_norm.c) or
 *     American (USNORM, us_norm.c)
 * The other entry points are the engine's own (dectalk.def). Version answers stay 4.60's.
 */
#include <windows.h>
#include <io.h>
#include <stdlib.h>

#ifdef NWSNOAA
#define MAIN_DICT "DTALK_NWS_US.DIC"	/* the NWS build's dictionary name (coop.h) */
#else
#define MAIN_DICT "DTALK_US.DIC"
#endif
#define OWN_AUDIO_DEVICE        0x00000001UL
#define DO_NOT_USE_AUDIO_DEVICE 0x80000000UL

/* the engine's own functions (ttsapi.c) */
DWORD __cdecl TextToSpeechStartup(HWND, void **, UINT, DWORD);
DWORD __cdecl TextToSpeechStartupEx(void **, UINT, DWORD, void *, LONG);
DWORD __cdecl TextToSpeechSpeak(void *, const char *, DWORD);

/* ---- start-up: the engine opens DTALK_US.DIC from the current folder. If it is not there,
 * start up from the DLL's own folder instead, then go back. ---- */
static WCHAR g_dir[MAX_PATH + 8];
static void enter_dir(WCHAR *saved)
{
	if (!g_dir[0])
	{
		HMODULE self = 0;
		DWORD n;
		GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
						   (LPCWSTR)enter_dir, &self);
		n = GetModuleFileNameW(self, g_dir, MAX_PATH);
		while (n && g_dir[n - 1] != L'\\' && g_dir[n - 1] != L'/')
			n--;
		g_dir[n] = 0;
	}
	saved[0] = 0;
	GetCurrentDirectoryW(MAX_PATH, saved);
	if (g_dir[0] && _access(MAIN_DICT, 0) != 0)
		SetCurrentDirectoryW(g_dir);
}
static void leave_dir(WCHAR *saved)
{
	if (saved[0])
		SetCurrentDirectoryW(saved);
}
static DWORD keep_device_open(DWORD opt)
{
	return (opt & DO_NOT_USE_AUDIO_DEVICE) ? opt : (opt | OWN_AUDIO_DEVICE);
}
DWORD __cdecl px_TextToSpeechStartup(HWND w, void **ph, UINT dev, DWORD opt)
{
	WCHAR sv[MAX_PATH + 8];
	DWORD r;
	opt = keep_device_open(opt);
	enter_dir(sv);
	r = TextToSpeechStartup(w, ph, dev, opt);
	leave_dir(sv);
	return r;
}
static DWORD startup_ex(void **ph, UINT dev, DWORD opt, void *cb, LONG inst)
{
	WCHAR sv[MAX_PATH + 8];
	DWORD r;
	enter_dir(sv);
	r = TextToSpeechStartupEx(ph, dev, opt, cb, inst);
	leave_dir(sv);
	return r;
}
DWORD __cdecl px_TextToSpeechStartupEx(void **ph, UINT dev, DWORD opt, void *cb, LONG inst)
{
	return startup_ex(ph, dev, keep_device_open(opt), cb, inst);
}

/* ---- later programs send [:spf n] (a command the 4.60 engine doesn't know and would
 * otherwise speak as an error). Drop a bracket that holds only an spf command. ---- */
static int is_spf(const char *p, const char **end)		/* p at '[' */
{
	const char *q = p + 1;
	while (*q == ' ') q++;
	if (*q != ':') return 0;
	q++;
	while (*q == ' ') q++;
	if ((q[0] | 32) != 's' || (q[1] | 32) != 'p' || (q[2] | 32) != 'f') return 0;
	q += 3;
	if (*q && *q != ' ' && *q != ']' && !(*q >= '0' && *q <= '9') && *q != '-') return 0;
	while (*q == ' ' || *q == '-' || (*q >= '0' && *q <= '9')) q++;
	if (*q != ']') return 0;
	*end = q + 1;
	return 1;
}
#if defined(CANADA) || defined(USNORM)
#ifdef CANADA
char *can_norm(const char *t);
#define TEXT_NORM can_norm	/* Canadian DECtalk: postal codes, provinces, metric units, ISO dates ... (canada_norm.c) */
#else
char *us_norm(const char *t);
#define TEXT_NORM us_norm	/* American text: states, ZIP codes, phone numbers, dates, units (us_norm.c) */
#endif
static DWORD speak_f(void *h, const char *t, DWORD fl);
DWORD __cdecl px_TextToSpeechSpeakF(void *h, const char *t, DWORD fl)
{
	char *c = t ? TEXT_NORM(t) : NULL;
	DWORD r = speak_f(h, c ? c : t, fl);
	if (c) free(c);
	return r;
}
static DWORD speak_f(void *h, const char *t, DWORD fl)
#else
DWORD __cdecl px_TextToSpeechSpeakF(void *h, const char *t, DWORD fl)
#endif
{
	const char *p, *e;
	char *s, *o;
	size_t n = 0;
	int found = 0;
	DWORD r;
	if (t)
		for (p = t; *p; p++)
			if (*p == '[' && is_spf(p, &e)) { found = 1; break; }
	if (!found)
		return TextToSpeechSpeak(h, t, fl);
	while (t[n]) n++;
	s = (char *)malloc(n + 1);
	if (!s)
		return TextToSpeechSpeak(h, t, fl);
	for (p = t, o = s; *p; )
	{
		if (*p == '[' && is_spf(p, &e)) { p = e; continue; }
		*o++ = *p++;
	}
	*o = 0;
	r = TextToSpeechSpeak(h, s, fl);
	free(s);
	return r;
}
