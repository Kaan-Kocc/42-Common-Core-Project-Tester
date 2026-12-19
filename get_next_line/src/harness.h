/* ************************************************************************** */
/*                                                                            */
/*   harness.h - small test framework for the get_next_line tester            */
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
# include <fcntl.h>

/* run.sh always passes -D BUFFER_SIZE=n, this is only a fallback */
# ifndef BUFFER_SIZE
#  define BUFFER_SIZE 42
# endif

char	*get_next_line(int fd);

extern FILE			*g_out;
extern FILE			*g_trace;
extern const char	*g_group;
extern int			g_failed;
extern const char	*g_green;
extern const char	*g_red;
extern const char	*g_reset;

/*
** One test case. A case can call get_next_line many times, on one or
** more file descriptors. It is OK only if every call returned what was
** expected. Only the first wrong call is written to the trace.
*/
typedef struct s_case
{
	const char	*name;
	const char	*file;
	int			line;
	const char	*input;
	size_t		input_len;
	int			calls;
	int			failed;
}	t_case;

void	h_begin(t_case *c, const char *name, const char *file, int line);
void	h_input(t_case *c, const char *data, size_t len);
int		h_line(t_case *c, int fd, const char *expected);
int		h_line_n(t_case *c, int fd, const char *expected, size_t len);
int		h_lines(t_case *c, int fd, const char *data, size_t len);
void	h_drain(int fd);
void	h_end(t_case *c);

void	h_check_file(const char *name, const char *data, size_t len,
			const char *file, int line);

/* input sources */
int		h_file(const char *data, size_t len);
char	*h_path(const char *data, size_t len);
int		h_pipe(const char *data, size_t len);
int		h_free_fd(void);

/*
** A pipe fed piece by piece by another process.
** wait_ack: write this chunk only after the reader called h_ack()
** delay_ms: sleep before writing this chunk
*/
typedef struct s_chunk
{
	const char	*data;
	int			wait_ack;
	int			delay_ms;
}	t_chunk;

int		h_script(const t_chunk *chunks, int n, int *ack_fd);
void	h_ack(int ack_fd);
void	h_stop_writers(void);

/* helpers to build test content (exit on malloc failure) */
char	*h_repeat(char c, size_t n, const char *end);
char	*h_join(char *a, const char *b);

# define BEGIN(c, name) h_begin(c, name, __FILE__, __LINE__)

/*
** CHECK(name, content)
** Writes content to a file, reads it with get_next_line until it returns
** NULL, and checks every line. Then get_next_line must return NULL again.
*/
# define CHECK(name, str) h_check_file(name, str, strlen(str), __FILE__, __LINE__)
# define CHECK_N(name, data, len) h_check_file(name, data, len, __FILE__, __LINE__)

/* mandatory groups */
void	test_basic(void);
void	test_empty(void);
void	test_no_newline(void);
void	test_boundary(void);
void	test_long(void);
void	test_stdin(void);
void	test_pipe(void);
void	test_errors(void);
void	test_reuse(void);

/* bonus groups */
void	test_multi(void);

#endif
