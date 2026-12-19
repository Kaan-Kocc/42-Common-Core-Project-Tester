/* ************************************************************************** */
/*                                                                            */
/*   tests_files.c - reading regular files                                    */
/*                                                                            */
/*   By: Kaan Koç                                                             */
/*                                                                            */
/* ************************************************************************** */

#include "harness.h"

/* lines are only tested around BUFFER_SIZE up to this size */
#define BOUNDARY_MAX 100000

void	test_basic(void)
{
	char	*s;
	char	line[128];
	int		i;

	CHECK("one line", "hello\n");
	CHECK("three lines", "a\nb\nc\n");
	CHECK("five words", "one\ntwo\nthree\nfour\nfive\n");
	CHECK("spaces and tabs", "  leading and trailing  \n\ttab\tinside\t\n");
	CHECK("utf-8", "çalışkan öğrenci\nİSTANBUL ŞEHİR\n€ and ✓\n");
	CHECK("carriage returns", "dos\r\nline\r\n\r\n");
	CHECK("special characters", "%s %d %% \\ \"quotes\" 'single'\n");
	CHECK("sentence per line",
		"Lorem ipsum dolor sit amet, consectetur adipiscing elit.\n"
		"Sed do eiusmod tempor incididunt ut labore.\n"
		"Ut enim ad minim veniam.\n"
		"Quis nostrud exercitation ullamco laboris nisi ut aliquip.\n");
	s = NULL;
	for (i = 1; i <= 80; i++)
	{
		memset(line, 'a' + i % 26, (size_t)i);
		line[i] = '\n';
		line[i + 1] = '\0';
		s = h_join(s, line);
	}
	CHECK("lines of 1 to 80 characters", s);
	free(s);
	s = NULL;
	for (i = 80; i >= 1; i--)
	{
		memset(line, 'A' + i % 26, (size_t)i);
		line[i] = '\n';
		line[i + 1] = '\0';
		s = h_join(s, line);
	}
	CHECK("lines of 80 to 1 characters", s);
	free(s);
}

void	test_empty(void)
{
	CHECK("empty file", "");
	CHECK("one newline", "\n");
	CHECK("only newlines", "\n\n\n\n\n");
	CHECK("empty lines between", "a\n\n\nb\n");
	CHECK("empty lines first", "\n\nfirst text\n");
	CHECK("empty lines at the end", "text\n\n\n");
	CHECK("newline, then text without newline", "\nx");
	CHECK("alternating", "a\n\nb\n\nc\n\n");
}

void	test_no_newline(void)
{
	char	*s;
	char	*tail;

	CHECK("one character", "a");
	CHECK("one word", "hello");
	CHECK("last line", "first\nsecond\nthird");
	CHECK("after an empty line", "first\n\nlast");
	CHECK("one space", " ");
	CHECK("one tab", "\t");
	s = h_repeat('x', 1000, "");
	CHECK("1000 characters", s);
	free(s);
	tail = h_repeat('y', 1000, "");
	s = h_join(h_join(NULL, "short\n"), tail);
	CHECK("1000 characters after a line", s);
	free(tail);
	free(s);
}

static void	check_repeat(const char *name, char c, size_t n, const char *end)
{
	char	*s;

	s = h_repeat(c, n, end);
	CHECK(name, s);
	free(s);
}

static void	check_lines_of(const char *name, size_t n, int count)
{
	char	*s;
	char	*line;
	int		i;

	line = h_repeat('=', n, "\n");
	s = NULL;
	for (i = 0; i < count; i++)
		s = h_join(s, line);
	CHECK(name, s);
	free(line);
	free(s);
}

/*
** Lines that end exactly at, just before and just after the end of a
** buffer. This is where most off-by-one bugs are.
*/
void	test_boundary(void)
{
	size_t		bs;
	char		name[128];
	size_t		i;
	const char	*labels[] = {"BUFFER_SIZE - 1", "BUFFER_SIZE",
		"BUFFER_SIZE + 1", "2 * BUFFER_SIZE - 1", "2 * BUFFER_SIZE",
		"2 * BUFFER_SIZE + 1"};
	size_t		lens[6];

	bs = BUFFER_SIZE > BOUNDARY_MAX ? BOUNDARY_MAX : BUFFER_SIZE;
	lens[0] = bs - 1;
	lens[1] = bs;
	lens[2] = bs + 1;
	lens[3] = 2 * bs - 1;
	lens[4] = 2 * bs;
	lens[5] = 2 * bs + 1;
	for (i = 0; i < 6; i++)
	{
		snprintf(name, sizeof(name), "line of %s characters, then a line",
			labels[i]);
		check_repeat(name, 'b', lens[i], "\nnext\n");
	}
	for (i = 0; i < 3; i++)
	{
		snprintf(name, sizeof(name), "%s characters, no newline", labels[i]);
		check_repeat(name, 'c', lens[i], "");
	}
	check_lines_of("5 lines of BUFFER_SIZE bytes with the newline", bs - 1, 5);
	check_lines_of("5 lines of BUFFER_SIZE characters", bs, 5);
	check_lines_of("5 lines of BUFFER_SIZE + 1 characters", bs + 1, 5);
	check_repeat("BUFFER_SIZE - 1 characters, then empty lines", 'd', bs - 1,
		"\n\n\n");
}

void	test_long(void)
{
	char	*s;
	char	*part;
	char	line[64];
	int		i;

	check_repeat("10000 characters, then a line", 'L', 10000, "\nafter\n");
	check_repeat("10000 characters, no newline", 'M', 10000, "");
	check_lines_of("3 lines of 5000 characters", 5000, 3);
	part = h_repeat('N', 4000, "\n\nmiddle\n\n");
	s = h_join(h_join(NULL, part), part);
	CHECK("long lines and empty lines", s);
	free(part);
	free(s);
	s = NULL;
	for (i = 1; i <= 1000; i++)
	{
		snprintf(line, sizeof(line), "line number %d\n", i);
		s = h_join(s, line);
	}
	CHECK("1000 short lines", s);
	free(s);
	s = NULL;
	for (i = 1; i <= 200; i++)
	{
		part = h_repeat('a' + i % 26, (size_t)i, "\n");
		s = h_join(s, part);
		free(part);
	}
	CHECK("lines of 1 to 200 characters", s);
	free(s);
}
