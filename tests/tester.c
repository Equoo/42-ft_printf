/*
 * ft_printf tester
 *
 * usage: ./tester [-v] [-a] [-l] [-s seed] [-n count] [section ...]
 *   -v         also print passing tests
 *   -a         print every failure (default: the first 8 of each section)
 *   -l         list sections and exit
 *   -s seed    seed for the fuzz sections (default 42)
 *   -n count   number of fuzz cases (default 3000)
 *   section    only run sections whose name contains one of these words;
 *              optional sections (marked *) only run when named
 */

#include "tester.h"

#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#define TIMEOUT_SEC 2
#define MEM_LIMIT (1L << 30)
#define FSIZE_LIMIT (2L * OUT_MAX)
#define SHOW_MAX 8
#define MAX_TIMEOUTS 5

#define GREEN "\033[32m"
#define RED "\033[31m"
#define YELLOW "\033[33m"
#define BOLD "\033[1m"
#define DIM "\033[2m"
#define RESET "\033[0m"

t_opts g_opt = {.seed = 42, .fuzz_n = 3000};
char g_exp[OUT_MAX];

static char g_got[OUT_MAX];
static char g_stray[4096];
static int g_out_fd = -1;
static int g_stray_fd = -1;
static int g_null_fd = -1;
static volatile int *g_shared;
static pid_t g_pid;

static int g_pass;
static int g_fail;
static int g_sec_pass;
static int g_sec_fail;
static int g_sec_timeouts;
static int g_sec_skipped;

/* ------------------------------------------------------------------------ */
/* child handling                                                           */

static int make_tmp(void) {
	FILE *f = tmpfile();

	if (!f) {
		perror("tmpfile");
		exit(2);
	}
	return (fileno(f));
}

static void reset_fd(int fd) {
	if (ftruncate(fd, 0) != 0 || lseek(fd, 0, SEEK_SET) != 0) {
		perror("reset tmp file");
		exit(2);
	}
}

int child_fd(void) { return (g_out_fd); }

/* A crash is caught by the child itself and reported through shared memory:
 * letting the kernel kill it would start the system's core dump handler
 * (apport, systemd-coredump...), which takes up to a second per crash. */
static void on_fatal(int sig) {
	g_shared[5] = sig;
	_exit(3);
}

static void child_signals(void) {
	static char alt[1 << 16];
	static const int fatal[] = {SIGSEGV, SIGBUS, SIGABRT, SIGFPE, SIGILL,
	                            SIGTRAP, SIGSYS};
	stack_t ss = {.ss_sp = alt, .ss_size = sizeof(alt)};
	struct sigaction sa = {.sa_handler = on_fatal, .sa_flags = SA_ONSTACK};
	struct rlimit rl = {0, 0};

	sigaltstack(&ss, NULL);
	sigemptyset(&sa.sa_mask);
	for (size_t i = 0; i < sizeof(fatal) / sizeof(*fatal); i++)
		sigaction(fatal[i], &sa, NULL);
	signal(SIGXFSZ, SIG_IGN); /* past the size limit, write() fails instead */
	setrlimit(RLIMIT_CORE, &rl);
}

int child_start(t_cap cap) {
	struct rlimit rl;

	reset_fd(g_out_fd);
	reset_fd(g_stray_fd);
	for (int i = 0; i < 4; i++)
		g_shared[i] = INT_MIN;
	g_shared[4] = 0;
	g_shared[5] = 0;
	fflush(stdout);
	fflush(stderr);
	g_pid = fork();
	if (g_pid != 0)
		return (0);
	child_signals();
	alarm(TIMEOUT_SEC);
	rl = (struct rlimit){MEM_LIMIT, MEM_LIMIT};
	setrlimit(RLIMIT_AS, &rl);
	rl = (struct rlimit){FSIZE_LIMIT, FSIZE_LIMIT};
	setrlimit(RLIMIT_FSIZE, &rl);
	dup2(cap == CAP_STDOUT ? g_out_fd : g_stray_fd, STDOUT_FILENO);
	dup2(g_null_fd, STDERR_FILENO);
	return (1);
}

