/*
 * Combinatorial tests: every combination of the flags that are defined for
 * a conversion, a set of widths, a set of precisions and a set of values.
 */

#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>

#include "tester.h"

#define MAX_SUBSETS 32

/* every subset of `chars`, in the order the bits count up */
static int subsets(const char *chars, char out[MAX_SUBSETS][8]) {
	int k = strlen(chars);
	int n = 1 << k;

	for (int mask = 0; mask < n; mask++) {
		int len = 0;
		for (int b = 0; b < k; b++)
			if (mask & (1 << b))
				out[mask][len++] = chars[b];
		out[mask][len] = 0;
	}
	return (n);
}

static void make_fmt(char *fmt, const char *flags, const char *width,
                     const char *prec, const char *len, char conv) {
	snprintf(fmt, 64, "[%%%s%s%s%s%c]", flags, width, prec, len, conv);
}

/* ------------------------------------------------------------------------ */

static const char *g_widths[] = {"", "1", "2", "5", "12", "25"};
static const char *g_precs[] = {"", ".", ".0", ".1", ".3", ".8", ".15"};
#define N_WIDTHS (int)(sizeof(g_widths) / sizeof(g_widths[0]))
#define N_PRECS (int)(sizeof(g_precs) / sizeof(g_precs[0]))

void test_grid_int(void) {
	static const int vals[] = {0,   1,       -1,      7,       -7,     42,
	                           -42, 100,     -100,    99999,   -99999, INT_MAX,
	                           INT_MIN, INT_MIN + 1};
	static const char convs[] = "di";
	char flags[MAX_SUBSETS][8];
	char fmt[64];
	int nf = subsets("-+ 0", flags);

	for (int c = 0; convs[c]; c++)
		for (int f = 0; f < nf; f++)
			for (int w = 0; w < N_WIDTHS; w++)
				for (int p = 0; p < N_PRECS; p++) {
					make_fmt(fmt, flags[f], g_widths[w], g_precs[p], "",
					         convs[c]);
					for (size_t v = 0; v < sizeof(vals) / sizeof(*vals); v++)
						check(0, fmt, vals[v]);
				}
}

void test_grid_unsigned(void) {
	static const unsigned vals[] = {0,     1,          7,          8,
	                                10,    15,         16,         255,
	                                256,   0777,       0xabcdef,   0x80000000u,
	                                INT_MAX, UINT_MAX - 1, UINT_MAX};
	static const char convs[] = "uxXo";
	char flags[MAX_SUBSETS][8];
	char fmt[64];
	int nf;

	for (int c = 0; convs[c]; c++) {
		/* '#' is undefined for %u */
		nf = subsets(convs[c] == 'u' ? "-0" : "-0#", flags);
		for (int f = 0; f < nf; f++)
			for (int w = 0; w < N_WIDTHS; w++)
				for (int p = 0; p < N_PRECS; p++) {
					make_fmt(fmt, flags[f], g_widths[w], g_precs[p], "",
					         convs[c]);
					for (size_t v = 0; v < sizeof(vals) / sizeof(*vals); v++)
						check(0, fmt, vals[v]);
				}
	}
}

void test_grid_char(void) {
	static const int vals[] = {0, 1, ' ', 'a', 'Z', '~', '\n', 127, 128, 255,
	                           -1, 300};
	static const char *widths[] = {"", "0", "1", "2", "3", "10", "42"};
	char flags[MAX_SUBSETS][8];
	char fmt[64];
	int nf = subsets("-", flags);

	for (int f = 0; f < nf; f++)
		for (size_t w = 0; w < sizeof(widths) / sizeof(*widths); w++) {
			if (!strcmp(widths[w], "0"))
				continue; /* "%0c" would be the 0 flag, undefined */
			make_fmt(fmt, flags[f], widths[w], "", "", 'c');
			for (size_t v = 0; v < sizeof(vals) / sizeof(*vals); v++)
				check(0, fmt, vals[v]);
		}
}

void test_grid_string(void) {
	static const char *vals[] = {
		"",
		"a",
		"ab",
		"hello",
		"hello world",
		"tabs\tand\nnewlines",
		"\xff\x80 high bytes",
		"%d %s not formats",
		"a string that is quite a bit longer than every width used here",
		NULL,
	};
	static const char *widths[] = {"", "1", "2", "5", "6", "11", "30", "70"};
	static const char *precs[] = {"",   ".",  ".0", ".1", ".2", ".5",
	                              ".6", ".7", ".11", ".50", ".100"};
	char flags[MAX_SUBSETS][8];
	char fmt[64];
	int nf = subsets("-", flags);

	for (int f = 0; f < nf; f++)
		for (size_t w = 0; w < sizeof(widths) / sizeof(*widths); w++)
			for (size_t p = 0; p < sizeof(precs) / sizeof(*precs); p++) {
				make_fmt(fmt, flags[f], widths[w], precs[p], "", 's');
				for (size_t v = 0; v < sizeof(vals) / sizeof(*vals); v++)
					check(0, fmt, vals[v]);
			}
}

