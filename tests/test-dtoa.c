#include <goffice/goffice.h>
#include <float.h>
#include <math.h>

static int fail = 0;

static void
test1d_main (const char *fmt, double d, const char *expected, gboolean qfail)
{
	GString *res = g_string_new (NULL);

	if (strchr (fmt, '!')) {
		if (d != go_strtod (expected, NULL)) {
			g_printerr ("Sanity check failed for \"%s\"\n", expected);
			fail++;
		}
	}

	go_dtoa (res, fmt, d);
	if (g_str_equal (res->str, expected)) {
		if (qfail)
			g_printerr ("Unexpected success for %a \"\%s\"\n",
				    d, fmt);
	} else {
		g_printerr ("Failed for %a \"%s\" (got \"%s\", expected \"%s\")%s\n",
			    d, fmt, res->str, expected,
			    qfail ? " (expected)" : "");
		if (!qfail)
			fail++;
	}
	g_string_free (res, TRUE);
}

static void
test1d (const char *fmt, double d, const char *expected)
{
	test1d_main (fmt, d, expected, FALSE);
}

static void
test1d_fail (const char *fmt, double d, const char *expected)
{
	test1d_main (fmt, d, expected, TRUE);
}

// Check that go_dtoa correctly identifies the string
// This isn't likely to work for denormals.
static void
test1d_shortest (double d)
{
	int e;
	gboolean qpow2 = fabs (frexp (d, &e)) == 0.5;
	char *candidate;
	GString *res;

	for (int dig = 2; dig <= 17; dig++) {
		char *epos;

		candidate = g_strdup_printf ("%.*g", dig, d);
		epos = strchr (candidate, 'e');
		if (epos && fabs (d) > 1e-4 && fabs (d) < 1e17) {
			// Reject candidate -- we don't want e-notation
			g_free (candidate);
			continue;
		}

		if (0) {
			// Get rid of extra 0 in exponent
			if (epos && (epos[1] == '-' || epos[1] == '+') &&
			    epos[2] == '0' && epos[3]) {
				memmove (epos + 2, epos + 3, strlen (epos + 2));
			}

			// Get rid of '+' in exponent
			if (epos && epos[1] == '+')
				memmove (epos + 1, epos + 2, strlen (epos + 1));
		}

		if (go_strtod (candidate, NULL) == d)
			break;

		if (qpow2 && strchr (candidate, '.')) {
			// Try adding one to last digit
			char *p = strchr (candidate, 'e');
			if (!p) p = strchr (candidate, 0);
			while (p[-1] == '9') {
				p[-1] = '0';
				p--;
			}
			p[-1]++;
			if (go_strtod (candidate, NULL) == d)
				break;
		}
		g_free (candidate);
		candidate = NULL;
	}

	if (!candidate) {
		g_printerr ("Unexpected lack of round-trip for %a\n", d);
		fail++;
		return;
	}

	res = g_string_new (NULL);
	go_dtoa (res, "!g", d);

	if (go_strtod (res->str, NULL) != d) {
		fail++;
		g_printerr ("Round-trip failure for shortest %a (got \"%s\", expected \"%s\")\n",
			    d, res->str, candidate);
	} else if (g_str_equal (res->str, candidate)) {
		// Got the candidate
	} else if (res->len == strlen (candidate)) {
		// No worse than candidate
		if (0 && !strchr (res->str, 'e') && strchr (candidate, 'e')) {
			// Good, we got a non-e version
		} else {
			g_printerr ("Candidate \"%s\" differs from result \"%s\".\n",
				    candidate, res->str);
		}
	} else if (res->len < strlen (candidate)) {
		// This is a failure of the test, not of go_dtoa
		g_printerr ("Candidate \"%s\" is sub-optimal vs. \"%s\".\n",
			    candidate, res->str);
	} else {
		fail++;
		g_printerr ("Failure for shortest %a (got \"%s\", expected \"%s\")\n",
			    d, res->str, candidate);
	}

	g_free (candidate);
	g_string_free (res, TRUE);
}

#ifdef GOFFICE_WITH_LONG_DOUBLE
/*
 * Valgrind does not implement the x87 extended format; it computes long
 * double in plain double precision.  The long double tests cannot pass
 * there, so skip them.  The double tests do not depend on long double
 * hardware semantics and are still run.
 */
static gboolean
long_double_is_real (void)
{
	volatile long double one = 1;
	volatile long double tiny = ldexpl (1, -(LDBL_MANT_DIG - 1));
	volatile long double sum = one + tiny;
	static gboolean noted = FALSE;
	gboolean ok = (LDBL_MANT_DIG > DBL_MANT_DIG && sum != one);

	if (!ok && !noted) {
		noted = TRUE;
		g_printerr ("long double has no extra precision (valgrind?); "
			    "skipping long double tests\n");
	}
	return ok;
}

static void
test1ld (const char *fmt, long double d, const char *expected)
{
	GString *res;

	if (!long_double_is_real ())
		return;

	res = g_string_new (NULL);
	go_dtoa (res, fmt, d);
	if (!g_str_equal (res->str, expected)) {
		g_printerr ("Failed for %La \"%s\" (got \"%s\", expected \"%s\")\n",
			    d, fmt, res->str, expected);
		fail++;
	}
	g_string_free (res, TRUE);
}
#endif

// Exact halfway cases.  Like C's printf, go_dtoa must round those to even
// (or away from zero if the '^' flag is given).
//
// Regression test for fmt_fp: the number is expanded in base 10^9 "limbs"
// and when the rounding position was exactly at the start of a limb, the
// parity of the preceding digit (which lives in the previous limb) was not
// taken into account.  So "%.0f" of 1.5 gave "1" and of 3.5 gave "3".
// Upstream musl fixed this in 2016 (51ab6db4, "fix float formatting of
// some exact halfway cases").

// n + 0.5 with no fractional digits.
static void
test_half_integer (gint64 n)
{
	// Value is exactly representable as long as n < 2^52
	double d = n + 0.5;
	gint64 even = (n & 1) ? n + 1 : n;
	gint64 away = n + 1;
	char *expected;

	expected = g_strdup_printf ("%" G_GINT64_FORMAT, even);
	test1d (".0f", d, expected);
	g_free (expected);

	expected = g_strdup_printf ("%" G_GINT64_FORMAT, away);
	test1d ("^.0f", d, expected);
	g_free (expected);

	if (n == 0)
		return; // Avoid the sign of zero

	expected = g_strdup_printf ("-%" G_GINT64_FORMAT, even);
	test1d (".0f", -d, expected);
	g_free (expected);

	expected = g_strdup_printf ("-%" G_GINT64_FORMAT, away);
	test1d ("^.0f", -d, expected);
	g_free (expected);
}

// m / 1024 with m odd has exactly ten decimals, the last being 5.  With
// nine decimals requested, the rounding position is the first digit of the
// second limb of the fraction.
static void
test_half_nine_decimals (gint64 m)
{
	double d = m / 1024.0;
	gint64 n = m * 9765625;      // d in units of 1e-10; ends in 5
	gint64 q = n / 10;           // truncated to units of 1e-9
	gint64 even = (q & 1) ? q + 1 : q;
	gint64 away = q + 1;
	gint64 limb = 1000000000;
	char *expected;

	expected = g_strdup_printf ("%" G_GINT64_FORMAT ".%09" G_GINT64_FORMAT,
				    even / limb, even % limb);
	test1d (".9f", d, expected);
	g_free (expected);

	expected = g_strdup_printf ("%" G_GINT64_FORMAT ".%09" G_GINT64_FORMAT,
				    away / limb, away % limb);
	test1d ("^.9f", d, expected);
	g_free (expected);

	expected = g_strdup_printf ("-%" G_GINT64_FORMAT ".%09" G_GINT64_FORMAT,
				    even / limb, even % limb);
	test1d (".9f", -d, expected);
	g_free (expected);
}

