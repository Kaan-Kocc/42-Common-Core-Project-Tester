/* ************************************************************************** */
/*                                                                            */
/*   main.c - runs every test group of the get_next_line tester               */
/*                                                                            */
/*   By: Kaan Koç                                                             */
/*                                                                            */
/* ************************************************************************** */

#include "harness.h"
#include <signal.h>
#include <sys/wait.h>

#define TIMEOUT_SEC 10
#define EXIT_ASAN 42
#define EXIT_NOTHING 3

FILE				*g_out = NULL;
FILE				*g_trace = NULL;
const char			*g_group = "";
int					g_failed = 0;
const char			*g_green = "";
const char			*g_red = "";
const char			*g_reset = "";

static const char	*g_yellow = "";

typedef struct s_group
{
	const char	*name;
	void		(*run)(void);
}	t_group;

#ifndef GNL_BONUS

static const t_group	g_groups[] = {
	{"basic", test_basic},
	{"empty", test_empty},
	{"no_newline", test_no_newline},
	{"boundary", test_boundary},
	{"long", test_long},
	{"stdin", test_stdin},
	{"pipe", test_pipe},
	{"errors", test_errors},
	{"reuse", test_reuse},
};
static const char		*g_title = "BUFFER_SIZE=%d";

#else

static const t_group	g_groups[] = {
	{"multi", test_multi},
};
static const char		*g_title = "Bonus, BUFFER_SIZE=%d";

#endif

#define N_GROUPS ((int)(sizeof(g_groups) / sizeof(g_groups[0])))

static int	wanted(const t_group *g, int argc, char **argv)
{
	int	i;

	if (argc < 2)
		return (1);
	for (i = 1; i < argc; i++)
		if (strcmp(argv[i], g->name) == 0)
			return (1);
	return (0);
}

/* ASan writes one log per process: <GNL_ASAN_LOG>.<pid> */
static const char	*asan_kind(pid_t pid)
{
	const char	*prefix;
	char		path[4096];
	char		line[512];
	FILE		*f;
	const char	*kind;

	kind = "MEMORY ERROR";
	prefix = getenv("GNL_ASAN_LOG");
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
	signal(SIGPIPE, SIG_IGN);
	g_group = g->name;
	alarm(TIMEOUT_SEC);
	g->run();
	h_stop_writers();
	if (g_trace)
		fclose(g_trace);
	fflush(g_out);
	exit(g_failed ? 1 : 0);
}

/* 0 = passed, 1 = failed */
static int	run_group(const t_group *g, const char *trace_path)
{
	pid_t	pid;
	int		status;

	fprintf(g_out, "%-12s", g->name);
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

	g_out = stdout;
	if (isatty(STDOUT_FILENO) && !getenv("NO_COLOR"))
	{
		g_green = "\033[32m";
		g_red = "\033[31m";
		g_yellow = "\033[33m";
		g_reset = "\033[0m";
	}
	ran = 0;
	for (i = 0; i < N_GROUPS; i++)
		ran += wanted(&g_groups[i], argc, argv);
	if (ran == 0)
		return (EXIT_NOTHING);
	trace_path = getenv("GNL_TRACE");
	failed = 0;
	fprintf(g_out, "\n%s[", g_yellow);
	fprintf(g_out, g_title, BUFFER_SIZE);
	fprintf(g_out, "]%s\n", g_reset);
	for (i = 0; i < N_GROUPS; i++)
		if (wanted(&g_groups[i], argc, argv))
			failed += run_group(&g_groups[i], trace_path);
	return (failed != 0);
}
