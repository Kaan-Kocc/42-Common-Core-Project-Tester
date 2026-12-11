/* ************************************************************************** */
/*                                                                            */
/*   part1.c - tests for the libc functions of libft                          */
/*                                                                            */
/*   By: Kaan Koç                                                             */
/*                                                                            */
/* ************************************************************************** */

#include "harness.h"
#include <ctype.h>
#include <limits.h>
#include <stdint.h>

/* ------------------------------------------------------------------ */
/* reference versions of the BSD functions that glibc may not have     */
/* ------------------------------------------------------------------ */

static size_t	ref_strlcpy(char *dst, const char *src, size_t size)
{
	size_t	len;

	len = strlen(src);
	if (size)
	{
		size_t	n = (len >= size) ? size - 1 : len;

		memcpy(dst, src, n);
		dst[n] = '\0';
	}
	return (len);
}

static size_t	ref_strlcat(char *dst, const char *src, size_t size)
{
	size_t	dlen;
	size_t	slen;

	slen = strlen(src);
	dlen = 0;
	while (dlen < size && dst[dlen])
		dlen++;
	if (dlen == size)
		return (size + slen);
	ref_strlcpy(dst + dlen, src, size - dlen);
	return (dlen + slen);
}

static char	*ref_strnstr(const char *big, const char *little, size_t len)
{
	size_t	n;
	size_t	i;

	n = strlen(little);
	if (n == 0)
		return ((char *)big);
	i = 0;
	while (big[i] && i + n <= len)
	{
		if (strncmp(big + i, little, n) == 0)
			return ((char *)big + i);
		i++;
	}
	return (NULL);
}

/* ------------------------------------------------------------------ */
/* character checks: compare with ctype over every value               */
/* ------------------------------------------------------------------ */

#define TEST_CTYPE(ft, ref) \
	do { \
		int	c; \
		int	bad = -2; \
		for (c = -1; c <= 255 && bad == -2; c++) \
			if (!!ft(c) != !!ref(c)) \
				bad = c; \
		CHECK(bad == -2, "wrong result for %d", bad); \
		CHECK(!!ft(-1) == 0 && !!ft(256) == 0, \
			"EOF (-1) and 256 must return 0"); \
	} while (0)

void	test_ft_isalpha(void) { TEST_CTYPE(ft_isalpha, isalpha); }
void	test_ft_isdigit(void) { TEST_CTYPE(ft_isdigit, isdigit); }
void	test_ft_isalnum(void) { TEST_CTYPE(ft_isalnum, isalnum); }
void	test_ft_isprint(void) { TEST_CTYPE(ft_isprint, isprint); }

void	test_ft_isascii(void)
{
	int	c;
	int	bad;

	bad = -2;
	for (c = -1; c <= 300 && bad == -2; c++)
		if (!!ft_isascii(c) != (c >= 0 && c <= 127))
			bad = c;
	CHECK(bad == -2, "wrong result for %d", bad);
	CHECK(!!ft_isascii(0) && !!ft_isascii(127) && !ft_isascii(128),
		"limits 0, 127, 128");
}

void	test_ft_toupper(void)
{
	int	c;
	int	bad;

	bad = -2;
	for (c = -1; c <= 255 && bad == -2; c++)
		if (ft_toupper(c) != toupper(c))
			bad = c;
	CHECK(bad == -2, "wrong result for %d", bad);
	CHECK_INT(ft_toupper('a'), 'A');
	CHECK_INT(ft_toupper('Z'), 'Z');
}

void	test_ft_tolower(void)
{
	int	c;
	int	bad;

	bad = -2;
	for (c = -1; c <= 255 && bad == -2; c++)
		if (ft_tolower(c) != tolower(c))
			bad = c;
	CHECK(bad == -2, "wrong result for %d", bad);
	CHECK_INT(ft_tolower('A'), 'a');
	CHECK_INT(ft_tolower('z'), 'z');
}

/* ------------------------------------------------------------------ */
/* strings                                                             */
/* ------------------------------------------------------------------ */