static void
test_ties (void)
{
	static const gint64 bases[] = {
		0, 999999990, 1999999990, 2999999990,
		999999999990, 999999999999990
	};

	for (unsigned ui = 0; ui < G_N_ELEMENTS (bases); ui++) {
		for (gint64 i = 0; i <= 20; i++)
			test_half_integer (bases[ui] + i);
	}
	for (gint64 n = 21; n <= 2000; n++)
		test_half_integer (n);

	for (gint64 m = 1; m <= 4095; m += 2)
		test_half_nine_decimals (m);

	// A few explicit ones, including e and g formats where the rounding
	// position is at a limb boundary as well.
	test1d (".0f", 0.5, "0");
	test1d (".0f", 1.5, "2");
	test1d (".0f", 2.5, "2");
	test1d (".0f", 3.5, "4");
	test1d (".0f", 1000000001.5, "1000000002");
	test1d (".0f", 1000000002.5, "1000000002");
	test1d (".0f", 999999999.5, "1000000000");
	test1d (".0e", 1.5, "2e+00");
	test1d (".0e", 2.5, "2e+00");
	test1d (".0e", 3.5, "4e+00");
	test1d (".0e", -3.5, "-4e+00");
	test1d (".3e", 8893.5, "8.894e+03");
	test1d (".3e", 8892.5, "8.892e+03");
	test1d (".1g", 2.5, "2");
	test1d (".1g", 3.5, "4");
	test1d (".4g", 4643.5, "4644");
	test1d (".4g", 4642.5, "4642");
	test1d (".4g", -4643.5, "-4644");
	test1d (".16g", -2615649855492091.5, "-2615649855492092");
	test1d (".16g", 2615649855492092.5, "2615649855492092");

#ifdef GOFFICE_WITH_LONG_DOUBLE
	test1ld (".0Lf", 0.5L, "0");
	test1ld (".0Lf", 1.5L, "2");
	test1ld (".0Lf", 2.5L, "2");
	test1ld (".0Lf", 3.5L, "4");
	test1ld ("^.0Lf", 2.5L, "3");
	test1ld (".4Lg", 4643.5L, "4644");
	test1ld (".4Lg", 4642.5L, "4642");
	test1ld (".16Lg", -2615649855492091.5L, "-2615649855492092");
#endif
}


// Hex floats.  For these the precision is the number of hex digits after the
// point, and rounding is to nearest, ties to even.
//
// Regression test for fmt_fp: the code that did the rounding counted the hex
// digits in the mantissa, which gave the wrong answer when the number of
// mantissa bits is not a multiple of four.  For the x87 format (64 bits) that
// meant that a precision of 15 did no rounding and printed 16 digits.  See
// musl commits cfa0a54c and 24ebbbde.

#if defined(GOFFICE_WITH_LONG_DOUBLE) && LDBL_MANT_DIG == 64
// The expected output for the number 1.<frac63>, with 63 bits after the
// binary point, formatted with "%.<p>La" (or "%La" for p < 0).
static char *
hex_expected (guint64 frac63, int p, gboolean neg)
{
	const guint64 one = 1;
	// The 63 bits as 16 hex digits.
	guint64 digits = frac63 << 1;
	guint64 lead = 1;
	GString *res = g_string_new (neg ? "-0x" : "0x");
	int nd;

	if (p < 0) {
		// Print everything but trailing zeros
		nd = 16;
		while (nd > 0 && ((digits >> (64 - 4 * nd)) & 15) == 0)
			nd--;
	} else if (p >= 16) {
		nd = p;  // All digits, and then zeros
	} else {
		guint64 q, rem, half, total;
		gboolean up;

		if (p == 0) {
			q = 0;
			rem = digits;
			half = one << 63;
		} else {
			int sh = 64 - 4 * p;
			q = digits >> sh;
			rem = digits & ((one << sh) - 1);
			half = one << (sh - 1);
		}
		// The digit that decides ties is the last one kept, or the
		// leading 1 if there are none.
		up = rem > half || (rem == half && ((p == 0 ? lead : q) & 1));
		total = (lead << (4 * p)) | q;
		if (up)
			total++;
		lead = total >> (4 * p);
		digits = p == 0 ? 0 : total << (64 - 4 * p);
		nd = p;
	}

	g_string_append_printf (res, "%d", (int)lead);
	if (nd > 0) {
		g_string_append_c (res, '.');
		for (int i = 0; i < nd; i++) {
			int dgt = i < 16 ? (int)((digits >> (60 - 4 * i)) & 15) : 0;
			g_string_append_c (res, "0123456789abcdef"[dgt]);
		}
	}
	g_string_append (res, "p+0");

	return g_string_free (res, FALSE);
}

static void
test_hex_ld_one (guint64 frac63, int p)
{
	long double x = 1.0L + ldexpl ((long double)frac63, -63);
	char fmt[20];
	char *expected;

	if (p < 0)
		strcpy (fmt, "La");
	else
		sprintf (fmt, ".%dLa", p);

	expected = hex_expected (frac63, p, FALSE);
	test1ld (fmt, x, expected);
	g_free (expected);

	expected = hex_expected (frac63, p, TRUE);
	test1ld (fmt, -x, expected);
	g_free (expected);
}

static void
test_hex_ld (void)
{
	static const guint64 fracs[] = {
		0,
		1,
		G_GUINT64_CONSTANT (0x4000000000000000), // 1.8
		G_GUINT64_CONSTANT (0x7123456789abcdef),
		G_GUINT64_CONSTANT (0x7fffffffffffffff), // Just below 2
		G_GUINT64_CONSTANT (0x5555555555555555),
	};
	GRand *rand = g_rand_new_with_seed (42);

	for (unsigned ui = 0; ui < G_N_ELEMENTS (fracs); ui++)
		for (int p = -1; p <= 18; p++)
			test_hex_ld_one (fracs[ui], p);

	for (int i = 0; i < 200; i++) {
		guint64 frac63 = (((guint64)g_rand_int (rand) << 32) |
				  g_rand_int (rand)) >> 1;
		for (int p = -1; p <= 18; p++)
			test_hex_ld_one (frac63, p);
	}

	// Exact ties, with the last kept digit both odd and even.
	for (int p = 0; p <= 15; p++) {
		for (int i = 0; i < 20; i++) {
			guint64 q = ((guint64)g_rand_int (rand) << 32) |
				g_rand_int (rand);
			guint64 half = G_GUINT64_CONSTANT (1) << (63 - 4 * p);
			guint64 digits;

			if (p == 0)
				digits = half;
			else
				digits = ((q >> (4 * p)) << (64 - 4 * p)) | half;
			test_hex_ld_one (digits >> 1, p);
		}
	}

	g_rand_free (rand);

	// A few spelled out.  The mantissa 1.7123456789abcdef (63 bits after
	// the point) is 0x1.e2468acf13579bde as 16 hex digits.
	{
		long double x = 1.0L + ldexpl
			((long double)G_GUINT64_CONSTANT (0x7123456789abcdef), -63);
		test1ld ("La", x, "0x1.e2468acf13579bdep+0");
		test1ld (".16La", x, "0x1.e2468acf13579bdep+0");
		test1ld (".15La", x, "0x1.e2468acf13579bep+0");
		test1ld (".14La", x, "0x1.e2468acf13579cp+0");
		test1ld (".17La", x, "0x1.e2468acf13579bde0p+0");
	}
	test1ld (".0La", 1.5L, "0x2p+0");
	test1ld (".0La", 1.25L, "0x1p+0");
	test1ld (".0La", 2.5L, "0x1p+1");
}
#endif

