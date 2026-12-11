/* ************************************************************************** */
/*                                                                            */
/*   main.c - runs every test in its own process                              */
/*                                                                            */
/*   By: Kaan Koç                                                             */
/*                                                                            */
/* ************************************************************************** */

#include "harness.h"
#include <stdarg.h>
#include <signal.h>
#include <sys/wait.h>

#define TIMEOUT_SEC 5
#define EXIT_ASAN 42

const char	*g_green = "";
const char	*g_red = "";
const char	*g_yellow = "";
const char	*g_reset = "";
FILE		*g_trace = NULL;
const char	*g_current = "";
int			g_case = 0;
int			g_failed = 0;

typedef struct s_test
{
	const char	*name;
	void		*fn;
	void		(*run)(void);
	int			part;
}	t_test;

#define ENTRY(name, part) { #name, (void *)name, test_##name, part }

static const t_test	g_tests[] = {
	ENTRY(ft_isalpha, 1), ENTRY(ft_isdigit, 1), ENTRY(ft_isalnum, 1),
	ENTRY(ft_isascii, 1), ENTRY(ft_isprint, 1), ENTRY(ft_strlen, 1),
	ENTRY(ft_memset, 1), ENTRY(ft_bzero, 1), ENTRY(ft_memcpy, 1),
	ENTRY(ft_memmove, 1), ENTRY(ft_strlcpy, 1), ENTRY(ft_strlcat, 1),
	ENTRY(ft_toupper, 1), ENTRY(ft_tolower, 1), ENTRY(ft_strchr, 1),
	ENTRY(ft_strrchr, 1), ENTRY(ft_strncmp, 1), ENTRY(ft_memchr, 1),
	ENTRY(ft_memcmp, 1), ENTRY(ft_strnstr, 1), ENTRY(ft_atoi, 1),
	ENTRY(ft_calloc, 1), ENTRY(ft_strdup, 1),
	ENTRY(ft_substr, 2), ENTRY(ft_strjoin, 2), ENTRY(ft_strtrim, 2),
	ENTRY(ft_split, 2), ENTRY(ft_itoa, 2), ENTRY(ft_strmapi, 2),
	ENTRY(ft_striteri, 2), ENTRY(ft_putchar_fd, 2), ENTRY(ft_putstr_fd, 2),
	ENTRY(ft_putendl_fd, 2), ENTRY(ft_putnbr_fd, 2),
};

#define N_TESTS ((int)(sizeof(g_tests) / sizeof(g_tests[0])))

static const char	*g_part_names[] = {"", "Part 1", "Part 2"};

/* ------------------------------------------------------------------ */
/* helpers used by the tests                                           */
/* ------------------------------------------------------------------ */

void	h_ok(void)
{
	printf(" %s%d.OK%s", g_green, g_case, g_reset);
	fflush(stdout);
}

void	h_ko(const char *file, int line, const char *fmt, ...)
{
	va_list	ap;

	g_failed++;
	printf(" %s%d.KO%s", g_red, g_case, g_reset);
	fflush(stdout);
	if (!g_trace)
		return ;
	if (strrchr(file, '/'))
		file = strrchr(file, '/') + 1;
	fprintf(g_trace, "%s case %d (%s:%d): ", g_current, g_case, file, line);
	va_start(ap, fmt);
	vfprintf(g_trace, fmt, ap);
	va_end(ap);
	fprintf(g_trace, "\n");
	fflush(g_trace);
}

char	*h_read_all(int fd)
{
	char	*buf;
	size_t	len;
	size_t	cap;
	ssize_t	r;

	cap = 256;
	len = 0;
	buf = malloc(cap);
	if (!buf)
		return (NULL);
	while ((r = read(fd, buf + len, cap - len - 1)) > 0)
	{
		len += r;
		if (cap - len - 1 == 0)
		{
			cap *= 2;
			buf = realloc(buf, cap);
			if (!buf)
				return (NULL);
		}
	}
	buf[len] = '\0';
	return (buf);
}

/* ------------------------------------------------------------------ */
/* runner                                                              */
/* ------------------------------------------------------------------ */