void child_exit(int r0, int r1) {
	g_shared[0] = r0;
	g_shared[1] = r1;
	g_shared[4] = 1;
	fflush(stdout);
	_exit(0);
}

static long slurp(int fd, char *buf, long cap) {
	struct stat st;
	long got = 0;
	ssize_t n;

	if (fstat(fd, &st) != 0)
		return (0);
	while (got < cap && got < st.st_size &&
	       (n = pread(fd, buf + got, cap - got, got)) > 0)
		got += n;
	return (st.st_size);
}

void child_wait(t_result *res) {
	static char why[96];
	int status;

	*res = (t_result){.out = g_got, .stray = g_stray};
	if (g_pid < 0) {
		res->err = "fork() failed";
		return;
	}
	waitpid(g_pid, &status, 0);
	res->out_len = slurp(g_out_fd, g_got, OUT_MAX);
	res->stray_len = slurp(g_stray_fd, g_stray, sizeof(g_stray));
	for (int i = 0; i < 4; i++)
		res->ret[i] = g_shared[i];
	if (WIFSIGNALED(status) || g_shared[5]) {
		int sig = g_shared[5] ? g_shared[5] : WTERMSIG(status);
		if (sig == SIGALRM) {
			res->err = "TIMEOUT";
			g_sec_timeouts++;
		} else {
			snprintf(why, sizeof(why), "CRASH (%s)", strsignal(sig));
			res->err = why;
		}
	} else if (WEXITSTATUS(status) != 0 || !g_shared[4])
		res->err = "child exited without returning (exit() called?)";
	else if (res->out_len >= FSIZE_LIMIT)
		res->err = "wrote way too much output";
}

/* ------------------------------------------------------------------------ */
/* reporting                                                                */