static void
test_hex (void)
{
	// Ties: the digit before the rounding position decides
	test1d (".1a", 1.09375, "0x1.2p+0");      // 0x1.18 -> odd 1, round up
	test1d (".1a", 1.03125, "0x1.0p+0");      // 0x1.08 -> even 0, stay
	test1d (".1a", 1.15625, "0x1.2p+0");      // 0x1.28 -> even 2, stay
	test1d (".0a", 1.5, "0x2p+0");            // leading 1 is odd
	test1d (".0a", 1.25, "0x1p+0");
	test1d (".0a", -1.5, "-0x2p+0");
	test1d (".0a", 1.75, "0x2p+0");

	// Not ties
	test1d (".3a", 1.0 / 3, "0x1.555p-2");
	test1d (".3a", 2.0 / 3, "0x1.555p-1");
	test1d (".1a", 1.99609375, "0x2.0p+0");   // 0x1.ff carries into lead
	test1d (".1a", -1.99609375, "-0x2.0p+0");
	test1d (".2a", 1.99609375, "0x1.ffp+0");

	// Padding
	test1d (".4a", 1.5, "0x1.8000p+0");
	test1d (".20a", 1.5, "0x1.80000000000000000000p+0");

	// No precision
	test1d ("a", 1.0, "0x1p+0");
	test1d ("a", 0.5, "0x1p-1");
	test1d ("a", 1.5, "0x1.8p+0");
	test1d ("a", -255.5, "-0x1.ffp+7");
	test1d ("A", 255.5, "0X1.FFP+7");
	test1d (".1A", 1.09375, "0X1.2P+0");

#if defined(GOFFICE_WITH_LONG_DOUBLE) && LDBL_MANT_DIG == 64
	test_hex_ld ();
#endif
}


// Sign, width and padding with the shortest representation.  They used to be
// ignored, except that '+' worked for f-notation but not for e-notation.
static void
test_shortest_flags (void)
{
	test1d ("+!g", 1.5, "+1.5");
	test1d ("+!g", 1e30, "+1e+30");
	test1d ("+!e", 1.5, "+1.5e+00");
	test1d ("+!f", 1.5, "+1.5");
	test1d ("+!g", -1.5, "-1.5");
	test1d ("+!g", 0.0, "+0");
	test1d ("+!E", 1e-30, "+1E-30");

	test1d ("!10g", 1.5, "       1.5");
	test1d ("!10f", 1.5, "       1.5");
	test1d ("!10e", 1.5, "   1.5e+00");
	test1d ("-!10g", 1.5, "1.5       ");
	test1d ("-!10e", 1.5, "1.5e+00   ");
	test1d ("!010g", 1.5, "00000001.5");
	test1d ("!010g", -1.5, "-0000001.5");
	test1d ("+!010g", 1.5, "+0000001.5");
	test1d ("!012f", -1.5e-5, "-0000.000015");
	test1d ("!010e", 1.5, "0001.5e+00");
	test1d ("-!010g", 1.5, "1.5       ");	// '-' wins over '0'
	test1d ("+!10g", 1.5, "      +1.5");

	// Exact halfway cases.  A lone '!' rounds to even, '^' rounds
	// away from zero.  The exact value here is 16.0000152587890625.
	test1d ("!g", 16.0000152587890625, "16.000015258789062");
	test1d ("!^g", 16.0000152587890625, "16.000015258789063");
	test1d ("!^G", 16.0000152587890625, "16.000015258789063");

	// A width that is too small does not truncate
	test1d ("!5g", 1e30, "1e+30");
	test1d ("!3g", 1e30, "1e+30");
	test1d ("!1g", 12345.0, "12345");

	// Not finite: no zero padding
	test1d ("!10g", INFINITY, "       inf");
	test1d ("!010g", INFINITY, "       inf");
	test1d ("!8g", -INFINITY, "    -inf");
	test1d ("+!g", INFINITY, "+inf");

	// Without '!' these go through the digit generator, which must not
	// be fooled into thinking infinity is finite (valgrind's long double
	// has no range beyond that of double).
	test1d ("g", INFINITY, "inf");
	test1d ("G", INFINITY, "INF");
	test1d ("f", -INFINITY, "-inf");
	test1d ("e", INFINITY, "inf");
	test1d ("10e", INFINITY, "       inf");
	test1d ("-10f", INFINITY, "inf       ");
	test1d ("+g", INFINITY, "+inf");
	test1d ("g", (double)NAN, "nan");
	test1d ("G", (double)NAN, "NAN");
	{
		// Not test1d: its sanity check cannot work for NaN
		GString *res = g_string_new (NULL);
		go_dtoa (res, "-!8g", (double)NAN);
		if (!g_str_equal (res->str, "nan     ")) {
			g_printerr ("Failed for NaN \"-!8g\" (got \"%s\")\n", res->str);
			fail++;
		}
		g_string_free (res, TRUE);
	}

	// The same flags without '!' are of course the usual printf ones
	test1d ("+g", 1e30, "+1e+30");
	test1d ("010g", -1.5, "-0000001.5");

#ifdef GOFFICE_WITH_LONG_DOUBLE
	test1ld ("+!Lg", 1.5L, "+1.5");
	test1ld ("+!Le", 1.5L, "+1.5e+00");
	test1ld ("!10Lg", 1.5L, "       1.5");
	test1ld ("!010Lg", -1.5L, "-0000001.5");
#endif
}

// '*' for width and precision.
static void
test_star (void)
{
	struct { const char *fmt; int w; int p; const char *want; } cases[] = {
		{ "*g", 8, 0, "     1.5" },
		{ "*g", -8, 0, "1.5     " },
		{ "-*g", -8, 0, "1.5     " },
		{ "*.*f", 8, 2, "    1.50" },
		{ "*.*f", 8, -1, "1.500000" },
		{ "*.*f", 0, 0, "2" },
		{ "!*g", 8, 0, "     1.5" },
		{ "0*.*f", 8, 2, "00001.50" },
	};

	for (unsigned ui = 0; ui < G_N_ELEMENTS (cases); ui++) {
		GString *res = g_string_new (NULL);
		const char *fmt = cases[ui].fmt;
		if (strstr (fmt, ".*"))
			go_dtoa (res, fmt, cases[ui].w, cases[ui].p, 1.5);
		else
			go_dtoa (res, fmt, cases[ui].w, 1.5);
		if (!g_str_equal (res->str, cases[ui].want)) {
			g_printerr ("Failed for \"%s\" with %d and %d (got \"%s\", expected \"%s\")\n",
				    fmt, cases[ui].w, cases[ui].p,
				    res->str, cases[ui].want);
			fail++;
		}
		g_string_free (res, TRUE);
	}
}

// Invalid formats
static int n_critical;

static void
count_critical (const gchar *domain, GLogLevelFlags level,
		const gchar *message, gpointer user_data)
{
	n_critical++;
}

static void
test_bad_format (const char *fmt)
{
	GString *res = g_string_new ("X");
	GLogFunc old_handler;
	GLogLevelFlags old_fatal;

	old_fatal = g_log_set_always_fatal (G_LOG_FATAL_MASK);
	old_handler = g_log_set_default_handler (count_critical, NULL);
	n_critical = 0;
	go_dtoa (res, fmt, 1.5, 1.5);
	g_log_set_default_handler (old_handler, NULL);
	g_log_set_always_fatal (old_fatal);

	if (n_critical != 1) {
		g_printerr ("Failed for \"%s\" (expected one critical warning, got %d)\n",
			    fmt, n_critical);
		fail++;
	}
	// In particular, no 0 and no NUL byte
	if (res->len != 1 || !g_str_equal (res->str, "X")) {
		g_printerr ("Failed for \"%s\" (destination was changed to \"%s\")\n",
			    fmt, res->str);
		fail++;
	}
	g_string_free (res, TRUE);
}

