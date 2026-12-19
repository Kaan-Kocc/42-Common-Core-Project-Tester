/* ************************************************************************** */
/*                                                                            */
/*   tests_fds.c - stdin, pipes, invalid file descriptors and reuse           */
/*                                                                            */
/*   By: Kaan Koç                                                             */
/*                                                                            */
/* ************************************************************************** */

#include "harness.h"

/* ------------------------------------------------------------------ */
/* stdin                                                               */
/* ------------------------------------------------------------------ */

static void	on_stdin(int fd)
{
	if (dup2(fd, STDIN_FILENO) < 0)
	{
		perror("get_next_line tester: dup2");
		exit(2);
	}
	close(fd);
}

static void	stdin_case(const char *name, const char *data, int from_file,
				const char *file, int line)
{
	t_case	c;
	size_t	len;

	len = strlen(data);
	h_begin(&c, name, file, line);
	h_input(&c, data, len);
	if (from_file)
		on_stdin(h_file(data, len));
	else
		on_stdin(h_pipe(data, len));
	if (!h_lines(&c, STDIN_FILENO, data, len))
		h_drain(STDIN_FILENO);
	h_end(&c);
}

#define STDIN_PIPE(name, data) stdin_case(name, data, 0, __FILE__, __LINE__)
#define STDIN_FILE(name, data) stdin_case(name, data, 1, __FILE__, __LINE__)

void	test_stdin(void)
{
	char	*s;
	char	line[64];
	int		i;

	STDIN_PIPE("three lines", "first\nsecond\nthird\n");
	STDIN_PIPE("last line without newline", "first\nlast");
	STDIN_PIPE("empty input", "");
	STDIN_PIPE("only newlines", "\n\n\n");
	s = NULL;
	for (i = 1; i <= 1500; i++)
	{
		snprintf(line, sizeof(line), "stdin line number %4d, more than a pipe holds\n",
			i);
		s = h_join(s, line);
	}
	STDIN_PIPE("more than a pipe can hold (70 KB)", s);
	free(s);
	STDIN_FILE("file redirected to stdin", "from a file\nsecond line\n");
}

/* ------------------------------------------------------------------ */
/* pipes written a little at a time                                    */
/* ------------------------------------------------------------------ */

/*
** The writer only sends a chunk marked wait_ack after the previous line
** was returned. If get_next_line keeps reading after it has a full line,
** it waits for data that never comes and the group ends with TIMEOUT.
*/
static void	script_case(const char *name, const t_chunk *chunks, int n,
				const char **lines, const char *file, int line)
{
	t_case	c;
	int		fd;
	int		ack;
	int		i;

	h_begin(&c, name, file, line);
	fd = h_script(chunks, n, &ack);
	for (i = 0; lines[i]; i++)
	{
		if (!h_line(&c, fd, lines[i]))
			break ;
		h_ack(ack);
	}
	if (!c.failed)
		h_line(&c, fd, NULL);
	close(ack);
	if (c.failed)
	{
		h_stop_writers();
		h_drain(fd);
	}
	close(fd);
	h_end(&c);
}

#define SCRIPT(name, chunks, lines) \
	script_case(name, chunks, (int)(sizeof(chunks) / sizeof(chunks[0])), \
		lines, __FILE__, __LINE__)

void	test_pipe(void)
{
	const t_chunk	one_by_one[] = {
		{"first line\n", 0, 0}, {"second line\n", 1, 0}, {"third line\n", 1, 0}};
	const char		*one_by_one_lines[] = {
		"first line\n", "second line\n", "third line\n", NULL};
	const t_chunk	pieces[] = {
		{"hel", 0, 0}, {"lo ", 0, 20}, {"wor", 0, 20}, {"ld\n", 0, 20},
		{"bye", 1, 0}, {"\n", 0, 20}};
	const char		*pieces_lines[] = {"hello world\n", "bye\n", NULL};
	const t_chunk	no_nl[] = {{"abc\n", 0, 0}, {"def", 1, 0}};
	const char		*no_nl_lines[] = {"abc\n", "def", NULL};
	const t_chunk	empty[] = {{"\n", 0, 0}, {"\n", 1, 0}, {"end\n", 1, 0}};
	const char		*empty_lines[] = {"\n", "\n", "end\n", NULL};
	const t_chunk	ahead[] = {
		{"one\ntwo\n", 0, 0}, {"", 1, 0}, {"three\n", 1, 0}};
	const char		*ahead_lines[] = {"one\n", "two\n", "three\n", NULL};

	SCRIPT("one line at a time", one_by_one, one_by_one_lines);
	SCRIPT("line written in pieces", pieces, pieces_lines);
	SCRIPT("last line without newline", no_nl, no_nl_lines);
	SCRIPT("empty lines one at a time", empty, empty_lines);
	SCRIPT("second line already read, no new data yet", ahead, ahead_lines);
}

