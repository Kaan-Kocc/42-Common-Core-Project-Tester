#!/usr/bin/env bash
# **************************************************************************** #
#                                                                              #
#   run.sh - get_next_line tester                                              #
#                                                                              #
#   By: Kaan Koç                                                               #
#                                                                              #
# **************************************************************************** #

set -u

TESTER_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TESTER_ROOT="$(cd "$TESTER_DIR/.." && pwd)"
BUILD_DIR="$TESTER_DIR/build"
TRACE_DIR="$TESTER_DIR/trace"
TMP_DIR="$BUILD_DIR/tmp"

DEFAULT_SIZES="1 2 3 5 10 42 1000 9999 10000000"
MANDATORY_GROUPS="basic empty no_newline boundary long stdin pipe errors reuse"
BONUS_GROUPS="multi"
MANDATORY_SRC=(get_next_line.c get_next_line_utils.c)
MANDATORY_HEADER="get_next_line.h"
BONUS_SRC=(get_next_line_bonus.c get_next_line_utils_bonus.c)
BONUS_HEADER="get_next_line_bonus.h"

if [ -t 1 ] && [ -z "${NO_COLOR:-}" ]; then
	GREEN=$'\033[32m'; RED=$'\033[31m'; YELLOW=$'\033[33m'
	BOLD=$'\033[1m'; RESET=$'\033[0m'
else
	GREEN=""; RED=""; YELLOW=""; BOLD=""; RESET=""
fi

usage() {
	cat <<EOF
Usage: ./run.sh [options] [get_next_line_dir] [group ...]

  get_next_line_dir  path to your get_next_line (default: ../.. if it has
                     get_next_line.c)
  group              only run these groups:
                     basic empty no_newline boundary long stdin pipe errors
                     reuse multi, or "mandatory" / "bonus"

Options:
  -s, --size N    only test these BUFFER_SIZE values, e.g. -s 1 -s 42 or -s 1,42
                  (default: $DEFAULT_SIZES)
  -a, --asan      build with AddressSanitizer (memory errors and leaks)
  -n, --no-norm   skip norminette
  -h, --help      show this help

Examples:
  ./run.sh ~/get_next_line
  ./run.sh -a ~/get_next_line
  ./run.sh -s 1,42 ~/get_next_line stdin pipe
EOF
}

KO_COUNT=0
ok()   { printf "  %-28s %sOK%s %s\n" "$1" "$GREEN" "$RESET" "${2:-}"; }
ko()   { printf "  %-28s %sKO%s %s\n" "$1" "$RED" "$RESET" "${2:-}"; KO_COUNT=$((KO_COUNT + 1)); }
warn() { printf "  %-28s %sWARNING%s %s\n" "$1" "$YELLOW" "$RESET" "${2:-}"; }

in_list() {
	case " $2 " in *" $1 "*) return 0 ;; esac
	return 1
}

# ----------------------------------------------------------------------------
# arguments
# ----------------------------------------------------------------------------

ASAN=0
NORM=1
PROJECT_DIR=""
SIZES=""
FILTERS=()

