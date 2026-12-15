/*
 * ft_printf tester - shared framework
 *
 * Every test runs ft_printf / ft_vdprintf in a forked child (so a crash,
 * infinite loop or runaway allocation only fails that one test), captures
 * what it writes and what it returns, and compares both to libc.
 */

#ifndef TESTER_H
#define TESTER_H

#include <stdarg.h>
#include <stddef.h>

#include "ft_printf.h"

#define OUT_MAX (1 << 20)

typedef enum e_cap {
	CAP_FD,     /* child writes to child_fd(); anything on stdout is a bug */
	CAP_STDOUT, /* child writes to stdout, which is captured */
} t_cap;

typedef struct s_result {
	const char *err; /* crash / timeout description, or NULL */
	const char *out; /* captured output (at most OUT_MAX bytes kept) */
	long out_len;    /* real number of bytes written */
	const char *stray;
	long stray_len; /* bytes written to stdout in CAP_FD mode */
	int ret[4];     /* values passed to child_exit */
} t_result;

typedef struct s_opts {
	int verbose;
	int show_all;
	unsigned seed;
	int fuzz_n;
} t_opts;

extern t_opts g_opt;
extern char g_exp[OUT_MAX];

/* low level: fork a child, collect what it did */
int child_start(t_cap cap);
int child_fd(void);
void child_exit(int r0, int r1) __attribute__((noreturn));
void child_wait(t_result *res);

/* reporting */
void expect(int line, const char *label, const char *exp, int exp_len,
            const t_result *res);
void verdict(int line, const char *label, int ok, const char *why);

/* compare ft_vdprintf(fd, fmt, ...) against vsnprintf(fmt, ...) */
void check(int line, const char *fmt, ...);
void vcheck(int line, const char *fmt, va_list ap);

#define T(...) check(__LINE__, __VA_ARGS__)

/* compare ft_printf(fmt, ...) on stdout against snprintf(fmt, ...) */
#define TP(fmt, ...)                                                      \
	do {                                                                  \
		t_result r_;                                                      \
		int el_ = snprintf(g_exp, OUT_MAX, fmt, ##__VA_ARGS__);           \
		if (child_start(CAP_STDOUT))                                      \
			child_exit(ft_printf(fmt, ##__VA_ARGS__), 0);                 \
		child_wait(&r_);                                                  \
		expect(__LINE__, fmt, g_exp, el_, &r_);                           \
	} while (0)

/* tiny deterministic PRNG (same sequence on every machine) */
unsigned rnd(void);
unsigned rnd_below(unsigned n);
void rnd_seed(unsigned seed);

/* sections, one per function */
void test_text(void);
void test_char(void);
void test_string(void);
void test_pointer(void);
void test_int(void);
void test_unsigned(void);
void test_hex(void);
void test_octal(void);
void test_length(void);
void test_star(void);
void test_mixed(void);
void test_float(void);
void test_float_round(void);
void test_grid_int(void);
void test_grid_unsigned(void);
void test_grid_char(void);
void test_grid_string(void);
void test_grid_pointer(void);
void test_grid_length(void);
void test_grid_float(void);
void test_many_args(void);
void test_buffer(void);
void test_api(void);
void test_errors(void);
void test_fuzz(void);
void test_fuzz_multi(void);
void test_ub(void);
void test_extra(void);

#endif