void	test_ft_strlen(void)
{
	char	big[10001];

	CHECK_INT(ft_strlen(""), 0);
	CHECK_INT(ft_strlen("a"), 1);
	CHECK_INT(ft_strlen("42 Istanbul"), 11);
	CHECK_INT(ft_strlen("abc\0def"), 3);
	memset(big, 'x', 10000);
	big[10000] = '\0';
	CHECK_INT(ft_strlen(big), 10000);
}

void	test_ft_strlcpy(void)
{
	char	a[20];
	char	b[20];
	size_t	ra;
	size_t	rb;

	memset(a, 'z', 20);
	memset(b, 'z', 20);
	ra = ft_strlcpy(a, "hello", 20);
	rb = ref_strlcpy(b, "hello", 20);
	CHECK(ra == rb && memcmp(a, b, 20) == 0, "size bigger than src");
	memset(a, 'z', 20);
	memset(b, 'z', 20);
	ra = ft_strlcpy(a, "hello world", 5);
	rb = ref_strlcpy(b, "hello world", 5);
	CHECK(ra == rb && memcmp(a, b, 20) == 0,
		"truncate: expected \"hell\" ret %zu, got \"%.20s\" ret %zu",
		rb, a, ra);
	memset(a, 'z', 20);
	ra = ft_strlcpy(a, "hello", 0);
	CHECK(ra == 5 && a[0] == 'z', "size 0 must not write, returns strlen");
	memset(a, 'z', 20);
	ra = ft_strlcpy(a, "", 10);
	CHECK(ra == 0 && a[0] == '\0', "empty src");
	memset(a, 'z', 20);
	ra = ft_strlcpy(a, "abc", 1);
	CHECK(ra == 3 && a[0] == '\0' && a[1] == 'z', "size 1");
	memset(a, 'z', 20);
	ra = ft_strlcpy(a, "abcd", 5);
	CHECK(ra == 4 && strcmp(a, "abcd") == 0, "size exactly strlen + 1");
}

void	test_ft_strlcat(void)
{
	char	a[20];
	char	b[20];
	size_t	ra;
	size_t	rb;

#define CAT_CASE(init, src, size) \
	memset(a, 'z', 20); memset(b, 'z', 20); \
	strcpy(a, init); strcpy(b, init); \
	ra = ft_strlcat(a, src, size); rb = ref_strlcat(b, src, size); \
	CHECK(ra == rb && memcmp(a, b, 20) == 0, \
		"dst \"%s\" src \"%s\" size %d: expected \"%s\" ret %zu, " \
		"got \"%.19s\" ret %zu", init, src, size, b, rb, a, ra);

	CAT_CASE("abc", "def", 20);
	CAT_CASE("abc", "defghi", 6);
	CAT_CASE("abc", "def", 3);
	CAT_CASE("abc", "def", 2);
	CAT_CASE("abc", "def", 0);
	CAT_CASE("", "hello", 20);
	CAT_CASE("hello", "", 20);
	CAT_CASE("abc", "defghijklmnop", 10);
#undef CAT_CASE
	memset(a, 'z', 20);
	a[19] = '\0';
	ra = ft_strlcat(a, "abc", 5);
	CHECK(ra == 8 && a[0] == 'z', "dst not terminated within size");
}

void	test_ft_strchr(void)
{
	const char	*s = "teste\0hidden";

	CHECK(ft_strchr(s, 't') == strchr(s, 't'), "first char");
	CHECK(ft_strchr(s, 'e') == strchr(s, 'e'), "middle char");
	CHECK(ft_strchr(s, 'x') == NULL, "char not found must return NULL");
	CHECK(ft_strchr(s, '\0') == s + 5, "'\\0' must return the end");
	CHECK(ft_strchr(s, 'h') == NULL, "must stop at '\\0'");
	CHECK(ft_strchr(s, 't' + 256) == strchr(s, 't' + 256),
		"c must be converted to char");
	CHECK(ft_strchr("", 'a') == NULL, "empty string");
}

