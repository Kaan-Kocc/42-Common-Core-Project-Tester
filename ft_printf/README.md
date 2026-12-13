# ft_printf tester

A tester for the mandatory part of ft_printf (`cspdiuxX%`).

Every case calls the real `printf` and your `ft_printf` with the same arguments,
then compares what they wrote, byte by byte, and what they returned.

## Usage

```sh
./run.sh /path/to/ft_printf             # everything
./run.sh -a /path/to/ft_printf          # with AddressSanitizer (memory errors + leaks)
./run.sh /path/to/ft_printf p x X       # only some groups
```

If you clone the tester inside your ft_printf folder, the path can be left out:

```sh
cd ft_printf
git clone https://github.com/Kaan-Kocc/42-Common-Core-Project-Tester.git
./42-Common-Core-Project-Tester/ft_printf/run.sh
```

| Option            | Meaning                                 |
|-------------------|-----------------------------------------|
| `-a`, `--asan`    | build with `-fsanitize=address`         |
| `-n`, `--no-norm` | skip norminette                         |
| `-h`, `--help`    | show help                               |

Groups: `c` `s` `p` `d` `i` `u` `x` `X` `percent` `mix` `types`
(`%c`, `%d`... and `%%` work too).

## What it checks

**Project**
- Makefile with `NAME = libftprintf.a` and the `$(NAME)`, `all`, `clean`, `fclean` and `re` rules
- `-Wall -Wextra -Werror` are in the Makefile
- `libtool` is not used (the subject asks for `ar`)
- a header declares `ft_printf`
- norminette on your `.c` and `.h` files (if installed)

**Build**
- `make re` creates `libftprintf.a` at the root of the project
- running `make` again does not relink
- `ft_printf` is inside `libftprintf.a`
- the library only calls `malloc`, `free` and `write` from outside (other functions are reported as a warning)
- if you use libft, its functions are inside `libftprintf.a` too, because the evaluation links only that file

**Conversions**

| Group     | What is tested                                                          |
|-----------|-------------------------------------------------------------------------|
| `%c`      | normal characters, `'\0'`, 127, 128, 255, -1, several in a row         |
| `%s`      | empty string, `NULL`, tabs and newlines, UTF-8, a 5000 character string |
| `%p`      | `NULL`, small values, stack and heap addresses, `LONG_MIN`, `ULONG_MAX` |
| `%d` `%i` | 0, ±1, ±9, ±10, `INT_MAX`, `INT_MIN`, several in a row                  |
| `%u`      | 0, `INT_MAX + 1`, `UINT_MAX`                                            |
| `%x` `%X` | 0, 15, 16, 255, `0xdeadbeef`, `UINT_MAX`, `INT_MIN`                     |
| `%%`      | alone, repeated, next to other conversions                             |
| `mix`     | empty format, no conversion, a 5000 character format, every conversion together, 10+ arguments |
| `types`   | every conversion reads the right argument size (see below)             |

### Argument sizes

`%c`, `%d` and `%i` must read an `int`, and `%u`, `%x` and `%X` an `unsigned int`.
A common bug is `va_arg(args, unsigned long)` for `%x`: it usually works, until
the upper half of the 64-bit register or stack slot holding the argument is not zero.

The `types` group passes 64-bit values with a non-zero upper half to simulate this.
The real `printf` reads only the lower 32 bits, so if your output differs, one of
your `va_arg` calls uses the wrong type.

## Reading the output

```
%c           1.OK 2.OK 3.KO
%s           1.OK 2.OK 3.OK CRASH (Segmentation fault)
%%           TIMEOUT
%d           MEMORY ERROR
%s           1.OK 2.OK LEAK
```

| Result         | Meaning                                                           |
|----------------|-------------------------------------------------------------------|
| `OK` / `KO`    | one test case passed / failed                                     |
| `CRASH`        | ft_printf crashed (segfault, bus error, abort...)                 |
| `TIMEOUT`      | it ran for more than 5 seconds, probably an infinite loop         |
| `MEMORY ERROR` | AddressSanitizer found an invalid memory access (only with `-a`)  |
| `LEAK`         | memory was not freed (only with `-a`)                             |

Every group runs in its own process, so one crash does not stop the others.

Details are written to `trace/`:

- `trace.txt`: the call, the expected output and the output you got, with both return values
- `asan.<pid>`: AddressSanitizer reports
- `make.txt`, `make_asan.txt`, `build.txt`, `norminette.txt`: build and norm output

## Notes

- With `-a`, your project is first built with `make re CC="cc -fsanitize=address ..."`,
  then built again normally, so it is left exactly as a plain `make` leaves it.
  If your Makefile does not use `$(CC)`, only leaks can be found.
- Results are compared with the `printf` of the system you run on. `%p` with `NULL`
  prints `(nil)` on Linux and `0x0` on macOS, so run the tester on the same system as
  your evaluation.
- Undefined behavior is not tested: an unknown conversion, a `%` at the end of the
  format, or a `NULL` format.
- Works on Linux and macOS. On macOS, `-a` finds memory errors but not leaks.
- Bonus tests are not included yet.