while [ $# -gt 0 ]; do
	case "$1" in
		-a|--asan)    ASAN=1 ;;
		-n|--no-norm) NORM=0 ;;
		-h|--help)    usage; exit 0 ;;
		-s|--size)
			if [ $# -lt 2 ]; then
				echo "$1 needs a value, e.g. $1 42"
				exit 2
			fi
			shift
			SIZES="$SIZES ${1//,/ }"
			;;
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

[ -z "$SIZES" ] && SIZES="$DEFAULT_SIZES"
CLEAN_SIZES=""
for n in $SIZES; do
	if ! [[ "$n" =~ ^[0-9]+$ ]] || [ "${#n}" -gt 10 ] \
		|| [ "$((10#$n))" -lt 1 ] || [ "$((10#$n))" -gt 2147483646 ]; then
		echo "Invalid BUFFER_SIZE: $n (use a number from 1 to 2147483646)"
		exit 2
	fi
	n=$((10#$n))
	in_list "$n" "$CLEAN_SIZES" || CLEAN_SIZES="$CLEAN_SIZES $n"
done
SIZES="${CLEAN_SIZES# }"

# which groups go to the mandatory and to the bonus tester
RUN_MANDATORY=0
RUN_BONUS=0
ALL_MANDATORY=0
ALL_BONUS=0
MANDATORY_ARGS=()
BONUS_ARGS=()
if [ ${#FILTERS[@]} -eq 0 ]; then
	RUN_MANDATORY=1; RUN_BONUS=1; ALL_MANDATORY=1; ALL_BONUS=1
fi
for f in ${FILTERS[@]+"${FILTERS[@]}"}; do
	if [ "$f" = "mandatory" ]; then
		RUN_MANDATORY=1; ALL_MANDATORY=1
	elif [ "$f" = "bonus" ]; then
		RUN_BONUS=1; ALL_BONUS=1
	elif in_list "$f" "$MANDATORY_GROUPS"; then
		RUN_MANDATORY=1; MANDATORY_ARGS+=("$f")
	elif in_list "$f" "$BONUS_GROUPS"; then
		RUN_BONUS=1; BONUS_ARGS+=("$f")
	else
		echo "Unknown group: $f"
		echo "Groups: $MANDATORY_GROUPS $BONUS_GROUPS mandatory bonus"
		exit 2
	fi
done
[ "$ALL_MANDATORY" -eq 1 ] && MANDATORY_ARGS=()
[ "$ALL_BONUS" -eq 1 ] && BONUS_ARGS=()

if [ -z "$PROJECT_DIR" ]; then
	if [ -f "$TESTER_ROOT/../get_next_line.c" ]; then
		PROJECT_DIR="$TESTER_ROOT/.."
	else
		echo "${RED}Could not find your get_next_line.${RESET} Pass its path:"
		echo "  ./run.sh /path/to/get_next_line"
		exit 2
	fi
fi
PROJECT_DIR="$(cd "$PROJECT_DIR" && pwd)"

printf "\n%sget_next_line tester%s - %s\n" "$BOLD" "$RESET" "$PROJECT_DIR"

rm -rf "$TRACE_DIR" "$BUILD_DIR"
mkdir -p "$BUILD_DIR" "$TRACE_DIR" "$TMP_DIR"

# ----------------------------------------------------------------------------
# project checks
# ----------------------------------------------------------------------------

printf "\n%s[Project]%s\n" "$YELLOW" "$RESET"

MISSING=0
for f in "${MANDATORY_SRC[@]}" "$MANDATORY_HEADER"; do
	if [ -f "$PROJECT_DIR/$f" ]; then
		ok "$f"
	else
		ko "$f" "not found"
		MISSING=1
	fi
done
[ "$MISSING" -eq 1 ] && exit 1

PROTOTYPE='get_next_line[[:space:]]*\([[:space:]]*int'
if grep -qE "$PROTOTYPE" "$PROJECT_DIR/$MANDATORY_HEADER"; then
	ok "prototype in $MANDATORY_HEADER"
else
	ko "prototype in $MANDATORY_HEADER" "char *get_next_line(int fd); not found"
fi

HAS_BONUS=0
BONUS_MISSING=""
for f in "${BONUS_SRC[@]}" "$BONUS_HEADER"; do
	if [ -f "$PROJECT_DIR/$f" ]; then
		HAS_BONUS=1
	else
		BONUS_MISSING="$BONUS_MISSING $f"
	fi
done

if [ "$NORM" -eq 1 ]; then
	if command -v norminette >/dev/null 2>&1; then
		NORM_OUT="$TRACE_DIR/norminette.txt"
		NORM_FILES=()
		for f in "${MANDATORY_SRC[@]}" "$MANDATORY_HEADER" \
			"${BONUS_SRC[@]}" "$BONUS_HEADER"; do
			[ -f "$PROJECT_DIR/$f" ] && NORM_FILES+=("$PROJECT_DIR/$f")
		done
		norminette "${NORM_FILES[@]}" > "$NORM_OUT" 2>&1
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
# build helpers
# ----------------------------------------------------------------------------

CC="${CC:-cc}"
WFLAGS=(-Wall -Wextra -Werror)
ASAN_FLAGS=()
[ "$ASAN" -eq 1 ] && ASAN_FLAGS=(-fsanitize=address -fno-omit-frame-pointer -g)

# compile_objs OUT_DIR LOG SOURCE... [-- EXTRA_FLAGS...]
# Compiles the project files into OUT_DIR, the project is not touched.
compile_objs() {
	local out="$1" log="$2" src
	local sources=()
	shift 2
	while [ $# -gt 0 ] && [ "$1" != "--" ]; do
		sources+=("$1")
		shift
	done
	[ $# -gt 0 ] && shift
	mkdir -p "$out"
	: > "$log"
	for src in "${sources[@]}"; do
		"$CC" "${WFLAGS[@]}" "$@" -I "$PROJECT_DIR" -c "$PROJECT_DIR/$src" \
			-o "$out/${src%.c}.o" >> "$log" 2>&1 || return 1
	done
}

# symbol names: macOS adds a leading underscore
strip_us() {
	if [ "$(uname)" = "Darwin" ]; then sed 's/^_//'; else cat; fi
}

# The subject allows read, malloc and free.
# The others below are added by the compiler, not written by the student.
ALLOWED="read malloc free __stack_chk_fail __stack_chk_guard \
_GLOBAL_OFFSET_TABLE_ __chkstk_darwin dyld_stub_binder"

# check_symbols OBJ_DIR: external functions and global variables
check_symbols() {
	local defined undefined sym globals
	local extra="" missing_ft="" lseek=0
	defined="$(nm "$1"/*.o 2>/dev/null \
		| awk 'NF >= 3 && $2 != "U" && $2 != "w" && $2 != "v" { print $3 }' \
		| strip_us | sort -u)"
	undefined="$(nm "$1"/*.o 2>/dev/null | awk '$1 == "U" { print $2 }' \
		| strip_us | sort -u)"
	for sym in $(comm -23 <(printf "%s\n" "$undefined") <(printf "%s\n" "$defined")); do
		in_list "$sym" "$ALLOWED" && continue
		case "$sym" in
			lseek) lseek=1 ;;
			ft_*)  missing_ft="$missing_ft $sym" ;;
			*)     extra="$extra $sym" ;;
		esac
	done
	if [ "$lseek" -eq 1 ]; then
		ko "external functions" "lseek is forbidden"
	elif [ -n "$missing_ft" ]; then
		ko "external functions" "not in your files:$missing_ft (libft is not allowed)"
	elif [ -n "$extra" ]; then
		warn "external functions" "also uses:$extra (allowed: read, malloc, free)"
	else
		ok "external functions" "(read, malloc, free)"
	fi

	globals="$(nm "$1"/*.o 2>/dev/null \
		| awk 'NF >= 3 && $2 ~ /^[BCDGSV]$/ { print $3 }' | strip_us | sort -u)"
	if [ -z "$globals" ]; then
		ok "no global variables"
	else
		ko "no global variables" "found: $(echo $globals)"
	fi
}

# check_statics OBJ_DIR: the bonus must use only one static variable
check_statics() {
	local statics count
	statics="$(nm "$1"/*.o 2>/dev/null \
		| awk 'NF >= 3 && $2 ~ /^[bd]$/ { print $3 }' | strip_us \
		| sed 's/\.[0-9]*$//' | sort -u)"
	count=$(printf "%s" "$statics" | grep -c . || true)
	if [ "$count" -eq 1 ]; then
		ok "one static variable" "($statics)"
	elif [ "$count" -eq 0 ]; then
		warn "one static variable" "none found"
	else
		warn "one static variable" "found $count: $(echo $statics) (the bonus allows one)"
	fi
}

# build_testers KIND: builds one tester per BUFFER_SIZE, sets BUILT
build_testers() {
	local kind="$1" n out log bin
	local sources=("${MANDATORY_SRC[@]}") extra=()
	if [ "$kind" = "bonus" ]; then
		sources=("${BONUS_SRC[@]}")
		extra=(-D GNL_BONUS)
	fi
	BUILT=""
	for n in $SIZES; do
		out="$BUILD_DIR/obj_${kind}_$n"
		log="$TRACE_DIR/build_${kind}_$n.txt"
		bin="$BUILD_DIR/gnl_${kind}_$n"
		if compile_objs "$out" "$log" "${sources[@]}" -- -D BUFFER_SIZE="$n" \
			${ASAN_FLAGS[@]+"${ASAN_FLAGS[@]}"} \
			&& "$CC" -Wall -Wextra -g -D BUFFER_SIZE="$n" \
				${extra[@]+"${extra[@]}"} ${ASAN_FLAGS[@]+"${ASAN_FLAGS[@]}"} \
				-I "$TESTER_DIR/src" "$TESTER_DIR"/src/*.c "$out"/*.o \
				-o "$bin" >> "$log" 2>&1; then
			BUILT="$BUILT $n"
			rm -f "$log"
		else
			ko "build, BUFFER_SIZE=$n" "see trace/build_${kind}_$n.txt"
		fi
	done
	if [ "${BUILT# }" = "$SIZES" ]; then
		ok "tester build" "(BUFFER_SIZE $SIZES)"
	fi
}

# run_testers KIND [GROUP...]: sets FAILED to the sizes that failed
run_testers() {
	local kind="$1" n status
	shift
	FAILED=""
	for n in $SIZES; do
		if ! in_list "$n" "$BUILT"; then
			FAILED="$FAILED $n"
			continue
		fi
		"$BUILD_DIR/gnl_${kind}_$n" "$@"
		status=$?
		[ "$status" -ne 0 ] && FAILED="$FAILED $n"
	done
	FAILED="${FAILED# }"
}

export GNL_TRACE="$TRACE_DIR/trace.txt"
export GNL_ASAN_LOG="$TRACE_DIR/asan"
export GNL_TMP="$TMP_DIR"
ASAN_OPTIONS="exitcode=42:log_path=$GNL_ASAN_LOG:handle_segv=0:handle_sigbus=0"
# LeakSanitizer is not available on macOS
[ "$(uname)" != "Darwin" ] && ASAN_OPTIONS="$ASAN_OPTIONS:detect_leaks=1"
export ASAN_OPTIONS
: > "$GNL_TRACE"

# ----------------------------------------------------------------------------
# mandatory
# ----------------------------------------------------------------------------

printf "\n%s[Build]%s\n" "$YELLOW" "$RESET"

if compile_objs "$BUILD_DIR/check" "$TRACE_DIR/compile.txt" \
	"${MANDATORY_SRC[@]}" -- -D BUFFER_SIZE=42; then
	ok "-Wall -Wextra -Werror"
	rm -f "$TRACE_DIR/compile.txt"
else
	ko "-Wall -Wextra -Werror" "see trace/compile.txt"
	exit 1
fi

if compile_objs "$BUILD_DIR/check_default" "$TRACE_DIR/compile_default.txt" \
	"${MANDATORY_SRC[@]}"; then
	ok "without -D BUFFER_SIZE"
	rm -f "$TRACE_DIR/compile_default.txt"
else
	ko "without -D BUFFER_SIZE" "see trace/compile_default.txt"
fi

check_symbols "$BUILD_DIR/check"

MANDATORY_FAILED=""
if [ "$RUN_MANDATORY" -eq 1 ]; then
	build_testers mandatory
	run_testers mandatory ${MANDATORY_ARGS[@]+"${MANDATORY_ARGS[@]}"}
	MANDATORY_FAILED="$FAILED"
fi

# ----------------------------------------------------------------------------
# bonus
# ----------------------------------------------------------------------------

BONUS_STATE="skipped"
BONUS_FAILED=""
if [ "$RUN_BONUS" -eq 1 ]; then
	printf "\n%s[Bonus]%s\n" "$YELLOW" "$RESET"
	if [ "$HAS_BONUS" -eq 0 ]; then
		printf "  %-28s %s\n" "bonus files" "not found, skipped"
		BONUS_STATE="not found"
	elif [ -n "$BONUS_MISSING" ]; then
		for f in $BONUS_MISSING; do
			ko "$f" "not found"
		done
		BONUS_STATE="failed"
	else
		for f in "${BONUS_SRC[@]}" "$BONUS_HEADER"; do
			ok "$f"
		done
		if grep -qE "$PROTOTYPE" "$PROJECT_DIR/$BONUS_HEADER"; then
			ok "prototype in $BONUS_HEADER"
		else
			ko "prototype in $BONUS_HEADER" "char *get_next_line(int fd); not found"
		fi
		if compile_objs "$BUILD_DIR/check_bonus" "$TRACE_DIR/compile_bonus.txt" \
			"${BONUS_SRC[@]}" -- -D BUFFER_SIZE=42; then
			ok "-Wall -Wextra -Werror"
			rm -f "$TRACE_DIR/compile_bonus.txt"
			check_symbols "$BUILD_DIR/check_bonus"
			check_statics "$BUILD_DIR/check_bonus"
			build_testers bonus
			run_testers bonus ${BONUS_ARGS[@]+"${BONUS_ARGS[@]}"}
			BONUS_FAILED="$FAILED"
			if [ -z "$BONUS_FAILED" ]; then
				BONUS_STATE="passed"
			else
				BONUS_STATE="failed"
			fi
		else
			ko "-Wall -Wextra -Werror" "see trace/compile_bonus.txt"
			BONUS_STATE="failed"
		fi
	fi
fi

# ----------------------------------------------------------------------------
# summary
# ----------------------------------------------------------------------------

STATUS=0
printf "\n"
if [ "$RUN_MANDATORY" -eq 1 ]; then
	if [ -z "$MANDATORY_FAILED" ]; then
		printf "%sMandatory: OK with every BUFFER_SIZE%s\n" "$GREEN" "$RESET"
	else
		printf "%sMandatory: KO with BUFFER_SIZE %s%s\n" "$RED" \
			"$MANDATORY_FAILED" "$RESET"
		STATUS=1
	fi
fi
if [ "$RUN_BONUS" -eq 1 ]; then
	case "$BONUS_STATE" in
		passed)
			printf "%sBonus:     OK with every BUFFER_SIZE%s\n" "$GREEN" "$RESET" ;;
		"not found")
			printf "Bonus:     not found\n" ;;
		*)
			if [ -n "$BONUS_FAILED" ]; then
				printf "%sBonus:     KO with BUFFER_SIZE %s%s\n" "$RED" \
					"$BONUS_FAILED" "$RESET"
			else
				printf "%sBonus:     KO%s\n" "$RED" "$RESET"
			fi
			STATUS=1
			;;
	esac
fi
if [ "$KO_COUNT" -gt 0 ]; then
	printf "%s%d project or build check(s) KO, see above%s\n" "$RED" \
		"$KO_COUNT" "$RESET"
	STATUS=1
fi

if [ -s "$GNL_TRACE" ] || ls "$TRACE_DIR"/asan.* >/dev/null 2>&1 \
	|| ls "$TRACE_DIR"/build_* >/dev/null 2>&1; then
	printf "Details of every KO are in %strace/%s\n" "$BOLD" "$RESET"
fi
if [ "$ASAN" -eq 0 ]; then
	printf "Tip: run with %s-a%s to also catch memory errors and leaks.\n" \
		"$BOLD" "$RESET"
fi

exit $STATUS
