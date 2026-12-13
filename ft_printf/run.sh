#!/usr/bin/env bash
# **************************************************************************** #
#                                                                              #
#   run.sh - ft_printf tester                                                  #
#                                                                              #
#   By: Kaan Koç                                                               #
#                                                                              #
# **************************************************************************** #

set -u

TESTER_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TESTER_ROOT="$(cd "$TESTER_DIR/.." && pwd)"
BUILD_DIR="$TESTER_DIR/build"
TRACE_DIR="$TESTER_DIR/trace"
LIB_NAME="libftprintf.a"

if [ -t 1 ] && [ -z "${NO_COLOR:-}" ]; then
	GREEN=$'\033[32m'; RED=$'\033[31m'; YELLOW=$'\033[33m'
	BOLD=$'\033[1m'; RESET=$'\033[0m'
else
	GREEN=""; RED=""; YELLOW=""; BOLD=""; RESET=""
fi

usage() {
	cat <<EOF
Usage: ./run.sh [options] [ft_printf_dir] [group ...]

  ft_printf_dir   path to your ft_printf (default: ../.. if it has a Makefile
                  that builds $LIB_NAME)
  group           only run these groups: c s p d i u x X percent mix types

Options:
  -a, --asan      build with AddressSanitizer (memory errors and leaks)
  -n, --no-norm   skip norminette
  -h, --help      show this help

Examples:
  ./run.sh ~/ft_printf
  ./run.sh -a ~/ft_printf
  ./run.sh ~/ft_printf p x X
EOF
}

ok()   { printf "  %-28s %sOK%s %s\n" "$1" "$GREEN" "$RESET" "${2:-}"; }
ko()   { printf "  %-28s %sKO%s %s\n" "$1" "$RED" "$RESET" "${2:-}"; }
warn() { printf "  %-28s %sWARNING%s %s\n" "$1" "$YELLOW" "$RESET" "${2:-}"; }

# file modification time, on Linux and macOS
mtime() {
	stat -c '%Y.%y' "$1" 2>/dev/null || stat -f '%m' "$1" 2>/dev/null
}

# ----------------------------------------------------------------------------
# arguments
# ----------------------------------------------------------------------------

ASAN=0
NORM=1
PROJECT_DIR=""
FILTERS=()