static void print_escaped(const char *s, long len) {
	putchar('"');
	for (long i = 0; i < len; i++) {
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

/* prints at most ~100 bytes of s, centred on offset `at` when s is long */
static void print_window(const char *s, long len, long at) {
	long from = 0;
	long n = len;

	if (len > 100) {
		from = at > 40 ? at - 40 : 0;
		if (from > len)
			from = len;
		n = len - from < 100 ? len - from : 100;
		if (from)
			printf(DIM "[%ld bytes] " RESET, from);
	}
	print_escaped(s + from, n);
	if (from + n < len)
		printf(DIM " [+%ld bytes]" RESET, len - from - n);
}

static void print_label(int line, const char *label) {
	if (line > 0)
		printf(DIM "line %-4d " RESET, line);
	print_window(label, strlen(label), 0);
}

static int show_failure(void) {
	return (g_opt.show_all || g_sec_fail <= SHOW_MAX);
}

static void pass(int line, const char *label) {
	g_pass++;
	g_sec_pass++;
	if (g_opt.verbose) {
		printf(GREEN "  OK " RESET);
		print_label(line, label);
		putchar('\n');
	}
}

void verdict(int line, const char *label, int ok, const char *why) {
	if (ok)
		return (pass(line, label));
	g_fail++;
	g_sec_fail++;
	if (!show_failure())
		return;
	printf(RED "  KO " RESET);
	print_label(line, label);
	if (why)
		printf("  " YELLOW "%s" RESET, why);
	putchar('\n');
}

void expect(int line, const char *label, const char *exp, int exp_len,
            const t_result *res) {
	long cmp_len;
	long diff = 0;
	int ok;

	if (res->err)
		ok = 0;
	else if (exp_len < 0)
		ok = res->ret[0] == -1 && res->stray_len == 0;
	else {
		cmp_len = exp_len < OUT_MAX ? exp_len : OUT_MAX;
		ok = res->ret[0] == exp_len && res->out_len == exp_len &&
		     res->stray_len == 0 && memcmp(exp, res->out, cmp_len) == 0;
	}
	if (ok)
		return (pass(line, label));
	g_fail++;
	g_sec_fail++;
	if (!show_failure())
		return;
	printf(RED "  KO " RESET);
	print_label(line, label);
	if (res->err)
		printf("  " YELLOW "%s" RESET, res->err);
	putchar('\n');
	if (exp_len < 0) {
		printf("       expected: return -1 (libc fails on this one)\n");
		if (!res->err)
			printf("       got     : return %d\n", res->ret[0]);
	} else {
		long n = res->out_len < OUT_MAX ? res->out_len : OUT_MAX;
		long e = exp_len < OUT_MAX ? exp_len : OUT_MAX;
		while (diff < n && diff < e && exp[diff] == res->out[diff])
			diff++;
		printf("       expected (ret %3d): ", exp_len);
		print_window(exp, e, diff);
		if (res->err)
			printf("\n       got      (no ret) : ");
		else
			printf("\n       got      (ret %3d): ", res->ret[0]);
		print_window(res->out, n, diff);
		if (res->out_len != res->ret[0] && !res->err)
			printf(YELLOW "  (wrote %ld bytes, returned %d)" RESET,
			       res->out_len, res->ret[0]);
		if (n && e && diff < n && diff < e && (n > 100 || e > 100))
			printf(YELLOW "  (first difference at byte %ld)" RESET, diff);
		putchar('\n');
	}
	if (res->stray_len) {
		printf("       " YELLOW "also wrote %ld bytes to stdout: " RESET,
		       res->stray_len);
		print_window(res->stray,
		             res->stray_len < (long)sizeof(g_stray) ? res->stray_len
		                                                    : (long)sizeof(g_stray),
		             0);
		putchar('\n');
	}
}

void vcheck(int line, const char *fmt, va_list ap) {
	t_result res;
	va_list ref;
	int exp_len;

	if (g_sec_timeouts >= MAX_TIMEOUTS) {
		g_fail++;
		g_sec_fail++;
		g_sec_skipped++;
		return;
	}
	va_copy(ref, ap);
	exp_len = vsnprintf(g_exp, OUT_MAX, fmt, ref);
	va_end(ref);
	if (child_start(CAP_FD))
		child_exit(ft_vdprintf(child_fd(), fmt, ap), 0);
	child_wait(&res);
	expect(line, fmt, g_exp, exp_len, &res);
}

void check(int line, const char *fmt, ...) {
	va_list ap;

	va_start(ap, fmt);
	vcheck(line, fmt, ap);
	va_end(ap);
}

/* ------------------------------------------------------------------------ */
/* PRNG (xorshift32)                                                        */

static unsigned g_rnd = 42;

void rnd_seed(unsigned seed) { g_rnd = seed ? seed : 1; }

unsigned rnd(void) {
	g_rnd ^= g_rnd << 13;
	g_rnd ^= g_rnd >> 17;
	g_rnd ^= g_rnd << 5;
	return (g_rnd);
}

unsigned rnd_below(unsigned n) { return (n ? rnd() % n : 0); }

/* ------------------------------------------------------------------------ */

typedef struct s_section {
	const char *name;
	void (*fn)(void);
	int optional;
	const char *desc;
} t_section;

static const t_section g_sections[] = {
	{"text", test_text, 0, "plain text and %%"},
	{"char", test_char, 0, "%c"},
	{"string", test_string, 0, "%s"},
	{"pointer", test_pointer, 0, "%p"},
	{"int", test_int, 0, "%d %i"},
	{"unsigned", test_unsigned, 0, "%u"},
	{"hex", test_hex, 0, "%x %X"},
	{"octal", test_octal, 0, "%o"},
	{"length", test_length, 0, "hh h l ll z modifiers"},
	{"star", test_star, 0, "precision given as .*"},
	{"mixed", test_mixed, 0, "several conversions in one format"},
	{"float", test_float, 0, "%f %F"},
	{"float-round", test_float_round, 0, "%f rounding, every precision"},
	{"grid-int", test_grid_int, 0, "every flag/width/precision on %d %i"},
	{"grid-unsigned", test_grid_unsigned, 0, "same on %u %x %X %o"},
	{"grid-char", test_grid_char, 0, "same on %c"},
	{"grid-string", test_grid_string, 0, "same on %s"},
	{"grid-pointer", test_grid_pointer, 0, "same on %p"},
	{"grid-length", test_grid_length, 0, "length modifiers x boundaries"},
	{"grid-float", test_grid_float, 0, "same on %f %F"},
	{"many-args", test_many_args, 0, "lots of arguments, ints and doubles"},
	{"buffer", test_buffer, 0, "outputs around and above 4096 bytes"},
	{"api", test_api, 0, "ft_printf on stdout, repeated calls"},
	{"errors", test_errors, 0, "NULL format, bad fd, overflowing width"},
	{"fuzz", test_fuzz, 0, "random single conversions (-s, -n)"},
	{"fuzz-multi", test_fuzz_multi, 0, "random formats with 6 conversions"},
	{"ub", test_ub, 1, "undefined behaviour, compared to glibc"},
	{"extra", test_extra, 1, "features beyond the subject (* width...)"},
};

#define N_SECTIONS (int)(sizeof(g_sections) / sizeof(g_sections[0]))

static int selected(const t_section *s, int argc, char **argv) {
	if (argc == 0)
		return (!s->optional);
	for (int i = 0; i < argc; i++)
		if (strstr(s->name, argv[i]))
			return (1);
	return (0);
}

static void usage(const char *name) {
	fprintf(stderr,
	        "usage: %s [-v] [-a] [-l] [-s seed] [-n count] [section ...]\n",
	        name);
	exit(2);
}

int main(int argc, char **argv) {
	int i = 1;

	for (; i < argc && argv[i][0] == '-'; i++) {
		if (!strcmp(argv[i], "-v"))
			g_opt.verbose = 1;
		else if (!strcmp(argv[i], "-a"))
			g_opt.show_all = 1;
		else if (!strcmp(argv[i], "-s") && i + 1 < argc)
			g_opt.seed = strtoul(argv[++i], NULL, 0);
		else if (!strcmp(argv[i], "-n") && i + 1 < argc)
			g_opt.fuzz_n = atoi(argv[++i]);
		else if (!strcmp(argv[i], "-l")) {
			for (int s = 0; s < N_SECTIONS; s++)
				printf("  %-14s%c %s\n", g_sections[s].name,
				       g_sections[s].optional ? '*' : ' ',
				       g_sections[s].desc);
			return (0);
		} else
			usage(argv[0]);
	}
	/* glibc prints "stack smashing detected" on the tty unless told not to */
	setenv("LIBC_FATAL_STDERR_", "1", 1);
	g_null_fd = open("/dev/null", O_WRONLY);
	g_out_fd = make_tmp();
	g_stray_fd = make_tmp();
	g_shared = mmap(NULL, 4096, PROT_READ | PROT_WRITE,
	                MAP_SHARED | MAP_ANONYMOUS, -1, 0);
	if (g_shared == MAP_FAILED) {
		perror("mmap");
		return (2);
	}
	for (int s = 0; s < N_SECTIONS; s++) {
		if (!selected(&g_sections[s], argc - i, argv + i))
			continue;
		printf(BOLD "== %s" RESET DIM " (%s)" RESET "\n", g_sections[s].name,
		       g_sections[s].desc);
		g_sec_pass = 0;
		g_sec_fail = 0;
		g_sec_timeouts = 0;
		g_sec_skipped = 0;
		g_sections[s].fn();
		if (g_sec_skipped)
			printf(YELLOW "  %d tests not run after %d timeouts, counted as "
			              "failed\n" RESET,
			       g_sec_skipped, MAX_TIMEOUTS);
		if (g_sec_fail > SHOW_MAX && !g_opt.show_all)
			printf(DIM "  ... %d more failures (use -a to see them)\n" RESET,
			       g_sec_fail - SHOW_MAX);
		printf("   %s%d/%d" RESET "\n\n", g_sec_fail ? RED : GREEN, g_sec_pass,
		       g_sec_pass + g_sec_fail);
	}
	printf(BOLD "%d/%d passed" RESET, g_pass, g_pass + g_fail);
	if (g_fail)
		printf(", " RED "%d failed" RESET "\n", g_fail);
	else
		printf(" " GREEN "- all good!" RESET "\n");
	return (g_fail != 0);
}