void test_grid_pointer(void) {
	int local;
	static int stat;
	void *vals[] = {
		NULL,        (void *)1,          (void *)0xf,        (void *)0x10,
		&local,      &stat,              (void *)test_grid_pointer,
		(void *)0xdeadbeef,              (void *)0x100000000,
		(void *)INTPTR_MAX,              (void *)INTPTR_MIN,
		(void *)UINTPTR_MAX,
	};
	static const char *widths[] = {"", "1", "3", "5", "6", "10", "14",
	                               "18", "19", "20", "40"};
	char flags[MAX_SUBSETS][8];
	char fmt[64];
	int nf = subsets("-", flags);

	for (int f = 0; f < nf; f++)
		for (size_t w = 0; w < sizeof(widths) / sizeof(*widths); w++) {
			make_fmt(fmt, flags[f], widths[w], "", "", 'p');
			for (size_t v = 0; v < sizeof(vals) / sizeof(*vals); v++)
				check(0, fmt, vals[v]);
		}
}

/* ------------------------------------------------------------------------ */

/* Every length modifier on every integer conversion, against values chosen to
 * sit on the boundaries of each type. The argument is passed with the type
 * the modifier expects. */
static void check_len(const char *fmt, const char *len, long long v) {
	if (!strcmp(len, "l"))
		check(0, fmt, (long)v);
	else if (!strcmp(len, "ll"))
		check(0, fmt, v);
	else if (!strcmp(len, "z"))
		check(0, fmt, (size_t)v);
	else
		check(0, fmt, (int)v);
}

void test_grid_length(void) {
	static const long long vals[] = {
		0,          1,          -1,         127,        128,
		-128,       -129,       255,        256,        32767,
		32768,      -32768,     -32769,     65535,      65536,
		INT_MAX,    INT_MIN,    UINT_MAX,   (long long)UINT_MAX + 1,
		LLONG_MAX,  LLONG_MIN,  LLONG_MIN + 1, 0x0123456789abcdefLL,
		-0x0123456789abcdefLL,
	};
	static const char *lens[] = {"hh", "h", "", "l", "ll", "z"};
	static const char *widths[] = {"", "25"};
	static const char *precs[] = {"", ".0", ".22"};
	static const char convs[] = "diuxXo";
	static const char *iflags[] = {"", "-", "+", " ", "0"};
	static const char *uflags[] = {"", "-", "0", "#"};
	char fmt[64];

	for (int c = 0; convs[c]; c++) {
		const int is_signed = convs[c] == 'd' || convs[c] == 'i';
		const char **flags = is_signed ? iflags : uflags;
		const int nf = is_signed ? 5 : (convs[c] == 'u' ? 3 : 4);
		for (size_t l = 0; l < sizeof(lens) / sizeof(*lens); l++)
			for (int f = 0; f < nf; f++)
				for (size_t w = 0; w < sizeof(widths) / sizeof(*widths); w++)
					for (size_t p = 0; p < sizeof(precs) / sizeof(*precs);
					     p++) {
						make_fmt(fmt, flags[f], widths[w], precs[p], lens[l],
						         convs[c]);
						for (size_t v = 0; v < sizeof(vals) / sizeof(*vals);
						     v++)
							check_len(fmt, lens[l], vals[v]);
					}
	}
}

/* ------------------------------------------------------------------------ */

void test_grid_float(void) {
	static const double vals[] = {
		0.0,     -0.0,   1.0,      -1.0,     0.5,   -2.5,     3.14159265,
		-0.001,  0.0049, 99.995,   123456.5, 1e-9,  1e15,     -987654.321,
		INFINITY, -INFINITY, NAN,
	};
	static const char *widths[] = {"", "6", "30"};
	static const char *precs[] = {"", ".0", ".1", ".5", ".14"};
	static const char convs[] = "fF";
	char flags[MAX_SUBSETS][8];
	char fmt[64];
	int nf = subsets("-+ 0#", flags);

	for (int c = 0; convs[c]; c++)
		for (int f = 0; f < nf; f++)
			for (size_t w = 0; w < sizeof(widths) / sizeof(*widths); w++)
				for (size_t p = 0; p < sizeof(precs) / sizeof(*precs); p++) {
					/* %F is only checked on a smaller grid */
					if (convs[c] == 'F' && (w == 1 || p > 1))
						continue;
					make_fmt(fmt, flags[f], widths[w], precs[p], "",
					         convs[c]);
					for (size_t v = 0; v < sizeof(vals) / sizeof(*vals); v++)
						check(0, fmt, vals[v]);
				}
}
