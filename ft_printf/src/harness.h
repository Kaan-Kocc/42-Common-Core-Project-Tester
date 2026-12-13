/* ************************************************************************** */
/*                                                                            */
/*   harness.h - small test framework for the ft_printf tester                */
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

typedef int	(*t_printf)(const char *, ...);

int	ft_printf(const char *format, ...);

/*
** Both functions are called through volatile pointers so the compiler
** cannot check or rewrite the calls (for example printf -> puts).
*/
extern t_printf volatile	g_real;
extern t_printf volatile	g_ft;

extern FILE			*g_out;
extern int			g_failed;

typedef struct s_capture
{
	char	*buf;
	size_t	len;
	int		ret;
}	t_capture;

void	cap_start(void);
void	cap_end(t_capture *cap, int ret);
void	h_compare(const char *call, const char *file, int line,
			t_capture *exp, t_capture *got);

/*
** TEST(format, args...)
** Runs printf and ft_printf with the same arguments and compares
** what they wrote (byte by byte) and what they returned.
*/
# define TEST(...) \
	do { \
		t_capture	_exp; \
		t_capture	_got; \
		cap_start(); \
		cap_end(&_exp, g_real(__VA_ARGS__)); \
		cap_start(); \
		cap_end(&_got, g_ft(__VA_ARGS__)); \
		h_compare(#__VA_ARGS__, __FILE__, __LINE__, &_exp, &_got); \
	} while (0)

/* One test group per conversion */
void	test_c(void);
void	test_s(void);
void	test_p(void);
void	test_d(void);
void	test_i(void);
void	test_u(void);
void	test_x(void);
void	test_upper_x(void);
void	test_percent(void);
void	test_mix(void);
void	test_types(void);

#endif
