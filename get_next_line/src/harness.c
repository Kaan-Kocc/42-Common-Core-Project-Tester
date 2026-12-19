/* ************************************************************************** */
/*                                                                            */
/*   harness.c - runs get_next_line, compares the lines and builds inputs     */
/*                                                                            */
/*   By: Kaan Koç                                                             */
/*                                                                            */
/* ************************************************************************** */

#include "harness.h"
#include <errno.h>
#include <signal.h>
#include <sys/wait.h>

#define SHOW_MAX 200
#define DRAIN_MAX 100000
#define MAX_WRITERS 128

static int		g_case = 0;
static pid_t	g_writers[MAX_WRITERS];
static int		g_n_writers = 0;

static void	fatal(const char *what)
{
	perror(what);
	exit(2);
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
		else if (c == '\r')
			fputs("\\r", f);
		else if (c == '\0')
			fputs("\\0", f);
		else if (c == '"' || c == '\\')
			fprintf(f, "\\%c", c);
		else if (c < 32 || c == 127)
			fprintf(f, "\\x%02x", c);
		else
			fputc(c, f);
	}
	fputc('"', f);
	if (len > SHOW_MAX)
		fprintf(f, "... (%zu bytes)", len);
}

static void	put_value(FILE *f, const char *s, size_t len)
{
	if (s)
		put_escaped(f, s, len);
	else
		fputs("NULL", f);
}

static void	report(t_case *c, int fd, const char *exp, size_t exp_len,
				const char *got)
{
	const char	*file;

	if (!g_trace)
		return ;
	file = c->file;
	if (strrchr(file, '/'))
		file = strrchr(file, '/') + 1;
	fprintf(g_trace, "BUFFER_SIZE=%d, %s case %d: %s (%s:%d)\n",
		BUFFER_SIZE, g_group, g_case, c->name, file, c->line);
	if (c->input)
	{
		fprintf(g_trace, "  input:    ");
		put_escaped(g_trace, c->input, c->input_len);
		fputc('\n', g_trace);
	}
	fprintf(g_trace, "  call:     get_next_line(%d), call number %d\n",
		fd, c->calls);
	fprintf(g_trace, "  expected: ");
	put_value(g_trace, exp, exp_len);
	fprintf(g_trace, "\n  got:      ");
	put_value(g_trace, got, got ? strlen(got) : 0);
	fprintf(g_trace, "\n\n");
	fflush(g_trace);
}

/* ------------------------------------------------------------------ */
/* test cases                                                          */
/* ------------------------------------------------------------------ */

void	h_begin(t_case *c, const char *name, const char *file, int line)
{
	memset(c, 0, sizeof(*c));
	c->name = name;
	c->file = file;
	c->line = line;
	g_case++;
}

void	h_input(t_case *c, const char *data, size_t len)
{
	c->input = data;
	c->input_len = len;
}

/* calls get_next_line(fd) once; expected == NULL means it must return NULL */
int	h_line_n(t_case *c, int fd, const char *expected, size_t len)
{
	char	*got;
	int		same;

	got = get_next_line(fd);
	c->calls++;
	if (!expected)
		same = (got == NULL);
	else
		same = got && strlen(got) == len && memcmp(got, expected, len) == 0;
	if (!same && !c->failed)
	{
		c->failed = 1;
		report(c, fd, expected, len, got);
	}
	free(got);
	return (same);
}

int	h_line(t_case *c, int fd, const char *expected)
{
	return (h_line_n(c, fd, expected, expected ? strlen(expected) : 0));
}

/* every line of data, in order, then NULL two times */
int	h_lines(t_case *c, int fd, const char *data, size_t len)
{
	size_t	pos;
	size_t	end;

	pos = 0;
	while (pos < len)
	{
		end = pos;
		while (end < len && data[end] != '\n')
			end++;
		if (end < len)
			end++;
		if (!h_line_n(c, fd, data + pos, end - pos))
			return (0);
		pos = end;
	}
	if (!h_line(c, fd, NULL))
		return (0);
	return (h_line(c, fd, NULL));
}

/*
** After a wrong line, reads what is left so the next case does not get
** the rest of this one from the static variable.
*/
void	h_drain(int fd)
{
	char	*s;
	int		i;

	for (i = 0; i < DRAIN_MAX; i++)
	{
		s = get_next_line(fd);
		if (!s)
			break ;
		free(s);
	}
}

void	h_end(t_case *c)
{
	h_stop_writers();
	if (c->failed)
	{
		g_failed++;
		fprintf(g_out, " %s%d.KO%s", g_red, g_case, g_reset);
	}
	else
		fprintf(g_out, " %s%d.OK%s", g_green, g_case, g_reset);
	fflush(g_out);
}

void	h_check_file(const char *name, const char *data, size_t len,
			const char *file, int line)
{
	t_case	c;
	int		fd;

	h_begin(&c, name, file, line);
	h_input(&c, data, len);
	fd = h_file(data, len);
	if (!h_lines(&c, fd, data, len))
		h_drain(fd);
	close(fd);
	h_end(&c);
}

