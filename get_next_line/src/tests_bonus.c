/* ************************************************************************** */
/*                                                                            */
/*   tests_bonus.c - reading several file descriptors at the same time        */
/*                                                                            */
/*   By: Kaan Koç                                                             */
/*                                                                            */
/* ************************************************************************** */

#include "harness.h"

#define MAX_FDS 64

/* the next line of data from *pos, as get_next_line should return it */
static size_t	next_line(const char *data, size_t *pos)
{
	size_t	len;
	size_t	start;

	len = strlen(data);
	start = *pos;
	while (*pos < len && data[*pos] != '\n')
		(*pos)++;
	if (*pos < len)
		(*pos)++;
	return (*pos - start);
}

/*
** Reads one line from each fd in turn until every fd returned NULL,
** then calls each fd once more (it must still return NULL).
*/
static void	round_robin(t_case *c, const int *fds, const char **data, int n)
{
	size_t	pos[MAX_FDS];
	int		done[MAX_FDS];
	size_t	start;
	size_t	len;
	int		left;
	int		i;

	memset(pos, 0, sizeof(pos));
	memset(done, 0, sizeof(done));
	left = n;
	while (left > 0 && !c->failed)
	{
		for (i = 0; i < n && !c->failed; i++)
		{
			if (done[i])
				continue ;
			start = pos[i];
			len = next_line(data[i], &pos[i]);
			if (len > 0)
				h_line_n(c, fds[i], data[i] + start, len);
			else
			{
				h_line(c, fds[i], NULL);
				done[i] = 1;
				left--;
			}
		}
	}
	for (i = 0; i < n && !c->failed; i++)
		h_line(c, fds[i], NULL);
}

static void	close_all(t_case *c, const int *fds, int n)
{
	int	i;

	for (i = 0; i < n; i++)
	{
		if (c->failed)
			h_drain(fds[i]);
		close(fds[i]);
	}
}

static void	files_case(const char *name, const char **data, int n,
				const char *file, int line)
{
	t_case	c;
	int		fds[MAX_FDS];
	int		i;

	h_begin(&c, name, file, line);
	for (i = 0; i < n; i++)
		fds[i] = h_file(data[i], strlen(data[i]));
	round_robin(&c, fds, data, n);
	close_all(&c, fds, n);
	h_end(&c);
}

#define FILES(name, data) \
	files_case(name, data, (int)(sizeof(data) / sizeof(data[0])), \
		__FILE__, __LINE__)

static void	same_file_twice(void)
{
	t_case		c;
	const char	*data;
	char		*path;
	int			a;
	int			b;

	BEGIN(&c, "same file opened two times");
	data = "first line of the file\nsecond line\nthird line\n";
	h_input(&c, data, strlen(data));
	path = h_path(data, strlen(data));
	a = open(path, O_RDONLY);
	b = open(path, O_RDONLY);
	h_line(&c, a, "first line of the file\n");
	h_line(&c, a, "second line\n");
	h_line(&c, b, "first line of the file\n");
	h_line(&c, a, "third line\n");
	h_line(&c, b, "second line\n");
	h_line(&c, a, NULL);
	h_line(&c, b, "third line\n");
	h_line(&c, b, NULL);
	if (c.failed)
	{
		h_drain(a);
		h_drain(b);
	}
	close(a);
	close(b);
	unlink(path);
	free(path);
	h_end(&c);
}

static void	stdin_and_files(void)
{
	t_case		c;
	const char	*data[] = {
		"stdin line 1\nstdin line 2\nstdin line 3\n",
		"file A line 1\nfile A line 2\n",
		"file B line 1\nfile B line 2\nfile B line 3\nfile B line 4"};
	int			fds[3];
	int			fd;

	BEGIN(&c, "stdin and two files");
	fd = h_pipe(data[0], strlen(data[0]));
	if (dup2(fd, STDIN_FILENO) < 0)
	{
		perror("get_next_line tester: dup2");
		exit(2);
	}
	close(fd);
	fds[0] = STDIN_FILENO;
	fds[1] = h_file(data[1], strlen(data[1]));
	fds[2] = h_file(data[2], strlen(data[2]));
	round_robin(&c, fds, data, 3);
	if (c.failed)
		h_drain(STDIN_FILENO);
	close_all(&c, fds + 1, 2);
	h_end(&c);
}

static void	many_files(void)
{
	t_case	c;
	char	*data[MAX_FDS];
	int		fds[MAX_FDS];
	char	line[64];
	int		i;
	int		j;

	BEGIN(&c, "64 files at the same time");
	for (i = 0; i < MAX_FDS; i++)
	{
		data[i] = NULL;
		for (j = 1; j <= 3; j++)
		{
			snprintf(line, sizeof(line), "file %d, line %d\n", i + 1, j);
			data[i] = h_join(data[i], line);
		}
		fds[i] = h_file(data[i], strlen(data[i]));
	}
	round_robin(&c, fds, (const char **)data, MAX_FDS);
	close_all(&c, fds, MAX_FDS);
	for (i = 0; i < MAX_FDS; i++)
		free(data[i]);
	h_end(&c);
}

/*
** Errors on other fds must not touch what is kept for a fd still being
** read, and a fd number freed after an error must start clean.
*/
static void	errors_between(void)
{
	t_case		c;
	const char	*a_data;
	const char	*b_data;
	const char	*r_data;
	int			a;
	int			b;
	int			reused;

	BEGIN(&c, "errors on other fds while reading one");
	a_data = "kept line number 1\nkept line number 2\nkept line number 3\n";
	a = h_file(a_data, strlen(a_data));
	b_data = "closed line number 1\nclosed line number 2\nclosed 3\n";
	b = h_file(b_data, strlen(b_data));
	h_line(&c, a, "kept line number 1\n");
	h_line(&c, b, "closed line number 1\n");
	h_line(&c, -1, NULL);
	h_line(&c, h_free_fd(), NULL);
	close(b);
	h_drain(b);
	h_line(&c, a, "kept line number 2\n");
	r_data = "new file in the same fd\nend\n";
	reused = h_file(r_data, strlen(r_data));
	h_line(&c, reused, "new file in the same fd\n");
	h_line(&c, a, "kept line number 3\n");
	h_line(&c, reused, "end\n");
	h_line(&c, a, NULL);
	h_line(&c, reused, NULL);
	if (c.failed)
	{
		h_drain(a);
		h_drain(reused);
	}
	close(a);
	close(reused);
	h_end(&c);
}

void	test_multi(void)
{
	const char	*three[] = {
		"first file, line 1\nfirst file, line 2\nfirst file, line 3\n",
		"second file, line 1\nsecond file, line 2\nsecond file, line 3\n",
		"third file, line 1\nthird file, line 2\nthird file, line 3\n"};
	const char	*uneven[] = {
		"only one line\n",
		"one\ntwo\nthree\nfour\nfive\n",
		"",
		"a longer line that needs more than one read for small sizes\nlast"};

	FILES("three files, one line from each in turn", three);
	FILES("files of different lengths", uneven);
	same_file_twice();
	stdin_and_files();
	many_files();
	errors_between();
}
