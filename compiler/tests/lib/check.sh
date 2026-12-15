# check.sh — pass/fail judgment for one conformance test (testing.md 6, 11).
#
# Sourced by one.sh; LIB is the runner script dir (default: this file's dir).
# Needs a TMP directory
# holding the header (TMP/hdr) and the mode's result files (TMP/c.*, TMP/p.*).
# Each check prints nothing on success and one reason line on failure.

chk_hdr_get() { # chk_hdr_get HEADER KEY: first value, empty if absent
    awk -F'\t' -v k="$2" \
        '$1 == k { print substr($0, index($0, "\t") + 1); exit }' "$1"
}

chk_hdr_all() { # chk_hdr_all HEADER KEY: all values, one per line
    awk -F'\t' -v k="$2" \
        '$1 == k { print substr($0, index($0, "\t") + 1) }' "$1"
}

chk_hdr_has() { # chk_hdr_has HEADER KEY
    awk -F'\t' -v k="$2" '$1 == k { found = 1 } END { exit found ? 0 : 1 }' "$1"
}

chk_base() { # chk_base PATH: basename
    printf '%s\n' "${1##*/}"
}

chk_diags() { # chk_diags TMP KEY SEV
    # Compare the diagnostics of severity SEV in TMP/c.out against the
    # KEY expectations in TMP/hdr.  Prints one reason per mismatch; returns 1.
    chk_tmp=$1
    chk_key=$2
    chk_sev=$3
    # A note is either a top-level record of severity `note` (a lint at
    # LINT_NOTE, printed by diags.awk) or an entry of a record's `notes`
    # array (printed by notes.awk under the enclosing record's id).  Both
    # are read for the note expectation, so `// note:` sees each note once.
    chk_lib=${LIB:-$(dirname "$0")}
    if [ "$chk_sev" = note ]; then
        { awk -f "$chk_lib/diags.awk" "$chk_tmp/c.out" 2>/dev/null
          awk -f "$chk_lib/notes.awk" "$chk_tmp/c.out" 2>/dev/null; } |
            awk -F'\t' -v s="$chk_sev" '$1 == s' >"$chk_tmp/act"
    else
        awk -f "$chk_lib/diags.awk" <"$chk_tmp/c.out" 2>/dev/null |
            awk -F'\t' -v s="$chk_sev" '$1 == s' >"$chk_tmp/act"
    fi
    chk_hdr_all "$chk_tmp/hdr" "$chk_key" >"$chk_tmp/exp"
    awk -F'\t' -v sev="$chk_sev" '
    FILENAME == ARGV[1] {
        ne++; exps[ne] = $0
        next
    }
    { na++; a_id[na] = $2; a_file[na] = $3; a_line[na] = $4; a_col[na] = $5 }
    END {
        bad = 0
        for (i = 1; i <= ne; i++) {
            m = split(exps[i], t, " ")
            id = t[1]; wline = ""; wcol = ""; wfile = ""
            for (j = 2; j < m; j++) {
                if      (t[j] == "line") { wline = t[j + 1]; j++ }
                else if (t[j] == "col")  { wcol  = t[j + 1]; j++ }
                else if (t[j] == "file") { wfile = t[j + 1]; j++ }
            }
            hit = 0
            for (k = 1; k <= na; k++) {
                if (xused[k] || a_id[k] != id) continue
                if (wline != "" && a_line[k] != wline) continue
                if (wcol != "" && a_col[k] != wcol) continue
                if (wfile != "") {
                    f = a_file[k]; sub(/.*\//, "", f)
                    if (f != wfile) continue
                }
                xused[k] = 1; hit = 1
                break
            }
            if (!hit) {
                printf "missing %s: %s\n", sev, exps[i]
                bad = 1
            }
        }
        for (k = 1; k <= na; k++) {
            if (xused[k]) continue
            printf "unexpected %s: %s at %s:%s:%s\n", sev, a_id[k], a_file[k], a_line[k], a_col[k]
            bad = 1
        }
        exit bad
    }' "$chk_tmp/exp" "$chk_tmp/act"
}

chk_c_rc() { # chk_c_rc TMP WANT
    chk_rc=$(cat "$1/c.rc" 2>/dev/null || printf '1')
    [ "$chk_rc" = "$2" ] || { printf 'safec exited %s, expected %s\n' "$chk_rc" "$2"; return 1; }
}

chk_run_results() { # chk_run_results TMP HDR: program status and stdout
    [ -f "$1/p.rc" ] || return 0
    chk_want_rc=$(chk_hdr_get "$2" exit)
    [ -n "$chk_want_rc" ] || chk_want_rc=0
    chk_got_rc=$(cat "$1/p.rc" 2>/dev/null || printf '1')
    [ "$chk_got_rc" = "$chk_want_rc" ] ||
        { printf 'program exited %s, expected %s\n' "$chk_got_rc" "$chk_want_rc"; return 1; }
    chk_hdr_all "$2" run >"$1/exp.out"
    if ! cmp -s "$1/exp.out" "$1/p.out"; then
        printf 'stdout mismatch\n'
        return 1
    fi
}

check_ok() { # check_ok TMP HDR
    chk_tmp=$1
    chk_hdr=$2
    chk_c_rc "$chk_tmp" 0 || return 1
    chk_diags "$chk_tmp" expect error || return 1
    chk_diags "$chk_tmp" warn warning || return 1
    if chk_hdr_has "$chk_hdr" note; then
        chk_diags "$chk_tmp" note note || return 1
    fi
    chk_run_results "$chk_tmp" "$chk_hdr" || return 1
    return 0
}

check_err() { # check_err TMP HDR
    chk_tmp=$1
    chk_hdr=$2
    chk_c_rc "$chk_tmp" 1 || return 1
    chk_diags "$chk_tmp" expect error || return 1
    if chk_hdr_has "$chk_hdr" warn; then
        chk_diags "$chk_tmp" warn warning || return 1
    fi
    if chk_hdr_has "$chk_hdr" note; then
        chk_diags "$chk_tmp" note note || return 1
    fi
    return 0
}

check_trap() { # check_trap TMP HDR
    chk_tmp=$1
    chk_hdr=$2
    chk_c_rc "$chk_tmp" 0 || return 1
    chk_diags "$chk_tmp" expect error || return 1
    chk_diags "$chk_tmp" warn warning || return 1
    [ -f "$chk_tmp/p.rc" ] || { printf 'program was not run\n'; return 1; }
    chk_got_rc=$(cat "$chk_tmp/p.rc")
    [ "$chk_got_rc" = 134 ] ||
        { printf 'program exited %s, expected 134\n' "$chk_got_rc"; return 1; }
    chk_kind=$(chk_hdr_get "$chk_hdr" trap)
    chk_entry=$(chk_hdr_get "$chk_hdr" __entry)
    head -n 1 "$chk_tmp/p.err" >"$chk_tmp/trap.line"
    awk -v kind="$chk_kind" -v entry="$chk_entry" '
    {
        i = index($0, ": trap: ")
        if (i == 0) exit 1
        head = substr($0, 1, i - 1)
        rest = substr($0, i + 8)
        n = split(head, p, ":")
        if (n != 3) exit 1
        want = entry; sub(/.*\//, "", want)
        if (p[1] != want) exit 1
        if (p[2] !~ /^[0-9]+$/ || p[3] !~ /^[0-9]+$/) exit 1
        if (kind == "") exit 0
        if (index(rest, kind) != 1) exit 1
        exit 0
    }' "$chk_tmp/trap.line" ||
        { printf 'trap line mismatch\n'; return 1; }
    return 0
}
