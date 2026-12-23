#include <goffice/goffice.h>
#include <goffice/goffice-config.h>

#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>

static int n_bad;

#ifdef GOFFICE_WITH_DECIMAL64

// Classify _Decimal64 values with isfiniteD(), isnanD() and signbitD();
// the type-generic macros have no decimal branch.  The "double" reference
// values use plain isfinite() and isnan().

/* ------------------------------------------------------------------------- */

static int n_section_good, n_section_bad;
static char *subsection;
static gboolean subsection_printed;

static int
double_eq (double x, double y)
{
	return memcmp (&x, &y, sizeof(x)) == 0;
}

static int
decimal_eq (_Decimal64 x, _Decimal64 y)
{
	if (signbitD (x) != signbitD (y))
		return FALSE;

	if (isnanD (x) != isnanD (y))
		return FALSE;
	else if (isnanD (x))
		return TRUE;

	return x == y;
}

static void
start_section (const char *header)
{
	g_printerr ("-----------------------------------------------------------------------------\n");
	g_printerr ("Testing %s\n\n", header);

	n_section_good = n_section_bad = 0;
}

static void
set_subsection (const char *sub)
{
	g_free (subsection);
	subsection = g_strdup (sub);
	subsection_printed = FALSE;
}

static void
end_section (void)
{
	if (n_section_bad)
		g_printerr ("\n");
	g_printerr ("For this section: good: %d, bad: %d\n\n",
		    n_section_good, n_section_bad);
	set_subsection (NULL);
}

static void
good (void)
{
	n_section_good++;
}

static void
bad (void)
{
	if (subsection && !subsection_printed) {
		g_printerr ("Trouble with %s\n", subsection);
		subsection_printed = TRUE;
	}
	n_section_bad++;
	n_bad++;
}

/* ------------------------------------------------------------------------- */

// Tests that are known to fail with the current implementation are marked
// "xfail".  A failing xfail check is reported as XFAIL and does not affect
// the exit status.  A passing one is reported as XPASS and *is* a failure:
// it means the bug was fixed and the marker should be removed.  Setting the
// environment variable GO_DECIMAL_TEST_STRICT to anything but "0" makes
// XFAILs count as failures too, which is handy while working on a fix.

static gboolean strict_xfail;
static int n_xfail, n_section_xfail;

static void G_GNUC_PRINTF (2, 3)
test_true (gboolean ok, const char *fmt, ...)
{
	if (ok) {
		good ();
	} else {
		va_list args;
		char *msg;

		va_start (args, fmt);
		msg = g_strdup_vprintf (fmt, args);
		va_end (args);

		bad ();
		g_printerr ("Failed: %s\n", msg);
		g_free (msg);
	}
}

static void G_GNUC_PRINTF (2, 3)
test_xfail (gboolean ok, const char *fmt, ...)
{
	va_list args;
	char *msg;

	va_start (args, fmt);
	msg = g_strdup_vprintf (fmt, args);
	va_end (args);

	if (ok) {
		bad ();
		g_printerr ("XPASS: %s\n", msg);
		g_printerr ("      (fixed?  remove the xfail marker)\n");
	} else if (strict_xfail) {
		bad ();
		g_printerr ("Failed (known bug): %s\n", msg);
	} else {
		n_xfail++;
		n_section_xfail++;
		g_printerr ("XFAIL: %s\n", msg);
	}
	g_free (msg);
}

// Either test_true or test_xfail
static void G_GNUC_PRINTF (3, 4)
test_expect (gboolean xfail, gboolean ok, const char *fmt, ...)
{
	va_list args;
	char *msg;

	va_start (args, fmt);
	msg = g_strdup_vprintf (fmt, args);
	va_end (args);

	if (xfail)
		test_xfail (ok, "%s", msg);
	else
		test_true (ok, "%s", msg);
	g_free (msg);
}

// Decimal64 <-> raw encoding.  We assume BID, like go-decimal.c does.
static uint64_t
d64_bits (_Decimal64 x)
{
	uint64_t u;
	memcpy (&u, &x, sizeof (u));
	return u;
}

static _Decimal64
d64_from_bits (uint64_t u)
{
	_Decimal64 x;
	memcpy (&x, &u, sizeof (x));
	return x;
}

// Number of ulps (in the 16-digit sense) between got and want.  The
// non-finite cases return 0 for "same" and something huge for "different".
static _Decimal64
ulp_err (_Decimal64 got, _Decimal64 want)
{
	int e;

	if (!isfiniteD (got) || !isfiniteD (want))
		return decimal_eq (got, want) ? 0.dd : 1e30dd;
	if (want == 0)
		return got == 0 ? 0.dd : 1e30dd;

	(void)unscalbnD (want, &e);
	// want = m * 10^e with 0.1 <= |m| < 1, so a ulp is normally 10^(e-16),
	// but clamp so this stays finite (and meaningful) all the way down
	// into the denormal range, where the actual quantum is 10^-398.
	e -= DECIMAL64_DIG;
	if (e < -398)
		e = -398;
	return fabsD (got - want) / powD (10.dd, e);
}

static void
expect_eq (const char *what, _Decimal64 got, _Decimal64 want, gboolean xfail)
{
	test_expect (xfail, decimal_eq (got, want),
		     "%s = %.16Dg, expected %.16Dg", what, got, want);
}

static void
expect_close (const char *what, _Decimal64 got, _Decimal64 want,
	      int max_ulps, gboolean xfail)
{
	_Decimal64 u = ulp_err (got, want);
	test_expect (xfail, u <= max_ulps,
		     "%s = %.16Dg, expected %.16Dg (%.1Dg ulp off, max %d)",
		     what, got, want, u, max_ulps);
}

static void
expect_nan (const char *what, _Decimal64 got, gboolean xfail)
{
	test_expect (xfail, isnanD (got),
		     "%s = %.16Dg, expected NaN", what, got);
}

#define EQ(expr, want) expect_eq (#expr, (expr), (want), FALSE)
#define EQ_XF(expr, want) expect_eq (#expr, (expr), (want), TRUE)
#define CLOSE(expr, want, ulps) expect_close (#expr, (expr), (want), (ulps), FALSE)
#define CLOSE_XF(expr, want, ulps) expect_close (#expr, (expr), (want), (ulps), TRUE)
#define NAN_(expr) expect_nan (#expr, (expr), FALSE)
#define NAN_XF(expr) expect_nan (#expr, (expr), TRUE)

#define PINF ((_Decimal64)INFINITY)
#define NINF (-(_Decimal64)INFINITY)
#define QNAN ((_Decimal64)NAN)

// Small deterministic PRNG so that failures are reproducible.
static uint64_t rng_state = 0x9e3779b97f4a7c15ull;

static uint64_t
rng (void)
{
	// xorshift64*
	rng_state ^= rng_state >> 12;
	rng_state ^= rng_state << 25;
	rng_state ^= rng_state >> 27;
	return rng_state * 0x2545f4914f6cdd1dull;
}

static int
rng_range (int lo, int hi)
{
	return lo + (int)(rng () % (uint64_t)(hi - lo + 1));
}

static const uint64_t pow10u[20] = {
	1ull, 10ull, 100ull, 1000ull, 10000ull, 100000ull, 1000000ull,
	10000000ull, 100000000ull, 1000000000ull, 10000000000ull,
	100000000000ull, 1000000000000ull, 10000000000000ull,
	100000000000000ull, 1000000000000000ull, 10000000000000000ull,
	100000000000000000ull, 1000000000000000000ull,
	10000000000000000000ull
};

// A random 16-digit-or-less mantissa, with some interesting ones mixed in
static uint64_t
rng_mant (void)
{
	static const uint64_t special[] = {
		0, 1, 5, 9, 10, 15, 25, 50, 95, 99, 100, 500, 995, 999, 5000,
		999999999999999ull, 1000000000000000ull, 1000000000000001ull,
		4999999999999999ull, 5000000000000000ull, 5000000000000001ull,
		9007199254740991ull, 9007199254740992ull, 9007199254740993ull,
		9999999999999998ull, 9999999999999999ull
	};
	int nd;

	if (rng () % 4 == 0)
		return special[rng () % G_N_ELEMENTS (special)];

	nd = rng_range (1, 16);
	return pow10u[nd - 1] + rng () % (pow10u[nd] - pow10u[nd - 1]);
}

// Exact powers of ten, 10^0 ... 10^63
static _Decimal64 P10[64];

static void
init_p10 (void)
{
	if (P10[0] == 0) {
		P10[0] = 1;
		for (int i = 1; i < 64; i++)
			P10[i] = P10[i - 1] * 10;
	}
}

// Construct (-1)^neg * m * 10^e exactly, without going through any of the
// functions under test.  Requires m <= 9999999999999999 and |e| < 64.
static _Decimal64
mk (uint64_t m, int e, int neg)
{
	_Decimal64 x;

	init_p10 ();
	x = (_Decimal64)m;
	if (e >= 0)
		x *= P10[e];
	else
		x /= P10[-e];
	return neg ? -x : x;
}

// A zero with quantum exponent q, i.e., the member of the cohort of zero that
// has exponent q.  Requires -398 <= q <= 369.  Zero (0.dd) has exponent 0 and
// scalbnD adds to the exponent (IEEE 754-2008, 5.3.3).  The sign is
// negated afterwards, which keeps the exponent.  test_samequantum checks
// that this is right independently of scalbnD.
static _Decimal64
build_0 (int q, int neg)
{
	_Decimal64 z = scalbnD (0.dd, q);

	return neg ? -z : z;
}

// Same value (including the sign of zero) and the same quantum exponent,
// which together mean the same representation.
static int
same_rep (_Decimal64 a, _Decimal64 b)
{
	return decimal_eq (a, b) && samequantumD (a, b);
}

static int
test_eq (_Decimal64 a, _Decimal64 b)
{
	if (decimal_eq (a, b)) {
		good ();
		return 1;
	} else {
		bad ();
		g_printerr ("%.16Dg vs %.16Dg\n", a, b);
		return 0;
	}
}

static int
test_quad_eq (GOQuadD const *a, GOQuadD const *b, _Decimal64 maxerr)
{
	GOQuadD qd, qc;

	go_quad_subD (&qd, a, b);
	go_quad_absD (&qd, &qd);

	go_quad_initD (&qc, maxerr);
	go_quad_subD (&qd, &qd, &qc);

	if (go_quad_valueD (&qd) <= 0) {
		good ();
		return 1;
	} else {
		bad ();
		g_printerr ("Quad %.16Dg + %.16Dg\n", a->h, a->l);
		g_printerr ("  vs %.16Dg + %.16Dg\n", b->h, b->l);
		return 0;
	}
}

/* ------------------------------------------------------------------------- */

typedef struct {
	_Decimal64 *vals;
	int nvals;
} Corpus;

static Corpus *
corpus_new (int count)
{
	Corpus *res = g_new (Corpus, 1);
	res->nvals = count;
	res->vals = g_new (_Decimal64, res->nvals);
	return res;
}

static void
corpus_free (Corpus *corpus)
{
	g_free (corpus->vals);
	g_free (corpus);
}

static Corpus *
corpus_concat (Corpus *first, gboolean free_first,
	       Corpus *second, gboolean free_second)
{
	Corpus *res = corpus_new (first->nvals + second->nvals);

	memcpy (res->vals, first->vals, first->nvals * sizeof(_Decimal64));
	memcpy (res->vals + first->nvals, second->vals, second->nvals * sizeof(_Decimal64));

	if (free_first) corpus_free (first);
	if (free_second) corpus_free (second);

	return res;
}

static Corpus *
basic_corpus (void)
{
	static const _Decimal64 values64[] = {
		0.dd, 3.14dd, 0.123dd, 0.05dd, 1.5dd, 0.567dd, 999999999.5dd,
		100.dd, 1e20dd, 0.01dd, 1e-20dd, 0.1dd,
		0.3333333333333333dd, 0.5555555555555555dd, 0.9999999999999999dd,
		INFINITY, NAN,
		1e15dd, 999999999999999.9dd, 999999999999999.0dd,
		1e15dd + 1, 1e22dd,
		2.5dd, 1.5dd, // make sure we don't round-ties-to-even
		1.000000001dd,

		// Out of double range
		DECIMAL64_MAX,
		DECIMAL64_MIN,
	};
	Corpus *res = corpus_new (2 * G_N_ELEMENTS (values64));
	_Decimal64 *p;
	size_t i;

	for (i = 0, p = res->vals; i < G_N_ELEMENTS (values64); i++) {
		*p++ = values64[i];
		*p++ = -values64[i];
	}

	return res;
}

static Corpus *
linear_corpus (int count, _Decimal64 slope, _Decimal64 offset)
{
	Corpus *res = corpus_new (count);
	int i;

	for (i = 0; i < count; i++)
		res->vals[i] = i * slope + offset;

	return res;
}

static Corpus *
power_corpus (int count, _Decimal64 low, _Decimal64 f)
{
	Corpus *res = corpus_new (count);
	int i;

	for (i = 0; i < count; i++) {
		res->vals[i] = low;
		low *= f;
	}

	return res;
}

/* ------------------------------------------------------------------------- */

static void
test_rounding (const Corpus *corpus)
{
	start_section ("rounding operations (floor, ceil, round, trunc)");

	for (int v = 0; v < corpus->nvals; v++) {
		_Decimal64 x = corpus->vals[v];

		_Decimal64 f = floorD (x);
		_Decimal64 c = ceilD (x);
		_Decimal64 r = roundD (x);
		_Decimal64 t = truncD (x);
		double dx = x;
		int sanity;
		int qunderflow = (dx == 0) && (x != 0);
		int qoverflow = isfiniteD (x) && !isfinite (dx);
		int ok;

		sanity = isnanD (x)
			? 1
			: (f <= x && x <= c &&
			   (c == f || c == f + 1) &&
			   (r == f || r == c) &&
			   (x < 0 ? t == c : t == f) &&
			   r <= x + 0.5dd &&
			   r >= x - 0.5dd);
		if (qunderflow)
			ok = (r == 0 && (f == 0 || c == 0));
		else if (qoverflow)
			ok = (f == x && f == x);
		else
			ok = (double_eq (f, floor (dx)) &&
			      double_eq (r, round (dx)) &&
			      double_eq (c, ceil (dx)));

		if (ok && sanity) {
			good ();
		} else {
			uint64_t d64;
			memcpy (&d64, &x, sizeof (d64));

			bad ();
			g_printerr ("Error: 0x%08lx: %.16Dg -> (%.16Dg , %.16Dg , %.16Dg , %.16Dg)\n",
				    d64, x, f, r, c, t);
		}
	}

	end_section ();
}

static void
test_properties (const Corpus *corpus)
{
	start_section ("properties (isnanD, isfiniteD, signbitD)");

	for (int v = 0; v < corpus->nvals; v++) {
		_Decimal64 x = corpus->vals[v];

		int qnan = isnanD (x);
		int qfinite = isfiniteD (x);
		int qsign = signbitD (x);
		double dx = x;

		if (!!qnan == (x != x) &&
		    !!qfinite == (fabsD (x) <= DECIMAL64_MAX) &&
		    !!qsign == !!signbit (dx)) {
			good ();
		} else {
			uint64_t d64;
			memcpy (&d64, &x, sizeof (d64));

			bad ();
			g_printerr ("Error: 0x%08lx: %.16Dg -> %d %d %d\n",
				    d64, x, qnan, qfinite, qsign);
		}
	}

	end_section ();
}

static void
test_copysign (const Corpus *corpus)
{
	start_section ("copysign");

	for (int v1 = 0; v1 < corpus->nvals; v1++) {
		_Decimal64 x1 = corpus->vals[v1];
		for (int v2 = 0; v2 < corpus->nvals; v2++) {
			_Decimal64 x2 = corpus->vals[v2];

			_Decimal64 y = copysignD (x1, x2);
			if (decimal_eq (fabsD (y), fabsD (x1)) &&
			    signbitD (y) == signbitD (x2))
				good ();
			else {
				bad ();
				g_printerr ("Failed for %.16Dg  %.16Dg\n", x1, x2);
			}
		}
	}

	end_section ();
}


static void
test_nextafter (void)
{
	_Decimal64 m;
	start_section ("nextafter");

	m = nextafterD (0, 4);
	test_eq (m, 1e-398dd);
	test_eq (nextafterD (0, -4), -1e-398dd);
	test_eq (nextafterD (nextafterD (0, +4), -4), 0.dd);
	test_eq (nextafterD (nextafterD (0, -4), +4), -0.dd);
	test_eq (nextafterD (1111111111111111.dd, INFINITY), 1111111111111112.dd);
	test_eq (nextafterD (-1111111111111111.dd, INFINITY), -1111111111111110.dd);
	test_eq (nextafterD (1000000000000000.dd, INFINITY), 1000000000000001.dd);
	test_eq (nextafterD (1000000000000000.dd, -INFINITY),999999999999999.9dd);
	test_eq (nextafterD (1000000000000000e-10dd, INFINITY), 1000000000000001e-10dd);
	test_eq (nextafterD (1000000000000000e-10dd, -INFINITY), 999999999999999.9e-10dd);
	test_eq (nextafterD (1000000000000000e+99dd, INFINITY), 1000000000000001e+99dd);
	test_eq (nextafterD (1000000000000000e+99dd, -INFINITY), 999999999999999.9e+99dd);
	test_eq (nextafterD (1000000000000001.dd, INFINITY), 1000000000000002.dd);
	test_eq (nextafterD (999999999999999.dd, +INFINITY), 999999999999999.1dd);
	test_eq (nextafterD (999999999999999.9dd, +INFINITY), 1000000000000000.dd);
	test_eq (nextafterD (INFINITY, INFINITY), INFINITY);
	test_eq (nextafterD (-INFINITY, -INFINITY), -INFINITY);
	test_eq (nextafterD (INFINITY, NAN), NAN);
	test_eq (nextafterD (m, 1), 2 * m);
	test_eq (nextafterD (2 * m, 0), m);
	test_eq (nextafterD (9 * m, 1), 10 * m);
	test_eq (nextafterD (10 * m, 1), 11 * m);
	test_eq (nextafterD (DECIMAL64_MAX / 10, INFINITY),
		 DECIMAL64_MAX / 10 + DECIMAL64_MAX / 1e17dd);
	test_eq (nextafterD (DECIMAL64_MAX, INFINITY), INFINITY);
	test_eq (nextafterD (-DECIMAL64_MAX, -INFINITY), -INFINITY);
	test_eq (nextafterD (INFINITY, 0), DECIMAL64_MAX);

	end_section ();
}

static void
test_modf (const Corpus *corpus)
{
	start_section ("modf");

	for (int v = 0; v < corpus->nvals; v++) {
		_Decimal64 x = corpus->vals[v];
		_Decimal64 y, z;

		z = modfD (x, &y);

		test_eq (y, copysignD (truncD (x), x));
		test_eq (z, copysignD (fabsD (x) == go_pinfD ? 0 : x - truncD (x), x));
	}

	end_section ();
}

static void
test_log (const char *name, int base, const Corpus *corpus)
{
	double (*fn_double) (double);
	_Decimal64 (*fn_decimal) (_Decimal64);

	start_section (name);

	switch (base) {
	default:
	case 2: fn_decimal = log2D; fn_double = log2; break;
	case 3: fn_decimal = logD; fn_double = log; break;
	case 10: fn_decimal = log10D; fn_double = log10; break;
	}

	for (int v = 0; v < corpus->nvals; v++) {
		_Decimal64 x = corpus->vals[v], y = fn_decimal (x);
		double dx = x, dy = fn_double (dx);
		gboolean ok;
		int qunderflow = (dx == 0) && (x != 0);
		int qoverflow = isfiniteD (x) && !isfinite (dx);

		if (fabsD (x - 1) < 0.01dd)
			continue;

		if (x < 0)
			ok = isnanD (y);
		else if (qunderflow)
			ok = isfiniteD (y) && y <= (_Decimal64)(fn_double (DBL_MIN));
		else if (qoverflow)
			ok = isfiniteD (y) && y >= (_Decimal64)(fn_double (DBL_MAX));
		else {
			ok = (!!isfiniteD (y) == !!isfinite (dy) &&
			      !!isnanD (y) == !!isnan (dy) &&
			      !!signbitD (y) == !!signbit (dy) &&
			      (y == 0) == (dy == 0));

			if (ok && isfinite (dy)) {
				ok = ((y == floorD (y)) == (dy == floor (dy)));

				if (ok && y != 0) {
					_Decimal64 d = y - (_Decimal64)dy;
					ok = fabsD (d / y) < 1e-10dd;
				}
			}
		}

		if (ok)
			good ();
		else {
			bad ();
			g_printerr ("Failed for %.16Dg -- got %.16Dg vs %.16g\n", x, y, dy);
		}
	}

	end_section ();
}

// Non-canonical encodings, here a coefficient of 2^53 + 2^51 - 1, which is
// at least 10^16, are zeros.  IEEE 754-2008, 3.5.2, maps them to the canonical
// encoding with coefficient zero, so the exponent is the one that is encoded.
// Needs -398 <= q <= 369.  This is an encoding test, so we do use the encoding.
static _Decimal64
build_noncanonical (int q, int neg)
{
	return d64_from_bits (((uint64_t)neg << 63) | ((uint64_t)3 << 61) |
			      ((uint64_t)(q + 398) << 51) | (((uint64_t)1 << 51) - 1));
}

static void
test_noncanonical (void)
{
	static const int qs[] = { -398, -397, -300, -1, 0, 1, 100, 368, 369 };
	static const int ns[] = { 0, 1, -1, 10, -10, 700, -700, G_MAXINT, G_MININT };

	start_section ("noncanonical encodings");

	for (unsigned i = 0; i < G_N_ELEMENTS (qs); i++) {
		for (int neg = 0; neg < 2; neg++) {
			int q = qs[i];
			_Decimal64 x = build_noncanonical (q, neg);

			// A zero with the encoded exponent
			test_true (x == 0 && !!signbitD (x) == neg, "noncanonical %d is a zero of the right sign", q);
			test_true (samequantumD (x, build_0 (q, neg)), "noncanonical zero with exponent %d, quantum", q);
			test_true (q == 369 || !samequantumD (x, build_0 (q + 1, neg)), "noncanonical zero with exponent %d, not next", q);

			// scalbnD moves the exponent, like for any other zero
			for (unsigned j = 0; j < G_N_ELEMENTS (ns); j++) {
				long long sum = (long long)q + ns[j];
				int want_q = CLAMP (sum, -398, 369);
				_Decimal64 got = scalbnD (x, ns[j]);

				test_true (same_rep (got, build_0 (want_q, neg)),
					   "scalbnD (noncanonical zero with exponent %d, %d), expected exponent %d (same exponent: %d)",
					   q, ns[j], want_q, samequantumD (got, build_0 (want_q, neg)));
			}

			// ... and so do the arithmetic operations, in whatever way
			// the preferred exponent for them is defined: zero times 1
			// plus 5 has exponent min (q, 0), and the hardware agrees
			{
				_Decimal64 one = 1.dd, five = 5.dd;
				_Decimal64 got = fmaD (x, one, five);
				_Decimal64 want = x * one + five;

				test_true (same_rep (got, want),
					   "fmaD (noncanonical zero with exponent %d, 1, 5): exponent differs from hardware (same exponent: %d)",
					   q, samequantumD (got, want));
			}
		}
	}

	end_section ();
}

static void
test_samequantum (void)
{
	// Mostly from the "samequantum" tests of the General Decimal
	// Arithmetic test suite, and the examples of ISO/IEC TS 18661-2.
	static const struct { const char *x, *y; int want; } t[] = {
		{ "1.23", "0.01", 1 },
		{ "1.234", "0.01", 0 },
		{ "1.000", "1.00", 0 },
		{ "1", "1.0", 0 },
		{ "1", "10e-1", 0 },
		{ "1e0", "1e0", 1 },
		{ "10", "1e1", 0 },
		{ "7", "-7", 1 },
		{ "7e3", "-7e3", 1 },
		{ "7e3", "7", 0 },
		{ "7e-3", "7", 0 },
		{ "7e-3", "-7e-3", 1 },
		{ "-7", "7e3", 0 },
		// Different values, same quantum exponent
		{ "123e5", "7e5", 1 },
		{ "9999999999999999e-3", "1e-3", 1 },
		// The extremes
		{ "1e-398", "9999999999999999e-398", 1 },
		{ "1e369", "9999999999999999e369", 1 },
		{ "1e-398", "1e369", 0 },
		{ "1e-397", "1e-398", 0 },
		{ "1e368", "1e369", 0 },
		// Finite and special
		{ "inf", "inf", 1 },
		{ "inf", "-inf", 1 },
		{ "-inf", "-inf", 1 },
		{ "inf", "nan", 0 },
		{ "nan", "nan", 1 },
		{ "-nan", "nan", 1 },
		{ "nan", "-7e3", 0 },
		{ "nan", "7", 0 },
		{ "inf", "-7e3", 0 },
		{ "inf", "7", 0 },
		{ "-inf", "7e-3", 0 },
	};
	_Decimal64 snan = __builtin_nansd64 ("");

	start_section ("samequantumD");

	for (unsigned i = 0; i < G_N_ELEMENTS (t); i++) {
		_Decimal64 x = strtoDd (t[i].x, NULL);
		_Decimal64 y = strtoDd (t[i].y, NULL);
		int got = !!samequantumD (x, y);
		int got_rev = !!samequantumD (y, x);

		test_true (got == t[i].want && got_rev == t[i].want,
			   "samequantumD (%s, %s) = %d, reversed %d, expected %d",
			   t[i].x, t[i].y, got, got_rev, t[i].want);
	}

	// First check build_0, which the rest of the tests use for zeros.  Its
	// exponent must be the one asked for, which we find out by comparing
	// with a non-zero number, as strtoDd keeps the exponent of those.
	for (int q = -398; q <= 369; q++) {
		char buf[32];
		_Decimal64 ref;

		g_snprintf (buf, sizeof (buf), "1e%d", q);
		ref = strtoDd (buf, NULL);
		for (int neg = 0; neg < 2; neg++) {
			_Decimal64 z = build_0 (q, neg);

			test_true (z == 0 && !!signbitD (z) == neg && samequantumD (z, ref),
				   "build_0 (%d, %d) is not a %czero with that exponent",
				   q, neg, neg ? '-' : '+');
		}
	}

	// Zeros have quantum exponents too.  Sign is irrelevant.
	for (int q1 = -398; q1 <= 369; q1 += 37)
		for (int q2 = -398; q2 <= 369; q2 += 41)
			for (int n = 0; n < 4; n++) {
				_Decimal64 x = build_0 (q1, n & 1);
				_Decimal64 y = build_0 (q2, n >> 1);

				test_true (!!samequantumD (x, y) == (q1 == q2),
					   "samequantumD (zero with exponent %d, zero with exponent %d)", q1, q2);
			}

	// ... which can be the same as that of a non-zero number
	test_true (samequantumD (build_0 (-3, 0), strtoDd ("1234e-3", NULL)), "0e-3 and 1234e-3");
	test_true (samequantumD (build_0 (5, 1), strtoDd ("-9e5", NULL)), "-0e5 and -9e5");
	test_true (!samequantumD (build_0 (5, 0), strtoDd ("9e4", NULL)), "0e5 and 9e4");

	// Signalling NaNs are NaNs
	test_true (samequantumD (snan, snan), "sNaN, sNaN");
	test_true (samequantumD (snan, (_Decimal64)NAN), "sNaN, NaN");
	test_true (!samequantumD (snan, (_Decimal64)INFINITY), "sNaN, inf");
	test_true (!samequantumD (snan, 1.dd), "sNaN, 1");

	// Same value does not mean same quantum exponent, and the same quantum
	// exponent does not mean the same value.  Values built by scaling an
	// integer, which has exponent 0.
	for (int i = 0; i < 5000; i++) {
		int e = rng_range (-390, 360);
		uint64_t m = rng_mant ();
		_Decimal64 x = scalbnD ((_Decimal64)m, e);
		_Decimal64 y = scalbnD ((_Decimal64)rng_mant (), e);
		_Decimal64 z = scalbnD ((_Decimal64)m, e + 1);
		_Decimal64 w = scalbnD ((_Decimal64)m, e - 1);

		test_true (samequantumD (x, y), "same exponent %d", e);
		test_true (samequantumD (x, -y), "same exponent %d, sign", e);
		test_true (!samequantumD (x, z), "exponents %d and %d", e, e + 1);
		test_true (!samequantumD (x, w), "exponents %d and %d", e, e - 1);
		// A value with a different exponent that is numerically the
		// same, when there is room for it
		if (m <= 999999999999999 && e > -398) {
			_Decimal64 v = scalbnD ((_Decimal64)(m * 10), e - 1);

			test_true (v == x && !samequantumD (x, v),
				   "%llu e%d and %llu e%d", (unsigned long long)m, e,
				   (unsigned long long)m * 10, e - 1);
		}
	}

	end_section ();
}

static void
test_scalbn (void)
{
	_Decimal64 x;
	int i;

	start_section ("scalbn");

	test_eq (scalbnD (0.1234567890123456dd, 10), 1234567890.123456dd);

	test_eq (scalbnD (0.0dd, G_MAXINT), 0.0dd);
	test_eq (scalbnD (0.0dd, G_MININT), 0.0dd);
	test_eq (scalbnD (0.0dd, 0), 0.0dd);
	test_eq (scalbnD (-0.0dd, G_MAXINT), -0.0dd);
	test_eq (scalbnD (-0.0dd, G_MININT), -0.0dd);

	test_eq (scalbnD ((_Decimal64)INFINITY, G_MAXINT), (_Decimal64)INFINITY);
	test_eq (scalbnD ((_Decimal64)INFINITY, G_MININT), (_Decimal64)INFINITY);
	test_eq (scalbnD ((_Decimal64)INFINITY, 0), (_Decimal64)INFINITY);
	test_eq (scalbnD (-(_Decimal64)INFINITY, G_MAXINT), -(_Decimal64)INFINITY);
	test_eq (scalbnD (-(_Decimal64)INFINITY, G_MININT), -(_Decimal64)INFINITY);

	test_eq (scalbnD ((_Decimal64)NAN, G_MAXINT), (_Decimal64)NAN);
	test_eq (scalbnD ((_Decimal64)NAN, G_MININT), (_Decimal64)NAN);
	test_eq (scalbnD ((_Decimal64)NAN, 0), (_Decimal64)NAN);
	test_eq (scalbnD (-(_Decimal64)NAN, G_MAXINT), -(_Decimal64)NAN);
	test_eq (scalbnD (-(_Decimal64)NAN, G_MININT), -(_Decimal64)NAN);

	test_eq (scalbnD (1e-398dd, 398 + 369), 1e369dd);
	test_eq (scalbnD (1e-398dd, 398 + 384), 1e384dd);
	test_eq (scalbnD (1e-398dd, 398 + 384 + 1), (_Decimal64)INFINITY);
	test_eq (scalbnD (1e384dd, -398 - 384), 1e-398dd);
	test_eq (scalbnD (9999999999999999e369dd, -369 - 383), 9999999999999999e-383dd);
	test_eq (scalbnD (1e384dd, -398 - 384 - 1), 0.dd);
	test_eq (scalbnD (-1e384dd, -398 - 384 - 1), -0.dd);
	test_eq (scalbnD (5e384dd, -398 - 384 - 1), 1e-398dd);

	test_eq (scalbnD (5e-398dd, -1), 1e-398dd);
	test_eq (scalbnD (5000000000000000e-398dd, -16), 1e-398dd);

	x = 1.dd;
	for (i = 0; i <= 384; i++) {
		test_eq (scalbnD (1.dd, i), x);
		test_eq (powD (10.dd, i), x);
		x *= 10;
	}

	// IEEE 754-2008, 5.3.3: the preferred exponent of scaleB (x, N) is
	// Q(x) + N.  That holds for zero too, which has a representation for
	// every exponent.  The values are equal, so compare the quantum
	// exponents too.
	{
		static const int qs[] = { -398, -300, -1, 0, 1, 100, 369 };
		static const int ns[] = { 0, 1, -1, 10, -10, 100, -100, 700, -700, 5000, -5000,
					  G_MAXINT, G_MININT };

		for (unsigned i = 0; i < G_N_ELEMENTS (qs); i++) {
			for (unsigned j = 0; j < G_N_ELEMENTS (ns); j++) {
				for (int neg = 0; neg < 2; neg++) {
					int q = qs[i], n = ns[j];
					_Decimal64 x = build_0 (q, neg);
					_Decimal64 got = scalbnD (x, n);
					long long sum = (long long)q + n;
					int want_q = CLAMP (sum, -398, 369);
					_Decimal64 want = build_0 (want_q, neg);

					test_true (same_rep (got, want),
						   "scalbnD (%czero with exponent %d, %d), expected zero with exponent %d",
						   neg ? '-' : '+', q, n, want_q);
				}
			}
		}
	}

	// ... and for a non-zero number the coefficient is kept as long as
	// the exponent stays in range.  strtoDd keeps the representation.
	{
		static const struct { const char *x; int n; const char *want; } t[] = {
			{ "123e0", 5, "123e5" },
			{ "123e0", -5, "123e-5" },
			{ "1230e0", -1, "1230e-1" },
			{ "1.00", 3, "100e1" },
			{ "-7e-100", 50, "-7e-50" },
			{ "123e-398", 0, "123e-398" },
			{ "123e369", 0, "123e369" },
			// Too large an exponent is compensated for by zeros in the coefficient
			{ "123e369", 1, "1230e369" },
			{ "123e0", 369, "123e369" },
			{ "123e0", 370, "1230e369" },
			{ "123e0", 382, "1230000000000000e369" },
			{ "-123e0", 382, "-1230000000000000e369" },
			// ... until it doesn't fit: 1.23e385 > 9.999999999999999e384
			{ "123e0", 383, "inf" },
			{ "-123e0", 383, "-inf" },
			{ "1e0", 384, "1000000000000000e369" },
			// ... and too small makes it subnormal: digits are lost
			{ "1234e-398", -1, "123e-398" },
			{ "1234e-398", -2, "12e-398" },
			{ "1234e-397", -1, "1234e-398" },
			{ "9999999999999999e-398", -15, "10e-398" },
		};

		for (unsigned i = 0; i < G_N_ELEMENTS (t); i++) {
			_Decimal64 x = strtoDd (t[i].x, NULL);
			_Decimal64 got = scalbnD (x, t[i].n);
			_Decimal64 want = strtoDd (t[i].want, NULL);

			test_true (same_rep (got, want),
				   "scalbnD (%s, %d) = %.16Dg, expected %s (same exponent: %d)",
				   t[i].x, t[i].n, got, t[i].want, samequantumD (got, want));
		}
	}

	// Underflow to zero gives the zero with the smallest exponent
	for (int neg = 0; neg < 2; neg++) {
		_Decimal64 x = neg ? -1e384dd : 1e384dd;
		_Decimal64 y = neg ? -1e-398dd : 1e-398dd;
		_Decimal64 z;

		z = scalbnD (x, -398 - 384 - 1);
		test_true (same_rep (z, build_0 (-398, neg)),
			   "scalbnD (%.16Dg, ...) is not zero with exponent -398", x);
		z = scalbnD (x, G_MININT);
		test_true (same_rep (z, build_0 (-398, neg)),
			   "scalbnD (%.16Dg, G_MININT) is not zero with exponent -398", x);
		z = scalbnD (y, -1);
		test_true (same_rep (z, build_0 (-398, neg)),
			   "scalbnD (%.16Dg, -1) is not zero with exponent -398", y);
	}

	// Scaling by zero gives back the argument, whatever it is
	for (int q = -398; q <= 369; q += 17)
		for (int neg = 0; neg < 2; neg++) {
			_Decimal64 x = build_0 (q, neg);
			_Decimal64 y = scalbnD (x, 0);

			test_true (same_rep (x, y),
				   "scalbnD (zero with exponent %d, 0) changed it", q);
		}

	end_section ();
}



static void
test_oneargs (const Corpus *corpus)
{
	static const struct {
		const char *name;
		_Decimal64 (*fn_decimal) (_Decimal64);
		double (*fn_double) (double);
	} funcs[] = {
		{ "acosD", acosD, acos },
		{ "acoshD", acoshD, acosh },
		{ "asinD", asinD, asin },
		{ "asinhD", asinhD, asinh },
		{ "atanD", atanD, atan },
		{ "atanhD", atanhD, atanh },
		{ "cbrtD", cbrtD, cbrt },
		{ "ceilD", ceilD, ceil },
		{ "cosD", cosD, cos },
		{ "coshD", coshD, cosh },
		{ "erfD", erfD, erf },
		{ "erfcD", erfcD, erfc },
		{ "expD", expD, exp },
		{ "expm1D", expm1D, expm1 },
		{ "fabsD", fabsD, fabs },
		{ "floorD", floorD, floor },
		{ "lgammaD", lgammaD, lgamma },
		// { "log10D", log10D, log10 },
		// { "log1pD", log1pD, log1p },
		// { "log2D", log2D, log2 },
		// { "logD", logD, log },
		{ "roundD", roundD, round },
		{ "sinD", sinD, sin },
		{ "sinhD", sinhD, sinh },
		{ "sqrtD", sqrtD, sqrt },
		{ "tanD", tanD, tan },
		{ "tanhD", tanhD, tanh },
		{ "truncD", truncD, trunc },
	};

	start_section ("one-arg functions");

	for (unsigned f = 0; f < G_N_ELEMENTS (funcs); f++) {
		set_subsection (funcs[f].name);
		for (int v = 0; v < corpus->nvals; v++) {
			_Decimal64 x = corpus->vals[v], y;
			double dx = x, dy;
			int ok;
			int qunderflow = (dx == 0) && (x != 0);
			int qoverflow = isfiniteD (x) && !isfinite (dx);
			_Decimal64 tol = 1e-10dd;

			if (qunderflow || qoverflow)
				continue;

			// Going through double doesn't work well here
			if (funcs[f].fn_decimal == atanhD &&
			    fabsD (fabsD (x) - 1) <= 1e-15dd)
				tol = 1e-2dd;

			y = funcs[f].fn_decimal (x);
			dy = funcs[f].fn_double (dx);

			//g_printerr ("%.16Dg  %.16Dg\n", x, y);
			//g_printerr ("%.16g  %.16g\n", dx, dy);

			ok = (!!isfiniteD (y) == !!isfinite (dy) &&
			      !!isnanD (y) == !!isnan (dy) &&
			      !!signbitD (y) == !!signbit (dy) &&
			      (y == 0) == (dy == 0));

			if (ok && isfinite (dy) && y != 0) {
				_Decimal64 d = y - (_Decimal64)dy;
				ok = fabsD (d / y) < tol;
			}

			if (ok)
				good ();
			else {
				g_printerr ("Failed for %.16Dg\n", x);
				test_eq (y, dy);
			}
		}
	}

	end_section ();
}


static void
test_dtoa (const Corpus *corpus)
{
	static const char *fmts[] = {
		"=^.0f", "=^.1f", "=^.2f", "=^.3f", "=^.4f",
		"=^.5f", "=^.6f", "=^.7f", "=^.8f", "=^.9f",
		"=^.0e", "=^.1e", "=^.2e", "=^.3e", "=^.4e",
		"=^.5e", "=^.6e", "=^.7e", "=^.8e", "=^.9e",
		"=^.0g", "=^.1g", "=^.2g", "=^.3g", "=^.4g",
		"=^.5g", "=^.6g", "=^.7g", "=^.8g", "=^.9g",
	};
	const int nfmts = G_N_ELEMENTS (fmts);
	GString *s1, *s2;

	start_section ("go_dtoa");

	s1 = g_string_new (NULL);
	s2 = g_string_new (NULL);

	g_assert (strlen (GO_DECIMAL64_MODIFIER) == 1);

	if (0) {
		_Decimal64 d = .567dd;
		g_printerr ("[%.0f]\n", (double)d);
		go_dtoa (s1, "=^.0Df", d);
		g_printerr ("[%s]\n", s1->str);
		return;
	}

	for (int f = 0; f < nfmts; f++) {
		const char *fmt = fmts[f];
		int lfmt = strlen (fmt);
		gboolean fstyle = g_ascii_toupper (fmt[lfmt - 1]) == 'F';
		char fmt2[100];
		strcpy (fmt2, fmt);
		fmt2[lfmt + 1] = 0;
		fmt2[lfmt + 0] = fmt2[lfmt - 1];
		fmt2[lfmt - 1] = GO_DECIMAL64_MODIFIER[0];

		set_subsection (fmt);

		for (int v = 0; v < corpus->nvals; v++) {
			_Decimal64 x = corpus->vals[v];
			double dx = x;
			int qunderflow = (dx == 0) && (x != 0);
			int qoverflow = isfiniteD (x) && !isfinite (dx);

			if (qunderflow || qoverflow)
				continue;

			if (fstyle && fabsD (x) > 0 && isfiniteD (x) &&
			    log10D (fabsD (x)) > 8)
				continue;

			go_dtoa (s1, fmt, dx);
			go_dtoa (s2, fmt2, x);
			if (g_string_equal (s1, s2)) {
				good ();
			} else {
				bad ();
				g_printerr ("Got [%s], expected [%s] [%.20g]\n",
					    s2->str, s1->str, dx);
			}
		}
	}
	g_string_free (s1, TRUE);
	g_string_free (s2, TRUE);

	end_section ();
}

static void
test_pow (const Corpus *corpus1, const Corpus *corpus2)
{
	start_section ("pow");

	for (int v1 = 0; v1 < corpus1->nvals; v1++) {
		_Decimal64 x1 = corpus1->vals[v1];
		double dx1 = x1;
		int qunderflow1 = (dx1 == 0) && (x1 != 0);
		int qoverflow1 = isfiniteD (x1) && !isfinite (dx1);

		if (qunderflow1 || qoverflow1)
			continue;

		for (int v2 = 0; v2 < corpus2->nvals; v2++) {
			_Decimal64 x2 = corpus2->vals[v2];
			double dx2 = x2;
			int qunderflow2 = (dx2 == 0) && (x2 != 0);
			int qoverflow2 = isfiniteD (x2) && !isfinite (dx2);
			gboolean ok;

			if (qunderflow2 || qoverflow2)
				continue;

			if (x1 < 0 && x2 < 0 &&
			    isfiniteD (x1) &&
			    isfiniteD (x2) && x2 == floorD (x2) &&
			    fmodD (x2, 2.dd) != fmodD (dx2, 2.dd))
				continue;

			double dy = pow (dx1, dx2);
			_Decimal64 y = powD (x1, x2);

			// Both sides must agree on NaN.  The sign is not
			// compared there, a NaN's sign being meaningless;
			// the other two branches do compare it, explicitly
			// and inside decimal_eq() respectively.
			if (isnanD (y) || isnan (dy))
				ok = isnanD (y) && isnan (dy);
			else if (!isfiniteD (y) || !isfinite (dy))
				ok = (!isfiniteD (y) && !isfinite (dy) &&
				      !!signbitD (y) == !!signbit (dy));
			else
				ok = ulp_err (y, dy) <= 60;  // That's a lot, but it is dy that is off.

			if (ok) {
				good ();
			} else {
				bad ();
				g_printerr ("Failed for %.16Dg  %.16Dg\n", x1, x2);
				g_printerr ("Got %.16Dg vs %.16g (%.1Dg ulp off)\n", y, dy, ulp_err (y, dy));
			}
		}
	}

	end_section ();
}

static void
test_pow2 (void)
{
	start_section ("pow2");

	for (int i = -1400; i < 1300; i++) {
		_Decimal64 tti = go_pow2D (i);
		gboolean ok;
		if (i >= -1022 && i <= 1023)
			ok = decimal_eq (tti, (_Decimal64)go_pow2 (i));
		else if (i >= 1024 && i <= 1278)
			ok = fabsD (log2D (tti) - i) < 0.01dd;  // thus not inf
		else if (i >= 1279)
			ok = (tti == go_pinfD);
		else if (i >= -1317 && i <= -1023)
			ok = fabsD (log2D (tti) - i) < 0.01dd;  // thus not zero
		else if (i >= -1322 && i <= -1018)
			// Way into denormal land
			ok = fabsD (log2D (tti) - i) < 0.49dd;  // thus not zero
		else if (i == -1323)
			// 2^-1323 == 2^-1322, strangely enough
			ok = tti > 0.0dd;
		else
			ok = decimal_eq (tti, 0.0dd);

		if (ok) {
			good ();
		} else {
			bad ();
			g_printerr ("Failed for %d; got %.16Dg\n", i, tti);
		}
	}

	end_section ();
}

static void
test_atan2 (const Corpus *corpus1, const Corpus *corpus2)
{
	start_section ("atan2");

	for (int v1 = 0; v1 < corpus1->nvals; v1++) {
		_Decimal64 x1 = corpus1->vals[v1];
		double dx1 = x1;

		for (int v2 = 0; v2 < corpus2->nvals; v2++) {
			_Decimal64 x2 = corpus2->vals[v2];
			_Decimal64 q = x1 / x2;
			double dx2 = x2;
			gboolean ok;

			double dy = (q == 0)
				? copysign (x2 > 0 ? 0 : M_PI, dx1)
				: (!isfiniteD (x1)
				   ? atan2 (dx1, x2 / 1e100dd)
				   : (x2 == 0 && x1 != 0
				      ? atan2 (x1 > 0 ? 1 : -1, dx2)
				      : (dx1 == 0 && dx2 == 0
					 ? atan2 (x1 * 1e100dd, x2 * 1e100dd)
					 : atan2 (dx1, dx2))));
			_Decimal64 y = atan2D (x1, x2);

			// Same three branches as test_pow.
			if (isnanD (y) || isnan (dy))
				ok = isnanD (y) && isnan (dy);
			else if (!isfiniteD (y) || !isfinite (dy))
				ok = (!isfiniteD (y) && !isfinite (dy) &&
				      !!signbitD (y) == !!signbit (dy));
			else if (dy == 0 && fabsD (y) <= (_Decimal64)DBL_MIN)
				ok = (!!signbitD (y) == !!signbit (dy));
			else
				ok = ulp_err(y, dy) <= 2;

			if (ok) {
				good ();
			} else {
				bad ();
				g_printerr ("Failed for %.16Dg  %.16Dg\n", x1, x2);
				g_printerr ("Got %.16Dg vs %.16g\n", y, dy);
			}
		}
	}

	end_section ();
}

static void
test_hypot (const Corpus *corpus1, const Corpus *corpus2)
{
	start_section ("hypot");

	for (int v1 = 0; v1 < corpus1->nvals; v1++) {
		_Decimal64 x1 = corpus1->vals[v1];
		double dx1 = x1;

		int qunderflow1 = (dx1 == 0) && (x1 != 0);
		int qoverflow1 = isfiniteD (x1) && !isfinite (dx1);

		if (qunderflow1 || qoverflow1)
			continue;

		for (int v2 = 0; v2 < corpus2->nvals; v2++) {
			_Decimal64 x2 = corpus2->vals[v2];
			double dx2 = x2;
			int qunderflow2 = (dx2 == 0) && (x2 != 0);
			int qoverflow2 = isfiniteD (x2) && !isfinite (dx2);
			gboolean ok;

			if (qunderflow2 || qoverflow2)
				continue;

			double dy = hypot (dx1, dx2);
			_Decimal64 y = hypotD (x1, x2);

			// Same three branches as test_pow, but hypot() is
			// never negative, so the finite branch needs no
			// sign check of its own.
			if (isnanD (y) || isnan (dy))
				ok = isnanD (y) && isnan (dy);
			else if (!isfiniteD (y) || !isfinite (dy))
				ok = (!isfiniteD (y) && !isfinite (dy) &&
				      !!signbitD (y) == !!signbit (dy));
			else {
				_Decimal64 y2 = dy;
				_Decimal64 diff = y - y2;
				if (fabsD (diff) <= y * 1e-15dd)
					ok = TRUE;
				else
					ok = decimal_eq (y, dy);
			}

			if (ok) {
				good ();
			} else {
				bad ();
				g_printerr ("Failed for %.16Dg  %.16Dg\n", x1, x2);
				g_printerr ("Got %.16Dg vs %.16g\n", y, dy);
			}
		}
	}

	end_section ();
}

static void
test_fmod (const Corpus *corpus1, const Corpus *corpus2)
{
	start_section ("fmodD");

	for (int v1 = 0; v1 < corpus1->nvals; v1++) {
		_Decimal64 x1 = corpus1->vals[v1];

		for (int v2 = 0; v2 < corpus2->nvals; v2++) {
			_Decimal64 x2 = corpus2->vals[v2];
			gboolean ok;
			_Decimal64 y = fmodD (x1, x2);

			ok = !signbitD (y) == !signbitD (x1);

			if (isnanD (x1) || isnanD (x2) || x2 == 0)
				ok = ok && isnanD (y);

			if ((x1 == 0 && fabsD (x2) > 0) ||
			    (isfiniteD (x1) && x2 == (_Decimal64)INFINITY))
				ok = ok && decimal_eq (y, x1);

			// This is a poor test.  We need something curated specially
			// for fmod.
			if (ok && isfiniteD (y) && isfiniteD (x2)) {
				_Decimal64 q = x1 / x2;
				_Decimal64 r = x1 - truncD (q) * x2;
				ok = (fabsD (y) < fabsD (x2));
				if (y != r) {
					//g_printerr ("   %.16Dg  %.16Dg\n", y, r);
				}
			}

			if (ok) {
				good ();
			} else {
				bad ();
				g_printerr ("Failed for %.16Dg  %.16Dg\n", x1, x2);
				g_printerr ("Got %.16Dg vs %.16g\n", y, fmod (x1, x2));
			}
		}
	}

	end_section ();
}

static void
test_quad_exp_pow (void)
{
	GOQuadD qa, qb, qc, qsqrt1000, qe;
	_Decimal64 p10;
	void *state;

	start_section ("quad exp, pow");

	state = go_quad_startD ();

	go_quad_initD (&qa, 1000);
	go_quad_sqrtD (&qb, &qa);
	qsqrt1000.h = 31.62277660168379dd;
	qsqrt1000.l =                 .3319988935444327e-14dd;  // observe ...329
	test_quad_eq (&qb, &qsqrt1000, 2e-30dd);

	qb = qsqrt1000;
	qb.h *= 1000;
	qb.l *= 1000;
	go_quad_expD (&qc, &p10, &qb);

	qe.h = 3.957132301185386dd;
	qe.l =                -.3807734103472098e-15dd;
	// * 10^13733
	test_eq (p10, 13733);
	test_quad_eq (&qc, &qe, 1e-27dd);

	// g_printerr ("c = %.16Dg + %.16Dg   (%.16Dg)\n", qc.h, qc.l, p10);
	// c = 3.957132301185386 + -3.807734103479432e-16   (13733)

	go_quad_end (state);

	end_section ();
}


static void
test_strto (void)
{
	// strtoDd keeps the representation: coefficient and exponent are those
	// of the text (IEEE 754-2008, 5.12.2; the examples are from WG14 N1215),
	// including for zeros, the sign of which is also kept.  The reference
	// values are decimal literals, which the compiler gives the same
	// quantum.
	{
#define REP(x) { #x, x##dd }
		static const struct { const char *s; _Decimal64 want; } t[] = {
			// Integers are not floating constants without a "."
			{ "0", 0.dd }, { "-0", -0.dd }, { "123", 123.dd }, { "-123", -123.dd },
			{ "000123", 123.dd }, { "12345678901234567890", 12345678901234567890.dd },
			REP (0.00), REP (-0.00), REP (0E+7), REP (-0E-7),
			REP (0e369), REP (-0e-398), REP (0.000000000000000000000000),
			REP (1.23E3), REP (12.3E+7), REP (12.0),
			REP (0.00123), REP (-1.23E-12), REP (1234.5E-4), REP (1.00),
			REP (1E369), REP (1E-398), REP (123E-398),
			REP (9999999999999999E369),
		};
#undef REP

		// The test must not pass trivially
		test_true (!samequantumD (0.00dd, 0.0dd) && !samequantumD (1.00dd, 1.0dd),
			   "the compiler does not preserve quantum of literals");

		for (unsigned i = 0; i < G_N_ELEMENTS (t); i++) {
			_Decimal64 got = strtoDd (t[i].s, NULL);

			test_true (same_rep (got, t[i].want),
				   "strtoDd (\"%s\") has the wrong value, sign, or exponent (value %.16Dg, expected %.16Dg, same quantum: %d)",
				   t[i].s, got, t[i].want, samequantumD (got, t[i].want));
		}
	}

	// Out of range exponents are clamped: padding the coefficient if that
	// is possible, otherwise losing digits.  Zero keeps the clamped exponent.
	test_true (same_rep (strtoDd ("0e500", NULL), build_0 (369, 0)), "0e500");
	test_true (same_rep (strtoDd ("-0e500", NULL), build_0 (369, 1)), "-0e500");
	test_true (same_rep (strtoDd ("0e-500", NULL), build_0 (-398, 0)), "0e-500");
	test_true (same_rep (strtoDd ("-0e-500", NULL), build_0 (-398, 1)), "-0e-500");
	test_true (same_rep (strtoDd ("1234e-402", NULL), build_0 (-398, 0)), "1234e-402");
	test_true (same_rep (strtoDd ("-1234e-402", NULL), build_0 (-398, 1)), "-1234e-402");
	test_true (same_rep (strtoDd ("0e99999999999999999999", NULL), build_0 (369, 0)), "huge exponent");
	test_true (same_rep (strtoDd ("-0e-99999999999999999999", NULL), build_0 (-398, 1)), "huge negative exponent");

	start_section ("strto");

	// Check that rounding applies where needed for denormals
	test_eq (strtoDd ( "-1.6285971684225496E-385", NULL), -1.6285971684225e-385dd);
	test_eq (strtoDd ( "-1.62859716842254949E-385", NULL), -1.6285971684225e-385dd);
	test_eq (strtoDd ( "-4.2384999999999999E-395", NULL), -4.238e-395dd);
	test_eq (strtoDd ( "-1.5049999999999999E-396", NULL), -1.50e-396dd);
	test_eq (strtoDd ( "-3.4999999999999999E-398", NULL), -3.e-398dd);
	test_eq (strtoDd ( "3.8194999999999999E-395", NULL), 3.819e-395dd);
	test_eq (strtoDd ( "3.8414999999999999E-395", NULL), 3.841e-395dd);
	test_eq (strtoDd ( "4.1351384999999999E-392", NULL), 4.135138e-392dd);
	test_eq (strtoDd ( "12345678901234565E-399", NULL), 1.234567890123457e-383dd);
	test_eq (strtoDd ( "1.0108144713502247E-384", NULL), 1.01081447135022e-384dd);
	test_eq (strtoDd ( "1.0108144713502253E-384", NULL), 1.01081447135023e-384dd);

	test_eq (strtoDd ("123", NULL), 123.dd);
	test_eq (strtoDd ("123.", NULL), 123.dd);
	test_eq (strtoDd ("+123.", NULL), 123.dd);
	test_eq (strtoDd ("-123.0", NULL), -123.dd);
	test_eq (strtoDd (".123", NULL), .123dd);
	test_eq (strtoDd ("0.0000000000000000000000000123", NULL), 0.0000000000000000000000000123dd);
	test_eq (strtoDd ("0.0000000000000000000000000123", NULL), 0.0000000000000000000000000123dd);
	test_eq (strtoDd ("9999999999999999", NULL), 9999999999999999.dd);
	test_eq (strtoDd ("99999999999999999", NULL), 1e17dd);
	test_eq (strtoDd ("10000000000000000", NULL), 1e16dd);

	test_eq (strtoDd ("1e10", NULL), 1e10dd);
	test_eq (strtoDd ("-1e10", NULL), -1e10dd);
	test_eq (strtoDd ("+1e10", NULL), +1e10dd);
	test_eq (strtoDd ("1e-10", NULL), 1e-10dd);
	test_eq (strtoDd ("1e+10", NULL), 1e+10dd);

	test_eq (strtoDd ("1E10", NULL), 1e10dd);
	test_eq (strtoDd ("-1E10", NULL), -1e10dd);
	test_eq (strtoDd ("+1E10", NULL), +1e10dd);
	test_eq (strtoDd ("1E-10", NULL), 1e-10dd);
	test_eq (strtoDd ("1E+10", NULL), 1e+10dd);

	test_eq (strtoDd ("123e+f", NULL), 123.dd);

	test_eq (strtoDd ("infinity", NULL), INFINITY);
	test_eq (strtoDd ("-infinity", NULL), -(_Decimal64)INFINITY);
	test_eq (strtoDd ("+infinity", NULL), INFINITY);
	test_eq (strtoDd ("inf", NULL), INFINITY);
	test_eq (strtoDd ("-inf", NULL), -(_Decimal64)INFINITY);
	test_eq (strtoDd ("+inf", NULL), INFINITY);
	test_eq (strtoDd ("INFInity", NULL), INFINITY);
	test_eq (strtoDd ("-INFInity", NULL), -(_Decimal64)INFINITY);
	test_eq (strtoDd ("+INFInity", NULL), INFINITY);
	test_eq (strtoDd ("INF", NULL), INFINITY);
	test_eq (strtoDd ("-INF", NULL), -(_Decimal64)INFINITY);
	test_eq (strtoDd ("+INF", NULL), INFINITY);

	// Many leading digits plus a huge exponent.  Its true magnitude is far
	// beyond Decimal64's range, so it must saturate to +Infinity -- not, as
	// an overflow of the internal scale accumulator used to silently
	// produce, 0.  (That the accumulator does not misbehave is tested in
	// test_regressions, in a child process.)
	{
		GString *s = g_string_new (NULL);
		for (int i = 0; i < 300; i++)
			g_string_append_c (s, '1');
		g_string_append (s, "e2147483400");
		EQ (strtoDd (s->str, NULL), PINF);
		g_string_free (s, TRUE);
	}

	end_section ();
}



/* ------------------------------------------------------------------------- */

static void
test_encoding (void)
{
	static const _Decimal64 vals[] = {
		0.dd, 1.dd, 9.dd, 10.dd, 1e15dd, 999999999999999.dd,
		1000000000000001.dd, 9007199254740991.dd, 9007199254740992.dd,
		9007199254740993.dd, 9999999999999999.dd, 9999999999999999e10dd,
		1234567890123456.dd, 8999999999999999e-100dd, 9999999999999999e-100dd,
		1e-383dd, 9.99999999999999e-384dd, 1e-398dd, 5e-398dd,
		DECIMAL64_MAX, DECIMAL64_MIN, 1e369dd, 1e384dd,
		9999999999999999e369dd, 1000000000000000e369dd,
		INFINITY,
	};
	static const struct { uint64_t bits; int nan, fin, sign; } special[] = {
		{ 0x7800000000000000ull, 0, 0, 0 },  // +inf
		{ 0xf800000000000000ull, 0, 0, 1 },  // -inf
		{ 0x7c00000000000000ull, 1, 0, 0 },  // qNaN
		{ 0xfc00000000000000ull, 1, 0, 1 },  // -qNaN
		{ 0x7e00000000000000ull, 1, 0, 0 },  // sNaN
		{ 0x7c00000000000001ull, 1, 0, 0 },  // NaN with payload
		{ 0x7fffffffffffffffull, 1, 0, 0 },  // all ones (sign clear)
		{ 0xffffffffffffffffull, 1, 0, 1 },  // all ones
		{ 0x31c0000000000000ull, 0, 1, 0 },  // +0
		{ 0xb1c0000000000000ull, 0, 1, 1 },  // -0
		{ 0x0000000000000001ull, 0, 1, 0 },  // 1e-398
		{ 0x8000000000000001ull, 0, 1, 1 },  // -1e-398
	};
	char *s;

	start_section ("encoding: decode/make round trip and special encodings");

	// scalbnD (x, 0) decodes and re-encodes; the result must be bit-for-bit
	// what the compiler produced for the literal, so this checks decode64
	// and make64 across the 2^53 mantissa boundary, denormals and extremes.
	for (unsigned i = 0; i < G_N_ELEMENTS (vals); i++) {
		for (int sgn = 0; sgn < 2; sgn++) {
			_Decimal64 x = sgn ? -vals[i] : vals[i];
			_Decimal64 y = scalbnD (x, 0);
			test_true (d64_bits (x) == d64_bits (y),
				   "scalbnD (%.16Dg, 0): bits 0x%016lx -> 0x%016lx",
				   x, d64_bits (x), d64_bits (y));
		}
	}

	// The same, for random values
	for (int i = 0; i < 5000; i++) {
		_Decimal64 x = mk (rng_mant (), rng_range (-40, 40), rng () & 1);
		_Decimal64 y = scalbnD (x, 0);
		test_true (d64_bits (x) == d64_bits (y),
			   "scalbnD (%.16Dg, 0): bits 0x%016lx -> 0x%016lx",
			   x, d64_bits (x), d64_bits (y));
	}

	for (unsigned i = 0; i < G_N_ELEMENTS (special); i++) {
		_Decimal64 x = d64_from_bits (special[i].bits);
		test_true (!!isnanD (x) == special[i].nan &&
			   !!isfiniteD (x) == special[i].fin &&
			   !!signbitD (x) == special[i].sign,
			   "classification of 0x%016lx: nan=%d finite=%d sign=%d",
			   special[i].bits, isnanD (x), isfiniteD (x), signbitD (x));
	}

	// Non-canonical encodings are meant to be treated as zero.
	// 10^16 needs 54 bits, so it lives in the "11" form; it is a valid
	// bit pattern for the hardware but not a valid coefficient.
	{
		_Decimal64 inv1 = d64_from_bits ((3ull << 61) | (398ull << 51) | 992800745259008ull);
		_Decimal64 inv2 = d64_from_bits ((3ull << 61) | (398ull << 51) | ((1ull << 51) - 1));
		_Decimal64 invs[2];
		invs[0] = inv1;
		invs[1] = inv2;
		for (int i = 0; i < 2; i++) {
			_Decimal64 inv = invs[i];
			test_true (!isnanD (inv) && isfiniteD (inv),
				   "non-canonical %d is finite and not NaN", i);
			s = g_strdup_printf ("%Dg", inv);
			test_true (strcmp (s, "0") == 0,
				   "non-canonical %d prints as [%s]", i, s);
			g_free (s);
			EQ (hypotD (inv, 4.dd), 4.dd);
			EQ (hypotD (3.dd, inv), 3.dd);
			EQ (nextafterD (inv, INFINITY), 1e-398dd);
			EQ (nextafterD (inv, -INFINITY), -1e-398dd);
			s = g_strdup_printf ("%Dg", fmodD (inv, 3.dd));
			test_true (strcmp (s, "0") == 0,
				   "fmodD (non-canonical %d, 3) = [%s]", i, s);
			g_free (s);
			s = g_strdup_printf ("%Dg", scalbnD (inv, 5));
			test_true (strcmp (s, "0") == 0,
				   "scalbnD (non-canonical %d, 5) = [%s]", i, s);
			g_free (s);
		}
	}

	end_section ();
}

static void
test_special_values (void)
{
	start_section ("special values (C99 Annex F style)");

	// classification helpers
	test_true (isnanD (QNAN) && !isnanD (PINF) && !isnanD (0.dd), "isnanD");
	test_true (!isfiniteD (PINF) && !isfiniteD (NINF) && !isfiniteD (QNAN) &&
		   isfiniteD (0.dd) && isfiniteD (DECIMAL64_MAX) &&
		   isfiniteD (1e-398dd), "isfiniteD");
	test_true (signbitD (-0.dd) && !signbitD (0.dd) &&
		   signbitD (NINF) && !signbitD (PINF), "signbitD");
	EQ (fabsD (-0.dd), 0.dd);
	EQ (fabsD (NINF), PINF);
	EQ (fabsD (-1e-398dd), 1e-398dd);
	EQ (copysignD (3.dd, -0.dd), -3.dd);
	EQ (copysignD (-3.dd, 0.dd), 3.dd);
	EQ (copysignD (0.dd, -1.dd), -0.dd);
	EQ (copysignD (PINF, -1.dd), NINF);

	// exp family
	EQ (expD (0.dd), 1.dd);
	EQ (expD (-0.dd), 1.dd);
	EQ (expD (PINF), PINF);
	EQ (expD (NINF), 0.dd);
	NAN_ (expD (QNAN));
	EQ (expm1D (0.dd), 0.dd);
	EQ (expm1D (-0.dd), -0.dd);
	EQ (expm1D (PINF), PINF);
	EQ (expm1D (NINF), -1.dd);
	EQ (expm1D (-1e5dd), -1.dd);
	EQ (expm1D (1e-350dd), 1e-350dd);
	EQ (expm1D (-1e-350dd), -1e-350dd);

	// logs
	EQ (logD (1.dd), 0.dd);
	EQ (logD (0.dd), NINF);
	EQ (logD (-0.dd), NINF);
	EQ (logD (PINF), PINF);
	NAN_ (logD (-1.dd));
	NAN_ (logD (NINF));
	NAN_ (logD (QNAN));
	EQ (log2D (1.dd), 0.dd);
	EQ (log2D (0.dd), NINF);
	EQ (log2D (PINF), PINF);
	NAN_ (log2D (-1.dd));
	EQ (log10D (1.dd), 0.dd);
	EQ (log10D (0.dd), NINF);
	EQ (log10D (-0.dd), NINF);
	EQ (log10D (PINF), PINF);
	NAN_ (log10D (-1.dd));
	NAN_ (log10D (NINF));
	EQ (log1pD (0.dd), 0.dd);
	EQ (log1pD (-0.dd), -0.dd);
	EQ (log1pD (-1.dd), NINF);
	NAN_ (log1pD (-2.dd));
	NAN_ (log1pD (NINF));
	EQ (log1pD (PINF), PINF);
	EQ (log1pD (1e-350dd), 1e-350dd);
	EQ (log1pD (-1e-350dd), -1e-350dd);

	// Exact results that must be exactly right
	for (int i = -398; i <= 384; i += 7) {
		char *what = g_strdup_printf ("log10D (10^%d)", i);
		expect_eq (what, log10D (scalbnD (1.dd, i)), (_Decimal64)i, FALSE);
		g_free (what);
	}
	// log2D (2^i) ought to be exactly i, but the "p2 + M_LG10D * p10"
	// combination in log_helper() suffers catastrophic cancellation for
	// some values, up to several ulp (16-digit sense) off.
	{
		int bad = 0, total = 0;
		_Decimal64 worst = 0;
		_Decimal64 x = 1.dd;
		int firstbad = 99, lastbad = 99;

		for (int i = -60; i <= 60; i++) {
			_Decimal64 got, want, u;

			// The "double" part of this is exact, so this produces
			// the correctly-rounded x.
			x = (_Decimal64)(ldexp (1.0, i));
			got = log2D (x);
			want = (_Decimal64)i;
			u = ulp_err (got, want);
			total++;
			if (got != want) {
				bad++;
				if (u > worst)
					worst = u;
				firstbad = MIN (firstbad, i);
				lastbad = i;
			}
		}
		test_true (worst <= 10,
			   "log2D (2^i) is up to %.1Dg ulp off for i in [%d,%d]",
			   worst, firstbad, lastbad);
		test_true (bad == 0,
			   "log2D (2^i) is not exact for %d of %d values of i "
			   "in [%d,%d] (worst %.1Dg ulp)", bad, total,
			   firstbad, lastbad, worst);
	}

	// trig
	EQ (sinD (0.dd), 0.dd);
	EQ (sinD (-0.dd), -0.dd);
	EQ (sinD (1e-350dd), 1e-350dd);
	EQ (sinD (-1e-350dd), -1e-350dd);
	NAN_ (sinD (PINF));
	NAN_ (sinD (NINF));
	NAN_ (sinD (QNAN));
	EQ (cosD (0.dd), 1.dd);
	EQ (cosD (-0.dd), 1.dd);
	EQ (cosD (1e-350dd), 1.dd);
	NAN_ (cosD (PINF));
	NAN_ (cosD (NINF));
	EQ (tanD (0.dd), 0.dd);
	EQ (tanD (-0.dd), -0.dd);
	EQ (tanD (1e-350dd), 1e-350dd);
	NAN_ (tanD (PINF));
	NAN_ (tanD (QNAN));
	EQ (asinD (0.dd), 0.dd);
	EQ (asinD (-0.dd), -0.dd);
	EQ (asinD (1e-350dd), 1e-350dd);
	NAN_ (asinD (1.000000000000001dd));
	NAN_ (asinD (-1.000000000000001dd));
	NAN_ (asinD (PINF));
	CLOSE (asinD (1.dd), 1.570796326794897dd, 1);
	CLOSE (asinD (-1.dd), -1.570796326794897dd, 1);
	EQ (acosD (1.dd), 0.dd);
	NAN_ (acosD (1.000000000000001dd));
	NAN_ (acosD (NINF));
	CLOSE (acosD (-1.dd), 3.141592653589793dd, 1);
	CLOSE (acosD (0.dd), 1.570796326794897dd, 1);
	EQ (atanD (0.dd), 0.dd);
	EQ (atanD (-0.dd), -0.dd);
	EQ (atanD (1e-350dd), 1e-350dd);
	CLOSE (atanD (PINF), 1.570796326794897dd, 1);
	CLOSE (atanD (NINF), -1.570796326794897dd, 1);
	CLOSE (atanD (1.dd), 0.7853981633974483dd, 1);
	NAN_ (atanD (QNAN));

	// hyperbolic
	EQ (sinhD (0.dd), 0.dd);
	EQ (sinhD (-0.dd), -0.dd);
	EQ (sinhD (1e-350dd), 1e-350dd);
	EQ (sinhD (PINF), PINF);
	EQ (sinhD (NINF), NINF);
	EQ (coshD (0.dd), 1.dd);
	EQ (coshD (PINF), PINF);
	EQ (coshD (NINF), PINF);
	EQ (tanhD (0.dd), 0.dd);
	EQ (tanhD (-0.dd), -0.dd);
	EQ (tanhD (1e-350dd), 1e-350dd);
	EQ (tanhD (PINF), 1.dd);
	EQ (tanhD (NINF), -1.dd);
	EQ (tanhD (1e5dd), 1.dd);
	EQ (asinhD (0.dd), 0.dd);
	EQ (asinhD (-0.dd), -0.dd);
	EQ (asinhD (1e-350dd), 1e-350dd);
	EQ (asinhD (PINF), PINF);
	EQ (asinhD (NINF), NINF);
	EQ (acoshD (1.dd), 0.dd);
	EQ (acoshD (PINF), PINF);
	NAN_ (acoshD (0.5dd));
	NAN_ (acoshD (NINF));
	EQ (atanhD (0.dd), 0.dd);
	EQ (atanhD (-0.dd), -0.dd);
	EQ (atanhD (1e-350dd), 1e-350dd);
	EQ (atanhD (1.dd), PINF);
	EQ (atanhD (-1.dd), NINF);
	NAN_ (atanhD (1.000000000000001dd));
	NAN_ (atanhD (PINF));

	// error function
	EQ (erfD (0.dd), 0.dd);
	EQ (erfD (-0.dd), -0.dd);
	EQ (erfD (PINF), 1.dd);
	EQ (erfD (NINF), -1.dd);
	CLOSE (erfD (1e-350dd), 1.128379167095513e-350dd, 1);
	EQ (erfcD (0.dd), 1.dd);
	EQ (erfcD (PINF), 0.dd);
	EQ (erfcD (NINF), 2.dd);
	EQ (erfcD (1000.dd), 0.dd);
	NAN_ (erfcD (QNAN));

	// roots
	EQ (sqrtD (0.dd), 0.dd);
	EQ (sqrtD (-0.dd), -0.dd);
	EQ (sqrtD (PINF), PINF);
	NAN_ (sqrtD (NINF));
	NAN_ (sqrtD (-1e-398dd));
	NAN_ (sqrtD (QNAN));
	EQ (cbrtD (0.dd), 0.dd);
	EQ (cbrtD (-0.dd), -0.dd);
	EQ (cbrtD (PINF), PINF);
	EQ (cbrtD (NINF), NINF);
	NAN_ (cbrtD (QNAN));

	// gamma
	EQ (lgammaD (1.dd), 0.dd);
	EQ (lgammaD (2.dd), 0.dd);
	EQ (lgammaD (0.dd), PINF);
	EQ (lgammaD (-1.dd), PINF);
	EQ (lgammaD (-2.dd), PINF);
	EQ (lgammaD (PINF), PINF);
	EQ (lgammaD (NINF), PINF);
	NAN_ (lgammaD (QNAN));

	// hypot, atan2, pow, fmod
	EQ (hypotD (PINF, QNAN), PINF);
	EQ (hypotD (QNAN, NINF), PINF);
	EQ (hypotD (NINF, 3.dd), PINF);
	NAN_ (hypotD (QNAN, 3.dd));
	NAN_ (hypotD (3.dd, QNAN));
	EQ (hypotD (0.dd, 0.dd), 0.dd);
	EQ (hypotD (-0.dd, -0.dd), 0.dd);
	EQ (hypotD (-3.dd, 4.dd), 5.dd);
	EQ (hypotD (3.dd, -4.dd), 5.dd);

	EQ (fmodD (5.dd, PINF), 5.dd);
	EQ (fmodD (-5.dd, NINF), -5.dd);
	EQ (fmodD (0.dd, 3.dd), 0.dd);
	EQ (fmodD (-0.dd, 3.dd), -0.dd);
	NAN_ (fmodD (5.dd, 0.dd));
	NAN_ (fmodD (5.dd, -0.dd));
	NAN_ (fmodD (PINF, 3.dd));
	NAN_ (fmodD (NINF, 3.dd));
	NAN_ (fmodD (QNAN, 3.dd));
	NAN_ (fmodD (3.dd, QNAN));

	// The C99 table for pow
	EQ (powD (QNAN, 0.dd), 1.dd);
	EQ (powD (QNAN, -0.dd), 1.dd);
	EQ (powD (1.dd, QNAN), 1.dd);
	EQ (powD (1.dd, PINF), 1.dd);
	EQ (powD (1.dd, NINF), 1.dd);
	EQ (powD (-3.dd, 0.dd), 1.dd);
	EQ (powD (PINF, 0.dd), 1.dd);
	EQ (powD (0.dd, 0.dd), 1.dd);
	EQ (powD (-1.dd, PINF), 1.dd);
	EQ (powD (-1.dd, NINF), 1.dd);
	NAN_ (powD (QNAN, 2.dd));
	NAN_ (powD (2.dd, QNAN));
	EQ (powD (0.dd, -1.dd), PINF);
	EQ (powD (-0.dd, -1.dd), NINF);
	EQ (powD (0.dd, -2.dd), PINF);
	EQ (powD (-0.dd, -2.dd), PINF);
	EQ (powD (-0.dd, -1.5dd), PINF);
	EQ (powD (0.dd, NINF), PINF);
	EQ (powD (-0.dd, NINF), PINF);
	EQ (powD (0.dd, 3.dd), 0.dd);
	EQ (powD (-0.dd, 3.dd), -0.dd);
	EQ (powD (0.dd, 2.dd), 0.dd);
	EQ (powD (-0.dd, 2.dd), 0.dd);
	EQ (powD (-0.dd, 1.5dd), 0.dd);
	EQ (powD (0.dd, PINF), 0.dd);
	EQ (powD (0.5dd, PINF), 0.dd);
	EQ (powD (-0.5dd, PINF), 0.dd);
	EQ (powD (2.dd, PINF), PINF);
	EQ (powD (-2.dd, PINF), PINF);
	EQ (powD (0.5dd, NINF), PINF);
	EQ (powD (2.dd, NINF), 0.dd);
	EQ (powD (NINF, 3.dd), NINF);
	EQ (powD (NINF, 2.dd), PINF);
	EQ (powD (NINF, 2.5dd), PINF);
	EQ (powD (NINF, -3.dd), -0.dd);
	EQ (powD (NINF, -2.dd), 0.dd);
	EQ (powD (NINF, -2.5dd), 0.dd);
	EQ (powD (PINF, 1.dd), PINF);
	EQ (powD (PINF, -1.dd), 0.dd);
	NAN_ (powD (-8.dd, 0.3333333333333333dd));
	NAN_ (powD (-2.dd, 0.5dd));
	EQ (powD (-2.dd, 3.dd), -8.dd);
	EQ (powD (-2.dd, 4.dd), 16.dd);
	EQ (powD (-2.dd, -3.dd), -0.125dd);
	EQ (powD (-2.dd, -2.dd), 0.25dd);
	EQ (powD (-2.dd, 1e20dd), PINF);
	EQ (powD (-2.dd, 1e20dd + 1e5dd), PINF);
	EQ (powD (10.dd, 0.dd), 1.dd);
	EQ (powD (10.dd, 2.dd), 100.dd);
	EQ (powD (10.dd, -2.dd), 0.01dd);
	EQ (powD (10.dd, 384.dd), 1e384dd);
	EQ (powD (10.dd, 385.dd), PINF);
	EQ (powD (10.dd, -398.dd), 1e-398dd);
	EQ (powD (10.dd, -399.dd), 0.dd);
	EQ (powD (10.dd, 1e12dd), PINF);
	EQ (powD (10.dd, -1e12dd), 0.dd);

	// atan2: argument order is (y, x)
	EQ (atan2D (0.dd, 1.dd), 0.dd);
	EQ (atan2D (-0.dd, 1.dd), -0.dd);
	CLOSE (atan2D (0.dd, -1.dd), 3.141592653589793dd, 1);
	CLOSE (atan2D (-0.dd, -1.dd), -3.141592653589793dd, 1);
	EQ (atan2D (0.dd, 0.dd), 0.dd);
	EQ (atan2D (-0.dd, 0.dd), -0.dd);
	CLOSE (atan2D (0.dd, -0.dd), 3.141592653589793dd, 1);
	CLOSE (atan2D (-0.dd, -0.dd), -3.141592653589793dd, 1);
	CLOSE (atan2D (1.dd, 0.dd), 1.570796326794897dd, 1);
	CLOSE (atan2D (-1.dd, 0.dd), -1.570796326794897dd, 1);
	CLOSE (atan2D (1.dd, -0.dd), 1.570796326794897dd, 1);
	EQ (atan2D (1.dd, PINF), 0.dd);
	EQ (atan2D (-1.dd, PINF), -0.dd);
	CLOSE (atan2D (1.dd, NINF), 3.141592653589793dd, 1);
	CLOSE (atan2D (-1.dd, NINF), -3.141592653589793dd, 1);
	CLOSE (atan2D (PINF, 1.dd), 1.570796326794897dd, 1);
	CLOSE (atan2D (NINF, 1.dd), -1.570796326794897dd, 1);
	CLOSE (atan2D (PINF, PINF), 0.7853981633974483dd, 1);
	CLOSE (atan2D (NINF, PINF), -0.7853981633974483dd, 1);
	CLOSE (atan2D (PINF, NINF), 2.356194490192345dd, 1);
	CLOSE (atan2D (NINF, NINF), -2.356194490192345dd, 1);
	NAN_ (atan2D (QNAN, 1.dd));
	NAN_ (atan2D (1.dd, QNAN));
	CLOSE (atan2D (1.dd, 2.dd), 0.4636476090008061dd, 1);
	CLOSE (atan2D (2.dd, 1.dd), 1.107148717794091dd, 1);
	CLOSE (atan2D (-1.dd, -1.dd), -2.356194490192345dd, 1);
	CLOSE (atan2D (1.dd, -1.dd), 2.356194490192345dd, 1);
	CLOSE (atan2D (-1.dd, 1.dd), -0.7853981633974483dd, 1);

	end_section ();
}

/* ------------------------------------------------------------------------- */

#ifdef HAVE___UINT128_T
typedef unsigned __int128 u128;

static u128
u128_pow10 (int n)
{
	u128 r = 1;
	while (n-- > 0)
		r *= 10;
	return r;
}
#endif

static void
expect_rounding (const char *fn, _Decimal64 x, _Decimal64 got, _Decimal64 want)
{
	test_true (decimal_eq (got, want),
		   "%s (%.16Dg) = %.16Dg, expected %.16Dg", fn, x, got, want);
}

static void
expect_rounding_quantum (const char *fn, _Decimal64 x,
			 _Decimal64 got, _Decimal64 want)
{
	test_true (same_rep (got, want),
		   "%s (%.16Dg) = %.16Dg, expected %.16Dg (same exponent: %d)",
		   fn, x, got, want, samequantumD (got, want));
}

static void
test_rounding_exact (void)
{
	start_section ("floor, ceil, round, trunc, modf vs. exact integer arithmetic");

	for (int i = 0; i < 40000; i++) {
		uint64_t m = rng_mant ();
		int e = rng_range (-22, 3);
		int neg = rng () & 1;
		_Decimal64 x = mk (m, e, neg);
		uint64_t q, rem = 0;
		gboolean frac = FALSE, half = FALSE;
		_Decimal64 f, c, r, t, fr, ip;
		_Decimal64 fg, cg, rg, tg;

		if (e >= 0) {
			q = 0;  // unused
		} else if (-e <= 19) {
			uint64_t p = pow10u[-e];
			q = m / p;
			rem = m % p;
			frac = rem != 0;
			half = rem >= p - rem;
		} else {
			q = 0;
			rem = m;
			frac = m != 0;
			half = FALSE;
		}

		if (e >= 0) {
			f = c = r = t = x;
			fr = mk (0, 0, neg);
		} else if (!neg) {
			f = (_Decimal64)q;
			c = (_Decimal64)(q + frac);
			r = (_Decimal64)(q + half);
			t = (_Decimal64)q;
			fr = mk (rem, e, 0);
		} else {
			f = -(_Decimal64)(q + frac);
			c = -(_Decimal64)q;
			r = -(_Decimal64)(q + half);
			t = -(_Decimal64)q;
			fr = mk (rem, e, 1);
		}

		fg = floorD (x);
		cg = ceilD (x);
		rg = roundD (x);
		tg = truncD (x);
		expect_rounding ("floorD", x, fg, f);
		expect_rounding ("ceilD", x, cg, c);
		expect_rounding ("roundD", x, rg, r);
		expect_rounding ("truncD", x, tg, t);
		expect_rounding_quantum ("floorD", x, fg, f);
		expect_rounding_quantum ("ceilD", x, cg, c);
		expect_rounding_quantum ("roundD", x, rg, r);
		expect_rounding_quantum ("truncD", x, tg, t);
		{
			_Decimal64 got = modfD (x, &ip);
			expect_rounding ("modfD (fraction)", x, got, fr);
			expect_rounding ("modfD (integer)", x, ip, t);
		}
	}

	end_section ();
}

static void
test_rounding_table (void)
{
	start_section ("floor, ceil, round, trunc: table");

	// Around the 10^15 where floorD and friends change strategy
	EQ (floorD (999999999999999.9dd), 999999999999999.dd);
	EQ (ceilD (999999999999999.1dd), 1e15dd);
	EQ (roundD (999999999999999.5dd), 1e15dd);
	EQ (roundD (999999999999999.4dd), 999999999999999.dd);
	EQ (truncD (999999999999999.9dd), 999999999999999.dd);
	EQ (floorD (1e15dd), 1e15dd);
	EQ (ceilD (1e15dd), 1e15dd);
	EQ (roundD (1e15dd), 1e15dd);
	EQ (floorD (1e16dd), 1e16dd);
	EQ (ceilD (9999999999999999e300dd), 9999999999999999e300dd);
	EQ (roundD (DECIMAL64_MAX), DECIMAL64_MAX);
	EQ (floorD (-DECIMAL64_MAX), -DECIMAL64_MAX);

	// Denormals and other tiny values
	EQ (floorD (1e-398dd), 0.dd);
	EQ (ceilD (1e-398dd), 1.dd);
	EQ (roundD (1e-398dd), 0.dd);
	EQ (truncD (1e-398dd), 0.dd);
	EQ (floorD (-1e-398dd), -1.dd);
	EQ (ceilD (-1e-398dd), -0.dd);
	EQ (roundD (-1e-398dd), -0.dd);
	EQ (truncD (-1e-398dd), -0.dd);
	EQ (floorD (1e-17dd), 0.dd);
	EQ (ceilD (1e-17dd), 1.dd);
	EQ (roundD (1e-17dd), 0.dd);

	// Ties go away from zero
	EQ (roundD (0.5dd), 1.dd);
	EQ (roundD (1.5dd), 2.dd);
	EQ (roundD (2.5dd), 3.dd);
	EQ (roundD (-0.5dd), -1.dd);
	EQ (roundD (-2.5dd), -3.dd);
	EQ (roundD (0.4999999999999999dd), 0.dd);
	EQ (roundD (-0.4999999999999999dd), -0.dd);
	EQ (roundD (0.5000000000000001dd), 1.dd);

	// Signed zeros and non-finite
	EQ (floorD (-0.dd), -0.dd);
	EQ (ceilD (-0.dd), -0.dd);
	EQ (roundD (-0.dd), -0.dd);
	EQ (truncD (-0.dd), -0.dd);
	EQ (floorD (0.dd), 0.dd);
	EQ (floorD (PINF), PINF);
	EQ (floorD (NINF), NINF);
	EQ (ceilD (PINF), PINF);
	EQ (ceilD (NINF), NINF);
	EQ (roundD (PINF), PINF);
	EQ (roundD (NINF), NINF);
	EQ (truncD (PINF), PINF);
	EQ (truncD (NINF), NINF);
	NAN_ (floorD (QNAN));
	NAN_ (ceilD (QNAN));
	NAN_ (roundD (QNAN));
	NAN_ (truncD (QNAN));

	// -0.3 has floor -1 but the others give -0
	EQ (floorD (-0.3dd), -1.dd);
	EQ (ceilD (-0.3dd), -0.dd);
	EQ (truncD (-0.3dd), -0.dd);
	EQ (roundD (-0.3dd), -0.dd);
	EQ (floorD (0.3dd), 0.dd);
	EQ (ceilD (0.3dd), 1.dd);

	// modf
	{
		_Decimal64 ip;
		EQ (modfD (3.25dd, &ip), 0.25dd);
		EQ (ip, 3.dd);
		EQ (modfD (-3.25dd, &ip), -0.25dd);
		EQ (ip, -3.dd);
		EQ (modfD (-0.25dd, &ip), -0.25dd);
		EQ (ip, -0.dd);
		EQ (modfD (5.dd, &ip), 0.dd);
		EQ (ip, 5.dd);
		EQ (modfD (-5.dd, &ip), -0.dd);
		EQ (ip, -5.dd);
		EQ (modfD (PINF, &ip), 0.dd);
		EQ (ip, PINF);
		EQ (modfD (NINF, &ip), -0.dd);
		EQ (ip, NINF);
		NAN_ (modfD (QNAN, &ip));
		NAN_ (ip);
		EQ (modfD (1e-398dd, &ip), 1e-398dd);
		EQ (ip, 0.dd);
	}

	end_section ();
}

static void
test_rounding_quantum (void)
{
	static const int qs[] = {
		-398, -397, -17, -16, -15, -1, 0, 1, 5, 368, 369
	};

	start_section ("floor, ceil, round, trunc: quantum and boundaries");

	// Positive exponents are already integral and keep their representation.
	{
		_Decimal64 x = 123e5dd;

		test_true (same_rep (floorD (x), x), "floorD (123e5) keeps quantum");
		test_true (same_rep (ceilD (x), x), "ceilD (123e5) keeps quantum");
		test_true (same_rep (roundD (x), x), "roundD (123e5) keeps quantum");
		test_true (same_rep (truncD (x), x), "truncD (123e5) keeps quantum");
	}

	// Negative exponents yield exponent zero, even when already integral.
	{
		_Decimal64 x = 1234500e-4dd;
		_Decimal64 nx = -1234500e-4dd;

		test_true (same_rep (floorD (x), 123e0dd),
			   "floorD (123.4500) quantum");
		test_true (same_rep (ceilD (x), 124e0dd),
			   "ceilD (123.4500) quantum");
		test_true (same_rep (roundD (x), 123e0dd),
			   "roundD (123.4500) quantum");
		test_true (same_rep (truncD (x), 123e0dd),
			   "truncD (123.4500) quantum");
		test_true (same_rep (floorD (nx), -124e0dd),
			   "floorD (-123.4500) quantum");
		test_true (same_rep (ceilD (nx), -123e0dd),
			   "ceilD (-123.4500) quantum");
		test_true (same_rep (roundD (nx), -123e0dd),
			   "roundD (-123.4500) quantum");
		test_true (same_rep (truncD (nx), -123e0dd),
			   "truncD (-123.4500) quantum");

		test_true (same_rep (floorD (1230000e-4dd), 123e0dd),
			   "floorD (123.0000) quantum");
		test_true (same_rep (ceilD (1230000e-4dd), 123e0dd),
			   "ceilD (123.0000) quantum");
	}

	// The 16-fractional-digit boundary uses division by 10^16.
	{
		_Decimal64 x = 5000000000000000e-16dd;
		_Decimal64 lo = 4999999999999999e-16dd;
		_Decimal64 hi = 5000000000000001e-16dd;

		test_true (same_rep (floorD (x), 0e0dd), "floorD (0.5 at e=-16)");
		test_true (same_rep (ceilD (x), 1e0dd), "ceilD (0.5 at e=-16)");
		test_true (same_rep (roundD (x), 1e0dd), "roundD (0.5 at e=-16)");
		test_true (same_rep (truncD (x), 0e0dd), "truncD (0.5 at e=-16)");
		test_true (same_rep (roundD (lo), 0e0dd), "roundD just below 0.5");
		test_true (same_rep (roundD (hi), 1e0dd), "roundD just above 0.5");

		test_true (same_rep (floorD (-x), -1e0dd), "floorD (-0.5 at e=-16)");
		test_true (same_rep (ceilD (-x), -0e0dd), "ceilD (-0.5 at e=-16)");
		test_true (same_rep (roundD (-x), -1e0dd), "roundD (-0.5 at e=-16)");
		test_true (same_rep (truncD (-x), -0e0dd), "truncD (-0.5 at e=-16)");
	}

	// Carry across the 16-digit mantissa limit.
	{
		_Decimal64 x = 9999999999999995e-1dd;
		_Decimal64 y = 9999999999999999e-16dd;
		_Decimal64 one = 1000000000000000e0dd;

		test_true (same_rep (floorD (x), 999999999999999e0dd),
			   "floorD near 10^15 carry");
		test_true (same_rep (ceilD (x), one), "ceilD near 10^15 carry");
		test_true (same_rep (roundD (x), one), "roundD near 10^15 carry");
		test_true (same_rep (floorD (y), 0e0dd), "floorD near 1");
		test_true (same_rep (ceilD (y), 1e0dd), "ceilD near 1");
		test_true (same_rep (roundD (y), 1e0dd), "roundD near 1");
	}

	// Zeros, canonical or not, keep their sign and get exponent max(q, 0).
	for (unsigned i = 0; i < G_N_ELEMENTS (qs); i++) {
		int q = qs[i];
		int want_q = MAX (q, 0);
		for (int neg = 0; neg < 2; neg++) {
			_Decimal64 z[2] = { build_0 (q, neg), build_noncanonical (q, neg) };
			for (int nc = 0; nc < 2; nc++) {
				_Decimal64 want = build_0 (want_q, neg);
				_Decimal64 got;

				got = floorD (z[nc]);
				test_true (same_rep (got, want),
					   "floorD (%szero with exponent %d%s): expected exponent %d",
					   neg ? "-" : "", q, nc ? ", noncanonical" : "", want_q);
				got = ceilD (z[nc]);
				test_true (same_rep (got, want),
					   "ceilD (%szero with exponent %d%s): expected exponent %d",
					   neg ? "-" : "", q, nc ? ", noncanonical" : "", want_q);
				got = roundD (z[nc]);
				test_true (same_rep (got, want),
					   "roundD (%szero with exponent %d%s): expected exponent %d",
					   neg ? "-" : "", q, nc ? ", noncanonical" : "", want_q);
				got = truncD (z[nc]);
				test_true (same_rep (got, want),
					   "truncD (%szero with exponent %d%s): expected exponent %d",
					   neg ? "-" : "", q, nc ? ", noncanonical" : "", want_q);
			}
		}
	}

	end_section ();
}

static void
test_nextafter_exact (void)
{
	start_section ("nextafter vs. exact arithmetic");

	for (int i = 0; i < 20000; i++) {
		uint64_t m = rng_mant ();
		int e = rng_range (-30, 30);
		int neg = rng () & 1;
		gboolean up = rng () & 1;
		_Decimal64 x = mk (m, e, neg);
		_Decimal64 want, got;

		if (m == 0) {
			// Smallest denormals
			want = up ? 1e-398dd : -1e-398dd;
		} else {
			// Away from zero?
			gboolean away = (up != !!neg);
			uint64_t m2 = m;
			int e2 = e;
			while (m2 < 1000000000000000ull) {
				m2 *= 10;
				e2--;
			}
			if (away) {
				m2++;
				if (m2 == 10000000000000000ull) {
					m2 = 1000000000000000ull;
					e2++;
				}
			} else {
				if (m2 == 1000000000000000ull) {
					m2 = 9999999999999999ull;
					e2--;
				} else
					m2--;
			}
			want = mk (m2, e2, neg);
		}

		got = nextafterD (x, up ? PINF : NINF);
		test_true (decimal_eq (got, want),
			   "nextafterD (%.16Dg, %cinf) = %.16Dg, expected %.16Dg",
			   x, up ? '+' : '-', got, want);
	}

	// Explicit boundary cases
	EQ (nextafterD (1.dd, 2.dd), 1.000000000000001dd);
	EQ (nextafterD (1.dd, 0.dd), 0.9999999999999999dd);
	EQ (nextafterD (-1.dd, -2.dd), -1.000000000000001dd);
	EQ (nextafterD (-1.dd, 0.dd), -0.9999999999999999dd);
	EQ (nextafterD (10.dd, 11.dd), 10.00000000000001dd);
	EQ (nextafterD (10.dd, 9.dd), 9.999999999999999dd);
	EQ (nextafterD (DECIMAL64_MIN, 0.dd), 9.99999999999999e-384dd);
	EQ (nextafterD (9.99999999999999e-384dd, 1.dd), DECIMAL64_MIN);
	EQ (nextafterD (1e-398dd, -1.dd), 0.dd);
	EQ (nextafterD (-1e-398dd, 1.dd), -0.dd);
	EQ (nextafterD (1e-398dd, 1.dd), 2e-398dd);
	EQ (nextafterD (2e-398dd, 0.dd), 1e-398dd);
	EQ (nextafterD (0.dd, 1.dd), 1e-398dd);
	EQ (nextafterD (-0.dd, 1.dd), 1e-398dd);
	EQ (nextafterD (0.dd, -1.dd), -1e-398dd);
	EQ (nextafterD (DECIMAL64_MAX, 0.dd), 9.999999999999998e384dd);
	EQ (nextafterD (-DECIMAL64_MAX, 0.dd), -9.999999999999998e384dd);
	EQ (nextafterD (9.999999999999998e384dd, PINF), DECIMAL64_MAX);
	EQ (nextafterD (1e384dd, 0.dd), 9.999999999999999e383dd);

	// Equal arguments: y is returned, including its zero sign
	EQ (nextafterD (1.dd, 1.dd), 1.dd);
	EQ (nextafterD (0.dd, -0.dd), -0.dd);
	EQ (nextafterD (-0.dd, 0.dd), 0.dd);
	NAN_ (nextafterD (QNAN, 1.dd));
	NAN_ (nextafterD (1.dd, QNAN));
	EQ (nextafterD (NINF, 0.dd), -DECIMAL64_MAX);
	EQ (nextafterD (PINF, NINF), DECIMAL64_MAX);

	// Stepping through the ulp wraps around the decades smoothly
	{
		_Decimal64 x = 9999999999999990.dd;
		for (int i = 0; i < 20; i++) {
			_Decimal64 y = nextafterD (x, PINF);
			test_true (y > x, "nextafterD (%.16Dg) must increase", x);
			test_true (nextafterD (y, NINF) == x,
				   "nextafterD steps down from %.16Dg to %.16Dg",
				   y, x);
			x = y;
		}
	}

	end_section ();
}

static void
test_fmod_exact (void)
{
	start_section ("fmodD vs. exact integer arithmetic");

#ifdef HAVE___UINT128_T
	for (int i = 0; i < 40000; i++) {
		uint64_t mx = rng_mant (), my = rng_mant ();
		int ey = rng_range (-20, 20);
		int ex = ey + rng_range (-22, 22);
		int negx = rng () & 1, negy = rng () & 1;
		_Decimal64 x, y, got, want;
		uint64_t r;
		int er;

		if (my == 0)
			continue;
		if (ex >= ey) {
			u128 X = (u128)mx * u128_pow10 (ex - ey);
			r = (uint64_t)(X % my);
			er = ey;
		} else {
			u128 Y = (u128)my * u128_pow10 (ey - ex);
			r = (uint64_t)((u128)mx % Y);
			er = ex;
		}

		x = mk (mx, ex, negx);
		y = mk (my, ey, negy);
		want = mk (r, er, negx);
		got = fmodD (x, y);
		test_true (decimal_eq (got, want),
			   "fmodD (%.16Dg, %.16Dg) = %.16Dg, expected %.16Dg",
			   x, y, got, want);
	}
#endif

	EQ (fmodD (5.5dd, 2.dd), 1.5dd);
	EQ (fmodD (-5.5dd, 2.dd), -1.5dd);
	EQ (fmodD (5.5dd, -2.dd), 1.5dd);
	EQ (fmodD (-5.5dd, -2.dd), -1.5dd);
	EQ (fmodD (6.dd, 3.dd), 0.dd);
	EQ (fmodD (-6.dd, 3.dd), -0.dd);
	EQ (fmodD (1.dd, 3.dd), 1.dd);
	EQ (fmodD (1.dd, 0.1dd), 0.dd);
	EQ (fmodD (0.3dd, 0.1dd), 0.dd);
	EQ (fmodD (0.7dd, 0.2dd), 0.1dd);
	EQ (fmodD (1e-398dd * 7, 1e-398dd * 3), 1e-398dd);
	EQ (fmodD (DECIMAL64_MAX, 1e-398dd), 0.dd);
	EQ (fmodD (DECIMAL64_MAX, DECIMAL64_MAX), 0.dd);
	EQ (fmodD (-DECIMAL64_MAX, DECIMAL64_MAX), -0.dd);
	EQ (fmodD (1e-398dd, DECIMAL64_MAX), 1e-398dd);
	EQ (fmodD (9999999999999999e369dd, 3.dd), 0.dd);
	EQ (fmodD (1e300dd, 7.dd), 1.dd);            // 10^300 mod 7 == 1
	EQ (fmodD (1e30dd, 1e15dd + 1), 1.dd);       // 10^15 == -1 (mod 10^15+1)
	EQ (fmodD (123456789.123456dd, 0.001dd), 0.000456dd);
	EQ (fmodD (1234567890123456.dd, 1000.dd), 456.dd);

	end_section ();
}

// Random finite value with the given exponent range for the 16-digit
// integer mantissa.  Built from a string to cover the full exponent range.
static _Decimal64
fma_rnd (int elo, int ehi)
{
	char *s = g_strdup_printf ("%s%llue%d",
				   (rng () & 1) ? "-" : "",
				   (unsigned long long)rng_mant (),
				   rng_range (elo, ehi));
	_Decimal64 r = strtoDd (s, NULL);
	g_free (s);
	return r;
}

// Same value and quantum exponent (except for zero, which fmaD always returns
// with exponent 0)
static gboolean
fma_same (_Decimal64 a, _Decimal64 b)
{
	if (!decimal_eq (a, b))
		return FALSE;
	if (a == 0)
		return TRUE;
	return samequantumD (a, b);
}

static void
test_fma (void)
{
	// Test vectors: x * y + z is ref, with one rounding.  Compared with
	// fma_same, so the exponent matters for exact results.
	//
	// The reference values were not computed by fmaD or the decimal
	// arithmetic of the compiler, but by Python's decimal.Context.fma with
	// Context(prec=16, rounding=ROUND_HALF_EVEN, Emin=-383, Emax=384,
	// clamp=1), i.e., IEEE decimal64.  The hand written subsections were
	// converted from checks of the value only, and checked against that.
	// Zeros are in the table with the exponent that IEEE 754 prescribes,
	// but fma_same does not look at it since fmaD always gives exponent 0.
	// The last part of the table is generated by genfma.py, which also says
	// what it covers.
	static const struct { _Decimal64 x, y, z, ref; } vec[] = {
	// --- basics ---
	{ 2.dd, 3.dd, 4.dd, 10.dd },
	{ -2.dd, 3.dd, 4.dd, -2.dd },
	{ 2.dd, -3.dd, -4.dd, -10.dd },
	{ 0.5dd, 0.5dd, 0.25dd, 50e-2dd },
	{ 0.1dd, 0.1dd, 0.9dd, 0.91dd },
	{ 1e200dd, 1e-200dd, 1.dd, 2.dd },
	{ 123456789.dd, 987654321.dd, 1.dd, 121932631112635270.dd },
	{ 5.dd, 7.dd, 0.dd, 35.dd },
	{ 0.dd, 7.dd, 3.dd, 3.dd },
	{ 7.dd, 0.dd, -3.dd, -3.dd },
	// --- single rounding ---
	// e*e = 1 + 2e-15 + 1e-30.  Rounded to 16 digits that is
	// 1.000000000000002, and the fused result is the exact error.
	{ 1.000000000000001dd, 1.000000000000001dd, -1.000000000000002dd, 1e-30dd },
	{ 1.000000000000001dd, 1.000000000000001dd, -1.dd, 2.000000000000001e-15dd },
	{ -1.000000000000001dd, 1.000000000000001dd, 1.000000000000002dd, -1e-30dd },
	// Tie in the product broken by a tiny addend, in both directions
	{ 1000000000000001.dd, 5.dd, 0.dd, 5000000000000005.dd },
	{ 1000000000000001.dd, 0.5dd, 0.dd, 500000000000000.5dd },
	{ 3333333333333333.dd, 5.dd, 0.dd, 16666666666666660.dd },
	{ 3333333333333335.dd, 5.dd, 0.dd, 16666666666666680.dd },
	{ 3333333333333335.dd, 5.dd, 1e-300dd, 16666666666666680.dd },
	{ 3333333333333333.dd, 5.dd, 1e-300dd, 16666666666666670.dd },
	{ 4444444444444445.dd, 5.dd, 0.dd, 22222222222222220.dd },
	{ 4444444444444445.dd, 5.dd, 1e-300dd, 22222222222222230.dd },
	{ 4444444444444445.dd, 5.dd, -1e-300dd, 22222222222222220.dd },
	// Sticky digit: z far below the unit of the result, borrowing from 1.
	{ 1.dd, 1.dd, -1e-200dd, 1000000000000000e-15dd },
	{ 1.dd, 1.dd, 1e-200dd, 1000000000000000e-15dd },
	{ 1.dd, 1e15dd, -1e-200dd, 1000000000000000e0dd },
	{ 1.dd, 1.000000000000000dd, -1e-15dd, 0.999999999999999dd },
	// --- zero results ---
	{ 5.dd, 3.dd, -15.dd, 0.dd },
	{ -5.dd, 3.dd, 15.dd, 0.dd },
	{ 0.dd, 3.dd, 0.dd, 0.dd },
	{ -0.dd, 3.dd, -0.dd, -0.dd },
	{ -0.dd, 3.dd, 0.dd, 0.dd },
	{ 0.dd, 3.dd, -0.dd, 0.dd },
	{ 0.dd, -3.dd, -0.dd, -0.dd },
	{ 0.dd, 0.dd, -5.dd, -5.dd },
	// Underflow of the product to zero keeps the sign
	{ 1e-300dd, 1e-300dd, 0.dd, 0e-398dd },
	{ -1e-300dd, 1e-300dd, 0.dd, -0e-398dd },
	{ -1e-300dd, 1e-300dd, -0.dd, -0e-398dd },
	{ 1e-300dd, 1e-300dd, 1e-398dd, 1e-398dd },
	{ 1e-300dd, 1e-300dd, -1e-398dd, -1e-398dd },
	// Half the smallest denormal: ties to even, i.e., to zero ...
	{ 5e-200dd, 1e-199dd, 0.dd, 0e-398dd },
	{ -5e-200dd, 1e-199dd, 0.dd, -0e-398dd },
	// ... but not if it is more than half, and 1.5 and 2.5 go to 2
	{ 49e-201dd, 1e-199dd, 0.dd, 0e-398dd },
	{ 51e-201dd, 1e-199dd, 0.dd, 1e-398dd },
	{ -51e-201dd, 1e-199dd, 0.dd, -1e-398dd },
	{ 15e-200dd, 1e-199dd, 0.dd, 2e-398dd },
	{ 25e-200dd, 1e-199dd, 0.dd, 2e-398dd },
	{ 5e-200dd, 1e-199dd, 1e-398dd, 2e-398dd },
	// Exactly representable denormals
	{ 3e-200dd, 1e-198dd, 1e-398dd, 4e-398dd },
	{ 1e-200dd, 1e-198dd, -1e-398dd, 0e-398dd },
	// --- overflow ---
	{ DECIMAL64_MAX, 2.dd, 0.dd, PINF },
	{ -DECIMAL64_MAX, 2.dd, 0.dd, NINF },
	{ DECIMAL64_MAX, 1.dd, 0.dd, DECIMAL64_MAX },
	{ DECIMAL64_MAX, 1.dd, 1.dd, DECIMAL64_MAX },
	{ DECIMAL64_MAX, 1.dd, 1e369dd, PINF },
	{ DECIMAL64_MAX, 1.dd, 4e368dd, DECIMAL64_MAX },
	{ DECIMAL64_MAX, 1.dd, 6e368dd, PINF },
	// The product overflows, the sum does not
	{ 9e384dd, 2.dd, -9e384dd, 9e384dd },
	{ DECIMAL64_MAX, 2.dd, -DECIMAL64_MAX, DECIMAL64_MAX },
	{ -DECIMAL64_MAX, 2.dd, DECIMAL64_MAX, -DECIMAL64_MAX },
	// Rounds to exactly 10^385: overflow
	{ 9999999999999999e369dd, 1.dd, 5e368dd, PINF },
	// Fits exactly using the 16-digit mantissa and exponent 369
	{ 1e384dd, 1.dd, 0.dd, 1e384dd },
	{ 1e192dd, 1e192dd, 0.dd, 1e384dd },
	{ 1e192dd, 1e193dd, 0.dd, PINF },
	// --- big exponents with small coefficients ---
	// The sum of the exponents can exceed the largest exponent of the
	// type as long as the coefficient can be padded with zeros.
	{ 1e300dd, 1e75dd, 0.dd, 1000000000000000e360dd },
	{ 1e300dd, -1e75dd, 0.dd, -1000000000000000e360dd },
	{ 7e369dd, 1e10dd, 0.dd, 7000000000000000e364dd },
	{ 1e369dd, 1e15dd, 0.dd, 1e384dd },
	{ 1e369dd, 1e15dd, 1e0dd, 1e384dd },
	{ 12e369dd, 1e14dd, 0.dd, 1.2e384dd },
	{ 99e369dd, 1e14dd, 0.dd, 9.9e384dd },
	{ 9999999999e369dd, 1e6dd, 0.dd, 9.999999999e384dd },
	// ... and otherwise it overflows
	{ 1e369dd, 1e16dd, 0.dd, PINF },
	{ -1e369dd, 1e16dd, 0.dd, NINF },
	{ 100e369dd, 1e14dd, 0.dd, PINF },
	// The same, with an addend of equal sign that disappears in the rounding
	{ 1e300dd, 1e75dd, 1.dd, 1000000000000000e360dd },
	// --- specials ---
	{ PINF, 2.dd, 1.dd, PINF },
	{ PINF, -2.dd, 1.dd, NINF },
	{ -PINF, -2.dd, 1.dd, PINF },
	{ 2.dd, PINF, 1.dd, PINF },
	{ 2.dd, NINF, 1.dd, NINF },
	{ PINF, 2.dd, PINF, PINF },
	{ NINF, 2.dd, NINF, NINF },
	{ PINF, PINF, PINF, PINF },
	{ PINF, NINF, NINF, NINF },
	{ 2.dd, 3.dd, PINF, PINF },
	{ 2.dd, 3.dd, NINF, NINF },
	{ 0.dd, 3.dd, PINF, PINF },
	{ DECIMAL64_MAX, DECIMAL64_MAX, NINF, NINF },
	{ PINF, 2.dd, NINF, QNAN },
	{ NINF, 2.dd, PINF, QNAN },
	{ 2.dd, PINF, NINF, QNAN },
	{ PINF, 0.dd, 1.dd, QNAN },
	{ 0.dd, PINF, 1.dd, QNAN },
	{ -0.dd, NINF, 1.dd, QNAN },
	{ 0.dd, PINF, PINF, QNAN },
	{ 0.dd, PINF, QNAN, QNAN },
	{ QNAN, 2.dd, 3.dd, QNAN },
	{ 2.dd, QNAN, 3.dd, QNAN },
	{ 2.dd, 3.dd, QNAN, QNAN },
	{ QNAN, 0.dd, 0.dd, QNAN },
	{ PINF, 2.dd, QNAN, QNAN },
	// --- preferred exponent ---
	// For an exact result, the exponent should be the one closest to min (ex + ey, ez), like the basic operators.
	{ 2e0dd, 3e0dd, 4e0dd, 10e0dd },
	{ 25e-1dd, 4e0dd, 5e-1dd, 105e-1dd },
	{ 100e0dd, 100e0dd, -1e0dd, 9999e0dd },
	{ 1e5dd, 1e5dd, 1e-5dd, 1000000000000001e-5dd },
	{ 7e0dd, 1e10dd, 3e-3dd, 70000000000003e-3dd },
	{ -1e3dd, 1e3dd, 1e6dd, 0e6dd },
	{ 123e-5dd, 1e0dd, 0e0dd, 123e-5dd },
	{ 1e0dd, 1e0dd, 123e-8dd, 100000123e-8dd },
	{ 1000000000000000e0dd, 10e0dd, 0e0dd, 1000000000000000e1dd },
	{ 9999999999999999e0dd, 1e0dd, 1e0dd, 1000000000000000e1dd },
	{ 9999999999999999e0dd, 1e0dd, -9999999999999990e0dd, 9e0dd },
	// The rest of the table is the output of genfma.py
	// --- generated: moderate exponents, z near the product ---
	{ 5e-11dd, -874335299320811e-59dd, 4723706106441796e-37dd, 4723706106441796e-37dd },
	{ -1000000000000000e44dd, -7032951714e8dd, 28077279201e14dd, 7032951714000000e61dd },
	{ 4537308653336e-42dd, 925231209400e58dd, 68172e-19dd, 4198059572747153e25dd },
	{ 3795e14dd, 795378928e-58dd, -999999999999999e-49dd, 3008463031760000e-47dd },
	{ 473360271139157e-43dd, 43966076289e-13dd, -4999999999999999e-18dd, -4999999999999999e-18dd },
	{ -1905e59dd, 1e14dd, -2252e98dd, -2252000000000000e86dd },
	{ 6793192e45dd, -2e43dd, 2018213608446e100dd, 2018213608446000e97dd },
	{ -93630680736e28dd, -5000000000000001e-49dd, -4376e-11dd, 4681534036799563e-10dd },
	{ -293155140066399e-17dd, 1e-23dd, 801548435262118e-21dd, 8015484352621180e-22dd },
	{ -1932988538e-2dd, 8171407603608e50dd, 88591e35dd, -1579523723710031e55dd },
	{ -858971e16dd, 7203e34dd, 9999999999999998e14dd, -6187168113000000e44dd },
	{ 5000000000000000e10dd, -78584958982e55dd, 563607e100dd, 5636069999999961e90dd },
	{ 9999999999999999e-42dd, 54963448562e45dd, -6351121e10dd, 5496344856199364e14dd },
	{ 1000000000000000e39dd, -7e2dd, 4647510827e4dd, -7000000000000000e41dd },
	{ -61006845962e8dd, 909197e57dd, -238092152e34dd, -5546724132811251e66dd },
	{ 598e-39dd, 32151160689e-37dd, -50e-79dd, 1922639409202195e-78dd },
	{ -627316915011477e54dd, 66004139364e-22dd, 72328954e10dd, -4140551308381207e42dd },
	{ -65792455184070e53dd, -25089019e-11dd, -2808508212831996e54dd, -2808506562163838e54dd },
	{ 29327196798282e1dd, -136304063e59dd, -9e86dd, -9000039974160800e71dd },
	{ 1666871137130084e-23dd, 33268541579813e33dd, 1e-9dd, 5545437173380238e23dd },
	{ 5000000000000000e-11dd, -99521353150e-35dd, 94282613478371e-63dd, -4976067657500000e-35dd },
	{ 1846396485229e46dd, -803408452e28dd, -5000000000000001e64dd, -1483410541976072e80dd },
	{ -9999999999999999e18dd, -222914537e56dd, 161200846345382e58dd, 2229145370000000e83dd },
	{ -406187e29dd, -954464820595e-2dd, -968e42dd, -5803087979169787e29dd },
	{ -66580544e-20dd, -2840e-37dd, -95e-82dd, 1890887449600000e-61dd },
	{ -15e50dd, -7705e19dd, -9e52dd, 1155750000000000e59dd },
	{ -90222083e32dd, 95981765e44dd, -590e67dd, -8659674768316495e76dd },
	{ 169701e12dd, -1845702933906e-57dd, 9e-6dd, 9000000000000000e-21dd },
	{ 350912291032256e-35dd, 9999999999999999e59dd, -676e-7dd, 3509122910322560e39dd },
	{ 32683532444520e40dd, -5e46dd, -2418e46dd, -1634176622226000e85dd },
	{ -669930e-8dd, 999999999999999e39dd, -1e26dd, -6699299999999993e36dd },
	{ -961e5dd, -11037386096708e22dd, -50e51dd, -4999999998939307e37dd },
	{ -1000000000000001e-20dd, 3923067316465e0dd, -9e-8dd, -3923067316465013e-8dd },
	{ -3580289e29dd, 99e-29dd, -9266e18dd, -9266000000000354e6dd },
	{ -95e-27dd, 58145760e46dd, -54e-5dd, -5523847200000000e13dd },
	{ 9e26dd, -860919424374e42dd, -836e100dd, -8360000000000000e87dd },
	{ 77e42dd, 127615573586997e-59dd, 5608810311725e2dd, 5608810311725001e-1dd },
	{ 621946335e58dd, 2957061634097e53dd, -90714493411e126dd, -9071265427735430e121dd },
	{ 1000000000000001e-49dd, 5000000000000001e13dd, 9703830449573e2dd, 9703830449573000e-1dd },
	{ -58026129290913e3dd, 488194721e-43dd, 8656991345106791e-39dd, -2832796342997375e-33dd },
	{ 254411988e8dd, -94180389143889e4dd, -4999999999999999e-21dd, -2396062003271042e19dd },
	{ 63807672577e29dd, 8817e-41dd, -9086317252e-45dd, 5625922491114090e-13dd },
	{ -581594622e22dd, 10e8dd, 780572e51dd, 7805720000000000e41dd },
	{ 5e41dd, -5805e30dd, 99e40dd, -2902500000000000e60dd },
	{ -691656420e-10dd, 5e-60dd, -90e-53dd, -9000000003458282e-67dd },
	{ 62495771542e-58dd, -57607905794e22dd, -10e-62dd, -3600250519514882e-30dd },
	{ -9999999999999999e-43dd, 1000000000000001e-21dd, -5000000000000001e-46dd, -5010000000000001e-46dd },
	{ -1475261383210609e-40dd, -5000000000000001e55dd, 23957868e-21dd, 7376306916053046e30dd },
	{ 9704e-21dd, -559862136e49dd, -35558674e39dd, -3555872832902168e31dd },
	{ 6144e-25dd, -5000000000000001e26dd, 8145444864227e-5dd, -3071999999999186e5dd },
	{ -9488965903155610e-47dd, 99e-30dd, 8174e-57dd, 8173990605923756e-69dd },
	{ 23075e23dd, -605253519102984e-28dd, -90659530616942e-1dd, -1487282025947078e-1dd },
	{ 13e-39dd, -713792011940793e-57dd, 903e-99dd, -9279296155230308e-96dd },
	{ 31535e-1dd, 91796864600988e53dd, -42e48dd, 2894814125192157e55dd },
	{ 934026052638e-3dd, -1197933927e-57dd, 5056849589515e-70dd, -1118901497156948e-54dd },
	{ 61339109194872e57dd, -2289e60dd, 1000000000000000e83dd, -1404052209470620e119dd },
	{ -20457638447e39dd, -4390e57dd, 980647559291759e128dd, 9806475592917590e127dd },
	{ -6905136208705e52dd, 59671925123428e22dd, -9e85dd, -4120427708129172e85dd },
	{ -1000000000000000e-49dd, -15e-13dd, -7457609882913e-42dd, -7457609882913000e-45dd },
	{ 4328982045e34dd, -67794219220e30dd, -4180e66dd, -2934799577581743e69dd },
	{ 18108156964137e-32dd, -8e6dd, -389452e-2dd, -3894520000000001e-12dd },
	{ 5898086879290534e2dd, 759431310e-33dd, -4348730e-12dd, -3900810815476658e-21dd },
	{ -1870783552075026e-36dd, 3013077e38dd, -11745114894e14dd, -1738192978673556e9dd },
	{ -3553369e27dd, -4999999999999999e25dd, -15e20dd, 1776684500000000e59dd },
	{ -9291e45dd, 934958838462643e15dd, -6812131e56dd, -8686702568156417e63dd },
	{ -1313211e55dd, 10e13dd, -26851419395e76dd, -2685141939513132e71dd },
	{ 6424877404575e19dd, -9912849330016e-33dd, 9999999999999999e-13dd, -6368884157537623e-4dd },
	{ 1000000000000001e3dd, 99e20dd, 625110983730881e-7dd, 9900000000000010e24dd },
	{ -824128811608286e-20dd, 9999999999999999e-47dd, 52965929676005e-35dd, 5296592967600492e-37dd },
	{ 5e-36dd, 82983e35dd, -90386e19dd, -9038600000000000e8dd },
	{ -480e33dd, 51156942100e-59dd, -5788616083805840e-61dd, -2455533220800000e-28dd },
	{ -90298552e23dd, -145e-56dd, -1000000000000001e-71dd, 1309329004000000e-38dd },
	{ 9999999999999998e33dd, -9895405245e-20dd, -666351e-3dd, -9895405244999998e23dd },
	{ 2e15dd, -253097298360e50dd, -6252659827e52dd, -5061945967200006e61dd },
	{ -454593704997294e-39dd, -15e-33dd, -1462389861289e-99dd, 6818905574959410e-72dd },
	{ 564955931e-12dd, 50e-37dd, -61241617989155e-43dd, -6124161796090720e-45dd },
	{ -2612128327925e-4dd, 3975e39dd, 4218071943502067e0dd, -1038321010350187e36dd },
	{ -9999999999999998e-21dd, -4104190366e-10dd, -147020413e-8dd, -1470200025809634e-15dd },
	{ 1e-35dd, 5000000000000001e7dd, 95e8dd, 9500000000000000e-6dd },
	{ -3259099242627184e-1dd, 1e-46dd, -1000000000000000e-31dd, -1000000000000000e-31dd },
	{ 372478114e58dd, 9999999999999999e-26dd, 265178772724e49dd, 2652160205354000e45dd },
	{ 5311e-49dd, -32787003258e13dd, 2421974675662e-12dd, 2421974675662000e-15dd },
	{ 77e-4dd, 7e-52dd, 9706011267821040e-36dd, 9706011267821040e-36dd },
	{ 78224850859e52dd, -10e-28dd, -99e-8dd, -7822485085900000e20dd },
	{ -2e-19dd, 6e-30dd, -9245616324149372e-78dd, -1200000000000009e-63dd },
	{ 561e39dd, 7e-30dd, -96715e-29dd, 3927000000000000e-3dd },
	{ -10e-44dd, 99e52dd, -9e3dd, -99000009e3dd },
	{ -1000000000000000e-30dd, -880018997536143e-25dd, 15e-88dd, 8800189975361430e-41dd },
	{ -69991579e18dd, -379e-37dd, 999999999999999e-15dd, 1000000002652680e-15dd },
	{ 5e-39dd, -164565e11dd, -763225052158548e-56dd, -8228250000000000e-38dd },
	// --- generated: huge exponent gaps both ways (sticky digit) ---
	{ -5000000000000000e37dd, 95e4dd, 106494853e97dd, 1064948530000000e90dd },
	{ -1637553e-60dd, 337608483e-86dd, -333e-62dd, -3330000000000000e-75dd },
	{ -82283782247489e58dd, -5898600293970e14dd, -7462990255e-15dd, 4853591421540021e83dd },
	{ 95641476724e-96dd, -3425769784e23dd, -10e20dd, -1000000000000000e6dd },
	{ 7e-28dd, -8487991746884e30dd, 46e108dd, 4600000000000000e94dd },
	{ -9999999999999998e-13dd, 9999999999999999e-79dd, 9999999999999998e-158dd, -9999999999999997e-76dd },
	{ -5000000000000001e-11dd, -53834069983e-55dd, 15e-96dd, 2691703499150001e-55dd },
	{ -3174146879555e1dd, 7198388e56dd, 70563879362e-17dd, -2284874080802616e61dd },
	{ -5327499002501e51dd, -404e57dd, 5e12dd, 2152309597010404e108dd },
	{ 9e68dd, 929e77dd, -8938365421739e207dd, -8938365421739000e204dd },
	{ -4721940895496827e-85dd, -311677926e-21dd, 15e-193dd, 1471724745003034e-97dd },
	{ 542097002138520e-65dd, 35e28dd, 387255402e59dd, 3872554020000000e52dd },
	{ -99e-97dd, 5000000000000001e-75dd, 1612229827e-278dd, -4950000000000001e-170dd },
	{ -21172172743336e-62dd, -4999999999999999e34dd, -10e47dd, -1000000000000000e33dd },
	{ -4281617101163e90dd, -8841495003e30dd, 226746796e25dd, 3785589620469201e127dd },
	{ 54436729428e75dd, 8e90dd, 361794585418639e246dd, 3617945854186390e245dd },
	{ -5e52dd, 861708039070e77dd, 209698e75dd, -4308540195350000e126dd },
	{ 2108640083e-100dd, -50e8dd, -474872351e-189dd, -1054320041500000e-96dd },
	{ -9916e-69dd, 98524666643e-72dd, 1150344e-235dd, -9769705944319880e-142dd },
	{ 90952e77dd, 5000000000000001e32dd, -9999999999999998e39dd, 4547600000000001e114dd },
	{ 95e-34dd, 4999999999999999e-73dd, -1000000000000000e-195dd, 4749999999999999e-105dd },
	{ 10e85dd, 4999999999999999e-95dd, -21e52dd, -2100000000000000e38dd },
	{ -53e91dd, 327855526886e24dd, 999999999999999e161dd, 9999999999999990e160dd },
	{ -79337249834711e-35dd, 952438850e-64dd, 9e-189dd, -7556387899473483e-92dd },
	{ 2985e61dd, -15129440114099e68dd, -95e220dd, -9500000000000000e206dd },
	{ -7705651450358501e-58dd, -9999999999999999e-18dd, -767e16dd, -7670000000000000e3dd },
	{ 9869670852713631e13dd, 2879377e20dd, -6611903099e1dd, 2841850325087402e40dd },
	{ 8530713622e-61dd, -16749197539e-62dd, 999999999999999e-12dd, 9999999999999990e-13dd },
	{ -9499e9dd, -440836438545291e5dd, 50e-85dd, 4187505329741719e17dd },
	{ -1e-9dd, -99e95dd, 99e40dd, 9900000000000000e72dd },
	{ -63952e60dd, 9521449e89dd, -8721267275232576e107dd, -6089157064480000e145dd },
	{ -937e-92dd, -99e90dd, -561244e42dd, -5612440000000000e32dd },
	{ 853414056e100dd, 2137701e-22dd, 42356532e-11dd, 1824344080925256e78dd },
	{ 9e51dd, -4198147643977e-100dd, 7376235228383180e33dd, 7376235228383180e33dd },
	{ 78e88dd, -941974801404351e54dd, -487e249dd, -4870000000000000e236dd },
	{ -4406900002139145e69dd, 487e38dd, 4276662e149dd, 4276662000000000e140dd },
	{ 4601585483e100dd, -1000000000000001e34dd, -6880e40dd, -4601585483000005e143dd },
	{ -99e-15dd, -1256364e12dd, -351046452306e-47dd, 1243800360000000e-10dd },
	{ 895078e-77dd, 1e79dd, -97395048e79dd, -9739504800000000e71dd },
	{ 47478e46dd, -95e-55dd, -986853743962811e37dd, -9868537439628110e36dd },
	// --- generated: near cancellation, z close to -x*y ---
	{ 58623128368e30dd, -8615778e32dd, 5050838596841905e64dd, 196e62dd },
	{ 10398e41dd, 763e4dd, -7933674e45dd, 0e45dd },
	{ 639579560163088e-23dd, -50e1dd, 3197897800815442e-21dd, 20e-22dd },
	{ 96171852970e-11dd, 15e-14dd, -1442577794551e-25dd, -1e-25dd },
	{ 999999999999999e-33dd, 999999999999999e-43dd, -9999999999999979e-62dd, 100000000000001e-76dd },
	{ 9849910408534774e5dd, 838742548809e44dd, -8261538961594757e61dd, -2188131215834e49dd },
	{ 62e17dd, 1e49dd, -61e66dd, 1e66dd },
	{ 2772445189529373e-27dd, 999999999999999e-5dd, -2772445189529372e-17dd, -1772445189529373e-32dd },
	{ 9999999999999999e47dd, -235e-39dd, 2349999999999998e11dd, -1765e8dd },
	{ 1000000000000001e36dd, 968028173254583e-46dd, -9680281732545838e4dd, 168028173254583e-10dd },
	{ 73e-1dd, -2418537739e-2dd, 176553254947e-3dd, 0e-3dd },
	{ 883163e-24dd, -15e30dd, 13247445e6dd, 0e6dd },
	{ 84240911e-32dd, -27106772e0dd, 2283499167549290e-32dd, -2e-32dd },
	{ 1000000000000000e-25dd, 4999999999999999e-15dd, -4999999999999999e-25dd, 0e-40dd },
	{ 401714500594e31dd, -6951542e38dd, 2792535222888218e72dd, 2052e69dd },
	{ 100933547178015e-35dd, -477795313241155e-25dd, 4822557579046055e-47dd, -23213409207325e-60dd },
	{ 37e13dd, 783e-45dd, -28970e-32dd, 1e-32dd },
	{ 5541581979273e38dd, -50e24dd, 277079098963648e62dd, -2e62dd },
	{ 50e-41dd, 6506479487839e46dd, -325323974391949e5dd, 1e5dd },
	{ 28196287e-2dd, 8593442139245315e26dd, -2423031608760551e32dd, -234854595e24dd },
	{ 9e11dd, 9999999999999998e35dd, -8999999999999997e47dd, 12e46dd },
	{ 9e34dd, -6152500527471e-49dd, 55372504747241e-15dd, 2e-15dd },
	{ 704652648e8dd, 12e-31dd, -8455831776e-23dd, 0e-23dd },
	{ 8487564395435e12dd, 4999999999999999e-16dd, -4243782197717501e9dd, -18487564395435e-4dd },
	{ 1519321688802e5dd, 39421e-22dd, -5989318029426362e-16dd, 22e-17dd },
	{ 881592841219823e21dd, -56764e-46dd, 5004273603900204e-21dd, 7228e-25dd },
	{ 209943144038e-35dd, 10e-34dd, -2099431440378e-69dd, 2e-69dd },
	{ 5785e-8dd, -54e21dd, 312390e13dd, 0e13dd },
	{ 1000000000000001e46dd, -302941031e49dd, 3029410310000002e103dd, -102941031e95dd },
	{ 5e-43dd, -9833207e-45dd, 49166035e-88dd, 0e-88dd },
	{ 4999999999999999e-14dd, 7589645782e28dd, -3794822891000000e24dd, -7589645782e14dd },
	{ 855192371663e-26dd, 1153880024849762e17dd, -9867893950658291e2dd, 240041094206e-9dd },
	{ 797e33dd, 60198e-27dd, -47977805e6dd, 1e6dd },
	{ 9e-33dd, -23870075e-8dd, 214830675e-41dd, 0e-41dd },
	{ 2092e29dd, -2e30dd, 4183e59dd, -1e59dd },
	{ 6623652e-18dd, 16542e-7dd, -109568451385e-25dd, -1e-25dd },
	{ 367406041899e16dd, -60511e-19dd, 2223210700135037e-2dd, -19e-3dd },
	{ 480466417966448e-5dd, 9999999999999999e2dd, -4804664179664479e12dd, 519533582033552e-3dd },
	{ 54252671544619e-18dd, 3e3dd, -162758014633857e-15dd, 0e-15dd },
	{ 10e-16dd, -10e9dd, 101e-7dd, 1e-7dd },
	{ 876661006564e18dd, 24841e48dd, -2177713606405630e67dd, 24e66dd },
	{ 3787421408524e-7dd, -8093e37dd, 3065160145918474e31dd, 8e30dd },
	{ 176295793158e31dd, -9e-1dd, 1586662138424e30dd, 2e30dd },
	{ 819826e21dd, 1e-37dd, -819824e-16dd, 2e-16dd },
	{ 1e47dd, -32520520664095e-26dd, 32520520664094e21dd, -1e21dd },
	{ 68656e-4dd, 1e23dd, -68654e19dd, 2e19dd },
	{ 42914e-15dd, -1172796436024e31dd, 5032938625553393e17dd, -6e16dd },
	{ 7360162319277e22dd, -5e21dd, 36800811596385e43dd, 0e43dd },
	{ 578860976581e25dd, 25492056791255e-18dd, -1475635688924418e17dd, 2560599155e7dd },
	{ 1000000000000000e-23dd, 5000000000000000e35dd, -5000000000000001e27dd, -1000000000000000e12dd },
	{ 656520956240544e-31dd, -99102e12dd, 6506253980535038e-15dd, -11488e-19dd },
	{ 4999999999999999e44dd, 4403735e-40dd, -2201867499999998e11dd, 15596265e4dd },
	{ 10477135e17dd, -9e-28dd, 94294215e-11dd, 0e-11dd },
	{ 854576736e-23dd, -488762511090e2dd, 4176850714064559e-16dd, -102240e-21dd },
	{ 5000000000000001e36dd, -9999999999999998e-49dd, 5000000000000002e3dd, 2000000000000000e-12dd },
	{ 42977706e-42dd, -96911758e-46dd, 4165045043267146e-88dd, -2e-88dd },
	{ 1000000000000000e26dd, -634806e-19dd, 6348059999999998e12dd, -200000e7dd },
	{ 52380e-5dd, 9e49dd, -471418e44dd, 2e44dd },
	{ 5e18dd, -99e48dd, 494e66dd, -1e66dd },
	{ 631904166354e-49dd, -95e2dd, 60030895803630e-47dd, 0e-47dd },
	{ 9e-41dd, 79397765e-42dd, -714579885e-83dd, 0e-83dd },
	{ 95e37dd, -67073958e39dd, 6372026010e76dd, 0e76dd },
	{ 49e-23dd, -80e48dd, 3920e25dd, 0e25dd },
	{ 10e-15dd, -9999999999999998e27dd, 9999999999999998e13dd, 0e12dd },
	{ 805053768216224e-14dd, 36558e-18dd, -2943115565844872e-28dd, -3008e-32dd },
	{ 158858e-3dd, -5000000000000001e-48dd, 7942900000000002e-46dd, 41142e-51dd },
	{ 374e7dd, 242e-8dd, -90510e-1dd, -2e-1dd },
	{ 54856854817e-41dd, 411995e17dd, -2260074990032993e-23dd, -15e-24dd },
	{ 833682958653330e28dd, 25573e-8dd, -2131977430164161e24dd, -1910e20dd },
	{ 9999999999999998e-25dd, -59221e-37dd, 5922099999999999e-57dd, 18442e-62dd },
	// --- generated: exact ties in the product, with and without a small z ---
	{ 42475717e-2dd, -275679188e16dd, 0e0dd, -1170967117227780e15dd },
	{ 97970347e-5dd, -357519165e17dd, 0e0dd, -3502627665420026e13dd },
	{ 11484333e-4dd, 629484499e4dd, 0e0dd, 7229209604854167e0dd },
	{ 77992069e-2dd, -795316491e19dd, 0e0dd, -6202837864290988e18dd },
	{ 20354495e-9dd, -509709118e14dd, 0e0dd, -1037487169378541e6dd },
	{ 18588631e6dd, 178302896e4dd, 0e0dd, 3314406739975376e10dd },
	{ 65823295e19dd, 156995401e-12dd, 0e0dd, 1033395459366630e8dd },
	{ 19810135e-17dd, 593601504e12dd, 0e0dd, 1175932593044304e-4dd },
	{ 75428719e-12dd, 466976265e18dd, 0e0dd, 3522342147235454e7dd },
	{ 84484451e-15dd, 477643356e12dd, 0e0dd, 4035343670545756e-2dd },
	{ 20877611e12dd, 958901152e19dd, 0e0dd, 2001956523890787e32dd },
	{ 76563043e2dd, -646156803e-18dd, 0e0dd, -4947173109283153e-15dd },
	{ 28773637e-13dd, -485007676e-4dd, 0e0dd, -1395543481143761e-16dd },
	{ 75922051e-11dd, 669975866e-6dd, 0e0dd, 5086594186722117e-16dd },
	{ 16592507e7dd, 852927727e1dd, 0e0dd, 1415220928074159e9dd },
	{ 30051753e-8dd, -223264253e14dd, 0e0dd, -6709482184885509e6dd },
	{ 56563075e12dd, -218163006e-13dd, 0e0dd, -1233997047060345e0dd },
	{ 85422977e13dd, -549041539e-16dd, 0e0dd, -4690076275804160e-2dd },
	{ 88207937e-1dd, 627299613e6dd, 0e0dd, 5533280474362838e6dd },
	{ 20116425e18dd, 296070760e17dd, 0e0dd, 5955885238233000e35dd },
	{ 58200793e11dd, -792637427e-9dd, 0e0dd, -4613212681287961e3dd },
	{ 50895233e16dd, -678194649e16dd, 0e0dd, -3451687468020822e33dd },
	{ 88505893e9dd, 422426255e-16dd, 0e0dd, 3738721292542072e-6dd },
	{ 49326223e-19dd, 732657746e-20dd, 0e0dd, 3613923936187336e-38dd },
	{ 86270881e-18dd, 619125139e-7dd, 0e0dd, 5341247119077746e-24dd },
	{ 35028343e-18dd, -142848928e-13dd, 0e0dd, -5003761247166304e-31dd },
	{ 13325025e-8dd, -651959160e-9dd, 0e0dd, -8687372105979000e-17dd },
	{ 72932331e8dd, 180217131e1dd, 0e0dd, 1314365544996236e10dd },
	{ 80352153e7dd, -907906002e-16dd, 0e0dd, -7295220198232231e-8dd },
	{ 50418525e12dd, -385985495e-14dd, 0e0dd, -1946081932929488e-1dd },
	{ 7724241523254167e0dd, 5e-1dd, -0e-20dd, 3862120761627084e0dd },
	{ 2330802670470394e0dd, 5e-1dd, 1e-38dd, 1165401335235197e0dd },
	{ 1239954314327315e0dd, 5e-1dd, 0e-33dd, 6199771571636575e-1dd },
	{ 2557775618247163e0dd, 5e-1dd, 0e-22dd, 1278887809123582e0dd },
	{ 7879016092743362e0dd, 5e-1dd, -0e-23dd, 3939508046371681e0dd },
	{ 6271970849185244e0dd, 5e-1dd, -0e-36dd, 3135985424592622e0dd },
	{ 4652950960124529e0dd, 5e-1dd, -0e-27dd, 2326475480062264e0dd },
	{ 3879510858156276e0dd, 5e-1dd, -0e-21dd, 1939755429078138e0dd },
	{ 3856346557192404e0dd, 5e-1dd, 0e-23dd, 1928173278596202e0dd },
	{ 4708458211537228e0dd, 5e-1dd, -0e-36dd, 2354229105768614e0dd },
	{ 8186825348409403e0dd, 5e-1dd, -1e-33dd, 4093412674204701e0dd },
	{ 3730305455992246e0dd, 5e-1dd, -0e-37dd, 1865152727996123e0dd },
	{ 6065372367749155e0dd, 5e-1dd, -0e-26dd, 3032686183874578e0dd },
	{ 8338346757021560e0dd, 5e-1dd, -0e-40dd, 4169173378510780e0dd },
	{ 4851605765128188e0dd, 5e-1dd, 0e-39dd, 2425802882564094e0dd },
	{ 6168146460902473e0dd, 5e-1dd, -0e-39dd, 3084073230451236e0dd },
	{ 1739557482602674e0dd, 5e-1dd, -0e-24dd, 8697787413013370e-1dd },
	{ 8587388168906449e0dd, 5e-1dd, -0e-31dd, 4293694084453224e0dd },
	{ 4482247984476916e0dd, 5e-1dd, -1e-23dd, 2241123992238458e0dd },
	{ 5321794917731191e0dd, 5e-1dd, -1e-35dd, 2660897458865595e0dd },
	{ 9187569919857226e0dd, 5e-1dd, -0e-36dd, 4593784959928613e0dd },
	{ 1622607445302867e0dd, 5e-1dd, -1e-25dd, 8113037226514335e-1dd },
	{ 8983845758598304e0dd, 5e-1dd, 0e-33dd, 4491922879299152e0dd },
	{ 7702226304037998e0dd, 5e-1dd, 0e-35dd, 3851113152018999e0dd },
	{ 5711563117500101e0dd, 5e-1dd, 0e-33dd, 2855781558750050e0dd },
	{ 3551199628001245e0dd, 5e-1dd, -0e-24dd, 1775599814000622e0dd },
	{ 7789110769521253e0dd, 5e-1dd, 0e-33dd, 3894555384760626e0dd },
	{ 8340928196744154e0dd, 5e-1dd, 0e-25dd, 4170464098372077e0dd },
	{ 3096934282434379e0dd, 5e-1dd, -1e-25dd, 1548467141217189e0dd },
	{ 1496555778292628e0dd, 5e-1dd, -0e-34dd, 7482778891463140e-1dd },
	// --- generated: subnormal range ---
	{ -3101662e-158dd, -4999999999999999e-26dd, 0e0dd, 1550831000000000e-177dd },
	{ -5000000000000001e-358dd, -500465404555e-100dd, 0e0dd, 0e-398dd },
	{ 35175e-109dd, -91760869890261e-88dd, -6524e-385dd, -3227688598389931e-194dd },
	{ -999999999999999e-246dd, -5000000000000001e-85dd, 23765e-386dd, 4999999999999996e-316dd },
	{ 5e-391dd, -786e-75dd, 83467575852445e-395dd, 8346757585244500e-397dd },
	{ 99e-226dd, -9999999999999998e-99dd, 720298445001296e-381dd, -9899999999999998e-323dd },
	{ 1000000000000000e-277dd, 4999999999999999e-65dd, -9999999999999999e-393dd, 4999999999999999e-327dd },
	{ 9787118e-314dd, 75e-81dd, -50e-389dd, 684033850e-395dd },
	{ 2011824392449055e-321dd, -8464e-89dd, 0e0dd, -17028082e-398dd },
	{ 7340575115e-295dd, -9999999999999998e-5dd, 28470353120237e-392dd, -7340575114999999e-290dd },
	{ 9999999999999999e-140dd, 10e-78dd, 597324771212308e-384dd, 9999999999999999e-217dd },
	{ -9613338584214e-125dd, -4999999999999999e-73dd, 0e0dd, 4806669292106999e-185dd },
	{ -511939735091032e-308dd, 50e-28dd, 0e0dd, -2559698675455160e-335dd },
	{ -62702604633746e-142dd, -162520081533493e-39dd, 0e0dd, 1019043241743878e-168dd },
	{ 99e-136dd, 86006e-14dd, -46859851109919e-383dd, 8514594000000000e-159dd },
	{ 1000000000000001e-149dd, 38315794649e-9dd, 0e0dd, 3831579464900004e-148dd },
	{ 753447e-117dd, -4999999999999999e-22dd, -93e-387dd, -3767234999999999e-133dd },
	{ -93901584e-160dd, 742727173e-65dd, 0e0dd, -6974325802454203e-224dd },
	{ 99631242469721e-114dd, -225e-76dd, -35503098313e-390dd, -2241702955568723e-189dd },
	{ 662463767e-251dd, -47571251523525e-47dd, 0e0dd, -3151423048517886e-291dd },
	{ 1000000000000000e-216dd, 95e-92dd, -1e-396dd, 9500000000000000e-307dd },
	{ -606e-392dd, 14792810707e-21dd, 0e0dd, -0e-398dd },
	{ -790e-128dd, 99e-18dd, 0e0dd, -78210e-146dd },
	{ 5000000000000001e-161dd, -122777135339e-70dd, 0e0dd, -6138856766950001e-220dd },
	{ 9e-114dd, 77294877162e-37dd, 1000000000000000e-386dd, 6956538944580000e-155dd },
	{ -95e-376dd, -1652086169060e-37dd, -81211344323e-385dd, -8121134432300000e-390dd },
	{ -317876e-232dd, 45754390e-75dd, 0e0dd, -14544222475640e-307dd },
	{ 144158019517003e-152dd, -1e-25dd, 5e-397dd, -1441580195170030e-178dd },
	{ 1613779614e-310dd, 2531156e-20dd, 0e0dd, 4084727952653784e-330dd },
	{ -551701907e-336dd, -1000000000000001e-68dd, 0e0dd, 5517019070000006e-396dd },
	{ -8e-356dd, 700364631127e-26dd, 93796757521680e-388dd, -5602823252258478e-385dd },
	{ 375787167276e-282dd, 5320e-3dd, 3129106670660905e-397dd, 1999187729908320e-285dd },
	{ -3112175240410e-323dd, -59089150e-47dd, -266275e-391dd, 1838957896068726e-365dd },
	{ -6490484157e-282dd, -10e-78dd, -6e-387dd, 6490484157000000e-365dd },
	{ 8013181490e-214dd, -3e-16dd, 0e0dd, -24039544470e-230dd },
	{ -4999999999999999e-173dd, -85e-30dd, -1000000000000001e-389dd, 4249999999999999e-201dd },
	{ -5122533e-343dd, -865085972956e-54dd, -19870363760e-398dd, 4431431442317181e-394dd },
	{ 7293811196e-100dd, -37307935367234e-15dd, 4999999999999999e-393dd, -2721170366811757e-107dd },
	{ 3197234956923358e-187dd, 657801732e-9dd, 0e0dd, 2103146692275130e-187dd },
	{ 9999999999999999e-355dd, 4999999999999999e-44dd, 98550321137253e-392dd, 5000000000098549e-383dd },
	{ -809824913517958e-180dd, -2947e-96dd, 0e0dd, 2386554020137422e-273dd },
	{ 12546236951291e-323dd, 1e-96dd, 0e0dd, 0e-398dd },
	{ 1631200e-367dd, 5e-34dd, 0e0dd, 8156e-398dd },
	{ 6e-330dd, 281629e-15dd, 5083351196e-385dd, 1689774000000000e-354dd },
	{ 7534197e-147dd, 871343e-88dd, 0e0dd, 6564869816571e-235dd },
	{ 9e-144dd, 6076e-84dd, 8156644542111140e-386dd, 5468400000000000e-239dd },
	{ 4811795e-357dd, 9054165e-72dd, 0e0dd, 0e-398dd },
	{ 50e-144dd, 1e-14dd, -4999999999999999e-385dd, 5000000000000000e-172dd },
	{ -3923996970233e-210dd, 287133496779e-66dd, 5327e-396dd, -1126710971413203e-267dd },
	{ -50e-161dd, -967586e-59dd, 0e0dd, 48379300e-220dd },
	{ -2246162e-244dd, 3261695209443e-72dd, 45e-384dd, -7326295835032908e-313dd },
	{ -46203288795256e-259dd, 4960975830e-20dd, -99e-387dd, -2292133989797748e-271dd },
	{ 6130e-357dd, 999999999999999e-42dd, 81310e-391dd, 6130008130999994e-396dd },
	{ 99e-181dd, -9999999999999998e-13dd, -5408881e-380dd, -9899999999999998e-192dd },
	{ 3232e-220dd, 887e-98dd, 0e0dd, 2866784e-318dd },
	{ -3313e-252dd, -8854378621786e-84dd, 0e0dd, 2933455637397702e-335dd },
	{ -970840e-152dd, 8112e-92dd, 114295932e-392dd, -7875454080000000e-250dd },
	{ 50e-373dd, 99e-81dd, 0e0dd, 0e-398dd },
	{ -7641e-227dd, 78357187e-75dd, 6618043e-380dd, -5987272658670000e-306dd },
	{ 54049485e-304dd, -8576603722916e-97dd, 0e0dd, -4635610142726925e-396dd },
	{ 5484420e-395dd, 3021041071429587e-9dd, 0e0dd, 1656865807296986e-397dd },
	{ 2274488000088549e-391dd, 394367e-10dd, 0e0dd, 8969830091309208e-396dd },
	{ 2e-393dd, -357838388341e-10dd, 0e0dd, -7156768e-398dd },
	{ 1000000000000000e-390dd, -25209189e-3dd, 0e0dd, -2520918900000000e-386dd },
	{ 762132467e-390dd, 94690743731e-1dd, 0e0dd, 7216689012177181e-387dd },
	{ 80331813e-390dd, 8721891350719e-8dd, 0e0dd, 7006453449922761e-393dd },
	{ 9999999999999999e-396dd, -45801387e-5dd, 0e0dd, -4580138700000000e-393dd },
	{ 1e-397dd, -7520834e-7dd, 0e0dd, -8e-398dd },
	{ 5e-394dd, 98e-10dd, 0e0dd, 0e-398dd },
	{ 18489e-398dd, 59398181725341e-8dd, 0e0dd, 10982129819e-398dd },
	{ 64e-397dd, 6032974829e-4dd, 0e0dd, 386110389e-398dd },
	{ 9307262332942e-390dd, -4794e-10dd, 0e0dd, -446190156241239e-398dd },
	{ 31739941880e-396dd, 90220855312e-10dd, 0e0dd, 28636047039668e-398dd },
	{ 85922621e-390dd, -2513910314079e-7dd, 0e0dd, -2160017631446009e-392dd },
	{ 1000000000000001e-398dd, -83094371770187e-10dd, 0e0dd, -8309437177018708e-395dd },
	{ 3100425758296674e-391dd, -96648105936547e-3dd, 0e0dd, -2996502771362560e-380dd },
	{ 4e-398dd, 3927825e-6dd, 0e0dd, 16e-398dd },
	{ 180660e-393dd, -71908391e-6dd, 0e0dd, -1299096991806e-398dd },
	{ 98421904736785e-394dd, 8e-1dd, 0e0dd, 787375237894280e-395dd },
	{ 372619206086651e-391dd, -5809088634e-7dd, 0e0dd, -2164577994888068e-389dd },
	{ 4999999999999999e-395dd, -8698e-4dd, 0e0dd, -4348999999999999e-395dd },
	{ 47e-396dd, 7780971201262e-8dd, 0e0dd, 365705646e-398dd },
	{ 15e-392dd, -999999999999999e-5dd, 0e0dd, -1499999999999998e-396dd },
	{ 156906473796e-390dd, -9386e-9dd, 0e0dd, -147272416304926e-398dd },
	{ 45607e-398dd, 796099524e-5dd, 0e0dd, 363077110e-398dd },
	{ 10e-393dd, 5000000000000001e-10dd, 0e0dd, 500000000000e-398dd },
	{ 72401e-397dd, 95e-5dd, 0e0dd, 688e-398dd },
	{ 63397902313e-398dd, 3396378516367e-3dd, 0e0dd, 2153232733986069e-393dd },
	{ 5000000000000000e-390dd, -982889715527e-3dd, 0e0dd, -4914448577635000e-381dd },
	{ 7625e-395dd, 50e-2dd, 0e0dd, 381250e-397dd },
	// --- generated: overflow range ---
	{ -38224459e274dd, 5000000000000000e170dd, 999999999999999e357dd, NINF },
	{ 221e337dd, 5000000000000001e168dd, 695293773306e355dd, PINF },
	{ -9536249e320dd, -4151161248894e83dd, -88138086540979e352dd, PINF },
	{ 243e189dd, -1084368562234e93dd, -15e351dd, -1500000000000000e337dd },
	{ -43e300dd, -2627500765466e154dd, -5000000000000000e357dd, PINF },
	{ -3303348174227e258dd, 9147733113845e116dd, 64794e351dd, NINF },
	{ -9e324dd, -9739051460648405e124dd, 5e359dd, PINF },
	{ -9001e215dd, 596848688e47dd, -17e346dd, -1700000000000000e332dd },
	{ 15e210dd, 951282e198dd, -10e369dd, PINF },
	{ -648240301596966e317dd, -541e164dd, 15e368dd, PINF },
	{ -999999999999999e173dd, -5e85dd, -85712e364dd, -8571200000000000e353dd },
	{ 5000000000000001e324dd, -4488550693e109dd, 69341e352dd, NINF },
	{ 1e192dd, 65897896803066e23dd, 9315822852e364dd, 9315822852000000e358dd },
	{ 1000000000000001e353dd, -9e39dd, 62e369dd, NINF },
	{ -5000000000000000e266dd, -999999999999999e36dd, -481379394295070e348dd, -4813793942950700e347dd },
	{ -736874e275dd, -2473936024898e155dd, 2921991634e355dd, PINF },
	{ -5e356dd, 9945077190740e5dd, 1000000000000000e346dd, -4972538595369900e359dd },
	{ -7684161742238411e239dd, -65276189643e129dd, 43578127e352dd, PINF },
	{ 7e319dd, 95e74dd, 554618e365dd, PINF },
	{ 50e363dd, -354160904e135dd, -638378624353e362dd, NINF },
	{ 2620e275dd, 7741870e5dd, -52123227884e369dd, -5212322788400000e364dd },
	{ -7e205dd, -1000000000000000e57dd, -5000000000000000e343dd, -5000000000000000e343dd },
	{ 248795221945462e327dd, -9999999999999999e71dd, 1275767996930647e348dd, NINF },
	{ 42e173dd, 9367e95dd, -6746120231747e358dd, -6746120231747000e355dd },
	{ -1000000000000001e223dd, 367e85dd, 5000000000000001e359dd, 5000000000000001e359dd },
	{ 8352621529480e277dd, -5000000000000000e167dd, 416418735e353dd, NINF },
	{ 4999999999999999e338dd, -312985414298493e47dd, -830e354dd, NINF },
	{ -9e213dd, -15e153dd, 3768213439071166e356dd, 3769563439071166e356dd },
	{ 368639515395293e270dd, -1460760713258497e22dd, 1000000000000000e346dd, 1000000000000000e346dd },
	{ -369509538e238dd, -84137e184dd, -95650793902617e366dd, PINF },
	{ 95e156dd, -6927354040e190dd, 9499063e362dd, 9499062999934190e353dd },
	{ -138e264dd, 525731468029827e74dd, -9999999999999999e345dd, -1000000725509426e346dd },
	{ 9999999999999998e267dd, -6e29dd, 94e359dd, 9400000000000000e345dd },
	{ -10e286dd, -299029831301e58dd, 7911e341dd, 2990298313017911e341dd },
	{ -1e249dd, -681928422e100dd, -11670409691e342dd, 6819272549590309e342dd },
	{ 46e205dd, 24e19dd, 4785993951601e347dd, 4785993951601000e344dd },
	{ 294372458e199dd, -28624123e54dd, 15e352dd, 1500000000000000e338dd },
	{ -60e214dd, -958e144dd, -2638315610739e360dd, -263831561016420e358dd },
	{ -8346473649305e364dd, 1000000000000001e23dd, -421303296775240e355dd, NINF },
	{ -1e174dd, -4965794084e5dd, 95e349dd, 9500000000000000e335dd },
	{ -440928123e260dd, 99e165dd, 691497176605651e355dd, NINF },
	{ -7e327dd, 1e93dd, -6626e364dd, NINF },
	{ 747694221953519e252dd, 846e141dd, 4999999999999999e342dd, PINF },
	{ 8776e195dd, -59942265672e97dd, -5e355dd, -5000000000000000e340dd },
	{ 166655081022806e226dd, 6173752245037387e110dd, -5744818509e342dd, 1028887180611430e351dd },
	{ -46892601987814e272dd, -5000000000000001e167dd, 2e355dd, PINF },
	{ -958222901459632e311dd, 4955243e58dd, 4e360dd, NINF },
	{ 496846e318dd, 58768299137100e76dd, -99e360dd, PINF },
	{ -83222331193e208dd, -41086e165dd, -253e365dd, PINF },
	{ 3106e271dd, -6456477285792e8dd, -479203135994676e367dd, -4792031359946760e366dd },
	{ 65744875167e196dd, -3e94dd, -54134160e343dd, -5413416000000000e335dd },
	{ -8535284e229dd, 5032626e2dd, 5e354dd, 5000000000000000e339dd },
	{ -16439774461e312dd, -2610832123789e192dd, -767e353dd, PINF },
	{ 565916e185dd, 99e50dd, 7284967e366dd, 7284967000000000e357dd },
	{ -15e366dd, 5000000000000001e74dd, 999999999999999e343dd, NINF },
	{ 1000000000000000e226dd, -390151598948e167dd, 5e349dd, NINF },
	{ 2e254dd, -20417468e35dd, -999999999999999e344dd, -9999999999999990e343dd },
	{ -1000000000000000e306dd, 7062382270059272e80dd, -93154e346dd, NINF },
	{ 9928e252dd, -47533087753945e124dd, 5e350dd, NINF },
	{ -61166e280dd, 4763871193e108dd, -931118415e360dd, NINF },
	// --- generated: the product overflows but the sum does not (x*y - x) ---
	{ 7361514259081127e369dd, 1546e-3dd, -7361514259081127e369dd, 4019386785458295e369dd },
	{ 6484749650571481e369dd, 1354e-3dd, -6484749650571481e369dd, 2295601376302304e369dd },
	{ 5688969779231128e369dd, 1520e-3dd, -5688969779231128e369dd, 2958264285200187e369dd },
	{ 9958442475670933e369dd, 1240e-3dd, -9958442475670933e369dd, 2390026194161024e369dd },
	{ 7204888877410666e369dd, 1439e-3dd, -7204888877410666e369dd, 3162946217183282e369dd },
	{ 7296629319330365e369dd, 1513e-3dd, -7296629319330365e369dd, 3743170840816477e369dd },
	{ 9379058098605770e369dd, 1841e-3dd, -9379058098605770e369dd, 7887787860927453e369dd },
	{ 7366553666700671e369dd, 1827e-3dd, -7366553666700671e369dd, 6092139882361455e369dd },
	{ 6182102495597365e369dd, 1934e-3dd, -6182102495597365e369dd, 5774083730887939e369dd },
	{ 5750270863065354e369dd, 1849e-3dd, -5750270863065354e369dd, 4881979962742486e369dd },
	{ 9464865857773752e369dd, 1430e-3dd, -9464865857773752e369dd, 4069892318842713e369dd },
	{ 6282980396460827e369dd, 1127e-3dd, -6282980396460827e369dd, 7979385103505250e368dd },
	{ 9569164871972924e369dd, 1829e-3dd, -9569164871972924e369dd, 7932837678865554e369dd },
	{ 6099716972704055e369dd, 1507e-3dd, -6099716972704055e369dd, 3092556505160956e369dd },
	{ 8995218085554353e369dd, 1522e-3dd, -8995218085554353e369dd, 4695503840659372e369dd },
	{ 9690348207965730e369dd, 1198e-3dd, -9690348207965730e369dd, 1918688945177215e369dd },
	{ 9520139598177817e369dd, 1651e-3dd, -9520139598177817e369dd, 6197610878413759e369dd },
	{ 8512737323357452e369dd, 1259e-3dd, -8512737323357452e369dd, 2204798966749580e369dd },
	{ 9307672466558367e369dd, 1351e-3dd, -9307672466558367e369dd, 3266993035761987e369dd },
	{ 5381035839852937e369dd, 1479e-3dd, -5381035839852937e369dd, 2577516167289557e369dd },
	{ 9056540962265135e369dd, 3e0dd, -6801109065183621e369dd, PINF },
	{ 7154256878006879e369dd, 5e0dd, -9354164025171149e369dd, PINF },
	{ 8858764021907887e369dd, 5e0dd, -5767655153597280e369dd, PINF },
	{ 6395593639170565e369dd, 6e0dd, -6316834496965834e369dd, PINF },
	{ 8649029020864307e369dd, 4e0dd, -9086957412291452e369dd, PINF },
	{ 7701670784502499e369dd, 8e0dd, -8453313826201799e369dd, PINF },
	{ 5778234662849468e369dd, 5e0dd, -8520568664118216e369dd, PINF },
	{ 9936472752473975e369dd, 3e0dd, -9209286532546015e369dd, PINF },
	{ 8698104773231547e369dd, 7e0dd, -7925469614026805e369dd, PINF },
	{ 9125773493063303e369dd, 4e0dd, -5067323388743117e369dd, PINF },
	// --- generated: the sticky digit decides a tie ---
	{ 1716413478514451e-22dd, 2913051e-65dd, 7659702215819828e-65dd, 7659702215819829e-65dd },
	{ 1716413478514451e-22dd, 2913051e-65dd, 7659702215819829e-65dd, 7659702215819830e-65dd },
	{ 1716413478514451e-22dd, 2913051e-65dd, -7659702215819828e-65dd, -7659702215819827e-65dd },
	{ 1716413478514451e-22dd, 2913051e-65dd, -7659702215819829e-65dd, -7659702215819828e-65dd },
	{ -1716413478514451e-22dd, 2913051e-65dd, 7659702215819828e-65dd, 7659702215819827e-65dd },
	{ -1716413478514451e-22dd, 2913051e-65dd, 7659702215819829e-65dd, 7659702215819828e-65dd },
	{ -1716413478514451e-22dd, 2913051e-65dd, -7659702215819828e-65dd, -7659702215819829e-65dd },
	{ -1716413478514451e-22dd, 2913051e-65dd, -7659702215819829e-65dd, -7659702215819830e-65dd },
	{ 1716413478514451e-33dd, 2913051e149dd, 6522733459291284e138dd, 6522733459291285e138dd },
	{ 1716413478514451e-33dd, 2913051e149dd, 6522733459291285e138dd, 6522733459291286e138dd },
	{ 1716413478514451e-33dd, 2913051e149dd, -6522733459291284e138dd, -6522733459291283e138dd },
	{ 1716413478514451e-33dd, 2913051e149dd, -6522733459291285e138dd, -6522733459291284e138dd },
	{ -1716413478514451e-33dd, 2913051e149dd, 6522733459291284e138dd, 6522733459291283e138dd },
	{ -1716413478514451e-33dd, 2913051e149dd, 6522733459291285e138dd, 6522733459291284e138dd },
	{ -1716413478514451e-33dd, 2913051e149dd, -6522733459291284e138dd, -6522733459291285e138dd },
	{ -1716413478514451e-33dd, 2913051e149dd, -6522733459291285e138dd, -6522733459291286e138dd },
	{ 1716413478514451e-39dd, 2913051e-83dd, 3417398130775470e-100dd, 3417398130775471e-100dd },
	{ 1716413478514451e-39dd, 2913051e-83dd, 3417398130775471e-100dd, 3417398130775472e-100dd },
	{ 1716413478514451e-39dd, 2913051e-83dd, -3417398130775470e-100dd, -3417398130775469e-100dd },
	{ 1716413478514451e-39dd, 2913051e-83dd, -3417398130775471e-100dd, -3417398130775470e-100dd },
	{ -1716413478514451e-39dd, 2913051e-83dd, 3417398130775470e-100dd, 3417398130775469e-100dd },
	{ -1716413478514451e-39dd, 2913051e-83dd, 3417398130775471e-100dd, 3417398130775470e-100dd },
	{ -1716413478514451e-39dd, 2913051e-83dd, -3417398130775470e-100dd, -3417398130775471e-100dd },
	{ -1716413478514451e-39dd, 2913051e-83dd, -3417398130775471e-100dd, -3417398130775472e-100dd },
	{ 721797981448637e-20dd, 6927146e-88dd, 2870415638366094e-86dd, 2870415638366095e-86dd },
	{ 721797981448637e-20dd, 6927146e-88dd, 2870415638366095e-86dd, 2870415638366096e-86dd },
	{ 721797981448637e-20dd, 6927146e-88dd, -2870415638366094e-86dd, -2870415638366093e-86dd },
	{ 721797981448637e-20dd, 6927146e-88dd, -2870415638366095e-86dd, -2870415638366094e-86dd },
	{ -721797981448637e-20dd, 6927146e-88dd, 2870415638366094e-86dd, 2870415638366093e-86dd },
	{ -721797981448637e-20dd, 6927146e-88dd, 2870415638366095e-86dd, 2870415638366094e-86dd },
	{ -721797981448637e-20dd, 6927146e-88dd, -2870415638366094e-86dd, -2870415638366095e-86dd },
	{ -721797981448637e-20dd, 6927146e-88dd, -2870415638366095e-86dd, -2870415638366096e-86dd },
	{ 721797981448637e-25dd, 6927146e-43dd, 4103007185458096e-46dd, 4103007185458097e-46dd },
	{ 721797981448637e-25dd, 6927146e-43dd, 4103007185458097e-46dd, 4103007185458098e-46dd },
	{ 721797981448637e-25dd, 6927146e-43dd, -4103007185458096e-46dd, -4103007185458095e-46dd },
	{ 721797981448637e-25dd, 6927146e-43dd, -4103007185458097e-46dd, -4103007185458096e-46dd },
	{ -721797981448637e-25dd, 6927146e-43dd, 4103007185458096e-46dd, 4103007185458095e-46dd },
	{ -721797981448637e-25dd, 6927146e-43dd, 4103007185458097e-46dd, 4103007185458096e-46dd },
	{ -721797981448637e-25dd, 6927146e-43dd, -4103007185458096e-46dd, -4103007185458097e-46dd },
	{ -721797981448637e-25dd, 6927146e-43dd, -4103007185458097e-46dd, -4103007185458098e-46dd },
	{ 721797981448637e-38dd, 6927146e-28dd, 4130609921908638e-44dd, 4130609921908639e-44dd },
	{ 721797981448637e-38dd, 6927146e-28dd, 4130609921908639e-44dd, 4130609921908640e-44dd },
	{ 721797981448637e-38dd, 6927146e-28dd, -4130609921908638e-44dd, -4130609921908637e-44dd },
	{ 721797981448637e-38dd, 6927146e-28dd, -4130609921908639e-44dd, -4130609921908638e-44dd },
	{ -721797981448637e-38dd, 6927146e-28dd, 4130609921908638e-44dd, 4130609921908637e-44dd },
	{ -721797981448637e-38dd, 6927146e-28dd, 4130609921908639e-44dd, 4130609921908638e-44dd },
	{ -721797981448637e-38dd, 6927146e-28dd, -4130609921908638e-44dd, -4130609921908639e-44dd },
	{ -721797981448637e-38dd, 6927146e-28dd, -4130609921908639e-44dd, -4130609921908640e-44dd },
	{ 290309619053e15dd, 17222991151e-53dd, 6957366421084142e-16dd, 6957366421084143e-16dd },
	{ 290309619053e15dd, 17222991151e-53dd, 6957366421084143e-16dd, 6957366421084144e-16dd },
	{ 290309619053e15dd, 17222991151e-53dd, -6957366421084142e-16dd, -6957366421084141e-16dd },
	{ 290309619053e15dd, 17222991151e-53dd, -6957366421084143e-16dd, -6957366421084142e-16dd },
	{ -290309619053e15dd, 17222991151e-53dd, 6957366421084142e-16dd, 6957366421084141e-16dd },
	{ -290309619053e15dd, 17222991151e-53dd, 6957366421084143e-16dd, 6957366421084142e-16dd },
	{ -290309619053e15dd, 17222991151e-53dd, -6957366421084142e-16dd, -6957366421084143e-16dd },
	{ -290309619053e15dd, 17222991151e-53dd, -6957366421084143e-16dd, -6957366421084144e-16dd },
	{ 290309619053e-31dd, 17222991151e90dd, 6579048323044320e81dd, 6579048323044321e81dd },
	{ 290309619053e-31dd, 17222991151e90dd, 6579048323044321e81dd, 6579048323044322e81dd },
	{ 290309619053e-31dd, 17222991151e90dd, -6579048323044320e81dd, -6579048323044319e81dd },
	{ 290309619053e-31dd, 17222991151e90dd, -6579048323044321e81dd, -6579048323044320e81dd },
	{ -290309619053e-31dd, 17222991151e90dd, 6579048323044320e81dd, 6579048323044319e81dd },
	{ -290309619053e-31dd, 17222991151e90dd, 6579048323044321e81dd, 6579048323044320e81dd },
	{ -290309619053e-31dd, 17222991151e90dd, -6579048323044320e81dd, -6579048323044321e81dd },
	{ -290309619053e-31dd, 17222991151e90dd, -6579048323044321e81dd, -6579048323044322e81dd },
	{ 290309619053e13dd, 17222991151e62dd, 7573481641993868e97dd, 7573481641993869e97dd },
	{ 290309619053e13dd, 17222991151e62dd, 7573481641993869e97dd, 7573481641993870e97dd },
	{ 290309619053e13dd, 17222991151e62dd, -7573481641993868e97dd, -7573481641993867e97dd },
	{ 290309619053e13dd, 17222991151e62dd, -7573481641993869e97dd, -7573481641993868e97dd },
	{ -290309619053e13dd, 17222991151e62dd, 7573481641993868e97dd, 7573481641993867e97dd },
	{ -290309619053e13dd, 17222991151e62dd, 7573481641993869e97dd, 7573481641993868e97dd },
	{ -290309619053e13dd, 17222991151e62dd, -7573481641993868e97dd, -7573481641993869e97dd },
	{ -290309619053e13dd, 17222991151e62dd, -7573481641993869e97dd, -7573481641993870e97dd },
	{ 83686681651e-2dd, 59746663404e109dd, 5091251325251272e129dd, 5091251325251273e129dd },
	{ 83686681651e-2dd, 59746663404e109dd, 5091251325251273e129dd, 5091251325251274e129dd },
	{ 83686681651e-2dd, 59746663404e109dd, -5091251325251272e129dd, -5091251325251271e129dd },
	{ 83686681651e-2dd, 59746663404e109dd, -5091251325251273e129dd, -5091251325251272e129dd },
	{ -83686681651e-2dd, 59746663404e109dd, 5091251325251272e129dd, 5091251325251271e129dd },
	{ -83686681651e-2dd, 59746663404e109dd, 5091251325251273e129dd, 5091251325251272e129dd },
	{ -83686681651e-2dd, 59746663404e109dd, -5091251325251272e129dd, -5091251325251273e129dd },
	{ -83686681651e-2dd, 59746663404e109dd, -5091251325251273e129dd, -5091251325251274e129dd },
	{ 83686681651e-28dd, 59746663404e-34dd, 7444336551646618e-40dd, 7444336551646619e-40dd },
	{ 83686681651e-28dd, 59746663404e-34dd, 7444336551646619e-40dd, 7444336551646620e-40dd },
	{ 83686681651e-28dd, 59746663404e-34dd, -7444336551646618e-40dd, -7444336551646617e-40dd },
	{ 83686681651e-28dd, 59746663404e-34dd, -7444336551646619e-40dd, -7444336551646618e-40dd },
	{ -83686681651e-28dd, 59746663404e-34dd, 7444336551646618e-40dd, 7444336551646617e-40dd },
	{ -83686681651e-28dd, 59746663404e-34dd, 7444336551646619e-40dd, 7444336551646618e-40dd },
	{ -83686681651e-28dd, 59746663404e-34dd, -7444336551646618e-40dd, -7444336551646619e-40dd },
	{ -83686681651e-28dd, 59746663404e-34dd, -7444336551646619e-40dd, -7444336551646620e-40dd },
	{ 83686681651e-50dd, 59746663404e185dd, 4594357074087704e157dd, 4594357074087705e157dd },
	{ 83686681651e-50dd, 59746663404e185dd, 4594357074087705e157dd, 4594357074087706e157dd },
	{ 83686681651e-50dd, 59746663404e185dd, -4594357074087704e157dd, -4594357074087703e157dd },
	{ 83686681651e-50dd, 59746663404e185dd, -4594357074087705e157dd, -4594357074087704e157dd },
	{ -83686681651e-50dd, 59746663404e185dd, 4594357074087704e157dd, 4594357074087703e157dd },
	{ -83686681651e-50dd, 59746663404e185dd, 4594357074087705e157dd, 4594357074087704e157dd },
	{ -83686681651e-50dd, 59746663404e185dd, -4594357074087704e157dd, -4594357074087705e157dd },
	{ -83686681651e-50dd, 59746663404e185dd, -4594357074087705e157dd, -4594357074087706e157dd },
	{ 73544552809e-30dd, 67986000445e116dd, 4693279280590712e108dd, 4693279280590713e108dd },
	{ 73544552809e-30dd, 67986000445e116dd, 4693279280590713e108dd, 4693279280590714e108dd },
	{ 73544552809e-30dd, 67986000445e116dd, -4693279280590712e108dd, -4693279280590711e108dd },
	{ 73544552809e-30dd, 67986000445e116dd, -4693279280590713e108dd, -4693279280590712e108dd },
	{ -73544552809e-30dd, 67986000445e116dd, 4693279280590712e108dd, 4693279280590711e108dd },
	{ -73544552809e-30dd, 67986000445e116dd, 4693279280590713e108dd, 4693279280590712e108dd },
	{ -73544552809e-30dd, 67986000445e116dd, -4693279280590712e108dd, -4693279280590713e108dd },
	{ -73544552809e-30dd, 67986000445e116dd, -4693279280590713e108dd, -4693279280590714e108dd },
	{ 73544552809e27dd, 67986000445e100dd, 2786718129159532e149dd, 2786718129159533e149dd },
	{ 73544552809e27dd, 67986000445e100dd, 2786718129159533e149dd, 2786718129159534e149dd },
	{ 73544552809e27dd, 67986000445e100dd, -2786718129159532e149dd, -2786718129159531e149dd },
	{ 73544552809e27dd, 67986000445e100dd, -2786718129159533e149dd, -2786718129159532e149dd },
	{ -73544552809e27dd, 67986000445e100dd, 2786718129159532e149dd, 2786718129159531e149dd },
	{ -73544552809e27dd, 67986000445e100dd, 2786718129159533e149dd, 2786718129159532e149dd },
	{ -73544552809e27dd, 67986000445e100dd, -2786718129159532e149dd, -2786718129159533e149dd },
	{ -73544552809e27dd, 67986000445e100dd, -2786718129159533e149dd, -2786718129159534e149dd },
	{ 73544552809e24dd, 67986000445e111dd, 4144447249058320e157dd, 4144447249058321e157dd },
	{ 73544552809e24dd, 67986000445e111dd, 4144447249058321e157dd, 4144447249058322e157dd },
	{ 73544552809e24dd, 67986000445e111dd, -4144447249058320e157dd, -4144447249058319e157dd },
	{ 73544552809e24dd, 67986000445e111dd, -4144447249058321e157dd, -4144447249058320e157dd },
	{ -73544552809e24dd, 67986000445e111dd, 4144447249058320e157dd, 4144447249058319e157dd },
	{ -73544552809e24dd, 67986000445e111dd, 4144447249058321e157dd, 4144447249058320e157dd },
	{ -73544552809e24dd, 67986000445e111dd, -4144447249058320e157dd, -4144447249058321e157dd },
	{ -73544552809e24dd, 67986000445e111dd, -4144447249058321e157dd, -4144447249058322e157dd },
	{ 3636181803473e-13dd, 1375068759e147dd, 4874262467122586e156dd, 4874262467122587e156dd },
	{ 3636181803473e-13dd, 1375068759e147dd, 4874262467122587e156dd, 4874262467122588e156dd },
	{ 3636181803473e-13dd, 1375068759e147dd, -4874262467122586e156dd, -4874262467122585e156dd },
	{ 3636181803473e-13dd, 1375068759e147dd, -4874262467122587e156dd, -4874262467122586e156dd },
	{ -3636181803473e-13dd, 1375068759e147dd, 4874262467122586e156dd, 4874262467122585e156dd },
	{ -3636181803473e-13dd, 1375068759e147dd, 4874262467122587e156dd, 4874262467122586e156dd },
	{ -3636181803473e-13dd, 1375068759e147dd, -4874262467122586e156dd, -4874262467122587e156dd },
	{ -3636181803473e-13dd, 1375068759e147dd, -4874262467122587e156dd, -4874262467122588e156dd },
	{ 3636181803473e37dd, 1375068759e63dd, 1808103268255160e122dd, 1808103268255161e122dd },
	{ 3636181803473e37dd, 1375068759e63dd, 1808103268255161e122dd, 1808103268255162e122dd },
	{ 3636181803473e37dd, 1375068759e63dd, -1808103268255160e122dd, -1808103268255159e122dd },
	{ 3636181803473e37dd, 1375068759e63dd, -1808103268255161e122dd, -1808103268255160e122dd },
	{ -3636181803473e37dd, 1375068759e63dd, 1808103268255160e122dd, 1808103268255159e122dd },
	{ -3636181803473e37dd, 1375068759e63dd, 1808103268255161e122dd, 1808103268255160e122dd },
	{ -3636181803473e37dd, 1375068759e63dd, -1808103268255160e122dd, -1808103268255161e122dd },
	{ -3636181803473e37dd, 1375068759e63dd, -1808103268255161e122dd, -1808103268255162e122dd },
	{ 3636181803473e-11dd, 1375068759e64dd, 4288653538125412e75dd, 4288653538125413e75dd },
	{ 3636181803473e-11dd, 1375068759e64dd, 4288653538125413e75dd, 4288653538125414e75dd },
	{ 3636181803473e-11dd, 1375068759e64dd, -4288653538125412e75dd, -4288653538125411e75dd },
	{ 3636181803473e-11dd, 1375068759e64dd, -4288653538125413e75dd, -4288653538125412e75dd },
	{ -3636181803473e-11dd, 1375068759e64dd, 4288653538125412e75dd, 4288653538125411e75dd },
	{ -3636181803473e-11dd, 1375068759e64dd, 4288653538125413e75dd, 4288653538125412e75dd },
	{ -3636181803473e-11dd, 1375068759e64dd, -4288653538125412e75dd, -4288653538125413e75dd },
	{ -3636181803473e-11dd, 1375068759e64dd, -4288653538125413e75dd, -4288653538125414e75dd },
	{ 5931600634649e-9dd, 842942792e129dd, 8536466612231130e142dd, 8536466612231131e142dd },
	{ 5931600634649e-9dd, 842942792e129dd, 8536466612231131e142dd, 8536466612231132e142dd },
	{ 5931600634649e-9dd, 842942792e129dd, -8536466612231130e142dd, -8536466612231129e142dd },
	{ 5931600634649e-9dd, 842942792e129dd, -8536466612231131e142dd, -8536466612231130e142dd },
	{ -5931600634649e-9dd, 842942792e129dd, 8536466612231130e142dd, 8536466612231129e142dd },
	{ -5931600634649e-9dd, 842942792e129dd, 8536466612231131e142dd, 8536466612231130e142dd },
	{ -5931600634649e-9dd, 842942792e129dd, -8536466612231130e142dd, -8536466612231131e142dd },
	{ -5931600634649e-9dd, 842942792e129dd, -8536466612231131e142dd, -8536466612231132e142dd },
	{ 5931600634649e36dd, 842942792e-136dd, 5222956990883570e-78dd, 5222956990883571e-78dd },
	{ 5931600634649e36dd, 842942792e-136dd, 5222956990883571e-78dd, 5222956990883572e-78dd },
	{ 5931600634649e36dd, 842942792e-136dd, -5222956990883570e-78dd, -5222956990883569e-78dd },
	{ 5931600634649e36dd, 842942792e-136dd, -5222956990883571e-78dd, -5222956990883570e-78dd },
	{ -5931600634649e36dd, 842942792e-136dd, 5222956990883570e-78dd, 5222956990883569e-78dd },
	{ -5931600634649e36dd, 842942792e-136dd, 5222956990883571e-78dd, 5222956990883570e-78dd },
	{ -5931600634649e36dd, 842942792e-136dd, -5222956990883570e-78dd, -5222956990883571e-78dd },
	{ -5931600634649e36dd, 842942792e-136dd, -5222956990883571e-78dd, -5222956990883572e-78dd },
	{ 5931600634649e40dd, 842942792e10dd, 6492589426180612e72dd, 6492589426180613e72dd },
	{ 5931600634649e40dd, 842942792e10dd, 6492589426180613e72dd, 6492589426180614e72dd },
	{ 5931600634649e40dd, 842942792e10dd, -6492589426180612e72dd, -6492589426180611e72dd },
	{ 5931600634649e40dd, 842942792e10dd, -6492589426180613e72dd, -6492589426180612e72dd },
	{ -5931600634649e40dd, 842942792e10dd, 6492589426180612e72dd, 6492589426180611e72dd },
	{ -5931600634649e40dd, 842942792e10dd, 6492589426180613e72dd, 6492589426180612e72dd },
	{ -5931600634649e40dd, 842942792e10dd, -6492589426180612e72dd, -6492589426180613e72dd },
	{ -5931600634649e40dd, 842942792e10dd, -6492589426180613e72dd, -6492589426180614e72dd },
	{ 77880133229e-49dd, 64201225559e139dd, 4269596644502516e112dd, 4269596644502517e112dd },
	{ 77880133229e-49dd, 64201225559e139dd, 4269596644502517e112dd, 4269596644502518e112dd },
	{ 77880133229e-49dd, 64201225559e139dd, -4269596644502516e112dd, -4269596644502515e112dd },
	{ 77880133229e-49dd, 64201225559e139dd, -4269596644502517e112dd, -4269596644502516e112dd },
	{ -77880133229e-49dd, 64201225559e139dd, 4269596644502516e112dd, 4269596644502515e112dd },
	{ -77880133229e-49dd, 64201225559e139dd, 4269596644502517e112dd, 4269596644502516e112dd },
	{ -77880133229e-49dd, 64201225559e139dd, -4269596644502516e112dd, -4269596644502517e112dd },
	{ -77880133229e-49dd, 64201225559e139dd, -4269596644502517e112dd, -4269596644502518e112dd },
	{ 77880133229e-18dd, 64201225559e50dd, 6006420277777120e54dd, 6006420277777121e54dd },
	{ 77880133229e-18dd, 64201225559e50dd, 6006420277777121e54dd, 6006420277777122e54dd },
	{ 77880133229e-18dd, 64201225559e50dd, -6006420277777120e54dd, -6006420277777119e54dd },
	{ 77880133229e-18dd, 64201225559e50dd, -6006420277777121e54dd, -6006420277777120e54dd },
	{ -77880133229e-18dd, 64201225559e50dd, 6006420277777120e54dd, 6006420277777119e54dd },
	{ -77880133229e-18dd, 64201225559e50dd, 6006420277777121e54dd, 6006420277777120e54dd },
	{ -77880133229e-18dd, 64201225559e50dd, -6006420277777120e54dd, -6006420277777121e54dd },
	{ -77880133229e-18dd, 64201225559e50dd, -6006420277777121e54dd, -6006420277777122e54dd },
	{ 77880133229e46dd, 64201225559e-28dd, 3223791170245804e40dd, 3223791170245805e40dd },
	{ 77880133229e46dd, 64201225559e-28dd, 3223791170245805e40dd, 3223791170245806e40dd },
	{ 77880133229e46dd, 64201225559e-28dd, -3223791170245804e40dd, -3223791170245803e40dd },
	{ 77880133229e46dd, 64201225559e-28dd, -3223791170245805e40dd, -3223791170245804e40dd },
	{ -77880133229e46dd, 64201225559e-28dd, 3223791170245804e40dd, 3223791170245803e40dd },
	{ -77880133229e46dd, 64201225559e-28dd, 3223791170245805e40dd, 3223791170245804e40dd },
	{ -77880133229e46dd, 64201225559e-28dd, -3223791170245804e40dd, -3223791170245805e40dd },
	{ -77880133229e46dd, 64201225559e-28dd, -3223791170245805e40dd, -3223791170245806e40dd },
	// --- generated: exact results, preferred exponent ---
	{ 2e0dd, 3e0dd, 4e0dd, 10e0dd },
	{ 25e-1dd, 4e0dd, 5e-1dd, 105e-1dd },
	{ 100e0dd, 100e0dd, -1e0dd, 9999e0dd },
	{ 1e5dd, 1e5dd, 1e-5dd, 1000000000000001e-5dd },
	{ 7e0dd, 1e10dd, 3e-3dd, 70000000000003e-3dd },
	{ -1e3dd, 1e3dd, 1e6dd, 0e6dd },
	// --- generated: boundary of the fast path (product exactly representable) ---
	{ 4999999999999999e-200dd, 2e-200dd, -39204e-398dd, 99999999960796e-398dd },
	{ -4999999999999999e-200dd, 2e-200dd, -37849135810e-398dd, -100037849135810e-398dd },
	{ 4999999999999999e-200dd, 2e-199dd, 1000000000000001e-398dd, 2000000000000001e-398dd },
	{ -4999999999999999e-200dd, 2e-199dd, -92518e-396dd, -1000000009251800e-398dd },
	{ 4999999999999999e-199dd, 2e-199dd, -78069684733e369dd, -7806968473300000e364dd },
	{ -4999999999999999e-199dd, 2e-199dd, 601581992238055e-398dd, -9398418007761943e-398dd },
	{ 4999999999999999e-199dd, 2e-198dd, 0e0dd, 9999999999999998e-397dd },
	{ -4999999999999999e-199dd, 2e-198dd, 10e369dd, 1000000000000000e355dd },
	{ 4999999999999999e183dd, 2e184dd, 1e369dd, 1000000000000010e368dd },
	{ -4999999999999999e183dd, 2e184dd, 98492586110e-398dd, -9999999999999998e367dd },
	{ 4999999999999999e184dd, 2e184dd, -9999999999999998e368dd, 0e368dd },
	{ -4999999999999999e184dd, 2e184dd, 0e0dd, -9999999999999998e368dd },
	{ 4999999999999999e184dd, 2e185dd, 0e0dd, 9999999999999998e369dd },
	{ -4999999999999999e184dd, 2e185dd, -5e369dd, NINF },
	{ 4999999999999999e185dd, 2e185dd, -9999999999999999e369dd, PINF },
	{ -4999999999999999e185dd, 2e185dd, 6734488e-398dd, NINF },
	{ 4999999999999999e185dd, 2e186dd, 5000000000000000e369dd, PINF },
	{ -4999999999999999e185dd, 2e186dd, 1e369dd, NINF },
	{ 3333333333333333e-200dd, 3e-200dd, -11e-398dd, 99999999999989e-398dd },
	{ -3333333333333333e-200dd, 3e-200dd, -5970e-397dd, -100000000059700e-398dd },
	{ 3333333333333333e-200dd, 3e-199dd, 999999999999999e369dd, 9999999999999990e368dd },
	{ -3333333333333333e-200dd, 3e-199dd, 4e369dd, 4000000000000000e354dd },
	{ 3333333333333333e-199dd, 3e-199dd, -5956369391e-398dd, 9999994043630608e-398dd },
	{ -3333333333333333e-199dd, 3e-199dd, -6411393753335534e-395dd, -6421393753335534e-395dd },
	{ 3333333333333333e-199dd, 3e-198dd, 4999999999999999e-398dd, 1050000000000000e-396dd },
	{ -3333333333333333e-199dd, 3e-198dd, 9999999999999999e-397dd, 0e-397dd },
	{ 3333333333333333e183dd, 3e184dd, 14340520e369dd, 1000000143405200e368dd },
	{ -3333333333333333e183dd, 3e184dd, 71148067e-398dd, -9999999999999999e367dd },
	{ 3333333333333333e184dd, 3e184dd, -5000000000000000e-398dd, 9999999999999999e368dd },
	{ -3333333333333333e184dd, 3e184dd, -75003e369dd, -1000000000075003e369dd },
	{ 3333333333333333e184dd, 3e185dd, 0e0dd, 9999999999999999e369dd },
	{ -3333333333333333e184dd, 3e185dd, 4638370081033209e-398dd, -9999999999999999e369dd },
	{ 3333333333333333e185dd, 3e185dd, 5000000000000001e369dd, PINF },
	{ -3333333333333333e185dd, 3e185dd, 1220639614e-398dd, NINF },
	{ 3333333333333333e185dd, 3e186dd, 0e0dd, PINF },
	{ -3333333333333333e185dd, 3e186dd, -9015765e369dd, NINF },
	{ 5000000000000000e-200dd, 2e-200dd, -71363e369dd, -7136300000000000e358dd },
	{ -5000000000000000e-200dd, 2e-200dd, 31499882171e-398dd, -99968500117829e-398dd },
	{ 5000000000000000e-200dd, 2e-199dd, 1539125253970e-398dd, 1001539125253970e-398dd },
	{ -5000000000000000e-200dd, 2e-199dd, 600553576414008e-398dd, -399446423585992e-398dd },
	{ 5000000000000000e-199dd, 2e-199dd, 4999999999999999e-398dd, 1500000000000000e-397dd },
	{ -5000000000000000e-199dd, 2e-199dd, 85877412e-398dd, -9999999914122588e-398dd },
	{ 5000000000000000e-199dd, 2e-198dd, 4242545160416562e369dd, 4242545160416562e369dd },
	{ -5000000000000000e-199dd, 2e-198dd, 50e-398dd, -9999999999999995e-397dd },
	{ 5000000000000000e183dd, 2e184dd, -72e367dd, 9999999999999928e367dd },
	{ -5000000000000000e183dd, 2e184dd, 1899914675505e366dd, -9999810008532450e367dd },
	{ 5000000000000000e184dd, 2e184dd, 4346782284e368dd, 1000000434678228e369dd },
	{ -5000000000000000e184dd, 2e184dd, -202139961e369dd, -1000000202139961e369dd },
	{ 5000000000000000e184dd, 2e185dd, 15374130417e369dd, PINF },
	{ -5000000000000000e184dd, 2e185dd, -9e369dd, NINF },
	{ 5000000000000000e185dd, 2e185dd, 79390e369dd, PINF },
	{ -5000000000000000e185dd, 2e185dd, -5000000000000001e367dd, NINF },
	{ 5000000000000000e185dd, 2e186dd, -868855418481370e-398dd, PINF },
	{ -5000000000000000e185dd, 2e186dd, 948e369dd, NINF },
	{ 3333333333333334e-200dd, 3e-200dd, -5395746951475608e369dd, -5395746951475608e369dd },
	{ -3333333333333334e-200dd, 3e-200dd, -55649169e-398dd, -100000055649169e-398dd },
	{ 3333333333333334e-200dd, 3e-199dd, 4118255093e-398dd, 1000004118255093e-398dd },
	{ -3333333333333334e-200dd, 3e-199dd, -520068265177745e-396dd, -5300682651777450e-397dd },
	{ 3333333333333334e-199dd, 3e-199dd, -15e-398dd, 9999999999999987e-398dd },
	{ -3333333333333334e-199dd, 3e-199dd, -4999999999999999e369dd, -4999999999999999e369dd },
	{ 3333333333333334e-199dd, 3e-198dd, 7790398133353174e-397dd, 1779039813335318e-396dd },
	{ -3333333333333334e-199dd, 3e-198dd, -48488973689e369dd, -4848897368900000e364dd },
	{ 3333333333333334e183dd, 3e184dd, -6842e365dd, 9999999999999934e367dd },
	{ -3333333333333334e183dd, 3e184dd, -9999999999999998e369dd, NINF },
	{ 3333333333333334e184dd, 3e184dd, 0e0dd, 1000000000000000e369dd },
	{ -3333333333333334e184dd, 3e184dd, -4999999999999999e-398dd, -1000000000000000e369dd },
	{ 3333333333333334e184dd, 3e185dd, 50e369dd, PINF },
	{ -3333333333333334e184dd, 3e185dd, -6710984e369dd, NINF },
	{ 3333333333333334e185dd, 3e185dd, 0e0dd, PINF },
	{ -3333333333333334e185dd, 3e185dd, 720313e369dd, NINF },
	{ 3333333333333334e185dd, 3e186dd, -1000000000000000e369dd, PINF },
	{ -3333333333333334e185dd, 3e186dd, -795025e369dd, NINF },
	{ 99999999e-200dd, 100000001e-200dd, -783987795616484e369dd, -7839877956164840e368dd },
	{ -99999999e-200dd, 100000001e-200dd, -6589952540e-397dd, -100065899525400e-398dd },
	{ 99999999e-200dd, 100000001e-199dd, 0e0dd, 1000000000000000e-398dd },
	{ -99999999e-200dd, 100000001e-199dd, 7897e-398dd, -999999999992103e-398dd },
	{ 99999999e-199dd, 100000001e-199dd, 7258283e-397dd, 1000000007258283e-397dd },
	{ -99999999e-199dd, 100000001e-199dd, 9814993e-395dd, -9999990185006999e-398dd },
	{ 99999999e-199dd, 100000001e-198dd, 443414287597e-395dd, 1004434142875970e-396dd },
	{ -99999999e-199dd, 100000001e-198dd, 0e0dd, -9999999999999999e-397dd },
	{ 99999999e183dd, 100000001e184dd, -1000000000000000e-398dd, 9999999999999999e367dd },
	{ -99999999e183dd, 100000001e184dd, 9999999999999999e367dd, 0e367dd },
	{ 99999999e184dd, 100000001e184dd, 69842659352e369dd, 1000069842659352e369dd },
	{ -99999999e184dd, 100000001e184dd, -33045e368dd, -1000000000003304e369dd },
	{ 99999999e184dd, 100000001e185dd, -9999999999999999e369dd, 0e369dd },
	{ -99999999e184dd, 100000001e185dd, 6464038132189817e368dd, -9353596186781017e369dd },
	{ 99999999e185dd, 100000001e185dd, -529680115360441e-398dd, PINF },
	{ -99999999e185dd, 100000001e185dd, -81225125708e-398dd, NINF },
	{ 99999999e185dd, 100000001e186dd, -9e369dd, PINF },
	{ -99999999e185dd, 100000001e186dd, 0e0dd, NINF },
	{ 100000000e-200dd, 100000000e-200dd, 99e-398dd, 100000000000099e-398dd },
	{ -100000000e-200dd, 100000000e-200dd, -99e-398dd, -100000000000099e-398dd },
	{ 100000000e-200dd, 100000000e-199dd, 0e0dd, 1000000000000000e-398dd },
	{ -100000000e-200dd, 100000000e-199dd, 1e-398dd, -999999999999999e-398dd },
	{ 100000000e-199dd, 100000000e-199dd, -478718570e-398dd, 9999999521281430e-398dd },
	{ -100000000e-199dd, 100000000e-199dd, 0e0dd, -1000000000000000e-397dd },
	{ 100000000e-199dd, 100000000e-198dd, 134e-398dd, 1000000000000001e-396dd },
	{ -100000000e-199dd, 100000000e-198dd, -286231426630761e-398dd, -1002862314266308e-396dd },
	{ 100000000e183dd, 100000000e184dd, 8e367dd, 1000000000000001e368dd },
	{ -100000000e183dd, 100000000e184dd, 738969353e-398dd, -1000000000000000e368dd },
	{ 100000000e184dd, 100000000e184dd, 882452618380e369dd, 1000882452618380e369dd },
	{ -100000000e184dd, 100000000e184dd, 0e0dd, -1000000000000000e369dd },
	{ 100000000e184dd, 100000000e185dd, 308121585716720e369dd, PINF },
	{ -100000000e184dd, 100000000e185dd, 1141e369dd, -9999999999998859e369dd },
	{ 100000000e185dd, 100000000e185dd, 6749357627328e369dd, PINF },
	{ -100000000e185dd, 100000000e185dd, 358677436e369dd, NINF },
	{ 100000000e185dd, 100000000e186dd, 0e0dd, PINF },
	{ -100000000e185dd, 100000000e186dd, 26388e369dd, NINF },
	{ 100000000e-200dd, 100000001e-200dd, 0e0dd, 100000001000000e-398dd },
	{ -100000000e-200dd, 100000001e-200dd, 0e0dd, -100000001000000e-398dd },
	{ 100000000e-200dd, 100000001e-199dd, 0e0dd, 1000000010000000e-398dd },
	{ -100000000e-200dd, 100000001e-199dd, 661069616744826e-398dd, -338930393255174e-398dd },
	{ 100000000e-199dd, 100000001e-199dd, 102453690084e-398dd, 1000010255369008e-397dd },
	{ -100000000e-199dd, 100000001e-199dd, -1000000000000000e-398dd, -1100000010000000e-397dd },
	{ 100000000e-199dd, 100000001e-198dd, 3082e-394dd, 1000000010308200e-396dd },
	{ -100000000e-199dd, 100000001e-198dd, 0e0dd, -1000000010000000e-396dd },
	{ 100000000e183dd, 100000001e184dd, -7555134e367dd, 1000000009244487e368dd },
	{ -100000000e183dd, 100000001e184dd, -7690e367dd, -1000000010000769e368dd },
	{ 100000000e184dd, 100000001e184dd, 95e369dd, 1000000010000095e369dd },
	{ -100000000e184dd, 100000001e184dd, 163e368dd, -1000000009999984e369dd },
	{ 100000000e184dd, 100000001e185dd, 50e369dd, PINF },
	{ -100000000e184dd, 100000001e185dd, -607022632e369dd, NINF },
	{ 100000000e185dd, 100000001e185dd, 225010251e368dd, PINF },
	{ -100000000e185dd, 100000001e185dd, -274866e-398dd, NINF },
	{ 100000000e185dd, 100000001e186dd, -583605e369dd, PINF },
	{ -100000000e185dd, 100000001e186dd, -8878314762200e369dd, NINF },
	{ 999999999999999e-200dd, 10e-200dd, 98724e-398dd, 100000000098724e-398dd },
	{ -999999999999999e-200dd, 10e-200dd, 0e0dd, -100000000000000e-398dd },
	{ 999999999999999e-200dd, 10e-199dd, 99e369dd, 9900000000000000e355dd },
	{ -999999999999999e-200dd, 10e-199dd, 9999999999999998e-398dd, 8999999999999999e-398dd },
	{ 999999999999999e-199dd, 10e-199dd, 0e0dd, 9999999999999990e-398dd },
	{ -999999999999999e-199dd, 10e-199dd, 0e0dd, -9999999999999990e-398dd },
	{ 999999999999999e-199dd, 10e-198dd, 4183778359159e369dd, 4183778359159000e366dd },
	{ -999999999999999e-199dd, 10e-198dd, 11750276985e369dd, 1175027698500000e364dd },
	{ 999999999999999e183dd, 10e184dd, -104728497626e364dd, 9999999895271492e367dd },
	{ -999999999999999e183dd, 10e184dd, -9e367dd, -9999999999999999e367dd },
	{ 999999999999999e184dd, 10e184dd, 15990015053009e369dd, 1015990015053008e369dd },
	{ -999999999999999e184dd, 10e184dd, 0e0dd, -9999999999999990e368dd },
	{ 999999999999999e184dd, 10e185dd, -5000000000000000e-398dd, 9999999999999990e369dd },
	{ -999999999999999e184dd, 10e185dd, -9999999999999998e369dd, NINF },
	{ 999999999999999e185dd, 10e185dd, 228203543e369dd, PINF },
	{ -999999999999999e185dd, 10e185dd, 7e369dd, NINF },
	{ 999999999999999e185dd, 10e186dd, -41e369dd, PINF },
	{ -999999999999999e185dd, 10e186dd, 405314882e369dd, NINF },
	{ 1000000000000000e-200dd, 10e-200dd, 1000000000000000e-398dd, 1100000000000000e-398dd },
	{ -1000000000000000e-200dd, 10e-200dd, 0e0dd, -100000000000000e-398dd },
	{ 1000000000000000e-200dd, 10e-199dd, 9999999999999999e369dd, 9999999999999999e369dd },
	{ -1000000000000000e-200dd, 10e-199dd, 1e-398dd, -999999999999999e-398dd },
	{ 1000000000000000e-199dd, 10e-199dd, 1295438e-398dd, 1000000000129544e-397dd },
	{ -1000000000000000e-199dd, 10e-199dd, 2903850758094806e-398dd, -7096149241905194e-398dd },
	{ 1000000000000000e-199dd, 10e-198dd, 108e-398dd, 1000000000000001e-396dd },
	{ -1000000000000000e-199dd, 10e-198dd, 3678014013083e-398dd, -9999632198598692e-397dd },
	{ 1000000000000000e183dd, 10e184dd, 15e366dd, 1000000000000000e368dd },
	{ -1000000000000000e183dd, 10e184dd, -982994357180471e369dd, -1082994357180471e369dd },
	{ 1000000000000000e184dd, 10e184dd, -9999999999999999e368dd, 1e368dd },
	{ -1000000000000000e184dd, 10e184dd, -2e367dd, -1000000000000000e369dd },
	{ 1000000000000000e184dd, 10e185dd, 0e0dd, PINF },
	{ -1000000000000000e184dd, 10e185dd, -5000000000000001e369dd, NINF },
	{ 1000000000000000e185dd, 10e185dd, -95704553570e367dd, PINF },
	{ -1000000000000000e185dd, 10e185dd, -899435697660e-398dd, NINF },
	{ 1000000000000000e185dd, 10e186dd, 573679456985993e369dd, PINF },
	{ -1000000000000000e185dd, 10e186dd, 62311767e369dd, NINF },
	{ 1000000000000000e-200dd, 9e-200dd, -5e-398dd, 89999999999995e-398dd },
	{ -1000000000000000e-200dd, 9e-200dd, 0e0dd, -90000000000000e-398dd },
	{ 1000000000000000e-200dd, 9e-199dd, -316987166286749e-398dd, 583012833713251e-398dd },
	{ -1000000000000000e-200dd, 9e-199dd, 1e-398dd, -899999999999999e-398dd },
	{ 1000000000000000e-199dd, 9e-199dd, 5550901865522e-398dd, 9005550901865522e-398dd },
	{ -1000000000000000e-199dd, 9e-199dd, 0e0dd, -9000000000000000e-398dd },
	{ 1000000000000000e-199dd, 9e-198dd, -36136797e-398dd, 8999999996386320e-397dd },
	{ -1000000000000000e-199dd, 9e-198dd, -9999999999999999e-398dd, -1000000000000000e-396dd },
	{ 1000000000000000e183dd, 9e184dd, -9000000000000000e367dd, 0e367dd },
	{ -1000000000000000e183dd, 9e184dd, 0e0dd, -9000000000000000e367dd },
	{ 1000000000000000e184dd, 9e184dd, -835717846e-398dd, 9000000000000000e368dd },
	{ -1000000000000000e184dd, 9e184dd, 1e369dd, -8999999999999990e368dd },
	{ 1000000000000000e184dd, 9e185dd, 748825634e369dd, 9000000748825634e369dd },
	{ -1000000000000000e184dd, 9e185dd, -50e369dd, -9000000000000050e369dd },
	{ 1000000000000000e185dd, 9e185dd, -258560e369dd, PINF },
	{ -1000000000000000e185dd, 9e185dd, 0e0dd, NINF },
	{ 1000000000000000e185dd, 9e186dd, -956205469e369dd, PINF },
	{ -1000000000000000e185dd, 9e186dd, 0e0dd, NINF },
	{ 9999999999999999e-200dd, 1e-200dd, 0e0dd, 100000000000000e-398dd },
	{ -9999999999999999e-200dd, 1e-200dd, -5089972128806039e-398dd, -5189972128806039e-398dd },
	{ 9999999999999999e-200dd, 1e-199dd, 999999999999999e-398dd, 1999999999999999e-398dd },
	{ -9999999999999999e-200dd, 1e-199dd, 0e0dd, -1000000000000000e-398dd },
	{ 9999999999999999e-199dd, 1e-199dd, -9999999999999999e-398dd, 0e-398dd },
	{ -9999999999999999e-199dd, 1e-199dd, 9999999999999999e-398dd, 0e-398dd },
	{ 9999999999999999e-199dd, 1e-198dd, 99665e-398dd, 1000000000000997e-396dd },
	{ -9999999999999999e-199dd, 1e-198dd, -39453891471e-394dd, -1003945389147100e-396dd },
	{ 9999999999999999e183dd, 1e184dd, 1e365dd, 9999999999999999e367dd },
	{ -9999999999999999e183dd, 1e184dd, -2e369dd, -1000000000000020e368dd },
	{ 9999999999999999e184dd, 1e184dd, -196461075e365dd, 9999999999803538e368dd },
	{ -9999999999999999e184dd, 1e184dd, 4460825483293638e369dd, 3460825483293638e369dd },
	{ 9999999999999999e184dd, 1e185dd, -937503644e-398dd, 9999999999999999e369dd },
	{ -9999999999999999e184dd, 1e185dd, 754436827601e369dd, -9999245563172398e369dd },
	{ 9999999999999999e185dd, 1e185dd, -98713424624e369dd, PINF },
	{ -9999999999999999e185dd, 1e185dd, -588333120e369dd, NINF },
	{ 9999999999999999e185dd, 1e186dd, 779494461108273e369dd, PINF },
	{ -9999999999999999e185dd, 1e186dd, -418411003747e-398dd, NINF },
	{ 1e-200dd, 9999999999999999e-200dd, 10e369dd, 1000000000000000e355dd },
	{ -1e-200dd, 9999999999999999e-200dd, -226058895652e-398dd, -100226058895652e-398dd },
	{ 1e-200dd, 9999999999999999e-199dd, 1000000000000000e-398dd, 2000000000000000e-398dd },
	{ -1e-200dd, 9999999999999999e-199dd, -631787431735420e-398dd, -1631787431735420e-398dd },
	{ 1e-199dd, 9999999999999999e-199dd, 95e-397dd, 1000000000000095e-397dd },
	{ -1e-199dd, 9999999999999999e-199dd, 10e-398dd, -9999999999999989e-398dd },
	{ 1e-199dd, 9999999999999999e-198dd, -59859e-396dd, 9999999999401409e-397dd },
	{ -1e-199dd, 9999999999999999e-198dd, 9999999999999999e-397dd, 0e-397dd },
	{ 1e183dd, 9999999999999999e184dd, 187522e-398dd, 9999999999999999e367dd },
	{ -1e183dd, 9999999999999999e184dd, 9999999999999999e367dd, 0e367dd },
	{ 1e184dd, 9999999999999999e184dd, 0e0dd, 9999999999999999e368dd },
	{ -1e184dd, 9999999999999999e184dd, -83964471372e369dd, -1000083964471372e369dd },
	{ 1e184dd, 9999999999999999e185dd, -47782437403e369dd, 9999952217562596e369dd },
	{ -1e184dd, 9999999999999999e185dd, 217983558282130e369dd, -9782016441717869e369dd },
	{ 1e185dd, 9999999999999999e185dd, 50e369dd, PINF },
	{ -1e185dd, 9999999999999999e185dd, 0e0dd, NINF },
	{ 1e185dd, 9999999999999999e186dd, 0e0dd, PINF },
	{ -1e185dd, 9999999999999999e186dd, 8491024e369dd, NINF },
	{ 2e-200dd, 5000000000000001e-200dd, -3075835561e-398dd, 99996924164439e-398dd },
	{ -2e-200dd, 5000000000000001e-200dd, 26914e-397dd, -99999999730860e-398dd },
	{ 2e-200dd, 5000000000000001e-199dd, 0e0dd, 1000000000000000e-398dd },
	{ -2e-200dd, 5000000000000001e-199dd, 375291357e-398dd, -999999624708643e-398dd },
	{ 2e-199dd, 5000000000000001e-199dd, 0e0dd, 1000000000000000e-397dd },
	{ -2e-199dd, 5000000000000001e-199dd, 2e369dd, 2000000000000000e354dd },
	{ 2e-199dd, 5000000000000001e-198dd, 8831e-397dd, 1000000000000883e-396dd },
	{ -2e-199dd, 5000000000000001e-198dd, -956e-398dd, -1000000000000010e-396dd },
	{ 2e183dd, 5000000000000001e184dd, 0e0dd, 1000000000000000e368dd },
	{ -2e183dd, 5000000000000001e184dd, -37645993805e367dd, -1000003764599381e368dd },
	{ 2e184dd, 5000000000000001e184dd, -10e368dd, 9999999999999992e368dd },
	{ -2e184dd, 5000000000000001e184dd, 1782288e366dd, -9999999999982179e368dd },
	{ 2e184dd, 5000000000000001e185dd, 97498e-398dd, PINF },
	{ -2e184dd, 5000000000000001e185dd, 2257315414087e369dd, -9997742684585915e369dd },
	{ 2e185dd, 5000000000000001e185dd, 0e0dd, PINF },
	{ -2e185dd, 5000000000000001e185dd, 0e0dd, NINF },
	{ 2e185dd, 5000000000000001e186dd, 1492875004257771e369dd, PINF },
	{ -2e185dd, 5000000000000001e186dd, -50e369dd, NINF },
	{ 7e-200dd, 1428571428571428e-200dd, 0e0dd, 100000000000000e-398dd },
	{ -7e-200dd, 1428571428571428e-200dd, 3088983220e-398dd, -99996911016780e-398dd },
	{ 7e-200dd, 1428571428571428e-199dd, 0e0dd, 1000000000000000e-398dd },
	{ -7e-200dd, 1428571428571428e-199dd, -136116589790e-396dd, -1013611658979000e-398dd },
	{ 7e-199dd, 1428571428571428e-199dd, 0e0dd, 9999999999999996e-398dd },
	{ -7e-199dd, 1428571428571428e-199dd, -2e-398dd, -9999999999999998e-398dd },
	{ 7e-199dd, 1428571428571428e-198dd, -2167235613e-398dd, 9999999783276435e-397dd },
	{ -7e-199dd, 1428571428571428e-198dd, -47290272e-398dd, -1000000000472902e-396dd },
	{ 7e183dd, 1428571428571428e184dd, 0e0dd, 9999999999999996e367dd },
	{ -7e183dd, 1428571428571428e184dd, -5369095246e369dd, -1000053690952460e368dd },
	{ 7e184dd, 1428571428571428e184dd, -38013e-398dd, 9999999999999996e368dd },
	{ -7e184dd, 1428571428571428e184dd, -67e365dd, -9999999999999996e368dd },
	{ 7e184dd, 1428571428571428e185dd, 0e0dd, 9999999999999996e369dd },
	{ -7e184dd, 1428571428571428e185dd, 42e369dd, -9999999999999954e369dd },
	{ 7e185dd, 1428571428571428e185dd, -91745996e369dd, PINF },
	{ -7e185dd, 1428571428571428e185dd, 9999999999999999e-398dd, NINF },
	{ 7e185dd, 1428571428571428e186dd, 432915822272e369dd, PINF },
	{ -7e185dd, 1428571428571428e186dd, 0e0dd, NINF },
	{ 7e-200dd, 1428571428571429e-200dd, -10e-398dd, 99999999999990e-398dd },
	{ -7e-200dd, 1428571428571429e-200dd, -818964e-398dd, -100000000818964e-398dd },
	{ 7e-200dd, 1428571428571429e-199dd, 1e-398dd, 1000000000000001e-398dd },
	{ -7e-200dd, 1428571428571429e-199dd, 9719449e-398dd, -999999990280551e-398dd },
	{ 7e-199dd, 1428571428571429e-199dd, -4999999999999999e-398dd, 5000000000000004e-398dd },
	{ -7e-199dd, 1428571428571429e-199dd, -80040150626e-398dd, -1000008004015063e-397dd },
	{ 7e-199dd, 1428571428571429e-198dd, -9999999999999999e-398dd, 9000000000000003e-397dd },
	{ -7e-199dd, 1428571428571429e-198dd, 10e369dd, 1000000000000000e355dd },
	{ 7e183dd, 1428571428571429e184dd, 1e-398dd, 1000000000000000e368dd },
	{ -7e183dd, 1428571428571429e184dd, 4050384356e369dd, -9999594961564403e367dd },
	{ 7e184dd, 1428571428571429e184dd, 15e369dd, 1000000000000015e369dd },
	{ -7e184dd, 1428571428571429e184dd, 0e0dd, -1000000000000000e369dd },
	{ 7e184dd, 1428571428571429e185dd, 9999999999999999e368dd, PINF },
	{ -7e184dd, 1428571428571429e185dd, -918118287e-398dd, NINF },
	{ 7e185dd, 1428571428571429e185dd, 0e0dd, PINF },
	{ -7e185dd, 1428571428571429e185dd, 54028767754622e369dd, NINF },
	{ 7e185dd, 1428571428571429e186dd, -98e-398dd, PINF },
	{ -7e185dd, 1428571428571429e186dd, -81e369dd, NINF },
	// --- generated: more overflowing products with finite sums ---
	{ 9653228401044908e369dd, 1581e-3dd, -9999999999999999e369dd, 5261754102052001e369dd },
	{ -4288396496648801e369dd, -1155e-3dd, -3764354444758318e369dd, 1188743508871047e369dd },
	{ -7847786992652799e369dd, -1276e-3dd, -9683321587938347e369dd, 3304546146866245e368dd },
	{ -8559496440064565e369dd, -1573e-3dd, -8091916828033158e369dd, 5372171072188403e369dd },
	{ -8532806966586419e369dd, 1246e-3dd, 9037095858311676e369dd, -1594781622055002e369dd },
	{ 8955549992241489e369dd, -1632e-3dd, 9999999999999999e369dd, -4615457587338111e369dd },
	{ 7927828085565015e369dd, -1994e-3dd, 9999999999999999e369dd, -5808089202616641e369dd },
	{ 8683448343555249e369dd, -1514e-3dd, 8006365142414872e369dd, -5140375649727775e369dd },
	{ -8450552529081497e369dd, 1393e-3dd, 7910528420263073e369dd, -3861091252747452e369dd },
	{ 8355666590750982e369dd, 1621e-3dd, -9999999999999999e369dd, 3544535543607343e369dd },
	{ -6434024499380998e369dd, -1733e-3dd, -8797479756910116e369dd, 2352684700517154e369dd },
	{ -9649397354692919e369dd, 1596e-3dd, 9999999999999999e369dd, -5400438178089900e369dd },
	{ -5870881370773386e369dd, 1810e-3dd, 7406527810926581e369dd, -3219767470173248e369dd },
	{ 8519551340831771e369dd, 1442e-3dd, -8415357227933398e369dd, 3869835805546016e369dd },
	{ -6976429312781167e369dd, 1233e-3dd, 5651472834127081e369dd, -2950464508532098e369dd },
	{ 4228708633121331e369dd, 1625e-3dd, -4356627069273251e369dd, 2515024459548912e369dd },
	{ 8834473442619951e369dd, 1607e-3dd, -9999999999999999e369dd, 4196998822290262e369dd },
	{ 7028294111498825e369dd, -1883e-3dd, 9999999999999999e369dd, -3234277811952288e369dd },
	{ 7956554108224325e369dd, 1706e-3dd, -9999999999999999e369dd, 3573881308630699e369dd },
	{ -7831532147234101e369dd, -1656e-3dd, -9999999999999999e369dd, 2969017235819672e369dd },
	{ -7740698031954155e369dd, 1148e-3dd, 6966875931095762e369dd, -1919445409587608e369dd },
	{ -4088458441151400e369dd, 1355e-3dd, 3955460888060745e369dd, -1584400299699402e369dd },
	{ -4893540160198946e369dd, 1929e-3dd, 8958217381603555e369dd, -4814215874202118e368dd },
	{ 7292267594861557e369dd, 1101e-3dd, -5796783941042539e369dd, 2232002680900035e369dd },
	{ -8773344140707704e369dd, -1572e-3dd, -8371560072439854e369dd, 5420136916752657e369dd },
	{ -8312125797192497e369dd, -1932e-3dd, -9999999999999999e369dd, 6059027040175905e369dd },
	{ -5190806912116619e369dd, 1596e-3dd, 7033564129145667e369dd, -1250963702592457e369dd },
	{ -9280664162683987e369dd, -1704e-3dd, -9999999999999999e369dd, 5814251733213515e369dd },
	{ 4010953127990430e369dd, 1650e-3dd, -4361309883720394e369dd, 2256762777463816e369dd },
	{ 4232937470219543e369dd, 1300e-3dd, -3868481554033640e369dd, 1634337157251766e369dd },
	{ -6504857274878057e369dd, -1598e-3dd, -8336599064054618e369dd, 2058162861200517e369dd },
	{ 4601544393087829e369dd, -1639e-3dd, 7541931260270952e369dd, 269e366dd },
	{ -9590021911091332e369dd, -1801e-3dd, -9999999999999999e369dd, 7271629461875490e369dd },
	{ 8268535432567345e369dd, 1759e-3dd, -9482918694477646e369dd, 5061435131408314e369dd },
	{ -5051432906918427e369dd, 1541e-3dd, 7644141463589193e369dd, -1401166459721030e368dd },
	{ 5028744961755311e369dd, -1636e-3dd, 7313826787356771e369dd, -9131999700749178e368dd },
	{ -9288466100739969e369dd, 1877e-3dd, 9999999999999999e369dd, -7434450871088923e369dd },
	{ 7420776839989294e369dd, -1359e-3dd, 7745153837218906e369dd, -2339681888326545e369dd },
	{ 6110730669448416e369dd, -1882e-3dd, 7785767496173599e369dd, -3714627623728320e369dd },
	{ 5779007894463387e369dd, 1632e-3dd, -6102077551795468e369dd, 3329263331968780e369dd },
	{ 5298259137880163e369dd, 1165e-3dd, -4870080325652378e369dd, 1302391569978012e369dd },
	{ 6797192286409135e369dd, -1473e-3dd, 6197591563248126e369dd, -3814672674632530e369dd },
	{ 8541927523847868e369dd, 1624e-3dd, -9999999999999999e369dd, 3872090298728939e369dd },
	{ -7896215451621173e369dd, 1302e-3dd, 9622896676858078e369dd, -6579758411526892e368dd },
	{ 9000188011025658e369dd, -1173e-3dd, 8456333650083411e369dd, -2100886886849686e369dd },
	{ -9077149024460066e369dd, 1293e-3dd, 9999999999999999e369dd, -1736753688626866e369dd },
	{ 9124542347241117e369dd, 1799e-3dd, -9999999999999999e369dd, 6415051682686770e369dd },
	{ -8238286941227546e369dd, 1936e-3dd, 9999999999999999e369dd, -5949323518216530e369dd },
	{ 8456202449253003e369dd, -1809e-3dd, 9999999999999999e369dd, -5297270230698683e369dd },
	{ 7648689194482895e369dd, 1978e-3dd, -9425433802226105e369dd, 5703673424461061e369dd },
	{ -4926214719068057e369dd, 1834e-3dd, 8429354382521172e369dd, -6053234122496445e368dd },
	{ -8313053582187508e369dd, -1249e-3dd, -9999999999999999e369dd, 3830039241521985e368dd },
	{ -8902374280012840e369dd, 1377e-3dd, 9402322717204081e369dd, -2856246666373600e369dd },
	{ 5135148804892310e369dd, 1950e-3dd, -7319897863933743e369dd, 2693642305606262e369dd },
	{ -6065264055753769e369dd, -1976e-3dd, -9999999999999999e369dd, 1984961774169449e369dd },
	{ -7924018770116818e369dd, 1857e-3dd, 9999999999999999e369dd, -4714902856106932e369dd },
	{ -8407090964141617e369dd, -1668e-3dd, -9999999999999999e369dd, 4023027728188218e369dd },
	{ 7365855697260260e369dd, -1912e-3dd, 8830364590412334e369dd, -5253151502749283e369dd },
	{ -6799890616325370e369dd, -1656e-3dd, -9999999999999999e369dd, 1260618860634814e369dd },
	{ -7560680063285386e369dd, 1985e-3dd, 9999999999999999e369dd, -5007949925621492e369dd },
	};
	int i;

	start_section ("fmaD");

	// The compiler must preserve the exponent of constants for the table
	// to mean what it says.  1e300 has coefficient 1 and exponent 300, 1e384
	// is moved to coefficient 1000000000000000 and exponent 369.
	test_true (samequantumD (1e300dd, scalbnD (1.dd, 300)) &&
		   samequantumD (1e384dd, scalbnD (1.dd, 369)) &&
		   samequantumD (0e-398dd, scalbnD (0.dd, -398)) &&
		   !samequantumD (0.5dd, 0.50dd) &&
		   !samequantumD (1e300dd, 1e299dd),
		   "the compiler does not preserve the exponent of decimal constants");

	// Some of the vectors in the table below are only worth anything if the
	// obvious computation without fusing gets them wrong: (1+e)^2 - (1+2e)
	// is 1e-30 where e = 1e-15, but the product is rounded to 1+2e.
	test_true (decimal_eq (1.000000000000001dd * 1.000000000000001dd -
			       1.000000000000002dd, 0.dd),
		   "x*y+z should have lost the error of the product");

	set_subsection ("reference table");
	for (i = 0; i < (int)G_N_ELEMENTS (vec); i++) {
		_Decimal64 x = vec[i].x;
		_Decimal64 y = vec[i].y;
		_Decimal64 z = vec[i].z;
		_Decimal64 want = vec[i].ref;
		_Decimal64 got = fmaD (x, y, z);

		test_true (fma_same (got, want),
			   "vector %d: fmaD (%.16Dg, %.16Dg, %.16Dg) = %.16Dg, expected %.16Dg (same exponent: %d)",
			   i, x, y, z, got, want, samequantumD (got, want));
	}

	set_subsection ("random vs. x*y");
	// With z == -0 the result is just the rounded product (a zero product
	// keeps its sign), and the compiler's multiplication is a reference.
	// Give that zero the largest exponent so that it does not change the
	// preferred exponent of an exact product.
	{
	// -0 with exponent 369
	_Decimal64 negzero = build_0 (369, 1);

	for (i = 0; i < 20000; i++) {
		_Decimal64 x = fma_rnd (-250, 200);
		_Decimal64 y = fma_rnd (-250, 200);
		_Decimal64 got = fmaD (x, y, negzero);
		_Decimal64 want = x * y;

		test_true (fma_same (got, want),
			   "fmaD (%.16Dg, %.16Dg, -0) = %.16Dg, expected %.16Dg",
			   x, y, got, want);
	}
	}

	set_subsection ("random vs. x+z");
	// With y == 1 it's just a rounded sum, including all alignment cases
	for (i = 0; i < 40000; i++) {
		_Decimal64 x = fma_rnd (-398, 369);
		_Decimal64 z = fma_rnd (-398, 369);
		_Decimal64 got, want;

		if (i % 3 == 0) {
			// Nearby exponents: lots of cancellation
			z = -x * (1 + rng_range (-3, 3) * 1e-15dd);
		} else if (i % 3 == 1) {
			z = fma_rnd (-10, 10);
			x = fma_rnd (-10, 40);
		}
		got = fmaD (x, 1.dd, z);
		want = x + z;
		test_true (fma_same (got, want),
			   "fmaD (%.16Dg, 1, %.16Dg) = %.16Dg, expected %.16Dg",
			   x, z, got, want);

		got = fmaD (1.dd, z, x);
		test_true (fma_same (got, want),
			   "fmaD (1, %.16Dg, %.16Dg) = %.16Dg, expected %.16Dg",
			   z, x, got, want);
	}

	set_subsection ("random vs. x+z, product not exactly representable");
	// With y == 1 the product is exact and short, so fmaD adds in
	// hardware too and the test above doesn't tell us much.  Here
	// y == 1 again, but written with a 16-digit coefficient, so that the
	// 128-bit path is used for everything but the shortest x.  The value
	// is still just x + z, correctly rounded once.
	{
		const _Decimal64 one = 1000000000000000e-15dd;

		for (i = 0; i < 40000; i++) {
			_Decimal64 x = fma_rnd (-398, 369);
			_Decimal64 z = fma_rnd (-398, 369);
			_Decimal64 got, want;

			if (i % 3 == 0) {
				z = -x * (1 + rng_range (-3, 3) * 1e-15dd);
			} else if (i % 3 == 1) {
				z = fma_rnd (-10, 10);
				x = fma_rnd (-10, 40);
			}
			got = fmaD (x, one, z);
			want = x + z;
			test_true (decimal_eq (got, want),
				   "fmaD (%.16Dg, 1.000000000000000, %.16Dg) = %.16Dg, expected %.16Dg",
				   x, z, got, want);
		}
	}

	end_section ();
}

static void
test_scalbn_frexp (void)
{
	_Decimal64 m;
	int e;

	start_section ("scalbln, unscalbn, frexp, ldexp");

	EQ (scalblnD (1.dd, G_MAXLONG), PINF);
	EQ (scalblnD (-1.dd, G_MAXLONG), NINF);
	EQ (scalblnD (1.dd, G_MINLONG), 0.dd);
	EQ (scalblnD (-1.dd, G_MINLONG), -0.dd);
	EQ (scalblnD (0.dd, G_MAXLONG), 0.dd);
	EQ (scalblnD (1.dd, 1000000), PINF);
	EQ (scalblnD (1.dd, -1000000), 0.dd);
	// scalbnD multiplies by 10^n; below 1e-398 it rounds, ties away from 0
	EQ (scalbnD (1e-398dd, -1), 0.dd);
	EQ (scalbnD (4e-398dd, -1), 0.dd);
	EQ (scalbnD (14e-398dd, -1), 1e-398dd);
	EQ (scalbnD (15e-398dd, -1), 2e-398dd);
	EQ (scalbnD (25e-398dd, -1), 3e-398dd);
	EQ (scalbnD (-25e-398dd, -1), -3e-398dd);
	EQ (scalbnD (-4e-398dd, -1), -0.dd);
	EQ (scalbnD (1.dd, 384), 1e384dd);
	EQ (scalbnD (9999999999999999.dd, 369), 9999999999999999e369dd);
	EQ (scalbnD (9999999999999999.dd, 370), PINF);
	// EQ (scalbnD (1000000000000000.dd, 370), 1e385dd);
	EQ (scalbnD (1.dd, 385), PINF);

	m = unscalbnD (123.45dd, &e);
	EQ (m, 0.12345dd);
	test_true (e == 3, "unscalbnD (123.45) exponent %d", e);
	m = unscalbnD (-5.5dd, &e);
	EQ (m, -0.55dd);
	test_true (e == 1, "unscalbnD (-5.5) exponent %d", e);
	m = unscalbnD (1e-398dd, &e);
	EQ (m, 0.1dd);
	test_true (e == -397, "unscalbnD (1e-398) exponent %d", e);
	m = unscalbnD (9999999999999999e369dd, &e);
	EQ (m, 0.9999999999999999dd);
	test_true (e == 385, "unscalbnD (max) exponent %d", e);
	m = unscalbnD (0.dd, &e);
	EQ (m, 0.dd);
	test_true (e == 0, "unscalbnD (0) exponent %d", e);
	m = unscalbnD (-0.dd, &e);
	EQ (m, -0.dd);
	m = unscalbnD (PINF, &e);
	EQ (m, PINF);
	m = unscalbnD (NINF, &e);
	EQ (m, NINF);
	m = unscalbnD (QNAN, &e);
	NAN_ (m);

	for (int i = 0; i < 5000; i++) {
		uint64_t mant = rng_mant ();
		int ex = rng_range (-40, 40);
		_Decimal64 x = mk (mant, ex, rng () & 1);
		m = unscalbnD (x, &e);
		if (mant == 0)
			continue;
		test_true (fabsD (m) >= 0.1dd && fabsD (m) < 1.dd &&
			   scalbnD (m, e) == x,
			   "unscalbnD (%.16Dg) = %.16Dg * 10^%d", x, m, e);
	}

	m = frexpD (8.dd, &e);
	CLOSE (m, 0.5dd, 1);
	test_true (e == 4, "frexpD (8) exponent %d", e);
	m = frexpD (1.dd, &e);
	CLOSE (m, 0.5dd, 1);
	test_true (e == 1, "frexpD (1) exponent %d", e);
	m = frexpD (0.75dd, &e);
	CLOSE (m, 0.75dd, 1);
	test_true (e == 0, "frexpD (0.75) exponent %d", e);
	m = frexpD (-3.dd, &e);
	CLOSE (m, -0.75dd, 1);
	test_true (e == 2, "frexpD (-3) exponent %d", e);
	m = frexpD (0.dd, &e);
	EQ (m, 0.dd);
	test_true (e == 0, "frexpD (0) exponent %d", e);
	m = frexpD (-0.dd, &e);
	EQ (m, -0.dd);
	m = frexpD (PINF, &e);
	EQ (m, PINF);
	m = frexpD (QNAN, &e);
	NAN_ (m);

	// frexp/ldexp round trip over the full range, including the parts
	// beyond the range of double
	for (int i = -398; i <= 384; i += 3) {
		_Decimal64 x = scalbnD (7.dd / 3, i);
		m = frexpD (x, &e);
		test_true (fabsD (m) >= 0.5dd && fabsD (m) <= 1.dd,
			   "frexpD (%.16Dg) mantissa %.16Dg out of range", x, m);
		CLOSE (ldexpD (m, e), x, 4);
	}

	EQ (ldexpD (1.dd, 3), 8.dd);
	EQ (ldexpD (3.dd, -1), 1.5dd);
	EQ (ldexpD (1.dd, 10), 1024.dd);
	EQ (ldexpD (-1.dd, 10), -1024.dd);
	EQ (ldexpD (0.dd, 100), 0.dd);
	EQ (ldexpD (-0.dd, 100), -0.dd);
	EQ (ldexpD (PINF, -100), PINF);
	NAN_ (ldexpD (QNAN, 1));
	EQ (ldexpD (1.dd, 0), 1.dd);
	CLOSE (ldexpD (1.dd, 60), 1152921504606846976.dd, 1);
	CLOSE (ldexpD (1.dd, -10), 0.0009765625dd, 1);
	CLOSE (ldexpD (1.dd, -1000), 9.332636185032189e-302dd, 1);

	end_section ();
}

/* ------------------------------------------------------------------------- */

static void
test_range (void)
{
	start_section ("results outside the range of double");

	// Decimal64 reaches 1e-398 ... 1e385, double only 1e-308 ... 1e308.
	// These have results in the former but not the latter range.

	// Ones that work
	CLOSE (expD (700.dd), 1.014232054735005e304dd, 3);
	CLOSE (expD (-700.dd), 9.859676543759771e-305dd, 3);
	CLOSE (expD (1.dd), 2.718281828459045dd, 1);
	CLOSE (expD (-1.dd), 0.3678794411714423dd, 1);
	CLOSE (expD (10.dd), 22026.46579480672dd, 1);
	CLOSE (expm1D (1e-5dd), 1.000005000016667e-5dd, 1);
	CLOSE (sinhD (1.dd), 1.175201193643801dd, 1);
	CLOSE (coshD (1.dd), 1.543080634815244dd, 1);
	CLOSE (tanhD (0.5dd), 0.4621171572600098dd, 1);
	CLOSE (sinhD (700.dd), 5.071160273675023e303dd, 3);
	CLOSE (powD (3.dd, 200.dd), 2.6561398887587476e95dd, 3);
	CLOSE (powD (9.215870288754e16dd, 19), 2.119291601259874e322dd, 3);

	// exp, sinh, cosh: the true result is far away from overflowing
	CLOSE (expD (800.dd), 2.726374572112567e347dd, 3);
	CLOSE (expD (885.dd), 2.241901277130624e384dd, 3);
	EQ (expD (888.dd), PINF);
	CLOSE (expD (-800.dd), 3.667874584177687e-348dd, 3);
	CLOSE (expD (-900.dd), 1.364477212365683e-391dd, 3);
	EQ (expD (-1000.dd), 0.dd);
	CLOSE (expm1D (800.dd), 2.726374572112567e347dd, 3);
	EQ (expm1D (-800.dd), -1.dd);
	CLOSE (sinhD (800.dd), 1.363187286056283e347dd, 3);
	CLOSE (sinhD (-800.dd), -1.363187286056283e347dd, 3);
	CLOSE (coshD (800.dd), 1.363187286056283e347dd, 3);
	CLOSE (coshD (-800.dd), 1.363187286056283e347dd, 3);
	CLOSE (sinhD (750.dd), 2.629247270727402e325dd, 3);
	EQ (sinhD (1000.dd), PINF);
	EQ (coshD (-1000.dd), PINF);

	// pow
	CLOSE (powD (2.dd, 1100.dd), 1.358298529049386e331dd, 3);
	CLOSE (powD (-2.dd, 1101.dd), -2.716597058098772e331dd, 3);
	CLOSE (powD (0.5dd, 1200.dd), 5.807713756217503e-362dd, 3);
	CLOSE (powD (3.dd, 700.dd), 9.657802140591758e333dd, 3);
	EQ (powD (0.9dd, -9000.dd), PINF);
	EQ (powD (2.dd, 1300.dd), PINF);
	EQ (powD (2.dd, -1400.dd), 0.dd);

	// lgamma
	CLOSE (lgammaD (1e300dd), 6.897755278982137e302dd, 2);
	CLOSE (lgammaD (1e306dd), 7.03591038456178e308dd, 2);
	EQ (lgammaD (DECIMAL64_MAX), PINF);   // ~7e387, truly out of range
	CLOSE (lgammaD (1e-300dd), 690.7755278982137dd, 2);
	CLOSE (lgammaD (1e-320dd), 736.8272297580946dd, 2);
	CLOSE (lgammaD (-1e-320dd), 736.8272297580946dd, 2);
	CLOSE (lgammaD (-1e-350dd), 805.904782547916dd, 2);

	// erfc: the answer is representable long after double gives up
	CLOSE (erfcD (26.dd), 5.663192408856143e-296dd, 3);
	CLOSE (erfcD (27.dd), 5.237048923789256e-319dd, 3);
	CLOSE (erfcD (28.dd), 6.563215840328784e-343dd, 3);
	CLOSE (erfcD (30.dd), 2.564656203756112e-393dd, 3);
	EQ (erfcD (31.dd), 0.dd);   // below the smallest denormal

	// atan2 with a tiny quotient
	CLOSE (atanD (1e-350dd), 1e-350dd, 1);
	CLOSE (atan2D (1e-300dd, 1e50dd), 1e-350dd, 1);
	CLOSE (atan2D (-1e-300dd, 1e50dd), -1e-350dd, 1);
	CLOSE (atan2D (1e-390dd, 1e-100dd), 1e-290dd, 1);
	CLOSE (atan2D (1e-300dd, 1e-200dd), 1e-100dd, 1);
	CLOSE (atan2D (1e-200dd, 1e50dd), 1e-250dd, 1);
	CLOSE (atan2D (1e-200dd, -1e50dd), 3.141592653589793dd, 1);

	// asinh, acosh: beyond double the log branch is used
	CLOSE (asinhD (1e320dd), 737.5203769386546dd, 2);
	CLOSE (acoshD (1e320dd), 737.5203769386546dd, 2);
	CLOSE (asinhD (1e300dd), 691.4686750787737dd, 2);
	CLOSE (acoshD (1e300dd), 691.4686750787737dd, 2);
	CLOSE (asinhD (-1e320dd), -737.5203769386546dd, 2);

	// Bessel: J_n(x) ~ (x/2)^n / n! underflows double before decimal does
	CLOSE (jnD (0, 1e-300dd), 1.dd, 1);
	CLOSE (jnD (1, 1e-320dd), 5e-321dd, 1);
	CLOSE (jnD (-1, 1e-320dd), -5e-321dd, 1);
	CLOSE (jnD (3, 1e-100dd), 2.083333333333333e-302dd, 3);
	CLOSE (jnD (2, 1e-190dd), 1.25e-381dd, 3);
	CLOSE (jnD (3, 1e-120dd), 2.083333333333333e-362dd, 3);
	CLOSE (jnD (3, 5e-107dd), 2.604166666666667e-321dd, 3);

	// ldexp: 2^n is computed in double
	CLOSE (ldexpD (1e-300dd, 1400), 2.766902970275812e121dd, 2);
	CLOSE (ldexpD (1e300dd, -1500), 2.851060964896706e-152dd, 2);
	CLOSE (ldexpD (1e-300dd, 900), 8.452712498170644e-30dd, 2);
	end_section ();
}

static void
test_lgamma (void)
{
	int sign;

	start_section ("lgamma");

	CLOSE (lgammaD (0.5dd), 0.5723649429247001dd, 2);
	CLOSE (lgammaD (10.dd), 12.80182748008147dd, 2);
	CLOSE (lgammaD (100.dd), 359.1342053695754dd, 2);
	CLOSE (lgammaD (1e20dd), 4.505170185988091e21dd, 2);
	CLOSE (lgammaD (-0.5dd), 1.265512123484645dd, 2);
	CLOSE (lgammaD (-1.5dd), 0.860047015376481dd, 2);

	EQ (lgammaD_r (0.5dd, &sign), lgammaD (0.5dd));
	test_true (sign == 1, "sign of gamma (0.5) is %d", sign);
	(void)lgammaD_r (-0.5dd, &sign);
	test_true (sign == -1, "sign of gamma (-0.5) is %d", sign);
	(void)lgammaD_r (-1.5dd, &sign);
	test_true (sign == 1, "sign of gamma (-1.5) is %d", sign);
	(void)lgammaD_r (-2.5dd, &sign);
	test_true (sign == -1, "sign of gamma (-2.5) is %d", sign);
	(void)lgammaD_r (1e-320dd, &sign);
	test_true (sign == 1, "sign of gamma (1e-320) is %d", sign);
	(void)lgammaD_r (-1e-320dd, &sign);
	test_true (sign == -1, "sign of gamma (-1e-320) is %d", sign);
	(void)lgammaD_r (0.dd, &sign);
	test_true (sign == 1, "sign of gamma (+0) is %d", sign);

	// C99: lgamma (-0) returns +inf and sets the sign to -1
	sign = 0;
	EQ (lgammaD_r (-0.dd, &sign), PINF);
	test_true (sign == -1, "sign of gamma (-0) is %d, expected -1", sign);

	end_section ();
}

static void
test_bessel (void)
{
	start_section ("Bessel functions jnD, ynD");

	// ----------------------------------------------------------------
	// Moderate arguments.  jnD/ynD are thin wrappers around libm's
	// jn()/yn() here (see the FIXME in go-decimal.c), so this mostly
	// guards against a broken wrapper (wrong argument order, sign
	// slip, off-by-one in n, etc.) rather than testing new math -- but
	// unlike every other one-arg function in go-decimal.c, jnD/ynD had
	// *no* coverage at all for this, their normal operating range;
	// the only existing tests exercised the tiny-x power-series branch
	// of jnD.  Reference values via mpmath.besselj/bessely.
	set_subsection ("moderate x, n=0..3");
	CLOSE (jnD (0, 0.5dd), 0.9384698072408129dd, 20);
	CLOSE (jnD (0, 1.dd), 0.7651976865579666dd, 20);
	CLOSE (jnD (0, 2.dd), 0.2238907791412357dd, 20);
	CLOSE (jnD (0, 5.dd), -0.1775967713143383dd, 20);
	CLOSE (jnD (0, 10.dd), -0.2459357644513483dd, 20);
	CLOSE (jnD (0, 100.dd), 0.01998585030422312dd, 20);
	CLOSE (jnD (1, 0.5dd), 0.2422684576748739dd, 20);
	CLOSE (jnD (1, 1.dd), 0.4400505857449335dd, 20);
	CLOSE (jnD (1, 2.dd), 0.5767248077568734dd, 20);
	CLOSE (jnD (1, 5.dd), -0.3275791375914652dd, 20);
	CLOSE (jnD (1, 10.dd), 0.04347274616886144dd, 20);
	CLOSE (jnD (1, 100.dd), -0.07714535201411216dd, 20);
	CLOSE (jnD (2, 0.5dd), 0.03060402345868264dd, 20);
	CLOSE (jnD (2, 1.dd), 0.1149034849319005dd, 20);
	CLOSE (jnD (2, 2.dd), 0.3528340286156377dd, 20);
	CLOSE (jnD (2, 5.dd), 0.04656511627775222dd, 20);
	CLOSE (jnD (2, 10.dd), 0.2546303136851206dd, 20);
	CLOSE (jnD (2, 100.dd), -0.02152875734450537dd, 20);
	CLOSE (jnD (3, 0.5dd), 0.002563729994587244dd, 20);
	CLOSE (jnD (3, 1.dd), 0.01956335398266841dd, 20);
	CLOSE (jnD (3, 2.dd), 0.1289432494744020dd, 20);
	CLOSE (jnD (3, 5.dd), 0.3648312306136670dd, 20);
	CLOSE (jnD (3, 10.dd), 0.05837937930518681dd, 20);
	CLOSE (jnD (3, 100.dd), 0.07628420172033194dd, 20);

	CLOSE (ynD (0, 0.5dd), -0.4445187335067066dd, 20);
	CLOSE (ynD (0, 1.dd), 0.08825696421567696dd, 20);
	CLOSE (ynD (0, 2.dd), 0.5103756726497451dd, 20);
	CLOSE (ynD (0, 5.dd), -0.3085176252490338dd, 20);
	CLOSE (ynD (0, 10.dd), 0.05567116728359939dd, 20);
	CLOSE (ynD (0, 100.dd), -0.07724431336508315dd, 20);
	CLOSE (ynD (1, 0.5dd), -1.471472392670243dd, 20);
	CLOSE (ynD (1, 1.dd), -0.7812128213002887dd, 20);
	CLOSE (ynD (1, 2.dd), -0.1070324315409376dd, 20);
	CLOSE (ynD (1, 5.dd), 0.1478631433912268dd, 20);
	CLOSE (ynD (1, 10.dd), 0.2490154242069539dd, 20);
	CLOSE (ynD (1, 100.dd), -0.02037231200275979dd, 20);
	CLOSE (ynD (2, 0.5dd), -5.441370837174266dd, 20);
	CLOSE (ynD (2, 1.dd), -1.650682606816254dd, 20);
	CLOSE (ynD (2, 2.dd), -0.6174081041906827dd, 20);
	CLOSE (ynD (2, 5.dd), 0.3676628826055245dd, 20);
	CLOSE (ynD (2, 10.dd), -0.005868082442208615dd, 20);
	CLOSE (ynD (2, 100.dd), 0.07683686712502796dd, 20);
	CLOSE (ynD (3, 0.5dd), -42.05949430472388dd, 20);
	CLOSE (ynD (3, 1.dd), -5.821517605964729dd, 20);
	CLOSE (ynD (3, 2.dd), -1.127783776840428dd, 20);
	CLOSE (ynD (3, 5.dd), 0.1462671626931928dd, 20);
	CLOSE (ynD (3, 10.dd), -0.2513626571838373dd, 20);
	CLOSE (ynD (3, 100.dd), 0.02344578668776091dd, 20);

	// ----------------------------------------------------------------
	// Special values.  J_n(0) = 1 for n=0, else 0; Y_n(0) = -inf for
	// every n >= 0 (it is an infinite discontinuity at x=0, not a
	// signed pole the way the negative-order identity might suggest);
	// both are NaN for negative or NaN x, and go to (signed) zero as
	// x -> +-inf.
	set_subsection ("special values at x=0, +-inf, nan, and x<0");
	EQ (jnD (0, 0.dd), 1.dd);
	EQ (jnD (1, 0.dd), 0.dd);
	EQ (jnD (2, 0.dd), 0.dd);
	EQ (jnD (0, -0.dd), 1.dd);
	EQ (ynD (0, 0.dd), NINF);
	EQ (ynD (1, 0.dd), NINF);
	EQ (ynD (2, 0.dd), NINF);
	EQ (ynD (3, 0.dd), NINF);

	// Unlike ynD, jnD *is* defined for negative x at integer order,
	// via J_n(-x) = (-1)^n J_n(x); it must not turn that into NaN.
	EQ (jnD (0, -1.dd), jnD (0, 1.dd));
	EQ (jnD (1, -1.dd), -jnD (1, 1.dd));
	NAN_ (ynD (0, -1.dd));
	NAN_ (ynD (1, -1.dd));
	NAN_ (jnD (0, QNAN));
	NAN_ (ynD (0, QNAN));

	EQ (jnD (0, PINF), 0.dd);
	EQ (jnD (1, PINF), 0.dd);
	EQ (ynD (0, PINF), 0.dd);
	EQ (ynD (1, PINF), 0.dd);

	// ----------------------------------------------------------------
	// Tiny arguments.  Casting these to double flushes anything below
	// ~4.9e-324 to zero, for which yn() returns -infinity, although the
	// true value is finite: ~(2/pi)(ln(x/2)+gamma) for n=0, and
	// ~-(n-1)!/pi*(2/x)^n otherwise.  Reference values via mpmath.
	set_subsection ("ynD: tiny x, including x that underflow in double");
	CLOSE (ynD (0, 1e-15dd), -22.06187226149152dd, 4);
	CLOSE (ynD (0, 1e-20dd), -29.3912282502858dd, 4);
	CLOSE (ynD (0, 1e-100dd), -146.6609240709942dd, 4);
	CLOSE (ynD (0, 1e-300dd), -439.8351636227653dd, 4);
	CLOSE (ynD (0, 1e-320dd), -469.1525875779424dd, 4);
	CLOSE (ynD (0, 1e-330dd), -483.811299555531dd, 4);
	CLOSE (ynD (0, 1e-398dd), -583.4905410031332dd, 4);
	CLOSE (ynD (1, 1e-15dd), -636619772367581.3dd, 4);
	CLOSE (ynD (1, 1e-100dd), -6.366197723675813e99dd, 4);
	CLOSE (ynD (1, 1e-300dd), -6.366197723675813e299dd, 4);
	CLOSE (ynD (1, 1e-320dd), -6.366197723675813e319dd, 4);
	CLOSE (ynD (1, 1e-330dd), -6.366197723675813e329dd, 4);
	CLOSE (ynD (1, 1e-380dd), -6.366197723675813e379dd, 4);
	// Result fits even though 2/x does not
	CLOSE (ynD (1, 1e-385dd), -6.366197723675813e384dd, 4);
	EQ (ynD (1, 1e-386dd), NINF);
	CLOSE (ynD (2, 1e-15dd), -1.273239544735163e30dd, 4);
	CLOSE (ynD (2, 1e-100dd), -1.273239544735163e200dd, 4);
	CLOSE (ynD (2, 1e-120dd), -1.273239544735163e240dd, 4);
	CLOSE (ynD (3, 1e-15dd), -5.092958178940651e45dd, 4);
	CLOSE (ynD (3, 1e-100dd), -5.092958178940651e300dd, 4);
	CLOSE (ynD (4, 1e-50dd), -3.05577490736439e201dd, 4);
	// True result beyond the range of Decimal64
	EQ (ynD (2, 1e-320dd), NINF);
	EQ (ynD (3, 1e-300dd), NINF);
	EQ (ynD (200, 1e-15dd), NINF);
	EQ (ynD (G_MAXINT, 1e-300dd), NINF);
	// Negative orders: Y_{-n} = (-1)^n Y_n
	CLOSE (ynD (-1, 1e-20dd), 6.366197723675813e19dd, 4);
	CLOSE (ynD (-2, 1e-20dd), -1.273239544735163e40dd, 4);
	CLOSE (ynD (-3, 1e-20dd), 5.092958178940651e60dd, 4);
	CLOSE (ynD (-1, 1e-320dd), 6.366197723675813e319dd, 4);
	test_true (ynD (-1, 1e-320dd) > 0, "ynD (-1, tiny) is positive");
	EQ (ynD (-3, 1e-300dd), PINF);
	// Still consistent with the unspecial-cased poles
	EQ (ynD (0, 0.dd), NINF);
	NAN_ (ynD (0, -1e-320dd));
	NAN_ (ynD (1, -1e-20dd));

	// ----------------------------------------------------------------
	// Order-negation identities: J_{-n}(x) = (-1)^n J_n(x) and
	// Y_{-n}(x) = (-1)^n Y_n(x), for x > 0.
	set_subsection ("negative order identities");
	for (int n = 0; n <= 4; n++) {
		_Decimal64 x = 3.5dd;
		_Decimal64 sign = (n & 1) ? -1.dd : 1.dd;
		CLOSE (jnD (-n, x), sign * jnD (n, x), 4);
		CLOSE (ynD (-n, x), sign * ynD (n, x), 4);
	}

	// ----------------------------------------------------------------
	// Known limitation (see the FIXME comments on jnD/ynD in
	// go-decimal.c): both functions fall back to libm's jn()/yn() on
	// a plain "double" cast of x for anything outside jnD's tiny-x
	// series branch, with no large-argument handling of their own.
	// _Decimal64 can represent huge values like 1e30 *exactly*, but
	// the nearest "double" to 1e30 is off by a relative ~1e-16, i.e.
	// by tens of units at that magnitude -- and since these are
	// oscillatory functions with period 2*pi, an absolute error that
	// large in the argument leaves the phase (and so the sign and
	// magnitude of the result) effectively unrelated to the true
	// answer.  This first becomes visible somewhere around x=1e23;
	// by x=1e30 it is already unambiguous.  We first confirm the
	// still-good regime below that threshold, then mark the broken
	// one as xfail with the true reference value (via mpmath,
	// evaluated at the *exact* decimal argument, which is how a fix
	// would need to do it -- not at the double-rounded argument).
	set_subsection ("large x: below the phase-loss threshold (should be fine)");
	CLOSE (jnD (0, 1e15dd), 6.156638646885022e-09dd, 20);
	CLOSE (ynD (0, 1e15dd), 2.446866512377132e-08dd, 20);
	CLOSE (jnD (0, 1e20dd), 6.698009040703426e-12dd, 20);
	CLOSE (ynD (0, 1e20dd), -7.95068198242545e-11dd, 20);

	set_subsection ("large x: known phase-loss bug above the threshold (xfail)");
	CLOSE_XF (jnD (0, 1e30dd), -6.127370231742229e-16dd, 1000);
	CLOSE_XF (ynD (0, 1e30dd), 5.110509884533765e-16dd, 1000);
	CLOSE_XF (jnD (0, 1e50dd), -7.916714451809859e-26dd, 1000);
	CLOSE_XF (ynD (0, 1e50dd), -9.93785452330156e-27dd, 1000);
	CLOSE_XF (jnD (0, 1e100dd), 5.444250503374563e-51dd, 1000);
	CLOSE_XF (ynD (0, 1e100dd), -5.832847820170174e-51dd, 1000);
	CLOSE_XF (jnD (0, 1e200dd), -7.804001009113744e-101dd, 1000);
	CLOSE_XF (jnD (0, 1e300dd), -4.316312013000372e-151dd, 1000);

	end_section ();
}

static void
test_log_accuracy (void)
{
	static const struct {
		_Decimal64 x, log2, ln, log10;
	} tab[] = {
		{ 0.6296650893515833dd, -0.6673434129506684dd, -0.4625672051520071dd, -0.2008903847069261dd },
		{ 0.3333333333333333dd, -1.584962500721156dd, -1.09861228866811dd, -0.4771212547196625dd },
		{ 0.1234567890123456dd, -3.017921920981519dd, -2.091864070678394dd, -0.9084850227873004dd },
		{ 3.141592653589793dd, 1.651496129472319dd, 1.1447298858494dd, 0.4971498726941338dd },
		{ 1.234567890123456dd, 0.3040061739058436dd, 0.2107210223156519dd, 0.09151497721269962dd },
		{ 7.777777777777777dd, 2.959358015502654dd, 2.05127066471314dd, 0.8908555305749319dd },
		{ 0.7071067811865476dd, -0.4999999999999998dd, -0.3465735902799725dd, -0.1505149978319906dd },
		{ 2.623398742333038dd, 1.391437106064881dd, 0.9644707069953619dd, 0.4188643060054137dd },
		{ 0.4321098765432109dd, -1.210529888544139dd, -0.839075379227915dd, -0.3644058070995619dd },
	};

	start_section ("log accuracy on 16-digit arguments");

	for (unsigned i = 0; i < G_N_ELEMENTS (tab); i++) {
		_Decimal64 x = tab[i].x;
		char *what;

		// log2D suffers cancellation (see log2D (2^i) above) and can be
		// off by tens of ulp even for an ordinary 16-digit argument.
		what = g_strdup_printf ("log2D (%.16Dg)", x);
		expect_close (what, log2D (x), tab[i].log2, 100, FALSE);
		g_free (what);
		what = g_strdup_printf ("logD (%.16Dg)", x);
		expect_close (what, logD (x), tab[i].ln, 5, FALSE);
		g_free (what);
		what = g_strdup_printf ("log10D (%.16Dg)", x);
		expect_close (what, log10D (x), tab[i].log10, 2, FALSE);
		g_free (what);
	}

	CLOSE (logD (2.718281828459045dd), 1.dd, 1);
	CLOSE (logD (1e-398dd), -916.428867011630dd, 5);
	CLOSE (logD (DECIMAL64_MAX), 886.4952608027076dd, 2);
	CLOSE (log1pD (-0.99dd), -4.605170185988091dd, 2);
	CLOSE (log1pD (1e300dd), 690.7755278982137dd, 2);
	CLOSE (log1pD (1e-5dd), 9.999950000333331e-6dd, 2);
	CLOSE (log1pD (-0.999999dd), -13.81551055796427dd, 2);
	CLOSE (log1pD (-0.9999999999999999dd), -36.84136148790473dd, 2);
	CLOSE (log1pD (-0.99999999999dd), -25.3284360229345dd, 2);

	end_section ();
}

static void
test_trig_accuracy (void)
{
	start_section ("trig accuracy");

	// Small arguments: fine
	CLOSE (sinD (1.5dd), 0.9974949866040544dd, 2);
	CLOSE (sinD (100.dd), -0.5063656411097588dd, 2);
	CLOSE (sinD (-100.dd), 0.5063656411097588dd, 2);
	CLOSE (cosD (1e6dd), 0.9367521275331448dd, 2);
	CLOSE (sinD (1e22dd), -0.8522008497671888dd, 2);
	CLOSE (asinD (0.5dd), 0.5235987755982989dd, 1);
	CLOSE (acosD (0.5dd), 1.047197551196598dd, 1);
	CLOSE (atanD (0.5dd), 0.4636476090008061dd, 1);
	CLOSE (atanhD (0.95dd), 1.831780823064823dd, 2);
	CLOSE (atanhD (0.9999999999999999dd), 18.76725433423234dd, 2);

	// The argument is converted to double and so is off by up to 1.1e-16
	// relative, which is a lot when it gets multiplied by the argument.
	CLOSE_XF (sinD (1000.1dd), 0.8788928116493108dd, 2);
	CLOSE_XF (cosD (12345.678dd), 0.7101193587161447dd, 2);
	CLOSE (sinD (100000.5dd), -0.4477465716572126dd, 2);
	CLOSE (tanD (1000.5dd), 10.24926078683731dd, 2);
	// 3.141592653589793 is not the double closest to pi, and so
	// sin (M_PID) is 2.38e-16, not 1.22e-16.
	CLOSE_XF (sinD (M_PID), 2.384626433832795e-16dd, 2);
	CLOSE (cosD (M_PID), -1.dd, 1);
	// Not representable in double, and no argument reduction
	CLOSE_XF (sinD (1.23456789e20dd), 0.604109571088993dd, 2);
	CLOSE_XF (tanD (1e300dd), -0.4911375502073446dd, 2);

	end_section ();
}

static void
test_sqrt_rounding (void)
{
	// IEEE 754-2008 5.4.1: squareRoot is correctly rounded.  The reference
	// values come from Python's decimal.Context.sqrt, which is, with
	// Context(prec=16, rounding=ROUND_HALF_EVEN, Emin=-383, Emax=384,
	// clamp=1), i.e., IEEE decimal64.  Only the value is compared.  The
	// hand picked part starts with the first cases found where the result
	// used to be a unit in the last place or more off, and the generated
	// part (gensqrt.py) is mostly the hardest cases, where the root is
	// as close as possible to halfway between two numbers, only 1e-17 ulp
	// from it.  An approximation that is not quite good enough fails there,
	// as the old sqrtD did for more than half of them.
	static const struct { _Decimal64 x, ref; } vec[] = {
	// --- hand picked: the first ones that sqrtD got wrong ---
	{ 633326e7dd, 2516596908525479e-9dd },
	{ 3174178950858617e-15dd, 1781622561279077e-15dd },
	{ 3009173764233326e-16dd, 5485593645389099e-16dd },
	{ 7091081255984487e-20dd, 8420855809230133e-18dd },
	{ 3174178950858617e-22dd, 5633985224384793e-19dd },
	{ 2e0dd, 1414213562373095e-15dd },
	{ 3e0dd, 1732050807568877e-15dd },
	{ 5e0dd, 2236067977499790e-15dd },
	{ 7e0dd, 2645751311064591e-15dd },
	{ 1e-1dd, 3162277660168379e-16dd },
	{ 2e-1dd, 4472135954999579e-16dd },
	{ 5e-1dd, 7071067811865475e-16dd },
	{ 1e1dd, 3162277660168379e-15dd },
	{ 2e1dd, 4472135954999579e-15dd },
	{ 1e2dd, 1e1dd },
	{ 999e0dd, 3160696125855822e-14dd },
	{ 9999999999999999e0dd, 9999999999999999e-8dd },
	{ 1000000000000001e-15dd, 1000000000000000e-15dd },
	// --- hand picked: perfect squares, with different exponents ---
	{ 4e0dd, 2e0dd },
	{ 9e0dd, 3e0dd },
	{ 225e-2dd, 15e-1dd },
	{ 1e0dd, 1e0dd },
	{ 4e2dd, 2e1dd },
	{ 49e-4dd, 7e-2dd },
	{ 1e300dd, 1e150dd },
	{ 1e-300dd, 1e-150dd },
	{ 1e-396dd, 1e-198dd },
	{ 1e368dd, 1e184dd },
	{ 9999999800000001e0dd, 99999999e0dd },
	{ 9999999800000001e-16dd, 99999999e-8dd },
	{ 9999999800000001e100dd, 99999999e50dd },
	{ 1000000000000000e-15dd, 100000000e-8dd },
	{ 1000000000000000e-16dd, 3162277660168379e-16dd },
	// --- hand picked: extremes of the type, and the scaling thresholds around 1e-308 and 1e308 ---
	{ 9999999999999999e369dd, 3162277660168379e177dd },
	{ 1000000000000000e369dd, 100000000e184dd },
	{ 1e-398dd, 1e-199dd },
	{ 99e-398dd, 9949874371066200e-214dd },
	{ 9999999999999999e-398dd, 9999999999999999e-207dd },
	{ 1e-397dd, 3162277660168379e-214dd },
	{ 1000000000000000e-383dd, 100000000e-192dd },
	{ 1000000000000000e-323dd, 100000000e-162dd },
	{ 9999999999999999e-324dd, 9999999999999999e-170dd },
	{ 1000000000000000e-322dd, 3162277660168379e-169dd },
	{ 2225073858507201e-323dd, 1491668146240041e-169dd },
	{ 2225073858507202e-323dd, 1491668146240042e-169dd },
	{ 1797693134862315e293dd, 1340780792994259e139dd },
	{ 1797693134862316e293dd, 1340780792994260e139dd },
	{ 1797693134862317e293dd, 1340780792994260e139dd },
	{ 1000000000000000e293dd, 100000000e146dd },
	{ 9999999999999999e292dd, 9999999999999999e138dd },
	// --- found by breaking sqrtD: the root is just above halfway, so the result has to be corrected upwards ---
	{ 5977120241446546e24dd, 7731183765405235e4dd },
	{ 5977120241446546e-388dd, 7731183765405235e-202dd },
	// --- found by breaking sqrtD: the first approximation, from a double, is more than one unit off ---
	{ 9056915309271293e0dd, 9516782707024099e-8dd },
	{ 9087070650838879e-2dd, 9532612784981292e-9dd },
	{ 9121969480527749e28dd, 9550900209157119e6dd },
	{ 9194815020210579e10dd, 9588959808139035e-3dd },
	{ 9254523913909436e-28dd, 9620043614199177e-22dd },
	{ 9270046954933520e-28dd, 9628108305858176e-22dd },
	{ 9302847591661068e-14dd, 9645127055493395e-15dd },
	{ 9325618644178982e54dd, 9656924274415215e19dd },
	{ 9400713932988418e42dd, 9695727890668352e13dd },
	{ 9403426281425705e-8dd, 9697126523576819e-12dd },
	{ 9403860324452449e-28dd, 9697350320810551e-22dd },
	{ 9461830131819055e34dd, 9727193907710001e9dd },
	{ 9468417650115040e-40dd, 9730579453514081e-28dd },
	{ 9539296219651966e10dd, 9766932076989154e-3dd },
	{ 9557909440241933e34dd, 9776456126962332e9dd },
	{ 9564567857898385e-22dd, 9779860867056538e-19dd },
	{ 9569913499111398e34dd, 9782593469582286e9dd },
	{ 9615086643201911e-22dd, 9805654819134677e-19dd },
	{ 9687275479749790e34dd, 9842395785452742e9dd },
	{ 9694013687260682e-40dd, 9845818242919520e-28dd },
	{ 9702115542791928e-52dd, 9849931747373648e-34dd },
	{ 9797578558095061e4dd, 9898271848204140e-6dd },
	{ 9798271986587847e4dd, 9898622119561817e-6dd },
	{ 9831342426259107e60dd, 9915312615474666e22dd },
	{ 9881578682503758e22dd, 9940613000466198e3dd },
	{ 9895603842694403e40dd, 9947664973597775e12dd },
	{ 9913572138961981e40dd, 9956692291600650e12dd },
	{ 9940747510612445e-32dd, 9970329739087090e-24dd },
	{ 9971090245452069e56dd, 9985534660423581e20dd },
	{ 9975723776827339e-46dd, 9987854512770668e-31dd },
	// --- generated: the hardest cases, the root is as close as possible to halfway between two numbers ---
	{ 1000000000000001e-397dd, 1000000000000000e-206dd },
	{ 1000000000000001e-349dd, 1000000000000000e-182dd },
	{ 1000000000000001e-329dd, 1000000000000000e-172dd },
	{ 1000000000000001e-325dd, 1000000000000000e-170dd },
	{ 1000000000000001e-15dd, 1000000000000000e-15dd },
	{ 1000000000000001e-1dd, 1000000000000000e-8dd },
	{ 1000000000000001e59dd, 1000000000000000e22dd },
	{ 1000000000000001e177dd, 1000000000000000e81dd },
	{ 1000000000000001e297dd, 1000000000000000e141dd },
	{ 1000000000000001e301dd, 1000000000000000e143dd },
	{ 1000000000000001e369dd, 1000000000000000e177dd },
	{ 1587393903173505e-397dd, 1259918212890624e-206dd },
	{ 1587393903173505e-343dd, 1259918212890624e-179dd },
	{ 1587393903173505e-263dd, 1259918212890624e-139dd },
	{ 1587393903173505e-199dd, 1259918212890624e-107dd },
	{ 1587393903173505e-159dd, 1259918212890624e-87dd },
	{ 1587393903173505e-157dd, 1259918212890624e-86dd },
	{ 1587393903173505e-127dd, 1259918212890624e-71dd },
	{ 1587393903173505e-15dd, 1259918212890624e-15dd },
	{ 1587393903173505e-1dd, 1259918212890624e-8dd },
	{ 1587393903173505e369dd, 1259918212890624e177dd },
	{ 3027884625829758e-397dd, 1740081787109375e-206dd },
	{ 3027884625829758e-289dd, 1740081787109375e-152dd },
	{ 3027884625829758e-175dd, 1740081787109375e-95dd },
	{ 3027884625829758e-15dd, 1740081787109375e-15dd },
	{ 3027884625829758e-1dd, 1740081787109375e-8dd },
	{ 3027884625829758e117dd, 1740081787109375e51dd },
	{ 3027884625829758e137dd, 1740081787109375e61dd },
	{ 3027884625829758e233dd, 1740081787109375e109dd },
	{ 3027884625829758e261dd, 1740081787109375e123dd },
	{ 3027884625829758e275dd, 1740081787109375e130dd },
	{ 3027884625829758e369dd, 1740081787109375e177dd },
	{ 3999999999999998e-397dd, 1999999999999999e-206dd },
	{ 3999999999999998e-379dd, 1999999999999999e-197dd },
	{ 3999999999999998e-245dd, 1999999999999999e-130dd },
	{ 3999999999999998e-15dd, 1999999999999999e-15dd },
	{ 3999999999999998e-1dd, 1999999999999999e-8dd },
	{ 3999999999999998e3dd, 1999999999999999e-6dd },
	{ 3999999999999998e47dd, 1999999999999999e16dd },
	{ 3999999999999998e123dd, 1999999999999999e54dd },
	{ 3999999999999998e125dd, 1999999999999999e55dd },
	{ 3999999999999998e243dd, 1999999999999999e114dd },
	{ 3999999999999998e369dd, 1999999999999999e177dd },
	{ 4000000000000002e-397dd, 2000000000000000e-206dd },
	{ 4000000000000002e-323dd, 2000000000000000e-169dd },
	{ 4000000000000002e-217dd, 2000000000000000e-116dd },
	{ 4000000000000002e-207dd, 2000000000000000e-111dd },
	{ 4000000000000002e-117dd, 2000000000000000e-66dd },
	{ 4000000000000002e-15dd, 2000000000000000e-15dd },
	{ 4000000000000002e-1dd, 2000000000000000e-8dd },
	{ 4000000000000002e43dd, 2000000000000000e14dd },
	{ 4000000000000002e285dd, 2000000000000000e135dd },
	{ 4000000000000002e369dd, 2000000000000000e177dd },
	{ 5107230328954754e-397dd, 2259918212890624e-206dd },
	{ 5107230328954754e-247dd, 2259918212890624e-131dd },
	{ 5107230328954754e-15dd, 2259918212890624e-15dd },
	{ 5107230328954754e-1dd, 2259918212890624e-8dd },
	{ 5107230328954754e19dd, 2259918212890624e2dd },
	{ 5107230328954754e139dd, 2259918212890624e62dd },
	{ 5107230328954754e143dd, 2259918212890624e64dd },
	{ 5107230328954754e197dd, 2259918212890624e91dd },
	{ 5107230328954754e287dd, 2259918212890624e136dd },
	{ 5107230328954754e369dd, 2259918212890624e177dd },
	{ 7508048200048509e-397dd, 2740081787109375e-206dd },
	{ 7508048200048509e-165dd, 2740081787109375e-90dd },
	{ 7508048200048509e-159dd, 2740081787109375e-87dd },
	{ 7508048200048509e-15dd, 2740081787109375e-15dd },
	{ 7508048200048509e-1dd, 2740081787109375e-8dd },
	{ 7508048200048509e183dd, 2740081787109375e84dd },
	{ 7508048200048509e191dd, 2740081787109375e88dd },
	{ 7508048200048509e313dd, 2740081787109375e149dd },
	{ 7508048200048509e351dd, 2740081787109375e168dd },
	{ 7508048200048509e369dd, 2740081787109375e177dd },
	{ 8999999999999997e-397dd, 2999999999999999e-206dd },
	{ 8999999999999997e-361dd, 2999999999999999e-188dd },
	{ 8999999999999997e-325dd, 2999999999999999e-170dd },
	{ 8999999999999997e-229dd, 2999999999999999e-122dd },
	{ 8999999999999997e-81dd, 2999999999999999e-48dd },
	{ 8999999999999997e-15dd, 2999999999999999e-15dd },
	{ 8999999999999997e-1dd, 2999999999999999e-8dd },
	{ 8999999999999997e259dd, 2999999999999999e122dd },
	{ 8999999999999997e277dd, 2999999999999999e131dd },
	{ 8999999999999997e337dd, 2999999999999999e161dd },
	{ 8999999999999997e369dd, 2999999999999999e177dd },
	{ 9000000000000003e-397dd, 3000000000000000e-206dd },
	{ 9000000000000003e-245dd, 3000000000000000e-130dd },
	{ 9000000000000003e-171dd, 3000000000000000e-93dd },
	{ 9000000000000003e-77dd, 3000000000000000e-46dd },
	{ 9000000000000003e-15dd, 3000000000000000e-15dd },
	{ 9000000000000003e-1dd, 3000000000000000e-8dd },
	{ 9000000000000003e215dd, 3000000000000000e100dd },
	{ 9000000000000003e247dd, 3000000000000000e116dd },
	{ 9000000000000003e277dd, 3000000000000000e131dd },
	{ 9000000000000003e343dd, 3000000000000000e164dd },
	{ 9000000000000003e369dd, 3000000000000000e177dd },
	{ 1398821177426726e-398dd, 3740081787109375e-207dd },
	{ 1398821177426726e-316dd, 3740081787109375e-166dd },
	{ 1398821177426726e-294dd, 3740081787109375e-155dd },
	{ 1398821177426726e-252dd, 3740081787109375e-134dd },
	{ 1398821177426726e-96dd, 3740081787109375e-56dd },
	{ 1398821177426726e-14dd, 3740081787109375e-15dd },
	{ 1398821177426726e0dd, 3740081787109375e-8dd },
	{ 1398821177426726e50dd, 3740081787109375e17dd },
	{ 1398821177426726e110dd, 3740081787109375e47dd },
	{ 1398821177426726e368dd, 3740081787109375e176dd },
	{ 3918657603207975e-398dd, 6259918212890624e-207dd },
	{ 3918657603207975e-218dd, 6259918212890624e-117dd },
	{ 3918657603207975e-130dd, 6259918212890624e-73dd },
	{ 3918657603207975e-116dd, 6259918212890624e-66dd },
	{ 3918657603207975e-110dd, 6259918212890624e-63dd },
	{ 3918657603207975e-16dd, 6259918212890624e-16dd },
	{ 3918657603207975e-14dd, 6259918212890624e-15dd },
	{ 3918657603207975e0dd, 6259918212890624e-8dd },
	{ 3918657603207975e250dd, 6259918212890624e117dd },
	{ 3918657603207975e330dd, 6259918212890624e157dd },
	{ 3918657603207975e368dd, 6259918212890624e176dd },
	{ 9999999999999999e-398dd, 9999999999999999e-207dd },
	{ 9999999999999999e-82dd, 9999999999999999e-49dd },
	{ 9999999999999999e-14dd, 9999999999999999e-15dd },
	{ 9999999999999999e-4dd, 9999999999999999e-10dd },
	{ 9999999999999999e0dd, 9999999999999999e-8dd },
	{ 9999999999999999e30dd, 9999999999999999e7dd },
	{ 9999999999999999e156dd, 9999999999999999e70dd },
	{ 9999999999999999e240dd, 9999999999999999e112dd },
	{ 9999999999999999e316dd, 9999999999999999e150dd },
	{ 9999999999999999e358dd, 9999999999999999e171dd },
	{ 9999999999999999e368dd, 9999999999999999e176dd },
	// --- generated: roots close to a power of ten, where the numbers below are closer together ---
	{ 9999999999999929e-18dd, 9999999999999964e-17dd },
	{ 9999999999999946e-28dd, 9999999999999973e-22dd },
	{ 9999999999999993e-6dd, 9999999999999996e-11dd },
	{ 1000000000000008e-33dd, 1000000000000004e-24dd },
	{ 1000000000000068e13dd, 1000000000000034e-1dd },
	{ 9999999999999984e-32dd, 9999999999999992e-24dd },
	{ 1000000000000087e19dd, 1000000000000043e2dd },
	{ 9999999999999971e-26dd, 9999999999999985e-21dd },
	{ 1000000000000063e33dd, 1000000000000031e9dd },
	{ 1000000000000106e-27dd, 1000000000000053e-21dd },
	{ 1000000000000032e-27dd, 1000000000000016e-21dd },
	{ 1000000000000093e-31dd, 1000000000000046e-23dd },
	{ 9999999999999947e-32dd, 9999999999999973e-24dd },
	{ 9999999999999957e40dd, 9999999999999978e12dd },
	{ 1000000000000023e7dd, 1000000000000011e-4dd },
	{ 1000000000000053e-41dd, 1000000000000026e-28dd },
	{ 1000000000000032e23dd, 1000000000000016e4dd },
	{ 1000000000000057e13dd, 1000000000000028e-1dd },
	{ 1000000000000112e-25dd, 1000000000000056e-20dd },
	{ 1000000000000009e-33dd, 1000000000000004e-24dd },
	{ 9999999999999913e10dd, 9999999999999956e-3dd },
	{ 1000000000000033e-31dd, 1000000000000016e-23dd },
	{ 1000000000000063e-11dd, 1000000000000031e-13dd },
	{ 1000000000000090e-41dd, 1000000000000045e-28dd },
	{ 9999999999999981e36dd, 9999999999999990e10dd },
	{ 1000000000000021e1dd, 1000000000000010e-7dd },
	{ 9999999999999914e28dd, 9999999999999957e6dd },
	{ 1000000000000071e35dd, 1000000000000035e10dd },
	{ 1000000000000061e1dd, 1000000000000030e-7dd },
	{ 1000000000000108e25dd, 1000000000000054e5dd },
	{ 1000000000000022e-21dd, 1000000000000011e-18dd },
	{ 1000000000000098e-21dd, 1000000000000049e-18dd },
	{ 9999999999999949e34dd, 9999999999999974e9dd },
	{ 1000000000000058e3dd, 1000000000000029e-6dd },
	{ 9999999999999956e-2dd, 9999999999999978e-9dd },
	{ 1000000000000040e35dd, 1000000000000020e10dd },
	{ 1000000000000071e-19dd, 1000000000000035e-17dd },
	{ 1000000000000117e-37dd, 1000000000000058e-26dd },
	{ 9999999999999988e-16dd, 9999999999999994e-16dd },
	{ 1000000000000059e21dd, 1000000000000029e3dd },
	{ 9999999999999954e40dd, 9999999999999977e12dd },
	{ 9999999999999952e-36dd, 9999999999999976e-26dd },
	{ 1000000000000022e19dd, 1000000000000011e2dd },
	{ 9999999999999993e10dd, 9999999999999996e-3dd },
	{ 1000000000000100e-5dd, 1000000000000050e-10dd },
	{ 1000000000000104e29dd, 1000000000000052e7dd },
	{ 9999999999999892e-38dd, 9999999999999946e-27dd },
	{ 1000000000000102e-21dd, 1000000000000051e-18dd },
	{ 1000000000000104e-1dd, 1000000000000052e-8dd },
	{ 9999999999999953e-30dd, 9999999999999976e-23dd },
	{ 1000000000000051e-41dd, 1000000000000025e-28dd },
	{ 1000000000000088e-7dd, 1000000000000044e-11dd },
	{ 1000000000000062e-17dd, 1000000000000031e-16dd },
	{ 1000000000000030e-21dd, 1000000000000015e-18dd },
	{ 9999999999999895e34dd, 9999999999999947e9dd },
	{ 9999999999999912e-34dd, 9999999999999956e-25dd },
	{ 9999999999999924e28dd, 9999999999999962e6dd },
	{ 1000000000000074e-5dd, 1000000000000037e-10dd },
	{ 9999999999999934e0dd, 9999999999999967e-8dd },
	{ 1000000000000100e-39dd, 1000000000000050e-27dd },
	{ 1000000000000092e23dd, 1000000000000046e4dd },
	{ 1000000000000104e-11dd, 1000000000000052e-13dd },
	{ 1000000000000022e33dd, 1000000000000011e9dd },
	{ 1000000000000108e-41dd, 1000000000000054e-28dd },
	{ 9999999999999917e26dd, 9999999999999958e5dd },
	{ 1000000000000024e-17dd, 1000000000000012e-16dd },
	{ 1000000000000099e1dd, 1000000000000049e-7dd },
	{ 1000000000000074e1dd, 1000000000000037e-7dd },
	{ 1000000000000022e-29dd, 1000000000000011e-22dd },
	{ 9999999999999977e-14dd, 9999999999999988e-15dd },
	{ 1000000000000012e-7dd, 1000000000000006e-11dd },
	{ 9999999999999910e14dd, 9999999999999955e-1dd },
	{ 9999999999999946e-12dd, 9999999999999973e-14dd },
	{ 1000000000000060e33dd, 1000000000000030e9dd },
	{ 1000000000000061e-1dd, 1000000000000030e-8dd },
	{ 1000000000000115e-25dd, 1000000000000057e-20dd },
	{ 1000000000000001e-27dd, 1000000000000000e-21dd },
	{ 9999999999999982e12dd, 9999999999999991e-2dd },
	{ 9999999999999900e28dd, 9999999999999950e6dd },
	{ 9999999999999998e-34dd, 9999999999999999e-25dd },
	{ 1000000000000116e3dd, 1000000000000058e-6dd },
	{ 9999999999999887e-36dd, 9999999999999943e-26dd },
	{ 9999999999999964e26dd, 9999999999999982e5dd },
	{ 9999999999999962e40dd, 9999999999999981e12dd },
	{ 9999999999999964e-32dd, 9999999999999982e-24dd },
	{ 1000000000000107e3dd, 1000000000000053e-6dd },
	{ 1000000000000038e-13dd, 1000000000000019e-14dd },
	{ 9999999999999888e32dd, 9999999999999944e8dd },
	{ 1000000000000112e37dd, 1000000000000056e11dd },
	{ 1000000000000016e-33dd, 1000000000000008e-24dd },
	{ 9999999999999974e-2dd, 9999999999999987e-9dd },
	{ 9999999999999930e24dd, 9999999999999965e4dd },
	{ 9999999999999892e24dd, 9999999999999946e4dd },
	{ 1000000000000095e-19dd, 1000000000000047e-17dd },
	{ 1000000000000064e-19dd, 1000000000000032e-17dd },
	{ 9999999999999906e-28dd, 9999999999999953e-22dd },
	{ 9999999999999967e-22dd, 9999999999999983e-19dd },
	{ 9999999999999988e10dd, 9999999999999994e-3dd },
	{ 1000000000000097e-19dd, 1000000000000048e-17dd },
	{ 1000000000000016e25dd, 1000000000000008e5dd },
	// --- generated: random 16 digit arguments over the whole range ---
	{ 4276996625978287e129dd, 2068090091359244e57dd },
	{ 9126944480658468e6dd, 9553504320749778e-5dd },
	{ 2129117946747702e-273dd, 1459149734176620e-144dd },
	{ 2883581449338282e103dd, 1698111141633045e44dd },
	{ 6068622579755263e127dd, 2463457444275274e56dd },
	{ 1850829789626984e11dd, 1360452053409816e-2dd },
	{ 3712850633857359e313dd, 1926875874014037e149dd },
	{ 6345432668842637e69dd, 2519014225613392e27dd },
	{ 9280156036201327e18dd, 9633356650825987e1dd },
	{ 9857013788586282e-354dd, 9928249487490875e-185dd },
	{ 6921056249372698e-362dd, 8319288580986176e-189dd },
	{ 2328835784040584e-201dd, 1526052352981569e-108dd },
	{ 2798251088937488e-370dd, 5289849798375648e-193dd },
	{ 5599764296864631e-156dd, 7483157286109006e-86dd },
	{ 7701326133165539e93dd, 2775126327424670e39dd },
	{ 3228624235493069e101dd, 1796837286871872e43dd },
	{ 7664222087799101e2dd, 8754554293508666e-7dd },
	{ 3749634012617936e-311dd, 1936397173262225e-163dd },
	{ 3691161469013925e-379dd, 1921239565752779e-197dd },
	{ 2282507924532351e-398dd, 4777559967737036e-207dd },
	{ 7718207845170649e-256dd, 8785333144036513e-136dd },
	{ 2385216272224585e-318dd, 4883867598762875e-167dd },
	{ 3584382223459702e-107dd, 1893246477207789e-61dd },
	{ 7274458431414663e341dd, 2697120396166004e163dd },
	{ 3730511385280313e152dd, 6107791241750419e68dd },
	{ 2819299365669906e-181dd, 1679076938579619e-98dd },
	{ 9862673533286690e113dd, 3140489377992973e49dd },
	{ 7610925295239255e-398dd, 8724061723325469e-207dd },
	{ 2129702482365075e-382dd, 4614869968227789e-199dd },
	{ 9026972685113957e17dd, 3004492084381977e1dd },
	{ 5677172210017415e-173dd, 2382681726546249e-94dd },
	{ 7704307076524976e-335dd, 2775663357924548e-175dd },
	{ 8725377162306075e232dd, 9340972734306677e108dd },
	{ 6903206438145080e124dd, 8308553687703462e54dd },
	{ 1193823938237761e-282dd, 3455175738276942e-149dd },
	{ 9367895762990910e44dd, 9678789058033505e14dd },
	{ 7112776725731283e20dd, 8433727957274460e2dd },
	{ 1666040907747636e299dd, 1290752070595913e142dd },
	{ 3058115630918493e-273dd, 1748746874455675e-144dd },
	{ 8481766439761809e-248dd, 9209650612136059e-132dd },
	{ 6582777437935664e-357dd, 2565692389577454e-186dd },
	{ 8139204307346997e209dd, 2852929075064257e97dd },
	{ 2180516258767967e-33dd, 1476657122953046e-24dd },
	{ 1534583960494449e169dd, 1238783258078042e77dd },
	{ 6269762214711710e-50dd, 7918183007932887e-33dd },
	{ 5061516523576606e340dd, 7114433585027417e162dd },
	{ 4001886665034830e137dd, 2000471610654555e61dd },
	{ 1065034796988375e105dd, 1032005231085761e45dd },
	{ 1123326076733460e-59dd, 1059870783036055e-37dd },
	{ 3041522919768514e360dd, 5515000380569809e172dd },
	{ 6789780262381777e239dd, 2605720680038783e112dd },
	{ 3208741357892262e-368dd, 5664575322027470e-192dd },
	{ 8255844137135112e275dd, 2873298476861586e130dd },
	{ 3277281601546995e-140dd, 5724754668583620e-78dd },
	{ 6489598184086284e-72dd, 8055804233027441e-44dd },
	{ 6644683149389990e170dd, 8151492593010184e77dd },
	{ 2664992483872204e-261dd, 1632480469675581e-138dd },
	{ 1903727533223125e-93dd, 1379756331104563e-54dd },
	{ 3451872834058472e37dd, 1857921643681044e11dd },
	{ 3980501367145864e99dd, 1995119386689895e42dd },
	{ 1870484771107590e-203dd, 1367656671503338e-109dd },
	{ 8296465462408648e246dd, 9108493543066629e115dd },
	{ 1351902104196820e-90dd, 3676822139017361e-53dd },
	{ 6742589527127936e323dd, 2596649673546267e154dd },
	{ 4025129894486337e156dd, 6344391140595240e70dd },
	{ 8274146077980967e354dd, 9096233329230823e169dd },
	{ 7231562649166180e10dd, 8503859505639883e-3dd },
	{ 2857966271353619e-226dd, 5345995016228147e-121dd },
	{ 3920299365247197e-339dd, 1979974587020550e-177dd },
	{ 9925696333531147e324dd, 9962778896237308e154dd },
	{ 5870908310056631e-138dd, 7662185269266615e-77dd },
	{ 6382556095062319e-327dd, 2526372121256550e-171dd },
	{ 7179809962927886e267dd, 2679516740557499e126dd },
	{ 7304566569434351e-67dd, 2702696166688803e-41dd },
	{ 4031702689302948e-245dd, 2007910030181369e-130dd },
	{ 3383266338130327e-248dd, 5816585199350498e-132dd },
	{ 1886424207216246e38dd, 4343298524412346e11dd },
	{ 2790779811610743e-116dd, 5282783178979375e-66dd },
	{ 1198816103062227e76dd, 3462392385421137e30dd },
	{ 4863829412054980e-375dd, 2205409125775755e-195dd },
	{ 8126235050106573e64dd, 9014563245164223e24dd },
	{ 5220216991353539e97dd, 2284779418533338e41dd },
	{ 9310076642584711e-85dd, 3051241819748922e-50dd },
	{ 3822986964956818e-292dd, 6183030781871313e-154dd },
	{ 9217986830794142e257dd, 3036113771055713e121dd },
	{ 9228572708814715e-24dd, 9606546054027282e-20dd },
	{ 9449977175790126e69dd, 3074081517427624e27dd },
	{ 3603131831193363e-246dd, 6002609291960758e-131dd },
	{ 9826123762168398e-384dd, 9912680647619189e-200dd },
	{ 6014150116919820e360dd, 7755095174735008e172dd },
	{ 3250841291668430e-182dd, 5701614939355717e-99dd },
	{ 3688601908785557e-141dd, 1920573328145936e-78dd },
	{ 7765606399926076e-19dd, 2786683763889630e-17dd },
	{ 5452249310606581e233dd, 2335005205691538e109dd },
	{ 9692655446474691e58dd, 9845128463597969e21dd },
	{ 6844342587155267e-387dd, 2616169449243544e-201dd },
	{ 9866192692964702e-54dd, 9932871031562175e-35dd },
	{ 9758865467229628e-282dd, 9878697012880610e-149dd },
	{ 8150238827081258e-100dd, 9027867315751411e-58dd },
	{ 1063358902234350e236dd, 3260918432335206e110dd },
	// --- generated: arguments with fewer digits ---
	{ 321320793361e-20dd, 5668516502234072e-20dd },
	{ 7740e-31dd, 2782085548648711e-29dd },
	{ 89212e-60dd, 2986837792716571e-43dd },
	{ 1e-46dd, 1e-23dd },
	{ 1906867207e-39dd, 1380893626243528e-30dd },
	{ 793e-19dd, 8905054744357274e-24dd },
	{ 323e-25dd, 5683308895353129e-27dd },
	{ 3921057e20dd, 1980165902140525e-2dd },
	{ 819928e7dd, 2863438492442260e-9dd },
	{ 371e3dd, 6090976933136424e-13dd },
	{ 37551285556940e-35dd, 1937815408054648e-26dd },
	{ 661438871837e5dd, 2571845391614745e-7dd },
	{ 401301341e1dd, 6334834970226138e-11dd },
	{ 15e26dd, 3872983346207417e-2dd },
	{ 305634852050e-19dd, 1748241550959134e-19dd },
	{ 43601017698e-33dd, 6603106670196991e-27dd },
	{ 7255334800798e15dd, 8517825309783008e-2dd },
	{ 12278324291e-38dd, 1108076003304827e-29dd },
	{ 965855205375e5dd, 3107821110319897e-7dd },
	{ 541307e-55dd, 2326600524370267e-40dd },
	{ 156415e-20dd, 3954933627761659e-23dd },
	{ 55130178e8dd, 7424969898928884e-8dd },
	{ 485129625443e-44dd, 6965124732860137e-32dd },
	{ 582912331e-25dd, 7634869553568024e-24dd },
	{ 46e22dd, 6782329983125268e-4dd },
	{ 724809317041343e-28dd, 2692228290916918e-22dd },
	{ 4124652031e27dd, 2030923935306293e3dd },
	{ 6589979859e-46dd, 8117869091701344e-34dd },
	{ 96521e1dd, 9824510165906492e-13dd },
	{ 195525e-44dd, 4421820891895103e-35dd },
	{ 843175366395246e-26dd, 2903748209461774e-21dd },
	{ 42810048e22dd, 6542938789259762e-1dd },
	{ 56e-12dd, 7483314773547883e-21dd },
	{ 48373169704e-36dd, 2199390136014982e-28dd },
	{ 31411460029434e30dd, 5604592762140172e6dd },
	{ 2410960954538e18dd, 1552726941396329e0dd },
	{ 944911228e-21dd, 9720654442988908e-22dd },
	{ 849909334429833e8dd, 2915320453106027e-4dd },
	{ 4e-25dd, 6324555320336759e-28dd },
	{ 247657566e-32dd, 1573713970199159e-27dd },
	{ 215054679006895e-56dd, 1466474271874195e-36dd },
	{ 9e-23dd, 9486832980505138e-27dd },
	{ 50324e22dd, 2243301138946798e-2dd },
	{ 77953353077883e-32dd, 8829119609444817e-25dd },
	{ 4000214617e-12dd, 6324724987697094e-17dd },
	{ 191541131962e30dd, 4376541236661663e5dd },
	{ 5757962129710e-38dd, 2399575406131260e-28dd },
	{ 495471239e-18dd, 2225918325096408e-20dd },
	{ 48e13dd, 2190890230020664e-8dd },
	{ 47072e0dd, 2169608259571299e-13dd },
	{ 975e-15dd, 9874208829065750e-22dd },
	{ 30053460214581e9dd, 1733593384118116e-4dd },
	{ 711265224970013e22dd, 2666955614497574e3dd },
	{ 620147271052e-37dd, 2490275629427393e-28dd },
	{ 36938110354e15dd, 6077673103581666e-3dd },
	{ 775618448e-10dd, 2784992725304682e-16dd },
	{ 4397075305e-11dd, 2096920433635955e-16dd },
	{ 58925e5dd, 7676262111210117e-11dd },
	{ 6186004923248e7dd, 7865115970694901e-6dd },
	{ 74719e6dd, 2733477638467160e-10dd },
	// --- generated: around 1e-308 and 1e308, and the subnormal range ---
	{ 1754410616135261e-329dd, 1324541662664962e-172dd },
	{ 6021736321050743e-316dd, 7759984742930068e-166dd },
	{ 8702085855800111e-322dd, 9328497122152159e-169dd },
	{ 2128615129892420e-308dd, 4613691721270961e-162dd },
	{ 5690350791128846e-324dd, 7543441383830623e-170dd },
	{ 2969492806068064e-315dd, 1723221635793859e-165dd },
	{ 8638342678132170e-313dd, 2939105761644547e-164dd },
	{ 6113981508226408e-307dd, 2472646660610126e-161dd },
	{ 1480017992956412e-335dd, 1216559901096700e-175dd },
	{ 5492535752149909e-326dd, 7411164383651134e-171dd },
	{ 4397848167909024e-327dd, 2097104710764111e-171dd },
	{ 1739031301198141e-332dd, 4170169422455329e-174dd },
	{ 6354709699020395e-318dd, 7971643305505079e-167dd },
	{ 7708098056047699e-313dd, 2776346170067360e-164dd },
	{ 2973343635533252e-314dd, 5452837459097100e-165dd },
	{ 8297195604528096e-333dd, 2880485307118940e-174dd },
	{ 6343440187551181e-313dd, 2518618706265635e-164dd },
	{ 8742654705468402e-338dd, 9350216417531950e-177dd },
	{ 1104808324485337e-328dd, 3323865708005269e-172dd },
	{ 7335644322343253e-326dd, 8564837606366657e-171dd },
	{ 2730982496498356e-306dd, 5225880305267579e-161dd },
	{ 6951765905839707e-316dd, 8337725052938425e-166dd },
	{ 2974080292400114e-325dd, 1724552200543699e-170dd },
	{ 4766683799901746e-301dd, 2183273642927461e-158dd },
	{ 4402757543348314e-329dd, 2098274896992364e-172dd },
	{ 5854457906796633e-301dd, 2419598707801902e-158dd },
	{ 3645127612942691e-316dd, 6037489223959485e-166dd },
	{ 3612147909302135e-328dd, 6010114732101322e-172dd },
	{ 3622925397434992e-327dd, 1903398381168533e-171dd },
	{ 8428994723886941e-304dd, 9180955682219004e-160dd },
	{ 9415331659935124e-340dd, 9703263193346414e-178dd },
	{ 4109328649026975e-300dd, 6410404549657514e-158dd },
	{ 4505264589467402e-320dd, 6712126778799252e-168dd },
	{ 1944683992146722e-304dd, 4409857131638985e-160dd },
	{ 4656584411824070e-321dd, 2157912049140110e-168dd },
	{ 1427899783935968e-338dd, 3778756123297676e-177dd },
	{ 8458742627549062e-308dd, 9197142288531292e-162dd },
	{ 7767851023497689e-319dd, 2787086475783930e-167dd },
	{ 6443879940742982e-319dd, 2538479848401988e-167dd },
	{ 3118684460708826e-323dd, 1765979745271396e-169dd },
	{ 1345221810575017e297dd, 1159836975861270e141dd },
	{ 8234373499826071e303dd, 2869559809417826e144dd },
	{ 6951201660587622e299dd, 2636513163363237e142dd },
	{ 4090814876437842e305dd, 2022576296814991e145dd },
	{ 4978305800143042e289dd, 2231211733597473e137dd },
	{ 4132110357602196e289dd, 2032759296523372e137dd },
	{ 1922886913514719e308dd, 4385073446950141e146dd },
	{ 4077879304577691e303dd, 2019375969099784e144dd },
	{ 4285635283346017e305dd, 2070177597054421e145dd },
	{ 7421922761512875e300dd, 8615058189886401e142dd },
	{ 6185565400493773e298dd, 7864836552970299e141dd },
	{ 8919900629404288e294dd, 9444522555113248e139dd },
	{ 6889535922804832e299dd, 2624792548527375e142dd },
	{ 1320904076531485e307dd, 1149305910770272e146dd },
	{ 5384597726361122e290dd, 7337981824971442e137dd },
	{ 6151835698786085e310dd, 7843363882152915e147dd },
	{ 1529888096118367e305dd, 1236886452395032e145dd },
	{ 5181594093024241e295dd, 2276311510541613e140dd },
	{ 8800892024777668e306dd, 9381306958402794e145dd },
	{ 4810193880959930e309dd, 2193215420554928e147dd },
	{ 1305721825207974e287dd, 1142681856514741e136dd },
	{ 3930569505809482e300dd, 6269425416901841e142dd },
	{ 6214646579046234e302dd, 7883302974671362e143dd },
	{ 5922321778881865e304dd, 7695662270969189e144dd },
	{ 6637010671442045e291dd, 2576239637813619e138dd },
	{ 2927154151553670e302dd, 5410318060478210e143dd },
	{ 1247689468247959e291dd, 1117000209600678e138dd },
	{ 6576616144465087e303dd, 2564491400739158e144dd },
	{ 7653951027558925e290dd, 8748686202830071e137dd },
	{ 6795567285332566e290dd, 8243523085024125e137dd },
	{ 2455965922795688e308dd, 4955770296125203e146dd },
	{ 3082728485178432e298dd, 5552232420548002e141dd },
	{ 7767353839985775e291dd, 2786997280225758e138dd },
	{ 7859243612712494e304dd, 8865237511038547e144dd },
	{ 9846828445293023e303dd, 3137965653937758e144dd },
	{ 2777767460723368e300dd, 5270452979321007e142dd },
	{ 5616384610489884e290dd, 7494254206050048e137dd },
	{ 4751697392719162e300dd, 6893255684159091e142dd },
	{ 9613627690411250e298dd, 9804910856510247e141dd },
	{ 4117764226519225e303dd, 2029227495013614e144dd },
	{ 75e-392dd, 8660254037844386e-211dd },
	{ 10834821e-398dd, 3291628928053708e-211dd },
	{ 6e-391dd, 7745966692414834e-211dd },
	{ 2422e-390dd, 4921381919745713e-209dd },
	{ 9872169106892e-388dd, 3142000812681626e-203dd },
	{ 7737693e-384dd, 2781670900735743e-204dd },
	{ 1559852447433189e-390dd, 3949496736842796e-203dd },
	{ 9530577904195522e-395dd, 3087163407433355e-205dd },
	{ 512336987354e-394dd, 7157771911384156e-207dd },
	{ 1e-395dd, 3162277660168379e-213dd },
	{ 693e-387dd, 8324662155306965e-208dd },
	{ 5590171800692e-382dd, 2364354415203440e-200dd },
	{ 9967028381104e-389dd, 9983500579007345e-204dd },
	{ 88e-398dd, 9380831519646859e-214dd },
	{ 1439e-382dd, 3793415347678132e-205dd },
	{ 5128021055e-396dd, 7161020217119904e-209dd },
	{ 43225e-386dd, 2079062288629179e-206dd },
	{ 48322163e-382dd, 6951414460381427e-203dd },
	{ 8451151399797e-384dd, 2907086410789504e-201dd },
	{ 40660544378335e-394dd, 6376562112795185e-206dd },
	{ 202e-386dd, 1421267040355190e-207dd },
	{ 133e-386dd, 1153256259467080e-207dd },
	{ 4849e-384dd, 6963476143421474e-206dd },
	{ 375e-387dd, 6123724356957945e-208dd },
	{ 671163157620146e-387dd, 8192454806833822e-202dd },
	{ 372e-396dd, 1928730152198591e-212dd },
	{ 3966406192494522e-389dd, 1991583840187132e-202dd },
	{ 9e-385dd, 9486832980505138e-208dd },
	{ 9462e-388dd, 9727281223445737e-208dd },
	{ 80329e-388dd, 2834237110758378e-207dd },
	};

	start_section ("sqrtD: correct rounding");

	for (int i = 0; i < (int)G_N_ELEMENTS (vec); i++) {
		_Decimal64 x = vec[i].x;
		_Decimal64 want = vec[i].ref;
		_Decimal64 got = sqrtD (x);

		test_true (decimal_eq (got, want),
			   "vector %d: sqrtD (%.16Dg) = %.16Dg, expected %.16Dg (%.1Dg ulp off)",
			   i, x, got, want, ulp_err (got, want));
	}

	end_section ();
}

// IEEE 754-2008, 5.4.1: if the result of squareRoot is exact, its quantum
// exponent is the one closest to the preferred exponent floor(Q(x)/2); if it
// is inexact it has full precision.  Zeros have preferred exponent
// floor(Q(x)/2) too, whether canonical or not.
static void
test_sqrt_quantum (void)
{
	static const struct { _Decimal64 x, want; } exact[] = {
		{ 4.dd, 2.dd },
		{ 2.25dd, 1.5dd },
		{ 1e300dd, 1e150dd },
		{ 1e-300dd, 1e-150dd },
		{ 1e-396dd, 1e-198dd },
		// 1e384dd is 1000000000000000e369, which has preferred exponent 184
		{ 1e384dd, 100000000e184dd },
		// Odd exponents: floor, also for negative exponents
		{ 10e1dd, 10.dd },
		{ 10e-3dd, 10e-2dd },
		// A bare 16-digit coefficient: exponent -15 has preferred
		// exponent floor(-15 / 2) = -8
		{ 4000000000000000e-15dd, 200000000e-8dd },
		// Zeros in the coefficient are kept: 1.00 -> 1.0
		{ 100e-2dd, 10e-1dd },
		{ 1234321e0dd, 1111.dd },
	};
	static const int qs[] = { -398, -397, -300, -3, -2, -1, 0, 1, 2, 3, 100, 367, 368, 369 };

	start_section ("sqrtD: quantum exponent");

	for (unsigned i = 0; i < G_N_ELEMENTS (exact); i++) {
		_Decimal64 x = exact[i].x;
		_Decimal64 got = sqrtD (x);
		test_true (same_rep (got, exact[i].want),
			   "sqrtD (%.16De): got %.16De, expected %.16De (same exponent: %d)",
			   x, got, exact[i].want, samequantumD (got, exact[i].want));
	}

	// Inexact results have full precision
	test_true (samequantumD (sqrtD (2.dd), 1.414213562373095dd), "sqrtD (2) quantum");
	test_true (samequantumD (sqrtD (3e100dd), 1732050807568877e35dd), "sqrtD (3e100) quantum");
	test_true (samequantumD (sqrtD (1e-397dd), 3162277660168379e-214dd), "sqrtD (1e-397) quantum");

	// Zeros, canonical or not, get exponent floor (q / 2), and keep their sign
	for (unsigned i = 0; i < G_N_ELEMENTS (qs); i++) {
		int q = qs[i];
		int want_q = (q - (q & 1)) / 2;
		for (int neg = 0; neg < 2; neg++) {
			_Decimal64 z[2] = { build_0 (q, neg), build_noncanonical (q, neg) };
			for (int nc = 0; nc < 2; nc++) {
				_Decimal64 got = sqrtD (z[nc]);
				test_true (got == 0 && !!signbitD (got) == neg &&
					   samequantumD (got, build_0 (want_q, neg)),
					   "sqrtD (%szero with exponent %d%s): exponent %d expected",
					   neg ? "-" : "", q, nc ? ", noncanonical" : "", want_q);
			}
		}
	}

	end_section ();
}

static void
test_roots_hypot (void)
{
	int sqrt_scaled_bad = 0, sqrt_scaled_total = 0;
	_Decimal64 sqrt_scaled_worst = 0;
	int cbrt_bad = 0, cbrt_total = 0;
	_Decimal64 cbrt_worst = 0;

	start_section ("sqrt, cbrt, hypot: exact and near-exact results");

	// sqrtD (k^2) for integer k is exact
	for (int k = 1; k <= 3000; k++) {
		_Decimal64 dk = k;
		char *what = g_strdup_printf ("sqrtD (%d^2)", k);
		expect_eq (what, sqrtD (dk * dk), dk, FALSE);
		g_free (what);
	}

	// sqrtD (k^2 / 10^4): still an exactly representable perfect square,
	// but scaling away from a bare integer coefficient is enough to lose
	// the last-digit exactness in some cases.
	for (int k = 1; k <= 3000; k++) {
		_Decimal64 dk = k;
		_Decimal64 got = sqrtD (dk * dk / 10000);
		_Decimal64 want = dk / 100;
		_Decimal64 u = ulp_err (got, want);
		sqrt_scaled_total++;
		if (got != want) {
			sqrt_scaled_bad++;
			if (u > sqrt_scaled_worst)
				sqrt_scaled_worst = u;
		}
	}
	test_true (sqrt_scaled_worst <= 2,
		   "sqrtD (k^2 / 1e4) is up to %.1Dg ulp off", sqrt_scaled_worst);
	test_true (sqrt_scaled_bad == 0,
		   "sqrtD (k^2 / 1e4) is not exact in %d of %d cases (worst %.1Dg ulp)",
		   sqrt_scaled_bad, sqrt_scaled_total, sqrt_scaled_worst);

	// cbrtD (k^3) for integer k: often but not always exact.
	for (int k = 1; k <= 2000; k++) {
		_Decimal64 dk = k;
		for (int neg = 0; neg < 2; neg++) {
			_Decimal64 base = neg ? -dk : dk;
			_Decimal64 got = cbrtD (base * base * base);
			_Decimal64 u = ulp_err (got, base);
			cbrt_total++;
			if (got != base) {
				cbrt_bad++;
				if (u > cbrt_worst)
					cbrt_worst = u;
			}
		}
	}
	test_true (cbrt_worst <= 5,
		   "cbrtD (k^3) is up to %.1Dg ulp off", cbrt_worst);
	test_true (cbrt_bad == 0,
		   "cbrtD (k^3) is not exact in %d of %d cases (worst %.1Dg ulp)",
		   cbrt_bad, cbrt_total, cbrt_worst);

	EQ (sqrtD (0.01dd), 0.1dd);
	EQ (sqrtD (2.25dd), 1.5dd);
	EQ (sqrtD (1e300dd), 1e150dd);
	EQ (sqrtD (1e-300dd), 1e-150dd);
	EQ (sqrtD (1e-396dd), 1e-198dd);
	EQ (sqrtD (1e384dd), 1e192dd);
	EQ (cbrtD (0.001dd), 0.1dd);
	EQ (cbrtD (-8.dd), -2.dd);
	EQ (cbrtD (1e300dd), 1e100dd);
	EQ (cbrtD (1e-300dd), 1e-100dd);
	EQ (cbrtD (-1e384dd), -1e128dd);
	CLOSE (sqrtD (2.dd), 1.414213562373095dd, 1);
	CLOSE (sqrtD (DECIMAL64_MAX), 3.162277660168379e192dd, 1);
	CLOSE (sqrtD (1e-398dd), 1e-199dd, 1);
	CLOSE (cbrtD (2.dd), 1.259921049894873dd, 1);
	CLOSE (cbrtD (DECIMAL64_MAX), 2.154434690031884e128dd, 1);

	// hypot
	EQ (hypotD (3.dd, 4.dd), 5.dd);
	EQ (hypotD (5.dd, 12.dd), 13.dd);
	EQ (hypotD (8.dd, 15.dd), 17.dd);
	EQ (hypotD (0.3dd, 0.4dd), 0.5dd);
	EQ (hypotD (3e-200dd, 4e-200dd), 5e-200dd);
	EQ (hypotD (3e200dd, 4e200dd), 5e200dd);
	EQ (hypotD (3e-398dd, 4e-398dd), 5e-398dd);
	EQ (hypotD (1e-398dd, 0.dd), 1e-398dd);
	EQ (hypotD (0.dd, DECIMAL64_MAX), DECIMAL64_MAX);
	EQ (hypotD (DECIMAL64_MAX, 1.dd), DECIMAL64_MAX);
	EQ (hypotD (DECIMAL64_MAX, DECIMAL64_MAX), PINF);
	EQ (hypotD (5e-398dd, 5e-398dd), 7e-398dd);
	CLOSE (hypotD (1e200dd, 1e200dd), 1.414213562373095e200dd, 1);
	CLOSE (hypotD (1.dd, 1.dd), 1.414213562373095dd, 1);

	end_section ();
}

static void
test_pow_exact (void)
{
	int wrong = 0, total = 0;
	_Decimal64 worst = 0;

	start_section ("pow with integer exponents");

	// Things that are exactly representable
	EQ (powD (2.dd, 10.dd), 1024.dd);
	EQ (powD (2.dd, 50.dd), 1125899906842624.dd);
	EQ (powD (3.dd, 5.dd), 243.dd);
	EQ (powD (5.dd, 3.dd), 125.dd);
	EQ (powD (0.5dd, 3.dd), 0.125dd);
	EQ (powD (0.1dd, 1.dd), 0.1dd);
	EQ (powD (1.5dd, 2.dd), 2.25dd);
	EQ (powD (-1.5dd, 3.dd), -3.375dd);
	EQ (powD (7.dd, 0.dd), 1.dd);
	EQ (powD (7.dd, 1.dd), 7.dd);
	EQ (powD (7.dd, -1.dd), 0.1428571428571429dd);  // off by 1 ulp: 0.1428571428571428
	EQ (powD (4.dd, 0.5dd), 2.dd);
	EQ (powD (8.dd, 0.3333333333333333dd) > 1.999999999999999dd, 1.dd);
	EQ (powD (10.dd, 3.dd), 1000.dd);
	EQ (powD (10.dd, -3.dd), 0.001dd);
	EQ (powD (-10.dd, 3.dd), -1000.dd);

#ifdef HAVE___UINT128_T
	// Compounding: x^n for 4-digit x.  Compare against exact integer
	// arithmetic, rounding the 16 digits half-even (the digit string of
	// m^n is at most 37 digits here so it fits in a u128).
	for (int m = 1001; m < 2000; m += 7) {
		u128 p = 1;
		for (int n = 1; n <= 11; n++) {
			int drop;
			u128 lim, q, r, half;
			uint64_t mant;
			_Decimal64 want, got;

			p *= m;
			if (n < 2)
				continue;
			// value = p * 10^(-3n); scale p to 16 digits
			drop = 0;
			lim = 10000000000000000ull;
			q = p;
			while (q >= lim) {
				q /= 10;
				drop++;
			}
			r = p - q * u128_pow10 (drop);
			half = u128_pow10 (drop) / 2;
			mant = (uint64_t)q;
			if (drop > 0 && (r > half || (r == half && (mant & 1))))
				mant++;
			want = mk (mant, drop - 3 * n, 0);
			got = powD ((_Decimal64)m / 1000, (_Decimal64)n);
			total++;
			if (got != want) {
				_Decimal64 u = ulp_err (got, want);
				wrong++;
				if (u > worst)
					worst = u;
			}
		}
	}
	// Doing this through double is not correctly rounded.  Being off in
	// the last digit or two is unfortunate but tolerable; being off by
	// 10 or more is not.
	test_true (worst <= 10, "powD (x, n) is up to %.1Dg ulp off", worst);
	test_xfail (wrong == 0,
		    "powD (x, n) for 4-digit x is not correctly rounded in %d of %d cases (worst %.1Dg ulp)",
		    wrong, total, worst);
#endif

	end_section ();
}

static void
test_strtoDd_extra (void)
{
	char *end;
	_Decimal64 x;

	start_section ("strtoDd: additional coverage");

	// end pointer placement
	x = strtoDd ("  +1.5abc", &end);
	EQ (x, 1.5dd);
	test_true (strcmp (end, "abc") == 0, "strtoDd end pointer after \"  +1.5abc\": [%s]", end);
	x = strtoDd ("-.5", &end);
	EQ (x, -0.5dd);
	test_true (*end == 0, "strtoDd end pointer after \"-.5\"");
	x = strtoDd ("5.", &end);
	EQ (x, 5.dd);
	test_true (*end == 0, "strtoDd end pointer after \"5.\"");
	x = strtoDd ("1e", &end);
	EQ (x, 1.dd);
	test_true (strcmp (end, "e") == 0, "strtoDd \"1e\" does not consume a bare \"e\": [%s]", end);
	x = strtoDd ("1e+", &end);
	EQ (x, 1.dd);
	test_true (strcmp (end, "e+") == 0, "strtoDd \"1e+\" does not consume \"e+\": [%s]", end);
	x = strtoDd ("1e+5x", &end);
	EQ (x, 1e5dd);
	test_true (strcmp (end, "x") == 0, "strtoDd end pointer after \"1e+5x\": [%s]", end);
	x = strtoDd ("no digits here", &end);
	EQ (x, 0.dd);
	test_true (strcmp (end, "no digits here") == 0,
		   "strtoDd consumes nothing from \"no digits here\": [%s]", end);
	x = strtoDd ("", &end);
	EQ (x, 0.dd);
	x = strtoDd ("   ", &end);
	EQ (x, 0.dd);
	test_true (strcmp (end, "   ") == 0, "strtoDd consumes nothing from spaces alone");
	x = strtoDd ("+", &end);
	EQ (x, 0.dd);
	test_true (strcmp (end, "+") == 0, "strtoDd does not consume a lone sign");
	x = strtoDd (".", &end);
	EQ (x, 0.dd);
	test_true (strcmp (end, ".") == 0, "strtoDd does not consume a lone dot");
	x = strtoDd ("1,5", &end);
	EQ (x, 1.dd);
	test_true (strcmp (end, ",5") == 0, "strtoDd stops at a comma in the \"C\" locale: [%s]", end);

	// IEEE 754 / the compiler's own literal parsing round exact ties at
	// the 17th significant digit to even.  strtoDd instead rounds such
	// ties away from zero, so it disagrees with "1.0000000000000005dd"
	// as parsed by the compiler (which is exactly 1.0, since the 16th
	// digit is already even).
	EQ_XF (strtoDd ("1.0000000000000005", NULL), 1.dd);
	EQ (strtoDd ("1.0000000000000015", NULL), 1.000000000000002dd);  // half-even == half-up here
	EQ_XF (strtoDd ("1.0000000000000025", NULL), 1.000000000000002dd);
	EQ (strtoDd ("9999999999999999.5", NULL), 1e16dd);  // half-even == half-up here
	EQ (strtoDd ("2.5", NULL), 2.5dd);

	// Extreme exponents: overflow/underflow must saturate, not wrap
	EQ (strtoDd ("1e2147483647", NULL), PINF);
	EQ (strtoDd ("1e-2147483647", NULL), 0.dd);
	EQ (strtoDd ("1e2147483648", NULL), PINF);   // one more than INT_MAX
	EQ (strtoDd ("-1e2147483648", NULL), NINF);
	EQ (strtoDd ("9999999999999999e2147483647", NULL), PINF);
	EQ (strtoDd ("0.0000000000000001e-2147483647", NULL), 0.dd);
	EQ (strtoDd ("1e400", NULL), PINF);
	EQ (strtoDd ("1e-400", NULL), 0.dd);
	EQ (strtoDd ("1e385", NULL), PINF);
	EQ (strtoDd ("1e384", NULL), 1e384dd);
	EQ (strtoDd ("1e-398", NULL), 1e-398dd);
	EQ (strtoDd ("1e-399", NULL), 0.dd);
	EQ_XF (strtoDd ("5e-399", NULL), 0.dd);  // exact tie; half-even rounds to 0, this rounds to 1e-398
	EQ (strtoDd ("6e-399", NULL), 1e-398dd);
	EQ (strtoDd ("1.5e-398", NULL), 2e-398dd);   // half-even == half-up here
	EQ_XF (strtoDd ("2.5e-398", NULL), 2e-398dd);  // tie rounds away from zero instead

	// Very many digits before the decimal point, with a compensating
	// negative exponent: must not overflow the internal scale counter.
	{
		GString *s = g_string_new (NULL);
		g_string_append (s, "1");
		for (int i = 0; i < 200; i++)
			g_string_append_c (s, '0');
		g_string_append (s, "e-200");
		x = strtoDd (s->str, &end);
		EQ (x, 1.dd);
		test_true (*end == 0, "strtoDd consumed all of a 200-zero literal");
		g_string_free (s, TRUE);
	}
	{
		// A huge number of digits paired with a huge negative exponent
		// that would overflow a 32 bit accumulator (the digit count is
		// added to the exponent internally).
		GString *s = g_string_new (NULL);
		for (int i = 0; i < 300; i++)
			g_string_append_c (s, '1');
		g_string_append (s, "e-2147483400");
		x = strtoDd (s->str, &end);
		EQ (x, 0.dd);
		g_string_free (s, TRUE);
	}

	// Leading zeros do not count against the 17-significant-digit window
	EQ (strtoDd ("0000000000001.5", NULL), 1.5dd);
	EQ (strtoDd ("00000000000000000000000.5", NULL), 0.5dd);
	EQ (strtoDd (".00000000000000000000001", NULL), 1e-23dd);

	end_section ();
}

static void
test_printf_extra (void)
{
	char *s;

#define PF(fmt, val, want) \
	do { \
		char *got = g_strdup_printf (fmt, (_Decimal64)(val)); \
		test_true (strcmp (got, (want)) == 0, \
			   "printf (\"%s\", %.16Dg) = [%s], expected [%s]", \
			   fmt, (_Decimal64)(val), got, want); \
		g_free (got); \
	} while (0)

// Like PF, but for cases where the current implementation is known not
// to match plain-double printf semantics.
#define PF_XF(fmt, val, want) \
	do { \
		char *got = g_strdup_printf (fmt, (_Decimal64)(val)); \
		test_xfail (strcmp (got, (want)) == 0, \
			    "printf (\"%s\", %.16Dg) = [%s], expected [%s]", \
			    fmt, (_Decimal64)(val), got, want); \
		g_free (got); \
	} while (0)

	start_section ("printf: additional coverage");

	PF ("%.2Df", 3.14159dd, "3.14");
	PF ("%.0Df", 3.14159dd, "3");
	PF ("%.5Df", 1.dd, "1.00000");
	PF ("%Df", 1.dd, "1.000000");
	PF ("%.2Df", -1.5dd, "-1.50");
	PF ("%08.2Df", 1.5dd, "00001.50");
	PF ("%+.2Df", 1.5dd, "+1.50");
	PF ("% .2Df", 1.5dd, " 1.50");
	PF ("%-8.2Df|", 1.5dd, "1.50    |");
	PF ("%.2De", 12345.dd, "1.23e+04");
	PF ("%.2DE", 12345.dd, "1.23E+04");
	PF ("%.0De", 9.dd, "9e+00");
	PF ("%.3Dg", 0.0001234dd, "0.000123");
	PF ("%.3Dg", 123400.dd, "1.23e+05");
	PF ("%Dg", 100.dd, "100");
	PF ("%Dg", 0.dd, "0");
	PF ("%Dg", -0.dd, "-0");
	PF ("%Df", 0.dd, "0.000000");
	PF ("%Df", -0.dd, "-0.000000");
	PF ("%De", PINF, "inf");
	PF ("%DE", PINF, "INF");
	PF ("%De", NINF, "-inf");
	PF ("%Df", QNAN, "nan");
	PF ("%DF", QNAN, "NAN");
	PF ("%Dg", PINF, "inf");
	PF ("%5De", PINF, "  inf");
	PF ("%-5De|", PINF, "inf  |");

	// The zero-fill flag has no effect on nonfinite values (C99 7.19.6.1p8)
	PF ("%05De", PINF, "  inf");
	PF ("%05De", QNAN, "  nan");

	// %#: keep the decimal point / trailing zeros for %f, %e, %g
	PF ("%#.0Df", 3.dd, "3.");
	PF_XF ("%#.0De", 3.dd, "3.e+00");
	PF_XF ("%#.3Dg", 1.dd, "1.00");
	PF_XF ("%#.0Dg", 100.dd, "1.e+02");

	// precision 0 for %g means precision 1
	PF ("%.0Dg", 123.dd, "1e+02");
	PF ("%.0Dg", 0.dd, "0");

	// Sign handling combined with zero-padding: the sign must stay to
	// the left of the padding, matching plain double printf.
	PF_XF ("%06.1Df", -1.dd, "-001.0");
	PF_XF ("%+06.1Df", 1.dd, "+001.0");

	// %g boundary: exponent >= -4 and < precision uses %f style, and
	// the decision must use the *rounded* exponent, not the pre-round one.
	PF ("%.1Dg", 0.99dd, "1");
	PF ("%.1Dg", 9.99dd, "1e+01");
	PF_XF ("%.0Dg", 0.000099999dd, "0.0001");
	PF_XF ("%.3Dg", 0.000099999dd, "0.0001");
	PF_XF ("%.1Dg", 0.000095dd, "0.0001");
	PF_XF ("%.6Dg", 99999.95dd, "1e+05");

	// Very high precision: exercise the buffer sizing, especially
	// around Decimal64's ~385-digit integer part.
	// Ideally "%.120Df" would print 120 digits after the point, but the
	// precision is silently clamped to 100.
	s = g_strdup_printf ("%.120Df", 1.dd);
	test_xfail (strlen (s) == 122 && g_str_has_prefix (s, "1.") &&
		    strspn (s + 2, "0") == 120,
		    "printf (\"%%.120Df\", 1) has the right shape: got %d chars, wanted 122",
		    (int)strlen (s));
	test_true (strlen (s) == 102 && g_str_has_prefix (s, "1.") &&
		   strspn (s + 2, "0") == 100,
		   "printf (\"%%.120Df\", 1) is clamped to 100 digits: [%d chars]",
		   (int)strlen (s));
	g_free (s);
	s = g_strdup_printf ("%.2Df", 1e384dd);
	test_true (s[0] == '1' && strlen (s) == 388,
		   "printf (\"%%.2Df\", 1e384) has the right length: %d",
		   (int)strlen (s));
	g_free (s);

	// A width larger than the formatted text must still be honored.
	s = g_strdup_printf ("%400.2Df", 1.dd);
	test_true (strlen (s) == 400, "printf (\"%%400.2Df\", 1) has length %d",
		   (int)strlen (s));
	g_free (s);

	end_section ();
}

/* ------------------------------------------------------------------------- */

// Things that may crash, hang or corrupt memory when they are broken, and
// that we do not want to take the whole test binary down with them.  Each
// is run in a forked child so a crash is reported as a failure instead of
// losing every later test too.  Only put things here that can actually
// crash; checks of results belong in the regular tests, which can use
// run_in_child to find out whether it is safe to run them.

typedef void (*ChildFunc) (void);

static gboolean
run_in_child (ChildFunc fn)
{
#ifdef G_OS_UNIX
	pid_t pid = fork ();
	if (pid == 0) {
		// Child.  Silence the child's own stdout/stderr chatter (if
		// any) and let a crash speak for itself via the exit status.
		signal (SIGABRT, SIG_DFL);
		fn ();
		_exit (0);
	} else if (pid > 0) {
		int status;
		while (waitpid (pid, &status, 0) != pid)
			; /* nothing */
		return WIFEXITED (status) && WEXITSTATUS (status) == 0;
	} else {
		// fork failed; run inline and hope for the best
		fn ();
		return TRUE;
	}
#else
	fn ();
	return TRUE;
#endif
}

static void
child_decimal128_wide_printf (void)
{
	char buf[64];
	// A Decimal128 value whose decimal exponent is far larger than
	// Decimal64's ~385-digit range.  decimal_format's fixed-size
	// on-stack buffer for the integer part is sized for Decimal64.
	snprintf (buf, sizeof (buf), "%.2DDf", 1e3000dl);
}

static void
child_huge_exponent_strtoDd (void)
{
	// Many leading digits plus a huge exponent; the internal exponent
	// accumulator is (at least in older builds) a plain "int".
	char s[400];
	int i;
	for (i = 0; i < 300; i++)
		s[i] = '1';
	strcpy (s + i, "e2147483400");
	(void) strtoDd (s, NULL);
}

static void
child_dtoa_shortest_F (void)
{
	// "!DF" of Decimal64 values that need an exponent when printed with
	// %G.  fmt_shortest has to switch to f-notation for those, and used
	// to hit g_assert (used_ryu) and abort the process instead.  What it
	// returns is tested elsewhere; this is only about not crashing.
	static const _Decimal64 cases[] = {
		1e20dd, -1e16dd, 1.5e-10dd, 1e-5dd, 1.5dd, 1e-398dd, 1e384dd
	};
	GString *s = g_string_new (NULL);

	for (unsigned i = 0; i < G_N_ELEMENTS (cases); i++)
		go_dtoa (s, "!DF", cases[i]);
}

/* ------------------------------------------------------------------------- */

// go_dtoa's "!" (shortest) flag with Decimal64.  There is no ryu for
// Decimal64: the value already is a decimal number with at most 16 digits,
// so fmt_shortest takes the digits from an e-notation formatting and then
// lays them out the same way as for binary types.
//
// Regression tests for several problems in that: with an upper-case
// conversion ("!DF") and a large value it hit g_assert (used_ryu); with a
// lower-case one ("!Df", "!De") the requested notation was ignored.

static void
check_dtoa_shortest (const char *fmt, _Decimal64 d, const char *expected)
{
	GString *s = g_string_new (NULL);

	go_dtoa (s, fmt, d);
	test_true (g_str_equal (s->str, expected),
		   "go_dtoa (\"%s\") = \"%s\", expected \"%s\"",
		   fmt, s->str, expected);
	g_string_free (s, TRUE);
}

// What "!D<conv>" should produce for a finite x, using printf as the
// reference for layout: the number of significant digits is that of the
// shortest representation (all that is left after dropping trailing zeros)
// and the choice between e- and f-notation follows %g's rule for P=16.
static char *
dtoa_shortest_expected (_Decimal64 x, char conv)
{
	char *s = g_strdup_printf ("%.15De", x);
	const char *epos = strchr (s, 'e');
	const char *dot = strchr (s, '.');
	const char *end = epos;
	int e = atoi (epos + 1);
	int k = 0;
	gboolean use_e;
	char *res;

	while (end > dot + 1 && end[-1] == '0')
		end--;
	for (const char *p = s; p < end; p++)
		k += g_ascii_isdigit (*p);

	switch (g_ascii_tolower (conv)) {
	case 'e': use_e = TRUE; break;
	case 'f': use_e = FALSE; break;
	default: use_e = (e < -4 || e >= 16); break;
	}

	if (use_e)
		res = g_strdup_printf (g_ascii_isupper (conv) ? "%.*DE" : "%.*De",
				       k - 1, x);
	else
		res = g_strdup_printf ("%.*Df", MAX (0, k - 1 - e), x);

	g_free (s);
	return res;
}

static void
test_dtoa_shortest_corpus (const Corpus *corpus, const char *convs)
{
	start_section ("go_dtoa, shortest representation of Decimal64, corpus");

	for (int c = 0; convs[c]; c++) {
		char fmt[4] = { '!', 'D', convs[c], 0 };
		set_subsection (fmt);

		for (int v = 0; v < corpus->nvals; v++) {
			_Decimal64 x = corpus->vals[v];
			GString *s;
			char *want;

			if (!isfiniteD (x))
				continue;

			s = g_string_new (NULL);
			go_dtoa (s, fmt, x);
			want = dtoa_shortest_expected (x, convs[c]);
			if (g_str_equal (s->str, want)) {
				good ();
			} else {
				char *xs = g_strdup_printf ("%.15De", x);
				bad ();
				g_printerr ("go_dtoa (\"%s\", %s) = \"%s\", "
					    "expected \"%s\"\n",
					    fmt, xs, s->str, want);
				g_free (xs);
			}
			g_free (want);
			g_string_free (s, TRUE);
		}
	}

	end_section ();
}

static void
test_dtoa_shortest (const Corpus *corpus)
{
	// "!DF" used to abort for some values.  If it still does, only
	// run_in_child can tell us without taking the whole test down, and
	// test_regressions will report it.
	gboolean f_ok = run_in_child (child_dtoa_shortest_F);

	start_section ("go_dtoa, shortest representation of Decimal64");

	check_dtoa_shortest ("!Dg", 1.5dd, "1.5");
	check_dtoa_shortest ("!Dg", 1e20dd, "1e+20");
	check_dtoa_shortest ("!DG", 1e20dd, "1E+20");
	check_dtoa_shortest ("!DG", 1e-10dd, "1E-10");
	check_dtoa_shortest ("!Dg", 0.1dd, "0.1");
	check_dtoa_shortest ("!Dg", -123.456dd, "-123.456");
	check_dtoa_shortest ("!Dg", 0.dd, "0");

	check_dtoa_shortest ("!Df", 1.5dd, "1.5");
	check_dtoa_shortest ("!Df", 123456.789dd, "123456.789");
	check_dtoa_shortest ("!Df", 1e20dd, "100000000000000000000");
	check_dtoa_shortest ("!Df", -1e20dd, "-100000000000000000000");
	check_dtoa_shortest ("!Df", 1e-10dd, "0.0000000001");
	check_dtoa_shortest ("!Df", 1.dd, "1");
	check_dtoa_shortest ("!Df", 0.dd, "0");

	check_dtoa_shortest ("!De", 1.5dd, "1.5e+00");
	check_dtoa_shortest ("!DE", 1.5dd, "1.5E+00");
	check_dtoa_shortest ("!De", 1e20dd, "1e+20");
	check_dtoa_shortest ("!De", 1e-5dd, "1e-05");
	check_dtoa_shortest ("!De", 1234.5dd, "1.2345e+03");
	check_dtoa_shortest ("!De", -1e100dd, "-1e+100");
	check_dtoa_shortest ("!De", 0.dd, "0e+00");

	// Sign and width, as for binary types
	check_dtoa_shortest ("+!Dg", 1.5dd, "+1.5");
	check_dtoa_shortest ("+!Dg", 1e20dd, "+1e+20");
	check_dtoa_shortest ("+!De", 1.5dd, "+1.5e+00");
	check_dtoa_shortest ("+!Df", 1.5dd, "+1.5");
	check_dtoa_shortest ("+!Dg", -1.5dd, "-1.5");
	check_dtoa_shortest ("!10Dg", 1.5dd, "       1.5");
	check_dtoa_shortest ("!10De", 1.5dd, "   1.5e+00");
	check_dtoa_shortest ("-!10Dg", 1.5dd, "1.5       ");
	check_dtoa_shortest ("!010Dg", -1.5dd, "-0000001.5");
	check_dtoa_shortest ("+!010Dg", 1.5dd, "+0000001.5");
	check_dtoa_shortest ("!5Dg", 1e20dd, "1e+20");
	check_dtoa_shortest ("!3Dg", 1e20dd, "1e+20");

	// Not finite: formatted like the corresponding printf conversion
	check_dtoa_shortest ("!Dg", PINF, "inf");
	check_dtoa_shortest ("!DG", -PINF, "-INF");
	check_dtoa_shortest ("!10Dg", PINF, "       inf");
	check_dtoa_shortest ("!010Dg", PINF, "       inf");

	if (f_ok) {
		check_dtoa_shortest ("!DF", 1.5dd, "1.5");
		check_dtoa_shortest ("!DF", 1e20dd, "100000000000000000000");
		check_dtoa_shortest ("!DF", -1e16dd, "-10000000000000000");
		check_dtoa_shortest ("!DF", 1.5e-10dd, "0.00000000015");
		check_dtoa_shortest ("!DF", 1e-5dd, "0.00001");
		check_dtoa_shortest ("+!DF", 1e20dd, "+100000000000000000000");
	} else {
		g_printerr ("Skipping \"!DF\" tests because that crashes.\n");
	}

	end_section ();

	test_dtoa_shortest_corpus (corpus, f_ok ? "eEfFgG" : "eEfgG");
}

static void
test_regressions (void)
{
	start_section ("regressions: things that must not crash, corrupt, or race "
			"(run last, and each in its own forked child, so a crash "
			"here cannot take any other test down with it; for a real "
			"check of the threading case, rerun this binary under "
			"-fsanitize=thread or valgrind --tool=helgrind, since a "
			"plain run can pass even when this is unsafe)");

	test_true (run_in_child (child_decimal128_wide_printf),
		   "printf (\"%%.2WLf\", 1e3000dl) must not overflow a stack buffer");
	test_true (run_in_child (child_huge_exponent_strtoDd),
		   "strtoDd on 300 digits + a huge exponent must not misbehave "
		   "on integer overflow of the internal exponent accumulator");

	test_true (run_in_child (child_dtoa_shortest_F),
		   "go_dtoa (\"!DF\") must not abort "
		   "(used to hit g_assert (used_ryu) in fmt_shortest)");
	end_section ();
}

/* ------------------------------------------------------------------------- */

#endif

int
main (G_GNUC_UNUSED int argc, G_GNUC_UNUSED char **argv)
{
#ifdef GOFFICE_WITH_DECIMAL64
	Corpus *corpus, *corpus2;
	const char *strict_env = g_getenv ("GO_DECIMAL_TEST_STRICT");

	strict_xfail = strict_env && strcmp (strict_env, "0") != 0;

	libgoffice_init ();

	corpus = basic_corpus ();

	test_encoding ();
	test_special_values ();
	test_rounding_exact ();
	test_rounding_table ();
	test_rounding_quantum ();
	test_nextafter_exact ();
	test_fmod_exact ();
	test_fma ();
	test_scalbn_frexp ();
	test_range ();
	test_lgamma ();
	test_bessel ();
	test_log_accuracy ();
	test_trig_accuracy ();
	test_roots_hypot ();
	test_sqrt_rounding ();
	test_sqrt_quantum ();
	test_pow_exact ();
	test_strtoDd_extra ();
	test_printf_extra ();

	test_rounding (corpus);
	test_properties (corpus);
	test_copysign (corpus);
	test_nextafter ();
	test_oneargs (corpus);
	test_modf (corpus);
	test_scalbn ();
	test_samequantum ();
	test_noncanonical ();

	corpus2 = corpus_concat
		(corpus, 0,
		 corpus_concat (power_corpus (50, 1.dd, 2), 1,
				power_corpus (16, 1.dd, 0.5dd), 1), 1);
	test_log ("log2", 2, corpus2);
	corpus_free (corpus2);

	test_log ("log", 3, corpus);

	corpus2 = corpus_concat
		(corpus, 0,
		 power_corpus (300, 1.dd, 10), 1);
	test_log ("log10", 10, corpus2);
	corpus_free (corpus2);

#ifdef HAVE_LONG_DOUBLE
	if (strtold ("1e-400", NULL) > 0) {
		// The offset here is partly for the benefit of going through
		// double for the reference string and partly to test something
		// else
		corpus2 = corpus_concat
			(corpus, 0,
			 corpus_concat (linear_corpus (10001, 1e-3dd, 1e-14dd), 1,
					linear_corpus (10001, 1e-3dd, -1e-14dd), 1), 1);
		test_dtoa (corpus2);
		corpus_free (corpus2);
	} else {
		start_section ("dummy");
		g_printerr ("Not running dtoa test due to buggy valgrind\n");
		end_section ();
	}
#endif

	test_dtoa_shortest (corpus);

	test_atan2 (corpus, corpus);

	test_hypot (corpus, corpus);

	test_fmod (corpus, corpus);

	// Very preliminary
	test_pow (corpus, corpus);
	test_pow2 ();
	test_quad_exp_pow ();

	test_strto ();

	// Run last: forks its own children, and can legitimately crash or
	// abort a child process to demonstrate a real bug (see the section
	// header).  Keeping it last means every other test above has already
	// reported its own pass/fail before that happens.
	test_regressions ();

	g_printerr ("-----------------------------------------------------------------------------\n");

	if (n_xfail)
		g_printerr ("(%d known-bug failures were expected via xfail "
			    "and not counted; set GO_DECIMAL_TEST_STRICT=1 "
			    "to count them.)\n", n_xfail);

	if (n_bad)
		g_printerr ("FAIL: A total of %d failures.\n", n_bad);
	else
		g_printerr ("Pass.\n");

	corpus_free (corpus);

	libgoffice_shutdown ();

#else
	g_printerr ("Not compiled with Decimal64 support, so no testing.\n");
#endif

	return n_bad ? 1 : 0;
}
