/* ************************************************************************** */
/*                                                                            */
/*   harness.h - small test framework for the libft tester                    */
/*                                                                            */
/*   By: Kaan Koç                                                             */
/*                                                                            */
/* ************************************************************************** */

#ifndef HARNESS_H
# define HARNESS_H

# include <stdio.h>
# include <stdlib.h>
# include <string.h>
# include <unistd.h>

/* Colors (disabled when stdout is not a terminal, see main.c) */
extern const char	*g_green;
extern const char	*g_red;
extern const char	*g_yellow;
extern const char	*g_reset;

/* Trace file where every KO is explained */
extern FILE			*g_trace;
extern const char	*g_current;
extern int			g_case;
extern int			g_failed;

void	h_ok(void);
void	h_ko(const char *file, int line, const char *fmt, ...);
char	*h_read_all(int fd);

/*
** CHECK(cond, "message", args...)
** Every CHECK is one numbered case on the output line.
*/
# define CHECK(cond, ...) \
	do { \
		g_case++; \
		if (cond) \
			h_ok(); \
		else \
			h_ko(__FILE__, __LINE__, __VA_ARGS__); \
	} while (0)

# define CHECK_STR(got, exp) \
	do { \
		const char *_g = (got); \
		const char *_e = (exp); \
		CHECK((_g == NULL && _e == NULL) \
			|| (_g && _e && strcmp(_g, _e) == 0), \
			"expected \"%s\", got \"%s\"", \
			_e ? _e : "(null)", _g ? _g : "(null)"); \
	} while (0)

# define CHECK_INT(got, exp) \
	do { \
		long _g = (long)(got); \
		long _e = (long)(exp); \
		CHECK(_g == _e, "expected %ld, got %ld", _e, _g); \
	} while (0)

# define CHECK_SIGN(got, exp) \
	do { \
		int _g = (got); \
		int _e = (exp); \
		CHECK((_g > 0) == (_e > 0) && (_g < 0) == (_e < 0), \
			"expected sign of %d, got %d", _e, _g); \
	} while (0)

# define CHECK_MEM(got, exp, n) \
	CHECK(memcmp((got), (exp), (n)) == 0, \
		"memory differs in the first %zu bytes", (size_t)(n))

/* ---------------------------------------------------------------------- */
/* libft prototypes                                                        */
/* Declared weak so a missing function shows up as MISSING instead of a    */
/* link error that stops every other test.                                 */
/* ---------------------------------------------------------------------- */

# define W __attribute__((weak))

typedef struct s_list
{
	void			*content;
	struct s_list	*next;
}	t_list;

/* Part 1 */
W int		ft_isalpha(int c);
W int		ft_isdigit(int c);
W int		ft_isalnum(int c);
W int		ft_isascii(int c);
W int		ft_isprint(int c);
W size_t	ft_strlen(const char *s);
W void		*ft_memset(void *s, int c, size_t n);
W void		ft_bzero(void *s, size_t n);
W void		*ft_memcpy(void *dst, const void *src, size_t n);
W void		*ft_memmove(void *dst, const void *src, size_t n);
W size_t	ft_strlcpy(char *dst, const char *src, size_t size);
W size_t	ft_strlcat(char *dst, const char *src, size_t size);
W int		ft_toupper(int c);
W int		ft_tolower(int c);
W char		*ft_strchr(const char *s, int c);
W char		*ft_strrchr(const char *s, int c);
W int		ft_strncmp(const char *s1, const char *s2, size_t n);
W void		*ft_memchr(const void *s, int c, size_t n);
W int		ft_memcmp(const void *s1, const void *s2, size_t n);
W char		*ft_strnstr(const char *big, const char *little, size_t len);
W int		ft_atoi(const char *nptr);
W void		*ft_calloc(size_t nmemb, size_t size);
W char		*ft_strdup(const char *s);

/* Part 2 */
W char		*ft_substr(char const *s, unsigned int start, size_t len);
W char		*ft_strjoin(char const *s1, char const *s2);
W char		*ft_strtrim(char const *s1, char const *set);
W char		**ft_split(char const *s, char c);
W char		*ft_itoa(int n);
W char		*ft_strmapi(char const *s, char (*f)(unsigned int, char));
W void		ft_striteri(char *s, void (*f)(unsigned int, char *));
W void		ft_putchar_fd(char c, int fd);
W void		ft_putstr_fd(char *s, int fd);
W void		ft_putendl_fd(char *s, int fd);
W void		ft_putnbr_fd(int n, int fd);

/* Bonus */
W t_list	*ft_lstnew(void *content);
W void		ft_lstadd_front(t_list **lst, t_list *new);
W int		ft_lstsize(t_list *lst);
W t_list	*ft_lstlast(t_list *lst);
W void		ft_lstadd_back(t_list **lst, t_list *new);
W void		ft_lstdelone(t_list *lst, void (*del)(void *));
W void		ft_lstclear(t_list **lst, void (*del)(void *));
W void		ft_lstiter(t_list *lst, void (*f)(void *));
W t_list	*ft_lstmap(t_list *lst, void *(*f)(void *), void (*del)(void *));

# undef W

/* Test functions, one per libft function */
# define T(name) void test_##name(void);

T(ft_isalpha) T(ft_isdigit) T(ft_isalnum) T(ft_isascii) T(ft_isprint)
T(ft_strlen) T(ft_memset) T(ft_bzero) T(ft_memcpy) T(ft_memmove)
T(ft_strlcpy) T(ft_strlcat) T(ft_toupper) T(ft_tolower) T(ft_strchr)
T(ft_strrchr) T(ft_strncmp) T(ft_memchr) T(ft_memcmp) T(ft_strnstr)
T(ft_atoi) T(ft_calloc) T(ft_strdup)

T(ft_substr) T(ft_strjoin) T(ft_strtrim) T(ft_split) T(ft_itoa)
T(ft_strmapi) T(ft_striteri) T(ft_putchar_fd) T(ft_putstr_fd)
T(ft_putendl_fd) T(ft_putnbr_fd)

T(ft_lstnew) T(ft_lstadd_front) T(ft_lstsize) T(ft_lstlast)
T(ft_lstadd_back) T(ft_lstdelone) T(ft_lstclear) T(ft_lstiter)
T(ft_lstmap)

# undef T

#endif
