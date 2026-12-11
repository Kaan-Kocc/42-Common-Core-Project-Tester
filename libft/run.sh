#!/usr/bin/env bash
# **************************************************************************** #
#                                                                              #
#   run.sh - libft tester                                                      #
#                                                                              #
#   By: Kaan Koç                                                               #
#                                                                              #
# **************************************************************************** #

set -u

TESTER_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$TESTER_DIR/build"
TRACE_DIR="$TESTER_DIR/trace"

if [ -t 1 ] && [ -z "${NO_COLOR:-}" ]; then
	GREEN=$'\033[32m'; RED=$'\033[31m'; YELLOW=$'\033[33m'
	BOLD=$'\033[1m'; RESET=$'\033[0m'
else
	GREEN=""; RED=""; YELLOW=""; BOLD=""; RESET=""
fi

usage() {
	cat <<EOF
Usage: ./run.sh [options] [libft_dir] [function|part ...]

  libft_dir       path to your libft (default: ../.. if it has libft.h)
  function        only run these tests, e.g. strlen ft_split
  part            part1, part2 or bonus

Options:
  -a, --asan      build with AddressSanitizer (memory errors and leaks)
  -n, --no-norm   skip norminette
  -h, --help      show this help

Examples:
  ./run.sh ~/libft
  ./run.sh -a ~/libft split itoa
  ./run.sh ~/libft bonus
EOF
}

ok()   { printf "  %-28s %sOK%s\n" "$1" "$GREEN" "$RESET"; }
ko()   { printf "  %-28s %sKO%s %s\n" "$1" "$RED" "$RESET" "${2:-}"; }
warn() { printf "  %-28s %sWARNING%s %s\n" "$1" "$YELLOW" "$RESET" "${2:-}"; }

# ----------------------------------------------------------------------------
# arguments
# ----------------------------------------------------------------------------

ASAN=0
NORM=1
LIBFT_DIR=""
FILTERS=()

while [ $# -gt 0 ]; do
	case "$1" in
		-a|--asan)    ASAN=1 ;;
		-n|--no-norm) NORM=0 ;;
		-h|--help)    usage; exit 0 ;;
		-*)           echo "Unknown option: $1"; usage; exit 2 ;;
		*)
			if [ -z "$LIBFT_DIR" ] && [ -d "$1" ]; then
				LIBFT_DIR="$1"
			else
				FILTERS+=("$1")
			fi
			;;
	esac
	shift
done

if [ -z "$LIBFT_DIR" ]; then
	if [ -f "$TESTER_DIR/../../libft.h" ]; then
		LIBFT_DIR="$TESTER_DIR/../.."
	else
		echo "${RED}Could not find your libft.${RESET} Pass its path:"
		echo "  ./run.sh /path/to/libft"
		exit 2
	fi
fi
LIBFT_DIR="$(cd "$LIBFT_DIR" && pwd)"

printf "\n%slibft tester%s - %s\n" "$BOLD" "$RESET" "$LIBFT_DIR"

rm -rf "$TRACE_DIR"
mkdir -p "$BUILD_DIR" "$TRACE_DIR"

# ----------------------------------------------------------------------------
# project checks
# ----------------------------------------------------------------------------

printf "\n%s[Project]%s\n" "$YELLOW" "$RESET"

MAKEFILE="$LIBFT_DIR/Makefile"
if [ ! -f "$MAKEFILE" ]; then
	ko "Makefile" "not found"
	exit 1
fi
ok "Makefile"

if [ -f "$LIBFT_DIR/libft.h" ]; then ok "libft.h"; else ko "libft.h" "not found"; fi

for rule in all clean fclean re; do
	if grep -qE "^$rule[[:space:]]*:" "$MAKEFILE"; then
		ok "rule: $rule"
	else
		ko "rule: $rule" "missing"
	fi
done

HAS_BONUS_RULE=0
if grep -qE "^bonus[[:space:]]*:" "$MAKEFILE"; then
	HAS_BONUS_RULE=1
	ok "rule: bonus"
fi