/* ------------------------------------------------------------------ */
/* input sources                                                       */
/* ------------------------------------------------------------------ */

static int	write_all(int fd, const char *data, size_t len)
{
	ssize_t	r;

	while (len > 0)
	{
		r = write(fd, data, len);
		if (r < 0 && errno == EINTR)
			continue ;
		if (r <= 0)
			return (-1);
		data += r;
		len -= (size_t)r;
	}
	return (0);
}

static int	make_temp(char *path, size_t size, const char *data, size_t len)
{
	const char	*dir;
	int			fd;

	dir = getenv("GNL_TMP");
	if (!dir || !*dir)
		dir = "/tmp";
	snprintf(path, size, "%s/gnl_XXXXXX", dir);
	fd = mkstemp(path);
	if (fd < 0)
		fatal("get_next_line tester: temp file");
	if (write_all(fd, data, len) < 0)
		fatal("get_next_line tester: temp file");
	close(fd);
	return (0);
}

/* a read-only fd on a file holding data (the file is already unlinked) */
int	h_file(const char *data, size_t len)
{
	char	path[4096];
	int		fd;

	make_temp(path, sizeof(path), data, len);
	fd = open(path, O_RDONLY);
	unlink(path);
	if (fd < 0)
		fatal("get_next_line tester: open");
	return (fd);
}

/* the path of a new file holding data; free it and unlink it after use */
char	*h_path(const char *data, size_t len)
{
	char	path[4096];
	char	*copy;

	make_temp(path, sizeof(path), data, len);
	copy = strdup(path);
	if (!copy)
		fatal("get_next_line tester: malloc");
	return (copy);
}

static void	add_writer(pid_t pid)
{
	if (g_n_writers < MAX_WRITERS)
		g_writers[g_n_writers++] = pid;
}

/* read end of a pipe; another process writes data into it, then closes it */
int	h_pipe(const char *data, size_t len)
{
	int		p[2];
	pid_t	pid;

	if (pipe(p) < 0)
		fatal("get_next_line tester: pipe");
	fflush(NULL);
	pid = fork();
	if (pid < 0)
		fatal("get_next_line tester: fork");
	if (pid == 0)
	{
		close(p[0]);
		write_all(p[1], data, len);
		_exit(0);
	}
	close(p[1]);
	add_writer(pid);
	return (p[0]);
}

/* read end of a pipe written chunk by chunk, see t_chunk in harness.h */
int	h_script(const t_chunk *chunks, int n, int *ack_fd)
{
	int		d[2];
	int		a[2];
	pid_t	pid;
	char	b;
	int		i;

	if (pipe(d) < 0 || pipe(a) < 0)
		fatal("get_next_line tester: pipe");
	fflush(NULL);
	pid = fork();
	if (pid < 0)
		fatal("get_next_line tester: fork");
	if (pid == 0)
	{
		close(d[0]);
		close(a[1]);
		for (i = 0; i < n; i++)
		{
			if (chunks[i].wait_ack && read(a[0], &b, 1) <= 0)
				_exit(0);
			if (chunks[i].delay_ms)
				usleep((useconds_t)chunks[i].delay_ms * 1000);
			if (write_all(d[1], chunks[i].data, strlen(chunks[i].data)) < 0)
				_exit(0);
		}
		_exit(0);
	}
	close(d[1]);
	close(a[0]);
	add_writer(pid);
	*ack_fd = a[1];
	return (d[0]);
}

void	h_ack(int ack_fd)
{
	if (write(ack_fd, "k", 1) < 0)
		return ;
}

void	h_stop_writers(void)
{
	int	i;

	for (i = 0; i < g_n_writers; i++)
	{
		kill(g_writers[i], SIGKILL);
		waitpid(g_writers[i], NULL, 0);
	}
	g_n_writers = 0;
}

/* a file descriptor number that is not open */
int	h_free_fd(void)
{
	int	fd;

	for (fd = 100; fd < 10000; fd++)
		if (fcntl(fd, F_GETFD) == -1 && errno == EBADF)
			return (fd);
	return (9999);
}

/* ------------------------------------------------------------------ */
/* content helpers                                                     */
/* ------------------------------------------------------------------ */

/* n times c, followed by end */
char	*h_repeat(char c, size_t n, const char *end)
{
	size_t	end_len;
	char	*s;

	end_len = strlen(end);
	s = malloc(n + end_len + 1);
	if (!s)
		fatal("get_next_line tester: malloc");
	memset(s, c, n);
	memcpy(s + n, end, end_len + 1);
	return (s);
}

/* appends b to a (a can be NULL) and returns the result */
char	*h_join(char *a, const char *b)
{
	size_t	a_len;
	size_t	b_len;
	char	*s;

	a_len = a ? strlen(a) : 0;
	b_len = strlen(b);
	s = realloc(a, a_len + b_len + 1);
	if (!s)
		fatal("get_next_line tester: malloc");
	memcpy(s + a_len, b, b_len + 1);
	return (s);
}
