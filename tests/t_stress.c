/*
 * Many arguments, outputs bigger than the internal buffer, the public
 * ft_printf entry point and error handling.
 */

#include <fcntl.h>
#include <limits.h>
#include <math.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "tester.h"

void test_many_args(void) {
	T("%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d", 1, 2, 3, 4, 5, 6, 7,
	  8, 9, 10, 11, 12, 13, 14, 15, 16);
	T("%s%s%s%s%s%s%s%s%s%s%s%s", "a", "b", "c", "d", "e", "f", "g", "h", "i",
	  "j", "k", "l");
	T("%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c", 'a', 'b', 'c', 'd', 'e', 'f',
	  'g', 'h', 'i', 'j', 'k', 'l', 'm', 'n', 'o', 'p', 'q', 'r', 's', 't');
	T("%f %f %f %f %f %f %f %f %f %f %f %f", 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0,
	  8.0, 9.0, 10.0, 11.0, 12.0);
	T("%lld %lld %lld %lld %lld %lld %lld %lld", LLONG_MIN, LLONG_MAX, 0LL,
	  -1LL, 1LL, LLONG_MIN, LLONG_MAX, 42LL);
	T("%p %p %p %p %p %p %p %p", (void *)1, (void *)2, (void *)3, (void *)4,
	  (void *)5, (void *)6, (void *)7, (void *)0);
	/* ints and doubles travel in different registers: interleave them so
	 * both overflow onto the stack */
	T("%d %f %d %f %d %f %d %f %d %f %d %f %d %f %d %f %d %f %d %f", 1, 1.5,
	  2, 2.5, 3, 3.5, 4, 4.5, 5, 5.5, 6, 6.5, 7, 7.5, 8, 8.5, 9, 9.5, 10, 10.5);
	T("%f %f %f %f %f %f %f %f %f %d %s %c", 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7,
	  0.8, 0.9, 42, "after doubles", '!');
	T("%d %s %c %u %x %X %o %p %f %hhd %hd %ld %lld %zu %F %i", -1, "s", 'c',
	  2u, 0xau, 0xbu, 8u, (void *)0x10, 1.25, 300, 70000, LONG_MIN, LLONG_MAX,
	  (size_t)7, -2.75, 9);
	T("%.*d %.*s %.*f %.*x %.*u", 3, 1, 2, "abc", 1, 2.25, 5, 0xffu, 0, 0u);
	T("%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d", 0, 1,
	  2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21,
	  22, 23, 24, 25, 26, 27, 28, 29, 30, 31);
}

static char *repeat(char c, size_t n) {
	char *s = malloc(n + 1);

	if (!s)
		exit(2);
	memset(s, c, n);
	s[n] = 0;
	return (s);
}

void test_buffer(void) {
	static const size_t sizes[] = {4094, 4095, 4096, 4097, 4098, 8191,
	                               8192, 8193, 10000, 65536, 200000};
	static const int widths[] = {4094, 4095, 4096, 4097, 8192, 12345, 100000};
	static char fmt[64];
	char *s;

	/* long literals (no conversions at all) */
	for (size_t i = 0; i < sizeof(sizes) / sizeof(*sizes); i++) {
		s = repeat('a', sizes[i]);
		s[sizes[i] / 2] = 'M';
		s[sizes[i] - 1] = 'Z';
		check(0, s);
		free(s);
	}
	/* long strings through %s */
	for (size_t i = 0; i < sizeof(sizes) / sizeof(*sizes); i++) {
		s = repeat('b', sizes[i]);
		s[sizes[i] - 1] = 'Z';
		T("%s", s);
		T("<%s>", s);
		T("%s|%s", s, s);
		T("%.4096s|", s);
		T("%.100s", s);
		free(s);
	}
	/* conversions that straddle the 4096 boundary */
	for (int pad = 4080; pad <= 4100; pad++) {
		s = repeat('c', pad);
		snprintf(fmt, sizeof(fmt), "%%s%%d|%%s|%%x");
		T(fmt, s, 123456789, "str", 0xdeadbeefu);
		T("%s%%%c%%", s, 'X');
		T("%s%p", s, (void *)0xabcdef);
		T("%s%.3f", s, M_PI);
		T("%s%-10d|", s, -42);
		free(s);
	}
	/* a literal %% sitting right on the boundary */
	for (int pad = 4090; pad <= 4100; pad++) {
		s = repeat('d', pad + 8);
		memcpy(s + pad, "%%%%end", 8);
		check(0, s);
		free(s);
	}
	/* huge widths and precisions */
	for (size_t i = 0; i < sizeof(widths) / sizeof(*widths); i++) {
		snprintf(fmt, sizeof(fmt), "[%%%dd]", widths[i]);
		T(fmt, 42);
		snprintf(fmt, sizeof(fmt), "[%%-%dd]", widths[i]);
		T(fmt, -42);
		snprintf(fmt, sizeof(fmt), "[%%0%dd]", widths[i]);
		T(fmt, -42);
		snprintf(fmt, sizeof(fmt), "[%%.%dd]", widths[i]);
		T(fmt, 42);
		snprintf(fmt, sizeof(fmt), "[%%#.%dx]", widths[i]);
		T(fmt, 0xabu);
		snprintf(fmt, sizeof(fmt), "[%%%ds]", widths[i]);
		T(fmt, "str");
		snprintf(fmt, sizeof(fmt), "[%%-%ds]", widths[i]);
		T(fmt, "str");
		snprintf(fmt, sizeof(fmt), "[%%%dc]", widths[i]);
		T(fmt, 'c');
		snprintf(fmt, sizeof(fmt), "[%%-%dc]", widths[i]);
		T(fmt, 'c');
		snprintf(fmt, sizeof(fmt), "[%%%dp]", widths[i]);
		T(fmt, (void *)0x1234);
		snprintf(fmt, sizeof(fmt), "[%%%d.2f]", widths[i]);
		T(fmt, 3.14159);
		snprintf(fmt, sizeof(fmt), "[%%.%df]", widths[i]);
		T(fmt, 1.0 / 3.0);
	}
	T("%4095s%c", "", 'X');
	T("%4096s%c", "", 'X');
	T("%2000d%2000d%2000d", 1, 2, 3);
	T("%5000d|%5000s|%5000c", 1, "two", '3');
	T("%f", 1e300);
	T("%.1000f", 1.0);
}

