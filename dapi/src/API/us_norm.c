/*
 * us_norm.c - American text normalization for the American DTC-03 DECtalk (built with -DUSNORM).
 *
 * Runs on the text given to TextToSpeechSpeak before the engine sees it. Text inside [...] (commands,
 * phonemes) is passed through untouched. Rewrites:
 *   states           "Austin, TX" ", NY" ...   -> , Texas / , New York  (after a comma that follows a capitalized word)
 *   ZIP codes        TX 78701 / 90210-1234      -> 7 8 7 0 1 / 9 0 2 1 0, 1 2 3 4 (digit by digit)
 *   phone numbers    (555) 123-4567, 555-123-4567, 1-800-555-1234
 *                                               -> 5 5 5, 1 2 3, 4 5 6 7 / 1, 8 hundred, 5 5 5, 1 2 3 4
 *   dates            11/18/2026, 7/4/76, 2026-11-18 -> November 18, 2026 / July 4, 1976
 *   interstates      I-95, I-405                -> I 95, I 4 oh 5
 *   streets          Ave Blvd Rd Ln Pkwy Hwy Apt Ste, NW NE SW SE -> Avenue Boulevard ... Northwest ...
 *   units            65 mph, 6 ft, 12 in., 5 lb(s), 8 oz, 72 °F, 3 gal, 10 mi, 2 yd, 30 psi, 30 mpg,
 *                    1,200 sq ft, 16 fl oz      -> 65 miles per hour, 6 feet, 12 inches, 5 pounds ...
 * The input is cp1252 (DT Pad sends ANSI text).
 */
#include <stdlib.h>
#include <string.h>

typedef struct { char *p; size_t n, cap; } obuf;

static void oput(obuf *o, const char *s, size_t n)
{
	if (o->n + n + 1 > o->cap)
	{
		size_t c = (o->cap ? o->cap * 2 : 256);
		char *q;
		while (c < o->n + n + 1) c *= 2;
		q = (char *)realloc(o->p, c);
		if (!q) return;
		o->p = q; o->cap = c;
	}
	memcpy(o->p + o->n, s, n);
	o->n += n;
	o->p[o->n] = 0;
}
static void ostr(obuf *o, const char *s) { oput(o, s, strlen(s)); }
static void odigits(obuf *o, const char *s, size_t n)	/* "90210" -> "9 0 2 1 0" */
{
	size_t k;
	for (k = 0; k < n; k++) { if (k) ostr(o, " "); oput(o, s + k, 1); }
}

static int isdig(int c) { return c >= '0' && c <= '9'; }
static int isup(int c) { return c >= 'A' && c <= 'Z'; }
static int islet(int c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || ((unsigned char)c >= 0xC0); }
static int isaln(int c) { return isdig(c) || islet(c); }
static int ndig(const char *t, size_t i, size_t n) { size_t k = i; while (k < n && isdig(t[k])) k++; return (int)(k - i); }

static const char *months[] = { "January", "February", "March", "April", "May", "June", "July",
	"August", "September", "October", "November", "December" };

static const struct { const char *code, *name; } states[] = {
	{ "AL", "Alabama" }, { "AK", "Alaska" }, { "AZ", "Arizona" }, { "AR", "Arkansas" }, { "CA", "California" },
	{ "CO", "Colorado" }, { "CT", "Connecticut" }, { "DE", "Delaware" }, { "FL", "Florida" }, { "GA", "Georgia" },
	{ "HI", "Hawaii" }, { "ID", "Idaho" }, { "IL", "Illinois" }, { "IN", "Indiana" }, { "IA", "Iowa" },
	{ "KS", "Kansas" }, { "KY", "Kentucky" }, { "LA", "Louisiana" }, { "ME", "Maine" }, { "MD", "Maryland" },
	{ "MA", "Massachusetts" }, { "MI", "Michigan" }, { "MN", "Minnesota" }, { "MS", "Mississippi" },
	{ "MO", "Missouri" }, { "MT", "Montana" }, { "NE", "Nebraska" }, { "NV", "Nevada" }, { "NH", "New Hampshire" },
	{ "NJ", "New Jersey" }, { "NM", "New Mexico" }, { "NY", "New York" }, { "NC", "North Carolina" },
	{ "ND", "North Dakota" }, { "OH", "Ohio" }, { "OK", "Oklahoma" }, { "OR", "Oregon" }, { "PA", "Pennsylvania" },
	{ "RI", "Rhode Island" }, { "SC", "South Carolina" }, { "SD", "South Dakota" }, { "TN", "Tennessee" },
	{ "TX", "Texas" }, { "UT", "Utah" }, { "VT", "Vermont" }, { "VA", "Virginia" }, { "WA", "Washington" },
	{ "WV", "West Virginia" }, { "WI", "Wisconsin" }, { "WY", "Wyoming" }, { "DC", "D C" },
	{ "PR", "Puerto Rico" }, { "GU", "Guam" }, { "VI", "the Virgin Islands" }, { 0, 0 } };