static void
test_bad_formats (void)
{
	// No conversion.
	test_bad_format ("");
	test_bad_format (".3");
	test_bad_format ("10");
	test_bad_format ("+");
	test_bad_format ("!");
	test_bad_format (".");
	test_bad_format ("-10.5");

	// Things printf has, but which we do not
	test_bad_format ("lf");
	test_bad_format ("#.3g");
	test_bad_format (" g");
	test_bad_format ("'g");
	test_bad_format ("d");
	test_bad_format ("xg");

	// Flags go first
	test_bad_format ("10!g");
	test_bad_format (".3+g");

	// Numbers that are too big, including ones that overflow an int
	test_bad_format ("1000000000g");
	test_bad_format ("99999999999g");
	test_bad_format ("99999999999999999999999g");
	test_bad_format (".1000000000g");
	test_bad_format (".99999999999g");

#ifndef GOFFICE_WITH_LONG_DOUBLE
	test_bad_format ("Lg");
	test_bad_format ("!Lg");
#endif
#ifndef GOFFICE_WITH_DECIMAL64
	test_bad_format ("Dg");
	test_bad_format ("!Dg");
#endif
}


// go_dtoa appends.  Padding must be inserted relative to the start of the
// new text and must leave what was already in the string alone.
static void
test_padding_appends (void)
{
	static const struct {
		const char *fmt;
		double d;
		const char *expected;
	} cases[] = {
		{ "!10g",   1.5, "abc       1.5" },
		{ "-!10g",  1.5, "abc1.5       " },
		{ "!010g", -1.5, "abc-0000001.5" },
		{ "+!010g", 1.5, "abc+0000001.5" },
		{ "!1g",    1.5, "abc1.5" },
	};

	for (unsigned ui = 0; ui < G_N_ELEMENTS (cases); ui++) {
		GString *res = g_string_new ("abc");
		go_dtoa (res, cases[ui].fmt, cases[ui].d);
		if (!g_str_equal (res->str, cases[ui].expected)) {
			g_printerr ("Failed appending \"%s\" to \"abc\" "
				    "(got \"%s\", expected \"%s\")\n",
				    cases[ui].fmt, res->str,
				    cases[ui].expected);
			fail++;
		}
		g_string_free (res, TRUE);
	}
}

/*
 * Rounding of doubles.  go_dtoa has to round the exact decimal expansion
 * of the double correctly regardless of how "long double" arithmetic
 * behaves, since valgrind and some other environments compute it in double
 * precision.  These are all expected strings that do not depend on libc.
 */
static void
test_double_rounding (void)
{
	// Slightly above or below a decimal tie: no tie rule involved
	test1d (".0f", 2.7, "3");
	test1d (".0f", 796.5429842800002, "797");
	test1d (".1f", 796.5429842800002, "796.5");
	test1d (".3f", 796.5429842800002, "796.543");
	test1d (".3e", 796.5429842800002, "7.965e+02");
	test1d (".10e", 796.5429842800002, "7.9654298428e+02");
	test1d (".2f", 1.005, "1.00");   // 1.00499999999999989...
	test1d (".2f", 2.675, "2.67");   // 2.67499999999999982...
	test1d (".1f", 0.15, "0.1");     // 0.1499999999999999944...
	test1d (".1f", 0.35, "0.3");     // 0.34999999999999997...
	test1d (".1f", 0.45, "0.5");     // 0.450000000000000011...
	test1d (".0f", 0.5000000000000001, "1");
	test1d (".0f", 0.49999999999999994, "0");
	test1d (".0f", 1.5000000000000002, "2");
	test1d (".0f", 2.4999999999999996, "2");

	// Rounding up with the previous digit even and odd, and carrying
	test1d (".1f", 0.96, "1.0");
	test1d (".1f", 9.96, "10.0");
	test1d (".2f", 99.995000000000005, "100.00");
	test1d (".3g", 999.5000000000001, "1e+03");
	test1d (".3g", 999.4999999999999, "999");

	// Exact ties, even and odd preceding digit, and negatives
	test1d (".1f", 0.25, "0.2");
	test1d (".1f", 0.75, "0.8");
	test1d (".1f", -0.25, "-0.2");
	test1d (".1f", -0.75, "-0.8");
	test1d ("^.1f", 0.25, "0.3");
	test1d ("^.1f", -0.25, "-0.3");
	test1d (".2f", 0.125, "0.12");
	test1d (".2f", 0.375, "0.38");
	test1d (".0f", 1e15 + 0.5, "1000000000000000");
	test1d (".0f", 1e15 + 1.5, "1000000000000002");
}

#ifdef __GLIBC__
/*
 * Compare with glibc's printf, which is exact for doubles.  Cover random
 * values, values just next to a decimal tie, and exact binary ties.
 */
static void
test_double_vs_printf (void)
{
	static const char * const fmts[] = {
		".0f", ".1f", ".2f", ".3f", ".5f", ".10f",
		".0e", ".3e", ".10e", ".1g", ".5g", ".15g", ".17g"
	};
	GRand *grand = g_rand_new_with_seed (17);
	int mismatches = 0;

	for (int i = 0; i < 20000; i++) {
		double d;

		switch (i % 4) {
		case 0:
			d = g_rand_double (grand) * 1000;
			break;
		case 1:
			d = g_rand_int_range (grand, 0, 100000) / 100.0 + 0.005;
			break;
		case 2:
			d = ldexp (g_rand_double (grand),
				   g_rand_int_range (grand, -60, 60));
			break;
		default:
			d = g_rand_int_range (grand, -1000, 1000) / 8.0;
			break;
		}

		for (unsigned f = 0; f < G_N_ELEMENTS (fmts); f++) {
			GString *res = g_string_new (NULL);
			char gfmt[20], expected[512];

			// ',' means ASCII decimal point, whatever the locale
			char *ofmt = g_strconcat (",", fmts[f], NULL);
			go_dtoa (res, ofmt, d);
			g_free (ofmt);

			sprintf (gfmt, "%%%s", fmts[f]);
			g_ascii_formatd (expected, sizeof (expected), gfmt, d);
			if (strcmp (res->str, expected) != 0) {
				if (mismatches++ < 10)
					g_printerr ("Failed for %a \"%s\" "
						    "(got \"%s\", expected \"%s\")\n",
						    d, fmts[f], res->str,
						    expected);
			}
			g_string_free (res, TRUE);
		}
	}
	if (mismatches)
		fail++;

	g_rand_free (grand);
}
#endif


// ---------------------------------------------------------------------
// f-notation of the shortest representation.
//
// go_dtoa used to format "!f" (and "!g" for 1e-4 <= |x| < 1e17) by taking
// the shortest digits from ryu, counting them, and then asking the musl
// code for the exact value with just that many decimals.  That gave the
// same digits, with one exception: for exact powers of two the interval of
// numbers that read back as the number is asymmetric.  The correctly
// rounded decimal with as many digits as the shortest one can then be just
// outside it, in which case the old result did not read back as the
// original number at all.
//
// The result is now made by moving the decimal point of ryu's digits.
// The one thing that is not done that way is integers from 2^54 (2^65 for
// long double) up to 1e17 (1e21), where every number is even and not all
// digits of the exact value are significant.  There we still print the
// exact value, as was always done.  Beyond 1e17 (1e21) we print the
// shortest digits followed by zeros.