void	test_ft_strrchr(void)
{
	const char	*s = "teste\0hidden";

	CHECK(ft_strrchr(s, 't') == s + 3, "last occurrence");
	CHECK(ft_strrchr(s, 'e') == s + 4, "last char");
	CHECK(ft_strrchr(s, 'x') == NULL, "not found must return NULL");
	CHECK(ft_strrchr(s, '\0') == s + 5, "'\\0' must return the end");
	CHECK(ft_strrchr(s, 'h') == NULL, "must stop at '\\0'");
	CHECK(ft_strrchr(s, 't' + 256) == strrchr(s, 't' + 256),
		"c must be converted to char");
	CHECK(ft_strrchr("", 'a') == NULL, "empty string");
}

void	test_ft_strncmp(void)
{
	CHECK_SIGN(ft_strncmp("abc", "abc", 3), 0);
	CHECK_SIGN(ft_strncmp("abc", "abd", 3), strncmp("abc", "abd", 3));
	CHECK_SIGN(ft_strncmp("abc", "abd", 2), 0);
	CHECK_SIGN(ft_strncmp("abc", "ab", 3), strncmp("abc", "ab", 3));
	CHECK_SIGN(ft_strncmp("ab", "abc", 3), strncmp("ab", "abc", 3));
	CHECK_SIGN(ft_strncmp("abc", "xyz", 0), 0);
	CHECK_SIGN(ft_strncmp("test\200", "test\0", 6),
		strncmp("test\200", "test\0", 6));
	CHECK_SIGN(ft_strncmp("abc\0x", "abc\0y", 10), 0);
	CHECK_SIGN(ft_strncmp("", "", 5), 0);
	CHECK_SIGN(ft_strncmp("a", "b", SIZE_MAX), -1);
}

void	test_ft_strnstr(void)
{
	const char	*big = "Foo Bar Baz";

#define NSTR_CASE(b, l, n) \
	CHECK(ft_strnstr(b, l, n) == ref_strnstr(b, l, n), \
		"strnstr(\"%s\", \"%s\", %zu)", b, l, (size_t)(n))

	NSTR_CASE(big, "Bar", 11);
	NSTR_CASE(big, "Bar", 7);
	NSTR_CASE(big, "Bar", 6);
	NSTR_CASE(big, "", 0);
	NSTR_CASE(big, "", 5);
	NSTR_CASE(big, "Foo", 0);
	NSTR_CASE(big, "Baz", 100);
	NSTR_CASE(big, "Bazz", 100);
	NSTR_CASE("aaabc", "aabc", 5);
	NSTR_CASE("", "a", 1);
#undef NSTR_CASE
}

void	test_ft_strdup(void)
{
	char	*d;
	char	*s;

	s = "copy me";
	d = ft_strdup(s);
	CHECK(d != NULL && d != s && strcmp(d, s) == 0, "basic copy");
	free(d);
	d = ft_strdup("");
	CHECK(d != NULL && d[0] == '\0', "empty string");
	free(d);
}

void	test_ft_atoi(void)
{
	const char	*cases[] = {
		"0", "42", "-42", "+42", "   \t\n\v\f\r 123", "2147483647",
		"-2147483648", "12abc", "abc12", "--5", "+-5", "-+5", " - 5",
		"", "   ", "0000123", "-0", "\x01" "5", NULL
	};
	int			i;

	for (i = 0; cases[i]; i++)
		CHECK(ft_atoi(cases[i]) == atoi(cases[i]),
			"atoi(\"%s\"): expected %d, got %d",
			cases[i], atoi(cases[i]), ft_atoi(cases[i]));
}

/* ------------------------------------------------------------------ */
/* memory                                                              */
/* ------------------------------------------------------------------ */

void	test_ft_memset(void)
{
	char	a[32];
	char	b[32];
	void	*r;

	memset(a, 'A', 32);
	memset(b, 'A', 32);
	r = ft_memset(a, 'x', 10);
	memset(b, 'x', 10);
	CHECK(r == a, "must return the pointer it got");
	CHECK_MEM(a, b, 32);
	ft_memset(a, 300, 5);
	memset(b, 300, 5);
	CHECK_MEM(a, b, 32);
	r = ft_memset(a, 'q', 0);
	CHECK(r == a && a[0] == b[0], "n = 0");
}

