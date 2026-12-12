/*
 * ft_printf tester
 *
 * Every test runs ft_vdprintf in a forked child (so a crash or infinite loop
 * only fails that one test), captures what it writes and what it returns,
 * and compares both to the libc reference (vsnprintf).
 *
 * usage: ./tester [-v] [section ...]
 *   -v         also print passing tests
 *   section    only run sections whose name contains one of these words
 */

#include "ft_printf.h"
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define TIMEOUT_SEC 2
#define OUT_MAX (1 << 16)

#define GREEN "\033[32m"
#define RED "\033[31m"
#define YELLOW "\033[33m"
#define BOLD "\033[1m"
#define DIM "\033[2m"
#define RESET "\033[0m"

static int g_verbose;
static int g_pass;
static int g_fail;
static int g_skip_section;
static int g_argc;
static char **g_argv;

/* ------------------------------------------------------------------------ */

static void print_escaped(const char *s, int len) {
	putchar('"');
	for (int i = 0; i < len; i++) {
		unsigned char c = s[i];
		if (c == '\n')
			fputs("\\n", stdout);
		else if (c == '\t')
			fputs("\\t", stdout);
		else if (c == '"' || c == '\\')
			printf("\\%c", c);
		else if (c < 32 || c >= 127)
			printf("\\x%02x", c);
		else
			putchar(c);
	}
	putchar('"');
}

static void section(const char *name) {
	g_skip_section = g_argc > 0;
	for (int i = 0; i < g_argc; i++)
		if (strstr(name, g_argv[i]))
			g_skip_section = 0;
	if (!g_skip_section)
		printf("\n" BOLD "== %s ==" RESET "\n", name);
}

/* Runs ft_vdprintf in a child. Returns a status string on failure, NULL if
 * the child exited cleanly. */
static const char *run_ft(char *out, int *out_len, int *ret, const char *fmt,
                          va_list ap) {
	int out_pipe[2];
	int ret_pipe[2];
	pid_t pid;
	int status;
	static char why[64];

	*out_len = 0;
	*ret = 0;
	if (pipe(out_pipe) || pipe(ret_pipe))
		return ("pipe() failed");
	fflush(stdout);
	pid = fork();
	if (pid < 0)
		return ("fork() failed");
	if (pid == 0) {
		close(out_pipe[0]);
		close(ret_pipe[0]);
		alarm(TIMEOUT_SEC);
		int r = ft_vdprintf(out_pipe[1], fmt, ap);
		if (write(ret_pipe[1], &r, sizeof(r)) < 0)
			_exit(2);
		_exit(0);
	}
	close(out_pipe[1]);
	close(ret_pipe[1]);
	ssize_t n;
	while (*out_len < OUT_MAX &&
	       (n = read(out_pipe[0], out + *out_len, OUT_MAX - *out_len)) > 0)
		*out_len += n;
	if (read(ret_pipe[0], ret, sizeof(*ret)) != sizeof(*ret))
		*ret = INT_MIN;
	close(out_pipe[0]);
	close(ret_pipe[0]);
	waitpid(pid, &status, 0);
	if (WIFSIGNALED(status)) {
		int sig = WTERMSIG(status);
		if (sig == SIGALRM)
			return ("TIMEOUT");
		snprintf(why, sizeof(why), "CRASH (%s)", strsignal(sig));
		return (why);
	}
	if (WEXITSTATUS(status) != 0)
		return ("child exited with error");
	return (NULL);
}

static void check(int line, const char *fmt, ...) {
	static char expected[OUT_MAX];
	static char got[OUT_MAX];
	va_list ap_ref;
	va_list ap_ft;
	int exp_len;
	int got_len;
	int got_ret;
	const char *err;

	if (g_skip_section)
		return;
	va_start(ap_ref, fmt);
	va_copy(ap_ft, ap_ref);
	exp_len = vsnprintf(expected, sizeof(expected), fmt, ap_ref);
	err = run_ft(got, &got_len, &got_ret, fmt, ap_ft);
	va_end(ap_ft);
	va_end(ap_ref);

	int ok = !err && got_ret == exp_len && got_len == exp_len &&
	         memcmp(expected, got, exp_len) == 0;
	if (ok) {
		g_pass++;
		if (g_verbose) {
			printf(GREEN "  OK " RESET DIM "line %-4d " RESET, line);
			print_escaped(fmt, strlen(fmt));
			putchar('\n');
		}
		return;
	}
	g_fail++;
	printf(RED "  KO " RESET DIM "line %-4d " RESET, line);
	print_escaped(fmt, strlen(fmt));
	if (err)
		printf("  " YELLOW "%s" RESET, err);
	putchar('\n');
	printf("       expected (ret %3d): ", exp_len);
	print_escaped(expected, exp_len < 200 ? exp_len : 200);
	printf("\n       got      (ret %3d): ", got_ret);
	print_escaped(got, got_len < 200 ? got_len : 200);
	if (got_len != got_ret)
		printf(YELLOW "  (wrote %d bytes, returned %d)" RESET, got_len, got_ret);
	putchar('\n');
}