for flag in -Wall -Wextra -Werror; do
	if grep -q -- "$flag" "$MAKEFILE"; then
		ok "flag: $flag"
	else
		ko "flag: $flag" "not in Makefile"
	fi
done

if [ "$NORM" -eq 1 ]; then
	if command -v norminette >/dev/null 2>&1; then
		NORM_OUT="$TRACE_DIR/norminette.txt"
		(cd "$LIBFT_DIR" && norminette ./*.c ./*.h) > "$NORM_OUT" 2>&1
		if grep -q "Error" "$NORM_OUT"; then
			ko "norminette" "see trace/norminette.txt"
		else
			ok "norminette"
		fi
	else
		warn "norminette" "not installed, skipped"
	fi
fi

# ----------------------------------------------------------------------------
# build
# ----------------------------------------------------------------------------

printf "\n%s[Build]%s\n" "$YELLOW" "$RESET"

MAKE_LOG="$TRACE_DIR/make.txt"
if ! make -C "$LIBFT_DIR" re > "$MAKE_LOG" 2>&1; then
	ko "make re" "see trace/make.txt"
	exit 1
fi
if [ ! -f "$LIBFT_DIR/libft.a" ]; then
	ko "make re" "libft.a was not created"
	exit 1
fi
ok "make re"

# relink: running make again must not touch libft.a
BEFORE="$(ls -l --time-style=full-iso "$LIBFT_DIR/libft.a" 2>/dev/null || stat -f '%m' "$LIBFT_DIR/libft.a")"
sleep 1
make -C "$LIBFT_DIR" > /dev/null 2>&1
AFTER="$(ls -l --time-style=full-iso "$LIBFT_DIR/libft.a" 2>/dev/null || stat -f '%m' "$LIBFT_DIR/libft.a")"
if [ "$BEFORE" = "$AFTER" ]; then ok "no relink"; else ko "no relink" "make rebuilt libft.a"; fi

if [ "$HAS_BONUS_RULE" -eq 1 ]; then
	if make -C "$LIBFT_DIR" bonus >> "$MAKE_LOG" 2>&1; then
		ok "make bonus"
	else
		ko "make bonus" "see trace/make.txt"
	fi
fi

cp "$LIBFT_DIR/libft.a" "$BUILD_DIR/libft.a"

CFLAGS=(-Wall -Wextra -g -I "$TESTER_DIR/src")
LDFLAGS=()
if [ "$(uname)" = "Darwin" ]; then
	# allow missing (weak) functions to resolve to NULL on macOS
	LDFLAGS+=(-Wl,-undefined,dynamic_lookup)
fi
if [ "$ASAN" -eq 1 ]; then
	CFLAGS+=(-fsanitize=address -fno-omit-frame-pointer)
fi

CC="${CC:-cc}"
if ! "$CC" "${CFLAGS[@]}" "$TESTER_DIR"/src/*.c "$BUILD_DIR/libft.a" \
	${LDFLAGS[@]+"${LDFLAGS[@]}"} -o "$BUILD_DIR/libft_tester" > "$TRACE_DIR/build.txt" 2>&1; then
	ko "tester build" "see trace/build.txt"
	exit 1
fi
ok "tester build"

# ----------------------------------------------------------------------------
# tests
# ----------------------------------------------------------------------------

export LIBFT_TRACE="$TRACE_DIR/trace.txt"
export ASAN_OPTIONS="exitcode=42:log_path=$TRACE_DIR/asan:detect_leaks=1"
export LSAN_OPTIONS="exitcode=43"
: > "$LIBFT_TRACE"

"$BUILD_DIR/libft_tester" ${FILTERS[@]+"${FILTERS[@]}"}
STATUS=$?

if [ -s "$LIBFT_TRACE" ] || ls "$TRACE_DIR"/asan* >/dev/null 2>&1; then
	printf "Details of every KO are in %strace/%s\n" "$BOLD" "$RESET"
fi
if [ "$ASAN" -eq 0 ]; then
	printf "Tip: run with %s-a%s to also catch memory errors and leaks.\n" "$BOLD" "$RESET"
fi

exit $STATUS