static char *
repeat_string (const char *prefix, char c, size_t n, const char *suffix)
{
	GString *s = g_string_new (prefix);
	for (size_t i = 0; i < n; i++)
		g_string_append_c (s, c);
	g_string_append (s, suffix);
	return g_string_free (s, FALSE);
}

// Compare go_dtoa's result with expected, without test1d's sanity check
// (which is not locale aware).
static void
test_str (const char *fmt, double d, const char *expected)
{
	GString *res = g_string_new (NULL);
	go_dtoa (res, fmt, d);
	if (!g_str_equal (res->str, expected)) {
		g_printerr ("Failed for %a \"%s\" (got \"%s\", expected \"%s\")\n",
			    d, fmt, res->str, expected);
		fail++;
	}
	g_string_free (res, TRUE);
}

static void
test_shortest_fnotation_exact (void)
{
	char *s;

	test1d ("!g", 1.0, "1");
	test1d ("!g", 15.0, "15");
	test1d ("!g", 150.0, "150");
	test1d ("!g", 1.5, "1.5");
	test1d ("!g", 12.5, "12.5");
	test1d ("!g", 123456.789, "123456.789");
	test1d ("!g", 0.5, "0.5");
	test1d ("!g", 0.0015, "0.0015");
	test1d ("!g", 0.0001, "0.0001");
	test1d ("!g", 0.00012345, "0.00012345");
	test1d ("!g", 1e-5, "1e-05");
	test1d ("!g", 1e15, "1000000000000000");
	test1d ("!g", 1e16, "10000000000000000");
	test1d ("!g", 1e17, "1e+17");
	test1d ("!g", -1.5, "-1.5");
	test1d ("!g", -0.0015, "-0.0015");
	test1d ("!g", -15.0, "-15");
	test1d ("!g", 0.0, "0");
	test1d ("!g", -0.0, "-0");
	test1d ("!f", 0.0, "0");
	test1d ("!f", -0.0, "-0");
	test1d ("!G", 1e-5, "1E-05");

	// From 2^54 up to 1e17 all digits of the exact integer are printed,
	// not just the shortest ones.
	test1d ("!g", ldexp (1, 54), "18014398509481984");
	test1d ("!g", ldexp (1, 55), "36028797018963968");
	test1d ("!g", 8.219730488010134e16, "82197304880101344");
	test1d ("!g", -4.105011644320775e16, "-41050116443207752");
	test1d ("!g", 2.109793591122499e16, "21097935911224992");
	test1d ("!f", 8.219730488010134e16, "82197304880101344");
	test1d ("!f", -2.109793591122499e16, "-21097935911224992");
	test1d ("+!g", 8.219730488010134e16, "+82197304880101344");
	test1d ("!22g", 8.219730488010134e16, "     82197304880101344");
	test1d ("!022g", -8.219730488010134e16, "-000082197304880101344");
	test1d ("-!20g", 8.219730488010134e16, "82197304880101344   ");
	// The upper end of that range: the largest double below 1e17, and
	// 1e17 itself, which is where 'g' switches to e-notation.
	test1d ("!g", nextafter (1e17, 0), "99999999999999984");
	test1d ("!g", 1e17, "1e+17");
	test1d ("!f", nextafter (1e17, 0), "99999999999999984");
	// And the lower end: below 2^54 the shortest digits are the exact ones
	test1d ("!g", nextafter (ldexp (1, 54), 0), "18014398509481982");
	test1d ("!g", 9007199254740991.0, "9007199254740991");
	test1d ("!g", 9007199254740992.0, "9007199254740992");
	test1d ("!g", 4503599627370495.5, "4503599627370495.5");

	// 'f' never uses an exponent
	test1d ("!f", 1e-5, "0.00001");
	test1d ("!f", -1.5e-7, "-0.00000015");
	test1d ("!f", 1.25e-10, "0.000000000125");
	test1d ("!f", 1e17, "100000000000000000");
	// Beyond 1e17 it is the shortest digits followed by zeros, not the
	// exact value (which is 12344999999999999737856)
	test1d ("!f", 1.2345e22, "12345000000000000000000");
	test1d ("!f", 1e22, "10000000000000000000000");
	test1d ("!f", 1.5e22, "15000000000000000000000");
	test1d ("!f", 1.2345e22, "12345000000000000000000");
	test1d ("!F", 1.5, "1.5");

	// Extremes: all digits are the shortest ones, followed by zeros.
	s = repeat_string ("1", '0', 300, "");
	test1d ("!f", 1e300, s);
	g_free (s);
	s = repeat_string ("17976931348623157", '0', 292, "");
	test1d ("!f", DBL_MAX, s);
	g_free (s);
	s = repeat_string ("-17976931348623157", '0', 292, "");
	test1d ("!f", -DBL_MAX, s);
	g_free (s);
	s = repeat_string ("0.", '0', 323, "5");
	test1d ("!f", 4.9406564584124654e-324, s);	// Smallest denormal
	g_free (s);
	s = repeat_string ("0.", '0', 307, "22250738585072014");
	test1d ("!f", DBL_MIN, s);
	g_free (s);

	// Exact powers of two: the correctly rounded 16 digit decimal does not
	// read back as the number, but the shortest one does.
	s = repeat_string ("0.", '0', 306, "7120236347223045");
	test1d ("!f", ldexp (1, -1017), s);
	g_free (s);
	s = repeat_string ("0.", '0', 303, "7291122019556398");
	test1d ("!f", ldexp (1, -1007), s);
	g_free (s);
	s = repeat_string ("-0.", '0', 288, "8209073602596753");
	test1d ("!f", -ldexp (1, -957), s);
	g_free (s);

	// Flags still work on top of that
	test1d ("+!f", 1e22, "+10000000000000000000000");
	test1d ("!25f", 1e22, "  10000000000000000000000");
	test1d ("!012f", -1.5e-5, "-0000.000015");
	test1d ("-!8f", 0.0015, "0.0015  ");
	test1d ("+!g", 0.0015, "+0.0015");
	test1d ("+!g", -0.0, "-0");

#ifdef GOFFICE_WITH_LONG_DOUBLE
	test1ld ("!Lg", 1.5L, "1.5");
	test1ld ("!Lg", 0.0015L, "0.0015");
	test1ld ("!Lg", 1e-5L, "1e-05");
	test1ld ("!Lg", 1e20L, "100000000000000000000");
	test1ld ("!Lg", 1e21L, "1e+21");
	test1ld ("!Lf", 1e-5L, "0.00001");
	test1ld ("!Lf", -1.5e-7L, "-0.00000015");
	test1ld ("!Lf", 0.0L, "0");
	test1ld ("!Lf", -0.0L, "-0");
	test1ld ("!Lf", 12345678901234567890.0L, "12345678901234567890");
	if (long_double_is_real () && LDBL_MANT_DIG == 64) {
		// From 2^65 up to 1e21 all digits of the exact integer are printed.
		test1ld ("!Lg", ldexpl (1, 64), "18446744073709551616");
		test1ld ("!Lg", ldexpl (1, 65), "36893488147419103232");
		test1ld ("!Lg", ldexpl (1, 66), "73786976294838206464");
		test1ld ("!Lf", -0x1.fedcba9876543p+68L, "-588984041891241852928");
		test1ld ("+!Lg", 0x1.fedcba9876543p+68L, "+588984041891241852928");
		test1ld ("!Lg", nextafterl (1e21L, 0), "999999999999999999936");
		test1ld ("!Lg", 1e21L, "1e+21");
		test1ld ("!Lf", 1e21L, "1000000000000000000000");
		// Beyond that: shortest digits and zeros
		test1ld ("!Lf", 1e22L, "10000000000000000000000");
	}
	if (long_double_is_real ()) {
		s = repeat_string ("1", '0', 4000, "");
		test1ld ("!Lf", 1e4000L, s);
		g_free (s);
	}
#endif
}