void	test_ft_bzero(void)
{
	char	a[16];
	char	b[16];

	memset(a, 'A', 16);
	memset(b, 'A', 16);
	ft_bzero(a, 8);
	memset(b, 0, 8);
	CHECK_MEM(a, b, 16);
	ft_bzero(a + 10, 0);
	CHECK_MEM(a, b, 16);
}

void	test_ft_memcpy(void)
{
	char	src[] = "copy\0this too";
	char	a[16];
	char	b[16];
	void	*r;

	memset(a, 'z', 16);
	memset(b, 'z', 16);
	r = ft_memcpy(a, src, 13);
	memcpy(b, src, 13);
	CHECK(r == a, "must return dst");
	CHECK_MEM(a, b, 16);
	r = ft_memcpy(a, src, 0);
	CHECK(r == a, "n = 0 must return dst");
	CHECK(ft_memcpy(NULL, NULL, 0) == NULL, "NULL, NULL, 0 returns NULL");
}

void	test_ft_memmove(void)
{
	char	a[32];
	char	b[32];
	void	*r;

	strcpy(a, "0123456789");
	strcpy(b, "0123456789");
	r = ft_memmove(a + 2, a, 6);
	memmove(b + 2, b, 6);
	CHECK(r == a + 2, "must return dst");
	CHECK_MEM(a, b, 11);
	strcpy(a, "0123456789");
	strcpy(b, "0123456789");
	ft_memmove(a, a + 3, 6);
	memmove(b, b + 3, 6);
	CHECK_MEM(a, b, 11);
	strcpy(a, "same");
	ft_memmove(a, a, 4);
	CHECK(strcmp(a, "same") == 0, "src == dst");
	CHECK(ft_memmove(NULL, NULL, 0) == NULL, "NULL, NULL, 0 returns NULL");
	memset(a, 'A', 32);
	ft_memmove(a, "abc", 0);
	CHECK(a[0] == 'A', "n = 0 must not write");
}

void	test_ft_memchr(void)
{
	const char	s[] = "find\0me\200x";

	CHECK(ft_memchr(s, 'f', 10) == s, "first byte");
	CHECK(ft_memchr(s, 'm', 10) == s + 5, "must go past '\\0'");
	CHECK(ft_memchr(s, 'x', 8) == NULL, "must stop after n bytes");
	CHECK(ft_memchr(s, '\200', 10) == s + 7, "byte above 127");
	CHECK(ft_memchr(s, 'f' + 256, 10) == s, "c converted to unsigned char");
	CHECK(ft_memchr(s, 'f', 0) == NULL, "n = 0");
}

void	test_ft_memcmp(void)
{
	CHECK_SIGN(ft_memcmp("abc", "abc", 3), 0);
	CHECK_SIGN(ft_memcmp("abc", "abd", 3), memcmp("abc", "abd", 3));
	CHECK_SIGN(ft_memcmp("ab\0x", "ab\0y", 4), memcmp("ab\0x", "ab\0y", 4));
	CHECK_SIGN(ft_memcmp("\200", "\0", 1), memcmp("\200", "\0", 1));
	CHECK_SIGN(ft_memcmp("abc", "xyz", 0), 0);
}

void	test_ft_calloc(void)
{
	unsigned char	*p;
	size_t			i;
	int				zero;

	p = ft_calloc(10, sizeof(int));
	zero = (p != NULL);
	for (i = 0; p && i < 10 * sizeof(int); i++)
		if (p[i] != 0)
			zero = 0;
	CHECK(zero, "memory must be zeroed");
	free(p);
	p = ft_calloc(0, 0);
	CHECK(1, "calloc(0, 0) must not crash");
	free(p);
	p = ft_calloc(SIZE_MAX, 2);
	CHECK(p == NULL, "overflow (SIZE_MAX * 2) must return NULL");
	free(p);
	p = ft_calloc(SIZE_MAX / 2 + 2, 2);
	CHECK(p == NULL, "overflow must return NULL");
	free(p);
}
