/*
 * Random formats built from the subset of printf the 42 subject covers.
 * Only defined behaviour is generated (no '#' on %d, no '0' on %s, ...).
 * The sequence depends only on the seed: ./tester -s 1234 fuzz
 */

#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>

#include "tester.h"

#define FMT_MAX 512

static void add(char *dst, const char *src) {
	strncat(dst, src, FMT_MAX - strlen(dst) - 1);
}

static void add_text(char *dst) {
	static const char *bits[] = {"",  "",  "",   "a",    " ",  "x=",    "%%",
	                             "|", "\n", "\t", "abc ", "%%%%", "\xc3\xa9",
	                             "[", "]",  "-",  "0",    "#",   "  "};
	int n = rnd_below(4);

	while (n--)
		add(dst, bits[rnd_below(sizeof(bits) / sizeof(*bits))]);
}

/* builds "%<flags><width><.prec><len><conv>" for conv; returns the length
 * modifier chosen, so the caller can pass the right argument type */
static const char *add_spec(char *dst, char conv, int allow_len) {
	static const char *ilens[] = {"", "", "", "hh", "h", "l", "ll", "z"};
	const char *allowed = "-";
	const char *len = "";
	char buf[64];
	int pos = 0;

	if (conv == 'd' || conv == 'i')
		allowed = "-+ 0";
	else if (conv == 'u')
		allowed = "-0";
	else if (strchr("xXo", conv))
		allowed = "-0#";
	else if (conv == 'f' || conv == 'F')
		allowed = "-+ 0#";
	buf[pos++] = '%';
	for (int i = rnd_below(4); i > 0; i--)
		buf[pos++] = allowed[rnd_below(strlen(allowed))];
	if (rnd_below(2))
		pos += snprintf(buf + pos, 12, "%u",
		                rnd_below(4) ? rnd_below(16) + 1 : rnd_below(60) + 1);
	if (conv != 'c' && conv != 'p' && rnd_below(2)) {
		if (rnd_below(6) == 0)
			pos += snprintf(buf + pos, 4, ".");
		else
			pos += snprintf(buf + pos, 12, ".%u",
			                rnd_below(4) ? rnd_below(10) : rnd_below(30));
	}
	if (allow_len && strchr("diuxXo", conv)) {
		len = ilens[rnd_below(sizeof(ilens) / sizeof(*ilens))];
		pos += snprintf(buf + pos, 4, "%s", len);
	}
	buf[pos++] = conv;
	buf[pos] = 0;
	add(dst, buf);
	return (len);
}

static long long rnd_int(void) {
	static const long long special[] = {
		0,        1,        -1,        INT_MAX,   INT_MIN,   UINT_MAX,
		LLONG_MAX, LLONG_MIN, SHRT_MAX, SHRT_MIN, CHAR_MAX, CHAR_MIN,
		255,      256,      65535,     65536,
	};
	unsigned long long r;

	switch (rnd_below(5)) {
	case 0:
		return (special[rnd_below(sizeof(special) / sizeof(*special))]);
	case 1:
		return ((long long)rnd_below(200) - 100);
	case 2:
		return ((int)rnd());
	default:
		r = ((unsigned long long)rnd() << 32) | rnd();
		return ((long long)(r >> rnd_below(64)));
	}
}

static double rnd_double(void) {
	static const double special[] = {0.0,  -0.0,   0.5,  -0.5, 1.5,
	                                 2.5,  0.05,   0.125, 1e-7, 0.9999995,
	                                 1e15, -1e15,  M_PI, INFINITY, -INFINITY,
	                                 NAN};
	double d;

	switch (rnd_below(4)) {
	case 0:
		return (special[rnd_below(sizeof(special) / sizeof(*special))]);
	case 1:
		/* a few decimals, the usual "money" values */
		return (((int)rnd_below(2000000) - 1000000) / 100.0);
	default:
		d = (double)rnd() / UINT_MAX;
		d *= pow(10, (int)rnd_below(17) - 6);
		return (rnd_below(2) ? d : -d);
	}
}

static const char *rnd_string(void) {
	static const char *strs[] = {
		"", "a", "hello", "hello world", "with\ttab", "\xff\xfe",
		"%s %d", "0123456789012345678901234567890123456789", NULL,
	};
	return (strs[rnd_below(sizeof(strs) / sizeof(*strs))]);
}

static void *rnd_ptr(void) {
	static int local;
	void *ptrs[] = {NULL, &local, (void *)1, (void *)UINTPTR_MAX,
	                (void *)(uintptr_t)rnd()};
	return (ptrs[rnd_below(sizeof(ptrs) / sizeof(*ptrs))]);
}

static void fuzz_one(char conv) {
	char fmt[FMT_MAX] = "";
	const char *len;
	long long v;

	add_text(fmt);
	len = add_spec(fmt, conv, 1);
	add_text(fmt);
	if (strchr("diuxXo", conv)) {
		v = rnd_int();
		if (!strcmp(len, "l"))
			check(0, fmt, (long)v);
		else if (!strcmp(len, "ll"))
			check(0, fmt, v);
		else if (!strcmp(len, "z"))
			check(0, fmt, (size_t)v);
		else
			check(0, fmt, (int)v);
	} else if (conv == 'c')
		check(0, fmt, (int)rnd_below(256));
	else if (conv == 's')
		check(0, fmt, rnd_string());
	else if (conv == 'p')
		check(0, fmt, rnd_ptr());
	else
		check(0, fmt, rnd_double());
}

void test_fuzz(void) {
	static const char convs[] = "diuxXocspfF";

	rnd_seed(g_opt.seed);
	printf("  seed %u, %d cases\n", g_opt.seed, g_opt.fuzz_n);
	for (int i = 0; i < g_opt.fuzz_n; i++)
		fuzz_one(convs[rnd_below(sizeof(convs) - 1)]);
}

/* Six conversions per format, in a fixed argument order (int, string,
 * double, int, char, pointer) with random specs, to check that the va_list
 * stays in step through a whole format. */
void test_fuzz_multi(void) {
	static const char iconvs[] = "diuxXo";
	char fmt[FMT_MAX];

	rnd_seed(g_opt.seed ^ 0x5eed);
	printf("  seed %u, %d cases\n", g_opt.seed, g_opt.fuzz_n / 3);
	for (int i = 0; i < g_opt.fuzz_n / 3; i++) {
		fmt[0] = 0;
		add_text(fmt);
		add_spec(fmt, iconvs[rnd_below(6)], 0);
		add_text(fmt);
		add_spec(fmt, 's', 0);
		add_text(fmt);
		add_spec(fmt, rnd_below(2) ? 'f' : 'F', 0);
		add_text(fmt);
		add_spec(fmt, iconvs[rnd_below(6)], 0);
		add_text(fmt);
		add_spec(fmt, 'c', 0);
		add_text(fmt);
		add_spec(fmt, 'p', 0);
		add_text(fmt);
		check(0, fmt, (int)rnd_int(), rnd_string(), rnd_double(),
		      (int)rnd_int(), (int)rnd_below(256), rnd_ptr());
	}
}
