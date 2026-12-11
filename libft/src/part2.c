/* ************************************************************************** */
/*                                                                            */
/*   part2.c - tests for the additional functions of libft                    */
/*                                                                            */
/*   By: Kaan Koç                                                             */
/*                                                                            */
/* ************************************************************************** */

#include "harness.h"
#include <limits.h>
#include <stdint.h>

/* Every result is freed right after the check so -a can find real leaks */
#define CHECK_FREE(call, exp) \
	do { \
		char *_r = (call); \
		CHECK_STR(_r, exp); \
		free(_r); \
	} while (0)

void	test_ft_substr(void)
{
	const char	*s = "lorem ipsum dolor";

	CHECK_FREE(ft_substr(s, 0, 5), "lorem");
	CHECK_FREE(ft_substr(s, 6, 5), "ipsum");
	CHECK_FREE(ft_substr(s, 12, 100), "dolor");
	CHECK_FREE(ft_substr(s, 0, 0), "");
	CHECK_FREE(ft_substr(s, 17, 3), "");
	CHECK_FREE(ft_substr(s, 400, 20), "");
	CHECK_FREE(ft_substr(s, 0, SIZE_MAX), s);
	CHECK_FREE(ft_substr("", 0, 1), "");
}

void	test_ft_strjoin(void)
{
	CHECK_FREE(ft_strjoin("42", "Istanbul"), "42Istanbul");
	CHECK_FREE(ft_strjoin("", "abc"), "abc");
	CHECK_FREE(ft_strjoin("abc", ""), "abc");
	CHECK_FREE(ft_strjoin("", ""), "");
}

void	test_ft_strtrim(void)
{
	CHECK_FREE(ft_strtrim("  hello  ", " "), "hello");
	CHECK_FREE(ft_strtrim("xxhixyx", "xy"), "hi");
	CHECK_FREE(ft_strtrim("abc", ""), "abc");
	CHECK_FREE(ft_strtrim("aaaa", "a"), "");
	CHECK_FREE(ft_strtrim("", "abc"), "");
	CHECK_FREE(ft_strtrim(" \t a b \n", " \t\n"), "a b");
	CHECK_FREE(ft_strtrim("-in-side-", "-"), "in-side");
}

static void	free_split(char **tab)
{
	int	i;

	if (!tab)
		return ;
	for (i = 0; tab[i]; i++)
		free(tab[i]);
	free(tab);
}

static int	split_eq(char **got, const char **exp, char *msg, size_t size)
{
	int	i;

	if (!got)
		return (snprintf(msg, size, "returned NULL"), 0);
	for (i = 0; exp[i]; i++)
	{
		if (!got[i] || strcmp(got[i], exp[i]) != 0)
			return (snprintf(msg, size, "word %d: expected \"%s\", got \"%s\"",
					i, exp[i], got[i] ? got[i] : "(null)"), 0);
	}
	if (got[i])
		return (snprintf(msg, size, "extra word \"%s\" or array not "
				"NULL terminated", got[i]), 0);
	return (1);
}

#define SPLIT_CASE(s, c, ...) \
	do { \
		const char	*_exp[] = {__VA_ARGS__}; \
		char		**_got = ft_split(s, c); \
		char		_msg[256]; \
		int			_ok = split_eq(_got, _exp, _msg, sizeof(_msg)); \
		CHECK(_ok, "split(\"%s\", '%c'): %s", s, c, _msg); \
		free_split(_got); \
	} while (0)

void	test_ft_split(void)
{
	SPLIT_CASE("hello world 42", ' ', "hello", "world", "42", NULL);
	SPLIT_CASE("   lots   of   spaces   ", ' ', "lots", "of", "spaces", NULL);
	SPLIT_CASE("nosep", ' ', "nosep", NULL);
	SPLIT_CASE("", ' ', NULL);
	SPLIT_CASE("     ", ' ', NULL);
	SPLIT_CASE(",a,,b,", ',', "a", "b", NULL);
	SPLIT_CASE("x", 'x', NULL);
	SPLIT_CASE("abc", '\0', "abc", NULL);
	SPLIT_CASE("  kaan  42  ", ' ', "kaan", "42", NULL);
}