#define T(...) check(__LINE__, __VA_ARGS__)

/* ------------------------------------------------------------------------ */

static void test_plain(void) {
	section("plain text");
	T("");
	T("hello");
	T("hello\n");
	T("tab\there");
	T("%%");
	T("100%%");
	T("%%%%%%");
	T("a%%b%%c");
}

static void test_char(void) {
	section("%c");
	T("%c", 'a');
	T("%c%c%c", 'a', 'b', 'c');
	T("[%c]", ' ');
	T("[%c]", '\n');
	T("[%c]", 0);
	T("%c", 127);
	T("%c", (char)200);
	T("[%5c]", 'x');
	T("[%-5c]", 'x');
	T("[%1c]", 'x');
}

static void test_string(void) {
	section("%s");
	T("%s", "hello");
	T("%s", "");
	T("[%s]", "with spaces ");
	T("%s %s", "two", "words");
	T("%s", (char *)NULL);
	T("[%10s]", "right");
	T("[%-10s]", "left");
	T("[%2s]", "longer than width");
	T("[%.3s]", "truncate");
	T("[%.0s]", "gone");
	T("[%.10s]", "short");
	T("[%10.3s]", "abcdef");
	T("[%-10.3s]", "abcdef");
	T("[%.*s]", 2, "abcdef");
	T("[%.3s]", (char *)NULL);
	T("[%10s]", (char *)NULL);
}

static void test_pointer(void) {
	int x;

	section("%p");
	T("%p", (void *)&x);
	T("%p", (void *)0);
	T("%p", (void *)1);
	T("%p", (void *)0xdeadbeef);
	T("%p", (void *)ULONG_MAX);
	T("%p", (void *)LONG_MIN);
	T("[%20p]", (void *)&x);
	T("[%-20p]", (void *)&x);
	T("[%10p]", (void *)0);
}

static void test_int(void) {
	section("%d %i");
	T("%d", 0);
	T("%d", 42);
	T("%d", -42);
	T("%i", 42);
	T("%i", -1);
	T("%d", INT_MAX);
	T("%d", INT_MIN);
	T("%d %i %d", 1, 2, 3);
	T("[%5d]", 42);
	T("[%-5d]", 42);
	T("[%05d]", 42);
	T("[%05d]", -42);
	T("[%+d]", 42);
	T("[%+d]", -42);
	T("[%+d]", 0);
	T("[% d]", 42);
	T("[% d]", -42);
	T("[%+ d]", 42);
	T("[%.5d]", 42);
	T("[%.5d]", -42);
	T("[%.0d]", 0);
	T("[%.d]", 0);
	T("[%5.0d]", 0);
	T("[%8.5d]", -42);
	T("[%-8.5d]", -42);
	T("[%08.5d]", 42);
	T("[%+08d]", 42);
	T("[%-+8d]", 42);
	T("[% 08d]", -42);
	T("[%.*d]", 4, 7);
	T("[%.*d]", -1, 7);
	T("[%1d]", INT_MIN);
	T("[%20d]", INT_MIN);
	T("[%-20d]", INT_MAX);
}

static void test_unsigned(void) {
	section("%u");
	T("%u", 0u);
	T("%u", 42u);
	T("%u", UINT_MAX);
	T("%u", -1);
	T("[%10u]", 42u);
	T("[%-10u]", 42u);
	T("[%010u]", 42u);
	T("[%.5u]", 42u);
	T("[%.0u]", 0u);
}

static void test_hex(void) {
	section("%x %X");
	T("%x", 0u);
	T("%x", 255u);
	T("%X", 255u);
	T("%x", 0xdeadbeefu);
	T("%X", 0xdeadbeefu);
	T("%x", UINT_MAX);
	T("%x", -1);
	T("[%#x]", 255u);
	T("[%#X]", 255u);
	T("[%#x]", 0u);
	T("[%8x]", 255u);
	T("[%-8x]", 255u);
	T("[%08x]", 255u);
	T("[%#08x]", 255u);
	T("[%#-8x]", 255u);
	T("[%.6x]", 255u);
	T("[%#.6x]", 255u);
	T("[%.0x]", 0u);
	T("[%#.0x]", 0u);
}

static void test_octal(void) {
	section("%o");
	T("%o", 0u);
	T("%o", 8u);
	T("%o", 0777u);
	T("%o", UINT_MAX);
	T("[%#o]", 8u);
	T("[%#o]", 0u);
	T("[%6o]", 8u);
	T("[%-6o]", 8u);
	T("[%06o]", 8u);
	T("[%.4o]", 8u);
	T("[%#.0o]", 0u);
}