// The decimal separator comes from the locale unless ',' is given.
static void
test_shortest_fnotation_locale (void)
{
	static const struct {
		const char *name;
		const char *dec;
	} locs[] = {
		{ "de_DE.UTF-8", "," },
		{ "de_DE.utf8", "," },
		{ "ps_AF.UTF-8", "\xd9\xab" },	// Two-byte U+066B
		{ "ps_AF.utf8", "\xd9\xab" },
	};
	gboolean done_single = FALSE, done_multi = FALSE;

	for (unsigned i = 0; i < G_N_ELEMENTS (locs); i++) {
		const char *dec = locs[i].dec;
		gboolean multi = (strlen (dec) > 1);
		char *s;

		if (multi ? done_multi : done_single)
			continue;
		if (!go_setlocale (LC_ALL, locs[i].name))
			continue;
		if (!g_str_equal (go_locale_get_decimal ()->str, dec)) {
			go_setlocale (LC_ALL, "C");
			continue;
		}
		if (multi) done_multi = TRUE; else done_single = TRUE;

		s = g_strconcat ("1", dec, "5", NULL);
		test_str ("!g", 1.5, s);
		test_str ("!f", 1.5, s);
		g_free (s);
		s = g_strconcat ("-0", dec, "0015", NULL);
		test_str ("!g", -0.0015, s);
		g_free (s);
		s = g_strconcat ("0", dec, "00001", NULL);
		test_str ("!f", 1e-5, s);
		g_free (s);
		s = g_strconcat ("123456", dec, "789", NULL);
		test_str ("!g", 123456.789, s);
		g_free (s);
		s = g_strconcat ("+0", dec, "0015", NULL);
		test_str ("+!g", 0.0015, s);
		g_free (s);
		// No decimal separator when there are no decimals
		test_str ("!g", 15.0, "15");
		test_str ("!f", 1e22, "10000000000000000000000");
		test_str ("!g", 0.0, "0");
		// e-notation uses the locale's separator too
		s = g_strconcat ("1", dec, "5e+30", NULL);
		test_str ("!g", 1.5e30, s);
		g_free (s);
		// Width counts characters, not bytes
		s = g_strconcat ("  1", dec, "5", NULL);
		test_str ("!5g", 1.5, s);
		g_free (s);
		s = g_strconcat ("001", dec, "5", NULL);
		test_str ("!05g", 1.5, s);
		g_free (s);
		// ',' always means ASCII
		test_str (",!g", 1.5, "1.5");
		test_str (",!f", 1.5e-5, "0.000015");
		test_str (",!g", 1.5e30, "1.5e+30");

		go_setlocale (LC_ALL, "C");
	}

	if (!done_single && !done_multi)
		g_printerr ("No test locale with a special decimal separator is "
			    "installed; skipping locale tests\n");
}

// Significant digits of a plain decimal number "[-]ddd[.ddd]" with trailing
// zeros removed, and the decimal exponent of the first of them.  Zero gives
// "0" and 0.
static char *
plain_digits (const char *s, int *pexp)
{
	GString *dig = g_string_new (NULL);
	int nint = 0, idx = 0, first = -1;
	gboolean after_point = FALSE;

	if (*s == '-') s++;
	for (; *s; s++) {
		if (*s == '.') {
			after_point = TRUE;
			continue;
		}
		g_assert (g_ascii_isdigit (*s));
		if (!after_point) nint++;
		if (first < 0 && *s != '0')
			first = idx;
		if (first >= 0)
			g_string_append_c (dig, *s);
		idx++;
	}
	if (first < 0) {
		g_string_assign (dig, "0");
		*pexp = 0;
	} else {
		while (dig->len > 1 && dig->str[dig->len - 1] == '0')
			g_string_truncate (dig, dig->len - 1);
		*pexp = nint - 1 - first;
	}
	return g_string_free (dig, FALSE);
}

// The same for "[-]d[.ddd]e[+-]xx"
static char *
sci_digits (const char *s, int *pexp)
{
	GString *dig = g_string_new (NULL);
	const char *epos = strpbrk (s, "eE");

	g_assert (epos);
	if (*s == '-') s++;
	for (; s < epos; s++)
		if (*s != '.')
			g_string_append_c (dig, *s);
	while (dig->len > 1 && dig->str[dig->len - 1] == '0')
		g_string_truncate (dig, dig->len - 1);
	*pexp = atoi (epos + 1);
	return g_string_free (dig, FALSE);
}

// Check a "!f" result against the "!e" one for the same number.
static void
check_fnotation_vs_enotation (const char *fres, const char *eres,
			      const char *what)
{
	char *fdig, *edig;
	int fexp, eexp;
	const char *p = fres;
	gboolean ok = TRUE;

	if (*p == '-') p++;
	if (!*p) ok = FALSE;
	// Leading zeros only as in "0" and "0.xxx"
	if (ok && p[0] == '0' && p[1] && p[1] != '.') ok = FALSE;
	// No trailing point, no trailing zeros after a point
	if (ok && strchr (p, '.')) {
		size_t l = strlen (p);
		if (p[l - 1] == '.' || p[l - 1] == '0') ok = FALSE;
	}
	if (ok && (strchr (fres, 'e') || strchr (fres, 'E')))
		ok = FALSE;
	if (ok && (*fres == '-') != (*eres == '-'))
		ok = FALSE;

	fdig = plain_digits (fres, &fexp);
	edig = sci_digits (eres, &eexp);
	if (ok && !g_str_equal (fdig, edig))
		ok = FALSE;
	if (ok && !g_str_equal (fdig, "0") && fexp != eexp)
		ok = FALSE;
	if (!ok) {
		g_printerr ("Inconsistent %s: f-notation \"%s\" vs e-notation \"%s\"\n",
			    what, fres, eres);
		fail++;
	}
	g_free (fdig);
	g_free (edig);
}

static void
test_shortest_fnotation_one (double d)
{
	GString *f = g_string_new (NULL);
	GString *e = g_string_new (NULL);
	GString *g = g_string_new (NULL);
	char what[64];

	if (!isfinite (d) || d == 0)
		goto done;

	go_dtoa (f, ",!f", d);
	go_dtoa (e, ",!e", d);
	go_dtoa (g, ",!g", d);
	g_snprintf (what, sizeof what, "%a", d);

	if (go_strtod (f->str, NULL) != d) {
		g_printerr ("Round-trip failure for !f of %s (got \"%s\")\n",
			    what, f->str);
		fail++;
	}
	{
		int exp;
		char *dig = sci_digits (e->str, &exp);
		g_free (dig);
		if (fabs (d) >= ldexp (1, DBL_MANT_DIG + 1) && exp < 17) {
			// All digits of the exact integer, as printf has them.
			char *exact = g_strdup_printf ("%.0f", d);
			if (!g_str_equal (f->str, exact)) {
				g_printerr ("!f of %s should be the exact integer "
					    "\"%s\" (got \"%s\")\n",
					    what, exact, f->str);
				fail++;
			}
			g_free (exact);
		} else {
			check_fnotation_vs_enotation (f->str, e->str, what);
		}
	}

	// 'g' is either the e-notation or the f-notation.
	if (!g_str_equal (g->str, f->str)) {
		int exp;
		char *dig = sci_digits (e->str, &exp);
		g_free (dig);
		if (exp >= -4 && exp < 17) {
			g_printerr ("!g and !f differ for %s: \"%s\" vs \"%s\"\n",
				    what, g->str, f->str);
			fail++;
		}
	}

	// Oracle: the old way of doing this, via the musl code.
	if (fabs (d) < 1e17) {
		int exp;
		char *dig = sci_digits (e->str, &exp);
		int ndec = strlen (dig) - 1;
		GString *old = g_string_new (NULL);
		go_dtoa (old, ",.*f", MAX (0, ndec - exp), d);
		if (!g_str_equal (old->str, f->str) &&
		    !(fabs (frexp (d, &exp)) == 0.5 &&
		      go_strtod (old->str, NULL) != d)) {
			// A difference is only acceptable for a power of two
			// for which the old rendering was not even valid.
			g_printerr ("!f differs from the %%.*f rendering for %s: "
				    "\"%s\" vs \"%s\"\n",
				    what, f->str, old->str);
			fail++;
		}
		g_string_free (old, TRUE);
		g_free (dig);
	}

done:
	g_string_free (f, TRUE);
	g_string_free (e, TRUE);
	g_string_free (g, TRUE);
}

