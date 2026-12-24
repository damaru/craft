#!/bin/sh
# Runtime tests for std/cli parse_args/parse_or_exit and >64 arguments.
set -u
. "$(dirname "$0")/lib.sh"

F="$(dirname "$0")/fixtures"
SCRATCH=$(sc_scratch ok_std_cli_args)
sc_trap_rm "$SCRATCH"
CRAFT=$(sc_craft)
if [ ! -x "$CRAFT" ]; then
    printf 'FAIL ok_std_cli_args: no craft binary at %s\n' "$CRAFT" >&2
    exit 2
fi

build() { # build NAME
    _out=$("$CRAFT" build --sci-dir "$SCRATCH/sci" --out-dir "$SCRATCH/build" \
        "$F/$1.craft" -o "$SCRATCH/$1" 2>&1)
    if [ $? -ne 0 ]; then
        printf 'FAIL ok_std_cli_args: build %s failed:\n%s\n' "$1" "$_out" >&2
        exit 1
    fi
}
build ok_std_cli_args
build ok_std_cli_or_exit

run_case() { # run_case NAME WANT_EXIT WANT_OUT WANT_ERR PROG ARGS...
    _name=$1; _wexit=$2; _wout=$3; _werr=$4; _prog=$5
    shift 5
    "$_prog" "$@" >"$SCRATCH/out" 2>"$SCRATCH/err"
    _rc=$?
    _got=$(cat "$SCRATCH/out")
    _gerr=$(cat "$SCRATCH/err")
    if [ "$_rc" -ne "$_wexit" ] || [ "$_got" != "$_wout" ] || [ "$_gerr" != "$_werr" ]; then
        printf 'FAIL ok_std_cli_args/%s: exit=%s out=[%s] err=[%s]\n' \
            "$_name" "$_rc" "$_got" "$_gerr" >&2
        exit 1
    fi
}

run_case noargs 0 "v=0 tail=0 name=world" "" "$SCRATCH/ok_std_cli_args"
run_case opts 0 "v=2 tail=3 name=bob" "" "$SCRATCH/ok_std_cli_args" \
    -vv --name bob a b c
run_case exit_ok 0 "v=1 name=bob tail=2" "" "$SCRATCH/ok_std_cli_or_exit" \
    -v --name bob a b
run_case exit_version 0 "ora 9.9" "" "$SCRATCH/ok_std_cli_or_exit" --version

# Help goes to stdout with exit 0.
"$SCRATCH/ok_std_cli_or_exit" --help >"$SCRATCH/out" 2>"$SCRATCH/err"
rc=$?
if [ "$rc" -ne 0 ] || [ -s "$SCRATCH/err" ] ||
   ! grep -qF 'Usage: ora [OPTIONS] [<tail>...]' "$SCRATCH/out"; then
    printf 'FAIL ok_std_cli_args/help: exit=%s out=[%s] err=[%s]\n' \
        "$rc" "$(cat "$SCRATCH/out")" "$(cat "$SCRATCH/err")" >&2
    exit 1
fi

# Parse errors go to stderr with exit 2 and include error line + usage.
"$SCRATCH/ok_std_cli_or_exit" --bogus >"$SCRATCH/out" 2>"$SCRATCH/err"
rc=$?
if [ "$rc" -ne 2 ] || [ -s "$SCRATCH/out" ] ||
   ! grep -qF "error: unknown argument '--bogus'" "$SCRATCH/err" ||
   ! grep -qF 'Usage: ora [OPTIONS] [<tail>...]' "$SCRATCH/err"; then
    printf 'FAIL ok_std_cli_args/error: exit=%s out=[%s] err=[%s]\n' \
        "$rc" "$(cat "$SCRATCH/out")" "$(cat "$SCRATCH/err")" >&2
    exit 1
fi

# 70 positional arguments: neither parse_args nor parse_or_exit truncates.
i=0
set --
while [ "$i" -lt 70 ]; do
    set -- "$@" "a$i"
    i=$((i + 1))
done
run_case args70 0 "v=0 tail=70 name=world" "" "$SCRATCH/ok_std_cli_args" "$@"
run_case exit70 0 "v=0 name=world tail=70" "" "$SCRATCH/ok_std_cli_or_exit" "$@"

printf 'PASS ok_std_cli_args\n'