/* units: abbreviation (case-sensitive), singular, plural; longest first */
static const struct { const char *ab, *one, *many; } units[] = {
	{ "sq ft", "square foot", "square feet" }, { "sq. ft.", "square foot", "square feet" },
	{ "fl oz", "fluid ounce", "fluid ounces" }, { "fl. oz.", "fluid ounce", "fluid ounces" },
	{ "\xB0" "F", "degree Fahrenheit", "degrees Fahrenheit" }, { "\xB0" "C", "degree Celsius", "degrees Celsius" },
	{ "mph", "mile per hour", "miles per hour" }, { "mpg", "mile per gallon", "miles per gallon" },
	{ "psi", "p s i", "p s i" }, { "lbs", "pound", "pounds" }, { "lb", "pound", "pounds" },
	{ "oz", "ounce", "ounces" }, { "gal", "gallon", "gallons" }, { "ft", "foot", "feet" },
	{ "yd", "yard", "yards" }, { "mi", "mile", "miles" }, { "in.", "inch", "inches" },
	{ "qt", "quart", "quarts" }, { "pt", "pint", "pints" }, { "tsp", "teaspoon", "teaspoons" },
	{ "tbsp", "tablespoon", "tablespoons" }, { "km", "kilometer", "kilometers" }, { "kg", "kilogram", "kilograms" },
	{ 0, 0, 0 } };

static int lastch(obuf *o)
{
	size_t i = o->n;
	while (i > 0 && o->p[i - 1] == ' ') i--;
	return i ? (unsigned char)o->p[i - 1] : 0;
}
/* the word before the last comma in the output starts with a capital letter (a city name) */
static int city_before_comma(obuf *o)
{
	size_t i = o->n;
	while (i > 0 && o->p[i - 1] == ' ') i--;
	if (!i || o->p[i - 1] != ',') return 0;
	i--;
	while (i > 0 && o->p[i - 1] == ' ') i--;
	if (!i || !islet((unsigned char)o->p[i - 1])) return 0;
	{
		int cap = 0;
		while (i > 0 && (islet((unsigned char)o->p[i - 1]) || o->p[i - 1] == '.' || o->p[i - 1] == '\'')) { i--; if (isup((unsigned char)o->p[i])) cap = 1; }
		return cap;	/* Austin, / Coeur d'Alene, */
	}
}
static void date(obuf *o, int mo, int d, const char *y, int ylen)
{
	char b[16]; int k = 0;
	ostr(o, months[mo - 1]); ostr(o, " ");
	if (d >= 10) b[k++] = '0' + d / 10;
	b[k++] = '0' + d % 10; b[k] = 0; ostr(o, b);
	if (ylen) { ostr(o, ", "); oput(o, y, ylen); }
}