while [ $# -gt 0 ]; do
	case "$1" in
		-a|--asan)    ASAN=1 ;;
		-n|--no-norm) NORM=0 ;;
		-h|--help)    usage; exit 0 ;;
		-*)           echo "Unknown option: $1"; usage; exit 2 ;;
		*)
			if [ -z "$PROJECT_DIR" ] && [ ${#FILTERS[@]} -eq 0 ] && [ -d "$1" ]; then
				PROJECT_DIR="$1"
			else
				FILTERS+=("$1")
			fi
			;;
	esac
	shift
done

if [ -z "$PROJECT_DIR" ]; then
	if [ -f "$TESTER_ROOT/../Makefile" ] \
		&& grep -q "$LIB_NAME" "$TESTER_ROOT/../Makefile"; then
		PROJECT_DIR="$TESTER_ROOT/.."
	else
		echo "${RED}Could not find your ft_printf.${RESET} Pass its path:"
		echo "  ./run.sh /path/to/ft_printf"
		exit 2
	fi
fi
PROJECT_DIR="$(cd "$PROJECT_DIR" && pwd)"
LIB="$PROJECT_DIR/$LIB_NAME"

printf "\n%sft_printf tester%s - %s\n" "$BOLD" "$RESET" "$PROJECT_DIR"

rm -rf "$TRACE_DIR"
mkdir -p "$BUILD_DIR" "$TRACE_DIR"
rm -f "$BUILD_DIR"/*.a "$BUILD_DIR/printf_tester"

# source files of the project, without this tester if it is cloned inside
project_files() {
	find "$PROJECT_DIR" \( -name '*.c' -o -name '*.h' \) \
		-not -path "$TESTER_ROOT/*" -not -path '*/.git/*' "$@"
}

# ----------------------------------------------------------------------------
# project checks
# ----------------------------------------------------------------------------

printf "\n%s[Project]%s\n" "$YELLOW" "$RESET"

MAKEFILE="$PROJECT_DIR/Makefile"
if [ ! -f "$MAKEFILE" ]; then
	ko "Makefile" "not found"
	exit 1
fi
ok "Makefile"

if grep -q "$LIB_NAME" "$MAKEFILE"; then
	ok "NAME = $LIB_NAME"
else
	ko "NAME = $LIB_NAME" "$LIB_NAME not found in the Makefile"
fi

if grep -qE '^(\$\(NAME\)|\$\{NAME\}|libftprintf\.a)[[:space:]]*:' "$MAKEFILE"; then
	ok "rule: \$(NAME)"
else
	ko "rule: \$(NAME)" "missing"
fi
for rule in all clean fclean re; do
	if grep -qE "^$rule[[:space:]]*:" "$MAKEFILE"; then
		ok "rule: $rule"
	else
		ko "rule: $rule" "missing"
	fi
done

for flag in -Wall -Wextra -Werror; do
	if grep -q -- "$flag" "$MAKEFILE"; then
		ok "flag: $flag"
	else
		ko "flag: $flag" "not in Makefile"
	fi
done

if grep -q "libtool" "$MAKEFILE"; then
	ko "no libtool" "libtool is forbidden, use ar"
else
	ok "no libtool"
fi

if [ -n "$(project_files -name '*.h' -exec grep -l "ft_printf" {} + 2>/dev/null)" ]; then
	ok "header with ft_printf"
else
	ko "header with ft_printf" "no .h file declares ft_printf"
fi

if [ "$NORM" -eq 1 ]; then
	if command -v norminette >/dev/null 2>&1; then
		NORM_OUT="$TRACE_DIR/norminette.txt"
		NORM_FILES=()
		while IFS= read -r -d '' f; do
			NORM_FILES+=("$f")
		done < <(project_files -print0)
		if [ ${#NORM_FILES[@]} -eq 0 ]; then
			: > "$NORM_OUT"
		else
			norminette "${NORM_FILES[@]}" > "$NORM_OUT" 2>&1
		fi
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

CC="${CC:-cc}"
MAKE_LOG="$TRACE_DIR/make.txt"
TEST_LIB="$BUILD_DIR/$LIB_NAME"

# With -a, first build the project with AddressSanitizer by overriding CC,
# keep that library, then build it again normally below so the project is
# left exactly as a plain "make" would leave it.
ASAN_LIB=""
if [ "$ASAN" -eq 1 ]; then
	if make -C "$PROJECT_DIR" re \
		CC="$CC -fsanitize=address -fno-omit-frame-pointer -g" \
		> "$TRACE_DIR/make_asan.txt" 2>&1 && [ -f "$LIB" ]; then
		if nm "$LIB" 2>/dev/null | grep -q "__asan"; then
			cp "$LIB" "$BUILD_DIR/libftprintf_asan.a"
			ASAN_LIB="$BUILD_DIR/libftprintf_asan.a"
			ok "ASan build"
		else
			warn "ASan build" "Makefile ignores \$(CC), only leaks will be found"
		fi
	else
		warn "ASan build" "failed, see trace/make_asan.txt"
	fi
fi

if ! make -C "$PROJECT_DIR" re > "$MAKE_LOG" 2>&1; then
	ko "make re" "see trace/make.txt"
	exit 1
fi
if [ ! -f "$LIB" ]; then
	ko "make re" "$LIB_NAME was not created at the root of the project"
	exit 1
fi
ok "make re"

BEFORE="$(mtime "$LIB")"
sleep 1
make -C "$PROJECT_DIR" > /dev/null 2>&1
AFTER="$(mtime "$LIB")"
if [ "$BEFORE" = "$AFTER" ]; then
	ok "no relink"
else
	ko "no relink" "make rebuilt $LIB_NAME"
fi

cp "$LIB" "$TEST_LIB"

# symbol names: macOS adds a leading underscore
strip_us() {
	if [ "$(uname)" = "Darwin" ]; then sed 's/^_//'; else cat; fi
}

DEFINED="$(nm "$TEST_LIB" 2>/dev/null \
	| awk 'NF >= 3 && $2 != "U" && $2 != "w" && $2 != "v" { print $3 }' \
	| strip_us | sort -u)"
UNDEFINED="$(nm "$TEST_LIB" 2>/dev/null | awk '$1 == "U" { print $2 }' \
	| strip_us | sort -u)"

if printf "%s\n" "$DEFINED" | grep -qx "ft_printf"; then
	ok "ft_printf in $LIB_NAME"
else
	ko "ft_printf in $LIB_NAME" "not found"
	exit 1
fi

# The subject allows malloc, free and write (va_* are compiler built-ins).
# The others below are added by the compiler, not written by the student.
ALLOWED="malloc free write __stack_chk_fail __stack_chk_guard \
_GLOBAL_OFFSET_TABLE_ __chkstk_darwin dyld_stub_binder"
EXTRA=""
MISSING_FT=""
for sym in $(comm -23 <(printf "%s\n" "$UNDEFINED") <(printf "%s\n" "$DEFINED")); do
	case " $ALLOWED " in
		*" $sym "*) ;;
		*)
			case "$sym" in
				ft_*) MISSING_FT="$MISSING_FT $sym" ;;
				*)    EXTRA="$EXTRA $sym" ;;
			esac
			;;
	esac
done
if [ -n "$MISSING_FT" ]; then
	ko "own functions" "not inside $LIB_NAME:$MISSING_FT (is libft merged in?)"
fi
if [ -z "$EXTRA" ]; then
	ok "external functions" "(malloc, free, write)"
else
	warn "external functions" "also uses:$EXTRA (allowed: malloc, free, write)"
fi

CFLAGS=(-Wall -Wextra -g -I "$TESTER_DIR/src")
LINK_LIB="$TEST_LIB"
if [ "$ASAN" -eq 1 ]; then
	CFLAGS+=(-fsanitize=address -fno-omit-frame-pointer)
	[ -n "$ASAN_LIB" ] && LINK_LIB="$ASAN_LIB"
fi

BUILD_LOG="$TRACE_DIR/build.txt"
if ! "$CC" "${CFLAGS[@]}" "$TESTER_DIR"/src/*.c "$LINK_LIB" \
	-o "$BUILD_DIR/printf_tester" > "$BUILD_LOG" 2>&1; then
	if grep -qiE "undefined reference|undefined symbol" "$BUILD_LOG"; then
		ko "tester build" "$LIB_NAME is missing functions, see trace/build.txt"
	else
		ko "tester build" "see trace/build.txt"
	fi
	exit 1
fi
ok "tester build"

# ----------------------------------------------------------------------------
# tests
# ----------------------------------------------------------------------------

export PRINTF_TRACE="$TRACE_DIR/trace.txt"
export PRINTF_ASAN_LOG="$TRACE_DIR/asan"
export ASAN_OPTIONS="exitcode=42:log_path=$PRINTF_ASAN_LOG:detect_leaks=1:handle_segv=0:handle_sigbus=0"
: > "$PRINTF_TRACE"

"$BUILD_DIR/printf_tester" ${FILTERS[@]+"${FILTERS[@]}"}
STATUS=$?

if [ -s "$PRINTF_TRACE" ] || ls "$TRACE_DIR"/asan.* >/dev/null 2>&1; then
	printf "Details of every KO are in %strace/%s\n" "$BOLD" "$RESET"
fi
if [ "$ASAN" -eq 0 ]; then
	printf "Tip: run with %s-a%s to also catch memory errors and leaks.\n" "$BOLD" "$RESET"
fi

exit $STATUS