#ifdef GOFFICE_WITH_LONG_DOUBLE
static void
test_shortest_fnotation_one_ld (long double d)
{
	GString *f = g_string_new (NULL);
	GString *e = g_string_new (NULL);
	char what[64];

	if (!isfinite (d) || d == 0)
		goto done;

	go_dtoa (f, ",!Lf", d);
	go_dtoa (e, ",!Le", d);
	g_snprintf (what, sizeof what, "%La", d);

	{
		int exp;
		char *dig = sci_digits (e->str, &exp);
		g_free (dig);
		if (fabsl (d) >= ldexpl (1, LDBL_MANT_DIG + 1) && exp < 21) {
			char *exact = g_strdup_printf ("%.0Lf", d);
			if (!g_str_equal (f->str, exact)) {
				g_printerr ("!Lf of %s should be the exact integer "
					    "\"%s\" (got \"%s\")\n",
					    what, exact, f->str);
				fail++;
			}
			g_free (exact);
		} else {
			check_fnotation_vs_enotation (f->str, e->str, what);
		}
	}

	// Oracle, as above.
	if (fabsl (d) < 1e21L) {
		int exp;
		char *dig = sci_digits (e->str, &exp);
		int ndec = strlen (dig) - 1;
		GString *old = g_string_new (NULL);
		go_dtoa (old, ",.*Lf", MAX (0, ndec - exp), d);
		if (!g_str_equal (old->str, f->str) &&
		    !(fabsl (frexpl (d, &exp)) == 0.5L &&
		      go_strtold (old->str, NULL) != d)) {
			g_printerr ("!Lf differs from the %%.*Lf rendering for %s: "
				    "\"%s\" vs \"%s\"\n",
				    what, f->str, old->str);
			fail++;
		}
		g_string_free (old, TRUE);
		g_free (dig);
	}

done:
	g_string_free (f, TRUE);
	g_string_free (e, TRUE);
}
#endif

static void
test_shortest_fnotation_random (void)
{
	GRand *grand = g_rand_new_with_seed (20260209);

	// Powers of two and neighbours over the whole range of exponents
	for (int p = -1074; p <= 1023; p++) {
		double p2 = ldexp (1, p);
		test_shortest_fnotation_one (p2);
		test_shortest_fnotation_one (nextafter (p2, go_pinf));
		test_shortest_fnotation_one (nextafter (p2, go_ninf));
		test_shortest_fnotation_one (-p2);
	}

	// Powers of ten
	for (int p = -323; p <= 308; p++) {
		double p10 = go_pow10 (p);
		test_shortest_fnotation_one (p10);
		test_shortest_fnotation_one (nextafter (p10, go_pinf));
		test_shortest_fnotation_one (nextafter (p10, go_ninf));
	}

	// Anything at all
	for (int i = 0; i < 200000; i++) {
		guint64 bits = ((guint64)g_rand_int (grand) << 32) | g_rand_int (grand);
		double d;
		memcpy (&d, &bits, sizeof d);
		test_shortest_fnotation_one (d);
	}

	// The range where the f-notation is used for 'g', with many digits
	for (int i = 0; i < 200000; i++) {
		double d = g_rand_double_range (grand, 1e-4, 1e17);
		test_shortest_fnotation_one (d);
	}
	for (int i = 0; i < 100000; i++) {
		double d = g_rand_double_range (grand, 0.5, 1.0) *
			go_pow10 (g_rand_int_range (grand, -4, 18));
		test_shortest_fnotation_one (d);
	}

	// Around 2^54 to 1e17, where "exact" and "shortest" part ways, and
	// the edges of that range
	for (int i = 0; i < 100000; i++) {
		double d = ldexp (g_rand_double_range (grand, 1, 2),
				  g_rand_int_range (grand, 50, 58));
		test_shortest_fnotation_one (d);
		test_shortest_fnotation_one (-d);
	}
	for (int i = 0; i < 20000; i++) {
		double d = g_rand_double_range (grand, 1e16, 1.0000001e17);
		test_shortest_fnotation_one (d);
	}
	{
		double edges[] = { ldexp (1, 53), ldexp (1, 54), 1e16, 1e17 };
		for (unsigned i = 0; i < G_N_ELEMENTS (edges); i++) {
			double x = edges[i], y = edges[i];
			for (int k = 0; k < 20; k++) {
				x = nextafter (x, go_pinf);
				y = nextafter (y, go_ninf);
				test_shortest_fnotation_one (x);
				test_shortest_fnotation_one (y);
			}
		}
	}

#ifdef GOFFICE_WITH_LONG_DOUBLE
	if (long_double_is_real ()) {
		for (int p = -16445; p <= 16383; p += 7) {
			long double p2 = ldexpl (1, p);
			test_shortest_fnotation_one_ld (p2);
			test_shortest_fnotation_one_ld (-p2);
		}
		for (int i = 0; i < 50000; i++) {
			guint64 m = ((guint64)g_rand_int (grand) << 32) | g_rand_int (grand);
			long double d = ldexpl ((long double)(m | (1ULL << 63)),
						g_rand_int_range (grand, -80, 20));
			test_shortest_fnotation_one_ld (d);
		}
		for (int i = 0; i < 20000; i++) {
			long double d = g_rand_double_range (grand, 0.5, 1.0) *
				go_pow10 (g_rand_int_range (grand, -4, 22));
			test_shortest_fnotation_one_ld (d);
		}
		// Around 2^65 to 1e21, and the edges of that range
		for (int i = 0; i < 50000; i++) {
			guint64 m = ((guint64)g_rand_int (grand) << 32) | g_rand_int (grand);
			long double d = ldexpl ((long double)(m | (1ULL << 63)),
						g_rand_int_range (grand, -2, 8));
			test_shortest_fnotation_one_ld (d);
			test_shortest_fnotation_one_ld (-d);
		}
		{
			long double edges[] = { ldexpl (1, 64), ldexpl (1, 65), 1e20L, 1e21L };
			for (unsigned i = 0; i < G_N_ELEMENTS (edges); i++) {
				long double x = edges[i], y = edges[i];
				for (int k = 0; k < 20; k++) {
					x = nextafterl (x, go_pinf);
					y = nextafterl (y, go_ninf);
					test_shortest_fnotation_one_ld (x);
					test_shortest_fnotation_one_ld (y);
				}
			}
		}
	}
#endif

	g_rand_free (grand);
}

// ---------------------------------------------------------------------
// Exact ties in the shortest representation.  A tie happens when the exact
// binary value has one digit more than the shortest representation and that
// digit is a 5.  The oracle uses printf, which is exact, to detect that and
// go_strtod to see which of the two neighbours read back as the number.