char *us_norm(const char *t)
{
	obuf o = { 0, 0, 0 };
	size_t i = 0, n = strlen(t);
	int depth = 0, after_state = 0;
	while (i < n)
	{
		unsigned char c = (unsigned char)t[i];
		int prev = i ? (unsigned char)t[i - 1] : 0;
		if (c == '[') depth++;
		if (c == ']' && depth > 0) { depth--; oput(&o, t + i, 1); i++; continue; }
		if (depth) { oput(&o, t + i, 1); i++; continue; }
		if (isaln(c) && after_state && !isdig(c)) after_state = 0;

		if (!isaln(prev))
		{
			int d1 = isdig(c) ? ndig(t, i, n) : 0;
			/* ISO date yyyy-mm-dd */
			if (d1 == 4 && i + 10 <= n && t[i+4] == '-' && ndig(t, i + 5, n) == 2 && t[i+7] == '-' && ndig(t, i + 8, n) == 2 &&
				(i + 10 == n || !isaln(t[i+10])))
			{
				int mo = (t[i+5] - '0') * 10 + t[i+6] - '0', d = (t[i+8] - '0') * 10 + t[i+9] - '0';
				if (mo >= 1 && mo <= 12 && d >= 1 && d <= 31) { date(&o, mo, d, t + i, 4); i += 10; continue; }
			}
			/* US date m/d/yyyy, m/d/yy */
			if ((d1 == 1 || d1 == 2) && i + d1 < n && t[i + d1] == '/')
			{
				size_t j = i + d1 + 1; int d2 = ndig(t, j, n);
				if ((d2 == 1 || d2 == 2) && j + d2 < n && t[j + d2] == '/')
				{
					size_t k = j + d2 + 1; int d3 = ndig(t, k, n);
					if ((d3 == 2 || d3 == 4) && (k + d3 == n || !isaln(t[k + d3])))
					{
						int mo = atoi(t + i), d = atoi(t + j);
						if (mo >= 1 && mo <= 12 && d >= 1 && d <= 31)
						{
							char y[8];
							if (d3 == 2) { int yy = atoi(t + k); y[0] = yy > 30 ? '1' : '2'; y[1] = yy > 30 ? '9' : '0'; y[2] = t[k]; y[3] = t[k+1]; }
							else memcpy(y, t + k, 4);
							date(&o, mo, d, y, 4); i = k + d3; continue;
						}
					}
				}
			}
			/* phone numbers: (555) 123-4567, 555-123-4567, 555.123.4567, 1-800-555-1234 */
			{
				size_t j = i; int lead1 = 0, paren = 0;
				if (c == '1' && i + 1 < n && (t[i+1] == '-' || t[i+1] == ' ') && i + 2 < n && (isdig(t[i+2]) || t[i+2] == '('))
					{ lead1 = 1; j = i + 2; }
				if (t[j] == '(') { paren = 1; j++; }
				if (ndig(t, j, n) == 3)
				{
					size_t a = j; j += 3;
					if (paren) { if (t[j] != ')') goto nophone; j++; if (t[j] == ' ') j++; }
					else { if (t[j] != '-' && t[j] != '.') goto nophone; j++; }
					if (ndig(t, j, n) == 3 && (t[j+3] == '-' || t[j+3] == '.') && ndig(t, j + 4, n) == 4 && (j + 8 == n || !isaln(t[j+8])))
					{
						if (lead1) ostr(&o, "1, ");
						if (!strncmp(t + a, "800", 3)) ostr(&o, "8 hundred");
						else odigits(&o, t + a, 3);
						ostr(&o, ", "); odigits(&o, t + j, 3); ostr(&o, ", "); odigits(&o, t + j + 4, 4);
						i = j + 8; continue;
					}
				}
			nophone:;
			}
			/* ZIP / ZIP+4: ddddd-dddd anywhere, ddddd right after a state */
			if (d1 == 5 && (i + 5 == n || !isaln(t[i+5]) ))
			{
				if (i + 10 <= n && t[i+5] == '-' && ndig(t, i + 6, n) == 4 && (i + 10 == n || !isaln(t[i+10])))
				{ odigits(&o, t + i, 5); ostr(&o, ", "); odigits(&o, t + i + 6, 4); i += 10; after_state = 0; continue; }
				if (after_state) { odigits(&o, t + i, 5); i += 5; after_state = 0; continue; }
			}
			/* state code after "City," */
			if (isup(c) && i + 1 < n && isup(t[i+1]) && (i + 2 == n || !islet(t[i+2])) && city_before_comma(&o))
			{
				int k;
				for (k = 0; states[k].code; k++)
					if (t[i] == states[k].code[0] && t[i+1] == states[k].code[1])
					{ ostr(&o, states[k].name); i += 2; after_state = 1; break; }
				if (states[k].code) continue;
			}
			/* street words after a capitalized word: Ave Blvd Rd Ln Pkwy Hwy Apt (with or without a period) */
			if (isup(c))
			{
				static const struct { const char *ab, *w; } st[] = { { "Ave", "Avenue" }, { "Blvd", "Boulevard" }, { "Rd", "Road" },
					{ "Ln", "Lane" }, { "Pkwy", "Parkway" }, { "Hwy", "Highway" }, { "Apt", "Apartment" }, { "Ste", "Suite" }, { 0, 0 } };
				static const struct { const char *ab, *w; } qd[] = { { "NW", "Northwest" }, { "NE", "Northeast" }, { "SW", "Southwest" },
					{ "SE", "Southeast" }, { 0, 0 } };
				int k, done = 0;
				for (k = 0; st[k].ab && !done; k++)
				{
					size_t L = strlen(st[k].ab);
					if (i + L <= n && !strncmp(t + i, st[k].ab, L) && (i + L == n || !islet(t[i + L])))
					{
						ostr(&o, st[k].w); i += L; if (i < n && t[i] == '.' && (i + 1 == n || t[i+1] == ' ')) i++; done = 1;
					}
				}
				for (k = 0; qd[k].ab && !done; k++)
					if (i + 2 <= n && t[i] == qd[k].ab[0] && t[i+1] == qd[k].ab[1] && (i + 2 == n || !islet(t[i+2])) && lastch(&o) != ',' && lastch(&o) != 0)
					{ ostr(&o, qd[k].w); i += 2; done = 1; }
				if (done) continue;
			}
			/* interstates I-95 */
			if (c == 'I' && i + 2 < n && t[i+1] == '-' && isdig(t[i+2]))
			{
				size_t j = i + 2; int L = ndig(t, j, n);
				if (j + L == n || !isaln(t[j + L]))
				{
					ostr(&o, "I ");
					if (L == 3 && t[j+1] == '0' && t[j+2] != '0') { char b[8] = { t[j], ' ', 'o', 'h', ' ', t[j+2], 0 }; ostr(&o, b); }
					else oput(&o, t + j, L);
					i = j + L; continue;
				}
			}
			/* number + unit */
			if (isdig(c) || ((c == '-' || c == '+') && i + 1 < n && isdig(t[i+1])))
			{
				size_t j = i, s0 = i, k2, u;
				int neg = 0;
				if (c == '-' || c == '+') { neg = (c == '-'); j++; s0 = j; }
				while (j < n && (isdig(t[j]) || ((t[j] == '.' || t[j] == ',') && j + 1 < n && isdig(t[j+1])))) j++;
				k2 = j;
				if (k2 < n && t[k2] == ' ') k2++;
				for (u = 0; units[u].ab; u++)
				{
					size_t L = strlen(units[u].ab);
					if (k2 + L <= n && !strncmp(t + k2, units[u].ab, L) && (k2 + L == n || !isaln(t[k2 + L])))
					{
						int one = (j - s0 == 1 && t[s0] == '1');
						if (neg) ostr(&o, "minus ");
						oput(&o, t + s0, j - s0); ostr(&o, " ");
						ostr(&o, one ? units[u].one : units[u].many);
						i = k2 + L; break;
					}
				}
				if (units[u].ab) continue;
				oput(&o, t + i, j - i); i = j; continue;
			}
		}
		if (!isaln(c) && c != ' ' && c != ',' && after_state) after_state = 0;
		oput(&o, t + i, 1); i++;
	}
	if (!o.p) { o.p = (char *)malloc(1); if (o.p) o.p[0] = 0; }
	return o.p;
}

#ifdef US_NORM_TEST
#include <stdio.h>
int main(void)
{
	char line[4096];
	while (fgets(line, sizeof line, stdin)) { char *r = us_norm(line); fputs(r, stdout); free(r); }
	return 0;
}
#endif