/* ------------------------------------------------------------------------ */

/* small helper, keeps the va_list plumbing out of test_api */
static int vd(int fd, const char *fmt, ...) {
	va_list ap;
	int r;

	va_start(ap, fmt);
	r = ft_vdprintf(fd, fmt, ap);
	va_end(ap);
	return (r);
}

static int vd_devnull(int fd) {
	/* returns 0 only if the count is right; nothing must reach stdout */
	return (vd(fd, "%s %d", "abc", 12345) == 9 ? 0 : -2);
}

void test_api(void) {
	t_result r;
	int null_fd;

	TP("");
	TP("hello");
	TP("hello\n");
	TP("%%");
	TP("%d", 42);
	TP("%d", INT_MIN);
	TP("%i|%u|%x|%X|%o", -1, 1u, 255u, 255u, 8u);
	TP("%c", 'a');
	TP("[%c]", 0);
	TP("%s", "string");
	TP("%s", (char *)NULL);
	TP("%p", (void *)0x2a);
	TP("%p", (void *)0);
	TP("%f", 2.5);
	TP("%lld", LLONG_MIN);
	TP("[%-8s|%08.3d|%#x]", "abc", -5, 0u);
	TP("%.*s", 3, "abcdef");
	TP("%5000d", 1);

	/* three calls in the same process: nothing may leak from one call to the
	 * next (static buffers, va_list misuse...) */
	if (child_start(CAP_STDOUT)) {
		int a = ft_printf("first %d|", 1);
		int b = ft_printf("%s|", "second");
		int c = ft_printf("%c%c%c", 't', 'h', 'r');
		child_exit(a + b + c, (a == 8) + (b == 7) * 2 + (c == 3) * 4);
	}
	child_wait(&r);
	expect(__LINE__, "3 consecutive ft_printf calls", "first 1|second|thr", 18,
	       &r);
	verdict(__LINE__, "3 consecutive ft_printf calls: each return value",
	        !r.err && r.ret[1] == 7, "one of the calls returned a wrong count");

	if (child_start(CAP_STDOUT)) {
		int total = 0;
		for (int i = 0; i < 500; i++)
			total += ft_printf("%d,", i % 10);
		child_exit(total, 0);
	}
	child_wait(&r);
	{
		static char exp[1001];
		for (int i = 0; i < 500; i++) {
			exp[i * 2] = '0' + i % 10;
			exp[i * 2 + 1] = ',';
		}
		expect(__LINE__, "500 consecutive ft_printf calls", exp, 1000, &r);
	}

	/* ft_vdprintf writes to the fd it is given and nowhere else */
	if (child_start(CAP_FD)) {
		null_fd = open("/dev/null", O_WRONLY);
		child_exit(vd_devnull(null_fd), 0);
	}
	child_wait(&r);
	expect(__LINE__, "ft_vdprintf to /dev/null returns the count", "", 0, &r);
}