static const char	*g_part_args[] = {"", "part1", "part2"};

static int	part_selected(int part, int argc, char **argv)
{
	int	i;

	for (i = 1; i < argc; i++)
		if (strcmp(argv[i], g_part_args[part]) == 0)
			return (1);
	return (0);
}

/* No argument runs everything; "strlen", "ft_strlen" or "part1" filter. */
static int	wanted(const t_test *t, int argc, char **argv)
{
	int	i;

	if (argc < 2)
		return (1);
	for (i = 1; i < argc; i++)
		if (strcmp(argv[i], t->name) == 0
			|| strcmp(argv[i], t->name + 3) == 0)
			return (1);
	return (part_selected(t->part, argc, argv));
}

/* ASan writes one log per process: <LIBFT_ASAN_LOG>.<pid> */
static const char	*asan_kind(pid_t pid)
{
	const char	*prefix;
	char		path[4096];
	char		line[512];
	FILE		*f;
	const char	*kind;

	kind = "MEMORY ERROR";
	prefix = getenv("LIBFT_ASAN_LOG");
	if (!prefix)
		return (kind);
	snprintf(path, sizeof(path), "%s.%d", prefix, (int)pid);
	f = fopen(path, "r");
	if (!f)
		return (kind);
	while (fgets(line, sizeof(line), f))
	{
		if (strstr(line, "ERROR: LeakSanitizer"))
			kind = "LEAK";
		if (strstr(line, "ERROR: AddressSanitizer"))
		{
			kind = "MEMORY ERROR";
			break ;
		}
	}
	fclose(f);
	return (kind);
}

/* 0 = passed, 1 = failed */
static int	run_one(const t_test *t, const char *trace_path)
{
	pid_t	pid;
	int		status;

	printf("%-16s", t->name);
	fflush(stdout);
	if (t->fn == NULL)
	{
		printf(" %sMISSING%s\n", g_red, g_reset);
		return (1);
	}
	fflush(NULL);
	pid = fork();
	if (pid < 0)
	{
		perror("fork");
		return (1);
	}
	if (pid == 0)
	{
		if (trace_path)
			g_trace = fopen(trace_path, "a");
		g_current = t->name;
		alarm(TIMEOUT_SEC);
		t->run();
		if (g_trace)
			fclose(g_trace);
		exit(g_failed ? 1 : 0);
	}
	waitpid(pid, &status, 0);
	if (WIFSIGNALED(status))
	{
		int	sig = WTERMSIG(status);

		if (sig == SIGALRM)
			printf(" %sTIMEOUT%s\n", g_red, g_reset);
		else
			printf(" %sCRASH (%s)%s\n", g_red, strsignal(sig), g_reset);
		return (1);
	}
	status = WEXITSTATUS(status);
	if (status == EXIT_ASAN)
		printf(" %s%s%s\n", g_red, asan_kind(pid), g_reset);
	else
		printf("\n");
	return (status != 0);
}

int	main(int argc, char **argv)
{
	const char	*trace_path;
	int			part;
	int			i;
	int			ran;
	int			failed;

	if (isatty(STDOUT_FILENO) && !getenv("NO_COLOR"))
	{
		g_green = "\033[32m";
		g_red = "\033[31m";
		g_yellow = "\033[33m";
		g_reset = "\033[0m";
	}
	trace_path = getenv("LIBFT_TRACE");
	ran = 0;
	failed = 0;
	for (part = 1; part <= 2; part++)
	{
		int	header = 0;

		for (i = 0; i < N_TESTS; i++)
		{
			if (g_tests[i].part != part || !wanted(&g_tests[i], argc, argv))
				continue ;
			if (!header)
			{
				printf("\n%s[%s]%s\n", g_yellow, g_part_names[part], g_reset);
				header = 1;
			}
			failed += run_one(&g_tests[i], trace_path);
			ran++;
		}
	}
	if (ran == 0)
	{
		fprintf(stderr, "No test matches the given names.\n");
		return (2);
	}
	printf("\n%s%d/%d functions passed%s\n",
		failed ? g_red : g_green, ran - failed, ran, g_reset);
	return (failed != 0);
}