// Reduce "d.ddd0000e+XX" to its significant digits and exponent.
static int
split_enotation (const char *s, char *digits)
{
	int n = 0;
	if (*s == '-')
		s++;
	for (; *s != 'e'; s++)
		if (g_ascii_isdigit (*s))
			digits[n++] = *s;
	while (n > 1 && digits[n - 1] == '0')
		n--;
	digits[n] = 0;
	return atoi (s + 1);
}

// The first len digits of xd, plus one unit in the last place if up, in
// the form go_dtoa uses for e-notation
static char *
neighbour (gboolean neg, const char *xd, int e, int len, gboolean up)
{
	char d[100];
	int i = len - 1;

	memcpy (d, xd, len);
	d[len] = 0;
	if (up) {
		while (i >= 0 && d[i] == '9')
			d[i--] = '0';
		if (i >= 0)
			d[i]++;
		else {
			strcpy (d, "1");
			e++;
		}
	}
	for (i = strlen (d) - 1; i > 0 && d[i] == '0'; i--)
		d[i] = 0;

	return g_strdup_printf ("%s%c%s%se%+03d", neg ? "-" : "",
				d[0], d[1] ? "." : "", d + 1, e);
}

static gboolean
reads_back (const char *s, long double d, gboolean is_ld)
{
#ifdef GOFFICE_WITH_LONG_DOUBLE
	if (is_ld)
		return go_strtold (s, NULL) == d;
#endif
	return go_strtod (s, NULL) == (double)d;
}

// Returns TRUE if d was an exact tie between two valid candidates
static gboolean
test_shortest_tie_one (long double d, gboolean is_ld)
{
	GString *even = g_string_new (NULL);
	GString *away = g_string_new (NULL);
	char exact[100], xd[100];
	int xe, nx;
	gboolean tie = FALSE;

	if (is_ld) {
#ifdef GOFFICE_WITH_LONG_DOUBLE
		go_dtoa (even, ",!Le", d);
		go_dtoa (away, ",!^Le", d);
		snprintf (exact, sizeof exact, "%.60Le", d);
#else
		abort ();
#endif
	} else {
		go_dtoa (even, ",!e", (double)d);
		go_dtoa (away, ",!^e", (double)d);
		snprintf (exact, sizeof exact, "%.60e", (double)d);
	}
	xe = split_enotation (exact, xd);
	nx = strlen (xd);

	// A tie needs a final 5 and a shortest length of nx-1 digits,
	// that is, nothing with nx-2 digits may read back.  (Longer
	// expansions than 30 digits cannot be ties.)
	if (nx >= 3 && nx <= 30 && xd[nx - 1] == '5') {
		char *s[4];
		for (int i = 0; i < 4; i++)
			s[i] = neighbour (d < 0, xd, xe,
					  nx - (i < 2 ? 1 : 2), i & 1);

		if (reads_back (s[0], d, is_ld) &&
		    reads_back (s[1], d, is_ld) &&
		    !reads_back (s[2], d, is_ld) &&
		    !reads_back (s[3], d, is_ld)) {
			// '^' goes away from zero; otherwise to even
			const char *seven = s[(xd[nx - 2] - '0') & 1];
			tie = TRUE;
			if (!g_str_equal (away->str, s[1]) ||
			    !g_str_equal (even->str, seven)) {
				g_printerr ("Tie failure for %s: got \"%s\" and "
					    "\"%s\", expected \"%s\" and \"%s\"\n",
					    exact, even->str, away->str,
					    seven, s[1]);
				fail++;
			}
		}
		for (int i = 0; i < 4; i++)
			g_free (s[i]);
	}

	// Without a tie '^' must make no difference
	if (!tie && !g_str_equal (even->str, away->str)) {
		g_printerr ("'^' changed non-tie %s: \"%s\" vs \"%s\"\n",
			    exact, even->str, away->str);
		fail++;
	}

	g_string_free (even, TRUE);
	g_string_free (away, TRUE);
	return tie;
}

static void
test_shortest_ties (void)
{
	GRand *grand = g_rand_new_with_seed (42);
	int ties = 0;

	// Last kept digit even, so the modes differ
	test1d ("!g", -16.0000152587890625, "-16.000015258789062");
	test1d ("!^g", -16.0000152587890625, "-16.000015258789063");
	test1d ("!f", 16.0000152587890625, "16.000015258789062");
	test1d ("!^f", 16.0000152587890625, "16.000015258789063");
	test1d ("!e", 16.0000152587890625, "1.6000015258789062e+01");
	test1d ("!^e", 16.0000152587890625, "1.6000015258789063e+01");
	// Last kept digit odd: both go up
	test1d ("!g", 16.0000457763671875, "16.000045776367188");
	test1d ("!^g", 16.0000457763671875, "16.000045776367188");
#ifdef GOFFICE_WITH_LONG_DOUBLE
	// 16 + 2^-19 = 16.0000019073486328125
	test1ld ("!Lg", 16.0000019073486328125L, "16.000001907348632812");
	test1ld ("!^Lg", 16.0000019073486328125L, "16.000001907348632813");
#endif

	for (int i = 0; i < 200000; i++) {
		guint64 m = ((guint64)g_rand_int (grand) << 32) | g_rand_int (grand);
		int shift = g_rand_int_range (grand, 0, 12);
		int p = g_rand_int_range (grand, -30, 12);
		double d = ldexp ((double)((m >> (11 + shift)) | 1), p);

		ties += test_shortest_tie_one (i & 1 ? -d : d, FALSE);
#ifdef GOFFICE_WITH_LONG_DOUBLE
		if (long_double_is_real ()) {
			long double ld = ldexpl ((long double)((m >> shift) | 1), p);
			ties += test_shortest_tie_one (i & 1 ? -ld : ld, TRUE);
		}
#endif
	}

	// Make sure the sweep is not vacuous
	if (ties < 100) {
		g_printerr ("Only %d ties tested\n", ties);
		fail++;
	}

	g_rand_free (grand);
}


int
main (void)
{
	GRand *grand;

	libgoffice_init ();
	(void)test1d_fail;

	test1d (".15g", ldexp(1, -44), "5.6843418860808e-14");
	test1d (".16g", ldexp(1, -44), "5.684341886080801e-14");
	test1d (".17g", ldexp(1, -44), "5.6843418860808015e-14");

	test_ties ();
	test_padding_appends ();
	test_double_rounding ();
#ifdef __GLIBC__
	test_double_vs_printf ();
#endif
	test_hex ();
	test_shortest_flags ();
	test_shortest_ties ();
	test_star ();
	test_bad_formats ();
	test_shortest_fnotation_exact ();
	test_shortest_fnotation_locale ();
	test_shortest_fnotation_random ();

	for (int p = -1; p >= -1021; p--) {
		double p2 = ldexp(1, p);
		test1d_shortest (p2);
		test1d_shortest (nextafter (p2, go_pinf));
		test1d_shortest (nextafter (p2, go_ninf));
	}

	for (int i = -99999; i <= 99999; i++)
		test1d_shortest (i);

	for (int i = 1; i <= 50; i++) {
		test1d_shortest (go_pow10 (i));
		test1d_shortest (-go_pow10 (i));
	}

	for (int n = -9999; n <= 9999; n++) {
		for (int ld = 0; ld <= 10; ld++) {
			test1d_shortest (n / go_pow10 (ld));
		}
	}

	grand = g_rand_new ();

	for (int i = 0; i < 100000; i++) {
		double n = g_rand_int_range (grand, -9999, +9999);
		double d = go_pow10 (g_rand_int_range (grand, 0, 10));
		test1d_shortest (n / d);
	}

	for (int i = 0; i < 100000; i++) {
		double d = g_rand_double (grand) * 1e10;
		test1d_shortest (d);
	}

	g_rand_free (grand);

	return fail;
}