void test_errors(void) {
	t_result r;

	/* NULL format: libc's behaviour is undefined, ft_printf must not crash
	 * and must return -1 */
	if (child_start(CAP_STDOUT))
		child_exit(ft_printf(NULL), 0);
	child_wait(&r);
	verdict(__LINE__, "ft_printf(NULL) returns -1", !r.err && r.ret[0] == -1,
	        r.err ? r.err : "did not return -1");
	verdict(__LINE__, "ft_printf(NULL) writes nothing", !r.err && !r.out_len,
	        "wrote something");

	/* write errors must be reported */
	if (child_start(CAP_STDOUT)) {
		close(STDOUT_FILENO);
		child_exit(ft_printf("hello %d", 42), 0);
	}
	child_wait(&r);
	verdict(__LINE__, "ft_printf with stdout closed returns -1",
	        !r.err && r.ret[0] == -1, r.err ? r.err : "did not return -1");

	if (child_start(CAP_FD))
		child_exit(vd(-1, "hello"), 0);
	child_wait(&r);
	verdict(__LINE__, "ft_vdprintf(-1, ...) returns -1",
	        !r.err && r.ret[0] == -1, r.err ? r.err : "did not return -1");

	if (child_start(CAP_FD))
		child_exit(vd(4242, "%s", "x"), 0);
	child_wait(&r);
	verdict(__LINE__, "ft_vdprintf on an unopened fd returns -1",
	        !r.err && r.ret[0] == -1, r.err ? r.err : "did not return -1");

	if (child_start(CAP_FD)) {
		int fd = open("/dev/null", O_RDONLY);
		child_exit(vd(fd, "%d", 1), 0);
	}
	child_wait(&r);
	verdict(__LINE__, "ft_vdprintf on a read-only fd returns -1",
	        !r.err && r.ret[0] == -1, r.err ? r.err : "did not return -1");

	if (child_start(CAP_FD)) {
		int p[2];
		if (pipe(p) == 0) {
			close(p[0]);
			signal(SIGPIPE, SIG_IGN);
			child_exit(vd(p[1], "%s", "into a closed pipe"), 0);
		}
		child_exit(-1, 0);
	}
	child_wait(&r);
	verdict(__LINE__, "ft_vdprintf into a broken pipe returns -1",
	        !r.err && r.ret[0] == -1, r.err ? r.err : "did not return -1");

	/* an empty format writes nothing, so it cannot fail: libc returns 0 */
	if (child_start(CAP_STDOUT)) {
		close(STDOUT_FILENO);
		child_exit(ft_printf(""), 0);
	}
	child_wait(&r);
	verdict(__LINE__, "ft_printf(\"\") with stdout closed returns 0 like libc",
	        !r.err && r.ret[0] == 0,
	        r.err ? r.err : "did not return 0 (a write of 0 bytes failed?)");

	/* widths / precisions that do not fit in an int: libc returns -1 */
	T("%2147483648d", 1);
	T("%99999999999d", 1);
	T("%.2147483648d", 1);
	T("%.99999999999s", "abc");
	T("abc%4294967296d", 1);
	T("%2147483648s", "x");
	T("%-2147483648c", 'x');
	T("%.4294967297f", 1.0);
	/* total output > INT_MAX: libc returns -1 */
	T("%2147483647d%d", 1, 2);
	T("%2147483000s%2147483000s", "a", "b");
}

/* ------------------------------------------------------------------------ */

/* Undefined by the C standard: glibc's behaviour is used as the reference.
 * Only run when asked for ("./tester ub"). */
void test_ub(void) {
	T("%5%");
	T("%-5%|");
	T("%05%");
	T("[%#d]", 42);
	T("[%#i]", -42);
	T("[%#u]", 42u);
	T("[%#c]", 'a');
	T("[%#s]", "str");
	T("[%#p]", (void *)0x2a);
	T("[%+u]", 42u);
	T("[% u]", 42u);
	T("[%+x]", 42u);
	T("[% X]", 42u);
	T("[%+o]", 8u);
	T("[%+c]", 'a');
	T("[% c]", 'a');
	T("[%+s]", "str");
	T("[% s]", "str");
	T("[%+p]", (void *)0x2a);
	T("[% p]", (void *)0x2a);
	T("[%05c]", 'a');
	T("[%05s]", "str");
	T("[%05p]", (void *)0x2a);
	T("[%.3c]", 'a');
	T("[%.3p]", (void *)0x2a);
	T("[%.20p]", (void *)0x2a);
	T("[%.0p]", (void *)0);
	T("[%lc]", 'a');
	T("[%hhs]", "str");
	T("[%llp]", (void *)1);
	T("[%hhf]", 1.0);
}

/* Standard printf features the 42 subject does not ask for.
 * Only run when asked for ("./tester extra"). */
void test_extra(void) {
	T("[%*d]", 5, 42);
	T("[%*d]", -5, 42);
	T("[%-*d]", 5, 42);
	T("[%*.*d]", 8, 4, 42);
	T("[%*s]", 6, "ab");
	T("[%*c]", 3, 'x');
	T("[%*f]", 10, 1.5);
	T("[%e]", 12345.678);
	T("[%E]", 0.000123);
	T("[%g]", 0.0001);
	T("[%G]", 1e20);
	T("[%a]", 1.0);
	T("[%A]", 0.5);
	T("[%jd]", (intmax_t)-1);
	T("[%td]", (ptrdiff_t)-1);
	T("[%Lf]", 1.5L);
	T("[%'d]", 1234567);
	T("[%1$d %1$d]", 7);
}
