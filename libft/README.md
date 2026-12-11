# libft tester

A tester for the mandatory part of libft (Part 1 and Part 2).

## Usage

```sh
./run.sh /path/to/libft                 # everything
./run.sh -a /path/to/libft              # with AddressSanitizer (memory errors + leaks)
./run.sh /path/to/libft strlen split    # only some functions
./run.sh /path/to/libft part2           # only Part 2
```

If you clone the tester inside your libft folder, the path can be left out:

```sh
cd libft
git clone https://github.com/Kaan-Kocc/42-Common-Core-Project-Tester.git
./42-Common-Core-Project-Tester/libft/run.sh
```

| Option          | Meaning                               |
|-----------------|---------------------------------------|
| `-a`, `--asan`  | build with `-fsanitize=address`       |
| `-n`, `--no-norm` | skip norminette                     |
| `-h`, `--help`  | show help                             |

## What it checks

**Project**
- Makefile exists with the `all`, `clean`, `fclean` and `re` rules
- `-Wall -Wextra -Werror` are in the Makefile
- `libft.h` exists
- norminette (if installed)
- `make re` builds `libft.a`
- running `make` again does not relink

**Functions**
- Part 1 results are compared with the real libc functions where they exist
  (`strlcpy`, `strlcat` and `strnstr` are compared with BSD-style reference versions)
- Part 2 results are compared with expected outputs, including edge cases such as
  `INT_MIN`, empty strings, a `start` past the end in `ft_substr`, and separators
  at the edges in `ft_split`
- `put*_fd` functions are tested by writing into a pipe

## Reading the output

```
ft_strlen        1.OK 2.KO 3.KO
ft_split         CRASH (Segmentation fault)
ft_isalnum       TIMEOUT
ft_bzero         MISSING
ft_strjoin       MEMORY ERROR
ft_strdup        1.OK 2.OK LEAK
```

| Result         | Meaning                                                          |
|----------------|------------------------------------------------------------------|
| `OK` / `KO`    | one test case passed / failed                                    |
| `CRASH`        | the function crashed (segfault, bus error, abort...)             |
| `TIMEOUT`      | it ran for more than 5 seconds, probably an infinite loop        |
| `MISSING`      | the function is not in `libft.a`                                 |
| `MEMORY ERROR` | AddressSanitizer found an out-of-bounds access (only with `-a`)  |
| `LEAK`         | memory was not freed (only with `-a`)                            |

Every function runs in its own process, so one crash does not stop the others.

Details are written to `trace/`:

- `trace.txt`: why each KO failed (expected vs got, with the line of the test)
- `asan.<pid>`: AddressSanitizer reports
- `make.txt`, `build.txt`, `norminette.txt`: build and norm output

## Notes

- `NULL` arguments are not tested on purpose: the subject does not say what should happen.
- A `LEAK` can come from a helper function. For example, if `ft_substr` uses
  `ft_strdup` and `ft_strdup` leaks, both are reported.
- Works on Linux and macOS. On macOS, `-a` finds memory errors but not leaks.
- Bonus tests are not included yet.