static void test_float(void) {
	section("%f %F");
	T("%f", 0.0);
	T("%f", 1.0);
	T("%f", -1.0);
	T("%f", 3.14159);
	T("%f", 0.1);
	T("%f", 0.5);
	T("%f", 1.5);
	T("%f", 2.5);
	T("%f", 123456.789);
	T("%f", 1e10);
	T("%f", -0.0);
	T("%F", 3.5);
	T("%.0f", 0.5);
	T("%.0f", 1.5);
	T("%.0f", 2.4);
	T("%.2f", 3.14159);
	T("%.2f", 0.005);
	T("%.10f", 1.0 / 3.0);
	T("[%10.2f]", 3.14159);
	T("[%-10.2f]", 3.14159);
	T("[%010.2f]", -3.14159);
	T("[%+f]", 1.0);
	T("[% f]", 1.0);
	T("[%#.0f]", 1.0);
	T("%f", 1.0 / 0.0);
	T("%f", -1.0 / 0.0);
	T("%F", 1.0 / 0.0);
	T("%f", 0.0 / 0.0);
}

static void test_length(void) {
	section("length modifiers");
	T("%hhd", 127);
	T("%hhd", 128);
	T("%hhd", -129);
	T("%hhu", 256 + 7);
	T("%hd", 32767);
	T("%hd", 32768);
	T("%hu", 65536 + 3);
	T("%ld", LONG_MAX);
	T("%ld", LONG_MIN);
	T("%lu", ULONG_MAX);
	T("%lx", ULONG_MAX);
	T("%lld", LLONG_MAX);
	T("%lld", LLONG_MIN);
	T("%llu", ULLONG_MAX);
	T("%llX", 0x123456789abcdefULL);
	T("%zu", (size_t)SIZE_MAX);
	T("%zd", (ssize_t)-1);
	T("[%20ld]", LONG_MIN);
	T("[%-+20lld]", LLONG_MAX);
}

static void test_mixed(void) {
	section("mixed");
	T("%d %s %c %x %u %p %%", 42, "str", 'c', 255u, 7u, (void *)0x1234);
	T("name: %-10s age: %3d|", "bob", 7);
	T("%s%s%s", "a", "", "c");
	T("%c%s%d", 'x', "y", 1);
	T("[%5%]");
	T("%d%%", 50);
	T("%x%X%o", 10u, 10u, 10u);
}

static void test_long_output(void) {
	static char big[8000];

	section("long output");
	memset(big, 'a', sizeof(big) - 1);
	big[sizeof(big) - 1] = 0;
	big[4095] = 'B';
	T("%s", big);
	T("%s|%s", big + 4000, big + 4000);
	T("[%5000d]", 42);
	T("%.4100s|", big);
	T("%4095s%c", "", 'X');
}

static void test_null_format(void) {
	int status;
	pid_t pid;

	if (g_skip_section)
		return;
	/* libc's behaviour is undefined here, so ft_printf is checked on its own:
	 * it must not crash and must return -1. */
	fflush(stdout);
	pid = fork();
	if (pid == 0) {
		alarm(TIMEOUT_SEC);
		dup2(open("/dev/null", O_WRONLY), STDOUT_FILENO);
		_exit(ft_printf(NULL) == -1 ? 0 : 1);
	}
	waitpid(pid, &status, 0);
	if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
		g_pass++;
		if (g_verbose)
			printf(GREEN "  OK " RESET "ft_printf(NULL) returns -1\n");
	} else {
		g_fail++;
		printf(RED "  KO " RESET "ft_printf(NULL) should return -1%s\n",
		       WIFSIGNALED(status) ? " (crashed)" : "");
	}
}

static void test_return(void) {
	section("ft_printf return value");
	test_null_format();
}

/* ------------------------------------------------------------------------ */

int main(int argc, char **argv) {
	int i = 1;

	if (i < argc && strcmp(argv[i], "-v") == 0) {
		g_verbose = 1;
		i++;
	}
	g_argc = argc - i;
	g_argv = argv + i;

	test_plain();
	test_char();
	test_string();
	test_pointer();
	test_int();
	test_unsigned();
	test_hex();
	test_octal();
	test_float();
	test_length();
	test_mixed();
	test_long_output();
	test_return();

	printf("\n" BOLD "%d/%d passed" RESET, g_pass, g_pass + g_fail);
	if (g_fail)
		printf(", " RED "%d failed" RESET "\n", g_fail);
	else
		printf(" " GREEN "- all good!" RESET "\n");
	return (g_fail != 0);
}
