# get_next_line tester

A tester for get_next_line, mandatory part and bonus.

Most cases write a known content to a file or a pipe, read it with your
`get_next_line` until it returns `NULL`, and check every line it got.
The whole tester is built and run once for each `BUFFER_SIZE`.

## Usage

```sh
./run.sh /path/to/get_next_line                 # everything
./run.sh -a /path/to/get_next_line              # with AddressSanitizer (memory errors + leaks)
./run.sh -s 1,42 /path/to/get_next_line         # only some buffer sizes
./run.sh /path/to/get_next_line stdin pipe      # only some groups
```

If you clone the tester inside your get_next_line folder, the path can be left out:

```sh
cd get_next_line
git clone https://github.com/Kaan-Kocc/42-Common-Core-Project-Tester.git
./42-Common-Core-Project-Tester/get_next_line/run.sh
```

| Option            | Meaning                                                      |
|-------------------|--------------------------------------------------------------|
| `-s`, `--size N`  | only test these `BUFFER_SIZE` values (`-s 1 -s 42` or `-s 1,42`) |
| `-a`, `--asan`    | build with `-fsanitize=address`                              |
| `-n`, `--no-norm` | skip norminette                                              |
| `-h`, `--help`    | show help                                                    |

Default sizes: `1 2 3 5 10 42 1000 9999 10000000`.

Groups: `basic` `empty` `no_newline` `boundary` `long` `stdin` `pipe` `errors`
`reuse` and `multi` (bonus). `mandatory` and `bonus` select all groups of one part.

## What it checks

**Project**
- `get_next_line.c`, `get_next_line_utils.c` and `get_next_line.h` exist
- the header declares `char *get_next_line(int fd)`
- norminette on these files and the bonus files (if installed)

**Build**
- every file compiles with `-Wall -Wextra -Werror -D BUFFER_SIZE=n`, for every size
- the files also compile without `-D BUFFER_SIZE` (the subject asks for both)
- only `read`, `malloc` and `free` are called from outside. `lseek` is a KO, an `ft_`
  function that is not in your files is a KO (libft is not allowed), anything else is a warning
- no global variables

Your files are compiled inside the tester's `build/` folder, your project is not changed.

**Tests**

| Group        | What is tested                                                              |
|--------------|-----------------------------------------------------------------------------|
| `basic`      | one line, several lines, spaces and tabs, UTF-8, `\r\n`, lines of 1 to 80 characters |
| `empty`      | empty file, only newlines, empty lines at the start, in the middle and at the end |
| `no_newline` | a last line without `\n`: one character, one word, after an empty line, 1000 characters |
| `boundary`   | lines of `BUFFER_SIZE - 1`, `BUFFER_SIZE`, `BUFFER_SIZE + 1` and `2 * BUFFER_SIZE ± 1` characters, lines whose `\n` is the last byte of a buffer |
| `long`       | 10000 character lines with and without `\n`, long lines between empty lines, 1000 short lines |
| `stdin`      | fd 0 from a pipe (also 70 KB, more than a pipe holds at once) and from a file |
| `pipe`       | data that arrives a little at a time (see below)                            |
| `errors`     | fd -1, a fd that was never opened, a closed fd, a write-only fd, a directory, a read error in the middle of a file |
| `reuse`      | `NULL` again after the end, several files one after the other, the same file read two times |
| `multi`      | bonus: 3 files read in turn, files of different lengths, the same file opened two times, stdin and files, 64 files at once, errors on other fds |

After the last line, every case calls `get_next_line` once more and expects `NULL` again.

### Reading as little as possible

The subject asks to return the line as soon as the newline is found, without reading
the whole file first. The `pipe` group checks this: the next line is only written
after `get_next_line` returned the previous one. If your `get_next_line` keeps reading
after it already has a full line, it waits for data that never comes and the group
ends with `TIMEOUT`.

The last `pipe` case writes two lines at once and nothing more until the second line
was returned. That line is already in your static variable, so `get_next_line` must
return it without calling `read` first.

### Read errors

`errors` case 7 reads two lines, closes the fd so the next `read` fails, then opens
the same file again. Lines that were already read may still be returned before `NULL`,
but after the error nothing of the old file can be left: the new fd must start at the
first line.

This usually fails when `get_next_line` returns `NULL` on an error without freeing its
static variable, for example `if (read(fd, 0, 0) < 0) return (NULL);`.

### BUFFER_SIZE=10000000

A buffer declared as `char buf[BUFFER_SIZE]` is on the stack, and 10 MB is more than
the default stack size (8 MB on Linux and macOS). That gives a `CRASH` with 10000000
only. Allocate the buffer with `malloc`.

## Bonus

The bonus is tested if `get_next_line_bonus.c`, `get_next_line_utils_bonus.c` and
`get_next_line_bonus.h` exist. It gets the same project and build checks, plus
"one static variable" (a warning, found from the symbol names in the compiled files).

With `BUFFER_SIZE=1` nothing is left over between two calls, so a bonus that keeps one
buffer for every fd can still pass with that size. The other sizes catch it.

## Reading the output

```
[BUFFER_SIZE=1]
basic        1.OK 2.OK 3.KO
pipe         1.OK TIMEOUT
long         CRASH (Segmentation fault)
errors       MEMORY ERROR
reuse        1.OK 2.OK LEAK
```

| Result         | Meaning                                                            |
|----------------|--------------------------------------------------------------------|
| `OK` / `KO`    | one test case passed / failed                                      |
| `CRASH`        | get_next_line crashed (segfault, bus error, abort...)              |
| `TIMEOUT`      | the group ran for more than 10 seconds, probably an infinite loop or a `read` that waits forever (see `pipe`) |
| `MEMORY ERROR` | AddressSanitizer found an invalid memory access (only with `-a`)   |
| `LEAK`         | memory was not freed (only with `-a`)                              |

Every group runs in its own process, once for each size, so one crash does not stop
the others.

Details are written to `trace/`:

- `trace.txt`: for each KO, the case and its line in the tester, the input, the call
  that went wrong, what was expected and what your `get_next_line` returned
- `asan.<pid>`: AddressSanitizer reports
- `norminette.txt`, `compile*.txt`, `build_*.txt`: norm and build output
  (the build files are only kept when something failed)

```
BUFFER_SIZE=3, no_newline case 1: one character (tests_files.c:71)
  input:    "a"
  call:     get_next_line(4), call number 1
  expected: "a"
  got:      NULL
```

## Notes

- With `-a`, only memory that nothing points to anymore is reported as a leak, so what
  your static variable still holds at exit is not a `LEAK`. Every case reads until `NULL`,
  so a correct `get_next_line` has freed everything by then.
- `BUFFER_SIZE=0` and negative sizes are not tested: the subject does not say what should happen.
- Binary files and files that change while they are read are not tested (undefined
  behavior in the subject).
- The `boundary` group uses lines of at most 200001 characters, so with `BUFFER_SIZE`
  above 100000 it tests around 100000.
- A full run takes a few seconds, about twice as long with `-a`.
- Works on Linux and macOS. On macOS, `-a` finds memory errors but not leaks.