/* ------------------------------------------------------------------ */
/* invalid file descriptors and read errors                            */
/* ------------------------------------------------------------------ */

void	test_errors(void)
{
	t_case		c;
	int			fd;
	char		*path;
	const char	*data;

	BEGIN(&c, "fd -1");
	h_line(&c, -1, NULL);
	h_end(&c);
	BEGIN(&c, "fd that was never opened");
	h_line(&c, h_free_fd(), NULL);
	h_end(&c);
	BEGIN(&c, "closed fd");
	fd = h_file("text\n", 5);
	close(fd);
	h_line(&c, fd, NULL);
	h_end(&c);
	BEGIN(&c, "fd opened write-only");
	path = h_path("text\n", 5);
	fd = open(path, O_WRONLY);
	h_line(&c, fd, NULL);
	close(fd);
	unlink(path);
	free(path);
	h_end(&c);
	BEGIN(&c, "directory");
	fd = open("/", O_RDONLY);
	h_line(&c, fd, NULL);
	close(fd);
	h_end(&c);
	BEGIN(&c, "a file still works after invalid fds");
	data = "after the errors\nsecond line\n";
	h_input(&c, data, strlen(data));
	h_line(&c, -1, NULL);
	h_line(&c, h_free_fd(), NULL);
	fd = h_file(data, strlen(data));
	if (!h_lines(&c, fd, data, strlen(data)))
		h_drain(fd);
	close(fd);
	h_end(&c);

	/*
	** Two lines are read, then the fd is closed so the next read fails.
	** The lines already read may still be returned, but after the error
	** nothing of this file can be left: reading it again from a new fd
	** must start at the first line.
	*/
	BEGIN(&c, "read error in the middle of a file, then the same file");
	data = "aaaaaaaaaa\nbbbbbbbbbb\ncccccccccc\ndddddddddd\neeeee";
	h_input(&c, data, strlen(data));
	path = h_path(data, strlen(data));
	fd = open(path, O_RDONLY);
	h_line(&c, fd, "aaaaaaaaaa\n");
	h_line(&c, fd, "bbbbbbbbbb\n");
	close(fd);
	h_drain(fd);
	fd = open(path, O_RDONLY);
	if (!h_lines(&c, fd, data, strlen(data)))
		h_drain(fd);
	close(fd);
	unlink(path);
	free(path);
	h_end(&c);
}

/* ------------------------------------------------------------------ */
/* calling get_next_line again after the end, and new files            */
/* ------------------------------------------------------------------ */

static void	read_all(t_case *c, const char *data)
{
	int	fd;

	fd = h_file(data, strlen(data));
	if (!h_lines(c, fd, data, strlen(data)))
		h_drain(fd);
	close(fd);
}

void	test_reuse(void)
{
	t_case		c;
	int			fd;
	char		*path;
	const char	*data;

	BEGIN(&c, "NULL every time after the end");
	data = "one\ntwo\n";
	h_input(&c, data, strlen(data));
	fd = h_file(data, strlen(data));
	if (h_lines(&c, fd, data, strlen(data)))
	{
		h_line(&c, fd, NULL);
		h_line(&c, fd, NULL);
	}
	close(fd);
	h_end(&c);
	BEGIN(&c, "two files, one after the other");
	read_all(&c, "first file\nline 2\n");
	read_all(&c, "second file\nline 2\nline 3\n");
	h_end(&c);
	BEGIN(&c, "file without newline, then another file");
	read_all(&c, "no newline");
	read_all(&c, "next file\n");
	h_end(&c);
	BEGIN(&c, "empty file between two files");
	read_all(&c, "first\n");
	read_all(&c, "");
	read_all(&c, "third\n");
	h_end(&c);
	BEGIN(&c, "same file read two times");
	data = "same\nfile\ntwice";
	path = h_path(data, strlen(data));
	fd = open(path, O_RDONLY);
	if (!h_lines(&c, fd, data, strlen(data)))
		h_drain(fd);
	close(fd);
	fd = open(path, O_RDONLY);
	if (!h_lines(&c, fd, data, strlen(data)))
		h_drain(fd);
	close(fd);
	unlink(path);
	free(path);
	h_end(&c);
}
