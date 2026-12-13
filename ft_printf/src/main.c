/* ************************************************************************** */
/*                                                                            */
/*   main.c - captures the output of printf and ft_printf and compares them   */
/*                                                                            */
/*   By: Kaan Koç                                                             */
/*                                                                            */
/* ************************************************************************** */

#include "harness.h"
#include <signal.h>
#include <sys/wait.h>

#define TIMEOUT_SEC 5
#define EXIT_ASAN 42
#define SHOW_MAX 200

t_printf volatile	g_real = printf;
t_printf volatile	g_ft = ft_printf;

FILE				*g_out = NULL;
int					g_failed = 0;

static const char	*g_green = "";
static const char	*g_red = "";
static const char	*g_yellow = "";
static const char	*g_reset = "";

static FILE			*g_trace = NULL;
static FILE			*g_tmp = NULL;
static int			g_saved_stdout = -1;
static const char	*g_group = "";
static int			g_case = 0;

typedef struct s_group
{
	const char	*title;
	const char	*key;
	const char	*alias;
	void		(*run)(void);
}	t_group;

static const t_group	g_groups[] = {
	{"%c", "c", "%c", test_c},
	{"%s", "s", "%s", test_s},
	{"%p", "p", "%p", test_p},
	{"%d", "d", "%d", test_d},
	{"%i", "i", "%i", test_i},
	{"%u", "u", "%u", test_u},
	{"%x", "x", "%x", test_x},
	{"%X", "X", "%X", test_upper_x},
	{"%%", "percent", "%%", test_percent},
	{"mixed", "mix", "mixed", test_mix},
	{"arg sizes", "types", "sizes", test_types},
};

#define N_GROUPS ((int)(sizeof(g_groups) / sizeof(g_groups[0])))

/* ------------------------------------------------------------------ */
/* capturing what is written on fd 1                                   */
/* ------------------------------------------------------------------ */

void	cap_start(void)
{
	int	fd;

	fflush(stdout);
	fd = fileno(g_tmp);
	if (ftruncate(fd, 0) != 0 || lseek(fd, 0, SEEK_SET) < 0
		|| dup2(fd, STDOUT_FILENO) < 0)
	{
		perror("ft_printf tester: capture");
		exit(2);
	}
}

void	cap_end(t_capture *cap, int ret)
{
	int		fd;
	off_t	size;
	size_t	done;
	ssize_t	r;

	fflush(stdout);
	dup2(g_saved_stdout, STDOUT_FILENO);
	fd = fileno(g_tmp);
	size = lseek(fd, 0, SEEK_END);
	if (size < 0)
		size = 0;
	cap->buf = malloc((size_t)size + 1);
	if (!cap->buf)
		exit(2);
	lseek(fd, 0, SEEK_SET);
	done = 0;
	while (done < (size_t)size
		&& (r = read(fd, cap->buf + done, (size_t)size - done)) > 0)
		done += (size_t)r;
	cap->buf[done] = '\0';
	cap->len = done;
	cap->ret = ret;
}

/* ------------------------------------------------------------------ */
/* reporting                                                           */
/* ------------------------------------------------------------------ */

static void	put_escaped(FILE *f, const char *s, size_t len)
{
	size_t			i;
	unsigned char	c;

	fputc('"', f);
	for (i = 0; i < len && i < SHOW_MAX; i++)
	{
		c = (unsigned char)s[i];
		if (c == '\n')
			fputs("\\n", f);
		else if (c == '\t')
			fputs("\\t", f);
		else if (c == '\0')
			fputs("\\0", f);
		else if (c == '"' || c == '\\')
			fprintf(f, "\\%c", c);
		else if (c < 32 || c >= 127)
			fprintf(f, "\\x%02x", c);
		else
			fputc(c, f);
	}
	fputc('"', f);
	if (len > SHOW_MAX)
		fprintf(f, "... (%zu bytes)", len);
}