void	test_ft_itoa(void)
{
	CHECK_FREE(ft_itoa(0), "0");
	CHECK_FREE(ft_itoa(42), "42");
	CHECK_FREE(ft_itoa(-42), "-42");
	CHECK_FREE(ft_itoa(9), "9");
	CHECK_FREE(ft_itoa(-9), "-9");
	CHECK_FREE(ft_itoa(10), "10");
	CHECK_FREE(ft_itoa(1000000), "1000000");
	CHECK_FREE(ft_itoa(INT_MAX), "2147483647");
	CHECK_FREE(ft_itoa(INT_MIN), "-2147483648");
}

static char	map_upper_even(unsigned int i, char c)
{
	if (i % 2 == 0 && c >= 'a' && c <= 'z')
		return (c - 32);
	return (c);
}

static char	map_index(unsigned int i, char c)
{
	(void)c;
	return ('0' + i % 10);
}

void	test_ft_strmapi(void)
{
	CHECK_FREE(ft_strmapi("abcdef", map_upper_even), "AbCdEf");
	CHECK_FREE(ft_strmapi("xxxxxxxxxxxx", map_index), "012345678901");
	CHECK_FREE(ft_strmapi("", map_index), "");
}

static void	iter_upper_odd(unsigned int i, char *c)
{
	if (i % 2 == 1 && *c >= 'a' && *c <= 'z')
		*c -= 32;
}

static int	g_iter_calls;

static void	iter_count(unsigned int i, char *c)
{
	(void)i;
	(void)c;
	g_iter_calls++;
}

void	test_ft_striteri(void)
{
	char	s[] = "abcdef";
	char	e[] = "";

	ft_striteri(s, iter_upper_odd);
	CHECK_STR(s, "aBcDeF");
	g_iter_calls = 0;
	ft_striteri(s, iter_count);
	CHECK_INT(g_iter_calls, 6);
	g_iter_calls = 0;
	ft_striteri(e, iter_count);
	CHECK_INT(g_iter_calls, 0);
}

/* ------------------------------------------------------------------ */
/* put*_fd: write into a pipe and read back what arrived               */
/* ------------------------------------------------------------------ */

#define FD_CASE(call_with_fd, exp) \
	do { \
		int		_p[2]; \
		char	*_out; \
		if (pipe(_p) != 0) \
			break ; \
		{ int fd = _p[1]; call_with_fd; } \
		close(_p[1]); \
		_out = h_read_all(_p[0]); \
		close(_p[0]); \
		CHECK_STR(_out, exp); \
		free(_out); \
	} while (0)

void	test_ft_putchar_fd(void)
{
	FD_CASE(ft_putchar_fd('a', fd), "a");
	FD_CASE(ft_putchar_fd('\n', fd), "\n");
	FD_CASE((ft_putchar_fd('4', fd), ft_putchar_fd('2', fd)), "42");
}

void	test_ft_putstr_fd(void)
{
	FD_CASE(ft_putstr_fd("hello", fd), "hello");
	FD_CASE(ft_putstr_fd("", fd), "");
	FD_CASE(ft_putstr_fd("with\nnewline", fd), "with\nnewline");
}

void	test_ft_putendl_fd(void)
{
	FD_CASE(ft_putendl_fd("hello", fd), "hello\n");
	FD_CASE(ft_putendl_fd("", fd), "\n");
}

void	test_ft_putnbr_fd(void)
{
	FD_CASE(ft_putnbr_fd(0, fd), "0");
	FD_CASE(ft_putnbr_fd(42, fd), "42");
	FD_CASE(ft_putnbr_fd(-42, fd), "-42");
	FD_CASE(ft_putnbr_fd(100, fd), "100");
	FD_CASE(ft_putnbr_fd(INT_MAX, fd), "2147483647");
	FD_CASE(ft_putnbr_fd(INT_MIN, fd), "-2147483648");
}
