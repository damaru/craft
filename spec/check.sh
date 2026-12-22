#!/bin/sh
# check.sh — structural checks for the Craft specification.
#
#   sh spec/check.sh
#
# Checks:
#   1. relative Markdown links resolve;
#   2. `spec/...md` references resolve;
#   3. no document repeats a heading;
#   4. no historical markers (Q-rows, annexes, open questions, drafts,
#      proposals, decision logs, or deleted document names) remain.

set -u

ROOT=$(cd "$(dirname "$0")" && pwd)
fail=0

files=$(find "$ROOT" -maxdepth 1 -name '*.md' -type f | sort; find "$ROOT/lib" -maxdepth 1 -name '*.md' -type f | sort)

tmp=$(mktemp -d "${TMPDIR:-/tmp}/craft-spec-check.XXXXXX") || exit 2
trap 'rm -rf "$tmp"' EXIT HUP INT TERM

# 1. Relative Markdown links.
: >"$tmp/badlinks"
for f in $files; do
    dir=$(dirname "$f")
    grep -oE '\[[^]]*\]\([^)]+\)' "$f" 2>/dev/null |
        sed -n 's/^.*](\([^)]*\)).*$/\1/p' |
        while IFS= read -r link; do
            case $link in
            http://*|https://*|mailto:*|\#*) continue ;;
            esac
            target=${link%%#*}
            case $target in
            *.*|*/*|*#*) ;;
            *) continue ;;
            esac
            [ -n "$target" ] || continue
            case $target in
            /*) path=$target ;;
            *) path=$dir/$target ;;
            esac
            [ -e "$path" ] || printf '%s: missing link target %s\n' "${f#"$ROOT"/}" "$link"
        done
done >>"$tmp/badlinks"
if [ -s "$tmp/badlinks" ]; then
    cat "$tmp/badlinks"
    fail=1
fi

# 2. `spec/...md` references.
: >"$tmp/badrefs"
for f in $files; do
    grep -oE 'spec/[A-Za-z0-9_./-]+\.md' "$f" 2>/dev/null |
        sort -u |
        while IFS= read -r ref; do
            rel=${ref#spec/}
            [ -f "$ROOT/$rel" ] || printf '%s: missing referenced file %s\n' "${f#"$ROOT"/}" "$ref"
        done
done >>"$tmp/badrefs"
if [ -s "$tmp/badrefs" ]; then
    cat "$tmp/badrefs"
    fail=1
fi

# 3. Duplicate headings in one document.
: >"$tmp/dupheads"
for f in $files; do
    grep -E '^#{1,6} ' "$f" 2>/dev/null |
        sed 's/[[:space:]]*$//' |
        sort |
        uniq -d |
        while IFS= read -r h; do
            printf '%s: duplicate heading: %s\n' "${f#"$ROOT"/}" "$h"
        done
done >>"$tmp/dupheads"
if [ -s "$tmp/dupheads" ]; then
    cat "$tmp/dupheads"
    fail=1
fi

# 4. Historical markers.  The patterns deliberately avoid ordinary words such
# as "decision procedure" and "candidate" in their non-historical senses.
: >"$tmp/history"
for f in $files; do
    case $f in "$ROOT/check.sh") continue ;; esac
    grep -nE '\bQ(-P)?[0-9]+\b|Annex [ABC]\b|\bTBD\b|Open questions|Decision log|\bdraft\b|\bproposal\b|\bCandidate\b|OPEN-QUESTIONS|DECISIONS-|review-neon|spec/todo\.md|spec/proofs\.md|comptime-requirements\.md' "$f" 2>/dev/null |
        sed "s|^|${f#"$ROOT"/}:|" >>"$tmp/history"
done
if [ -s "$tmp/history" ]; then
    cat "$tmp/history"
    fail=1
fi

if [ "$fail" -eq 0 ]; then
    printf 'spec/check.sh: ok\n'
fi
exit "$fail"