void	h_compare(const char *call, const char *file, int line,
			t_capture *exp, t_capture *got)
{
	int	same;

	g_case++;
	same = exp->len == got->len && exp->ret == got->ret
		&& memcmp(exp->buf, got->buf, exp->len) == 0;
	if (same)
		fprintf(g_out, " %s%d.OK%s", g_green, g_case, g_reset);
	else
	{
		g_failed++;
		fprintf(g_out, " %s%d.KO%s", g_red, g_case, g_reset);
	}
	fflush(g_out);
	if (!same && g_trace)
	{
		if (strrchr(file, '/'))
			file = strrchr(file, '/') + 1;
		fprintf(g_trace, "%s case %d (%s:%d)\n  call:     ft_printf(%s)\n",
			g_group, g_case, file, line, call);
		fprintf(g_trace, "  expected: ");
		put_escaped(g_trace, exp->buf, exp->len);
		fprintf(g_trace, " return %d\n  got:      ", exp->ret);
		put_escaped(g_trace, got->buf, got->len);
		fprintf(g_trace, " return %d\n\n", got->ret);
		fflush(g_trace);
	}
	free(exp->buf);
	free(got->buf);
}

/* ------------------------------------------------------------------ */
/* runner                                                              */
/* ------------------------------------------------------------------ */

static int	wanted(const t_group *g, int argc, char **argv)
{
	int	i;

	if (argc < 2)
		return (1);
	for (i = 1; i < argc; i++)
		if (strcmp(argv[i], g->key) == 0 || strcmp(argv[i], g->alias) == 0)
			return (1);
	return (0);
}

/* ASan writes one log per process: <PRINTF_ASAN_LOG>.<pid> */
static const char	*asan_kind(pid_t pid)
{
	const char	*prefix;
	char		path[4096];
	char		line[512];
	FILE		*f;
	const char	*kind;

	kind = "MEMORY ERROR";
	prefix = getenv("PRINTF_ASAN_LOG");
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

static void	child(const t_group *g, const char *trace_path)
{
	if (trace_path)
		g_trace = fopen(trace_path, "a");
	g_tmp = tmpfile();
	g_saved_stdout = dup(STDOUT_FILENO);
	if (!g_tmp || g_saved_stdout < 0)
	{
		perror("ft_printf tester");
		exit(2);
	}
	g_group = g->title;
	alarm(TIMEOUT_SEC);
	g->run();
	fclose(g_tmp);
	close(g_saved_stdout);
	if (g_trace)
		fclose(g_trace);
	exit(g_failed ? 1 : 0);
}

/* 0 = passed, 1 = failed */
static int	run_group(const t_group *g, const char *trace_path)
{
	pid_t	pid;
	int		status;

	fprintf(g_out, "%-12s", g->title);
	fflush(g_out);
	fflush(NULL);
	pid = fork();
	if (pid < 0)
	{
		perror("fork");
		return (1);
	}
	if (pid == 0)
		child(g, trace_path);
	waitpid(pid, &status, 0);
	if (WIFSIGNALED(status))
	{
		if (WTERMSIG(status) == SIGALRM)
			fprintf(g_out, " %sTIMEOUT%s\n", g_red, g_reset);
		else
			fprintf(g_out, " %sCRASH (%s)%s\n", g_red,
				strsignal(WTERMSIG(status)), g_reset);
		return (1);
	}
	status = WEXITSTATUS(status);
	if (status == EXIT_ASAN)
		fprintf(g_out, " %s%s%s\n", g_red, asan_kind(pid), g_reset);
	else if (status == 2)
		fprintf(g_out, " %sTESTER ERROR%s\n", g_red, g_reset);
	else
		fprintf(g_out, "\n");
	return (status != 0);
}

int	main(int argc, char **argv)
{
	const char	*trace_path;
	int			i;
	int			ran;
	int			failed;

	/* our own output goes to a copy of fd 1, so captures never mix with it */
	g_out = fdopen(dup(STDOUT_FILENO), "w");
	if (!g_out)
		return (perror("ft_printf tester"), 2);
	if (isatty(fileno(g_out)) && !getenv("NO_COLOR"))
	{
		g_green = "\033[32m";
		g_red = "\033[31m";
		g_yellow = "\033[33m";
		g_reset = "\033[0m";
	}
	trace_path = getenv("PRINTF_TRACE");
	ran = 0;
	failed = 0;
	fprintf(g_out, "\n%s[Mandatory]%s\n", g_yellow, g_reset);
	for (i = 0; i < N_GROUPS; i++)
	{
		if (!wanted(&g_groups[i], argc, argv))
			continue ;
		failed += run_group(&g_groups[i], trace_path);
		ran++;
	}
	if (ran == 0)
	{
		fprintf(stderr, "No test group matches the given names.\n");
		return (2);
	}
	fprintf(g_out, "\n%s%d/%d groups passed%s\n",
		failed ? g_red : g_green, ran - failed, ran, g_reset);
	fclose(g_out);
	return (failed != 0);
}
