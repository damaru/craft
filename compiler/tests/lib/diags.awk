# diags.awk — NDJSON diagnostic reader for the conformance runner.
#
# Reads one JSON diagnostic object per line from stdin (the record shape
# written by `safec --json`) and prints one line per record:
#
#     SEVERITY<TAB>ID<TAB>FILE<TAB>LINE<TAB>COL
#
# ID is the top-level `code` value, or `lint:NAME` when `code` is null and
# the record carries a `lint` name. FILE/LINE/COL come from the top-level
# `span` object only; the `notes` array and the `fix` object (which contain
# their own spans) are ignored. The line is scanned character by character
# with string and backslash-escape tracking and brace-depth counting, so
# message text containing escaped quotes, colons, braces or the literal
# text "span":{ cannot fool the reader. Blank lines are skipped; output
# keeps input order. POSIX awk only.

function unescape(s,    out, i, c, n, e) {
    out = ""
    n = length(s)
    i = 1
    while (i <= n) {
        c = substr(s, i, 1)
        if (c == "\\" && i < n) {
            i++
            e = substr(s, i, 1)
            if      (e == "n") out = out "\n"
            else if (e == "t") out = out "\t"
            else if (e == "r") out = out "\r"
            else               out = out e
        } else {
            out = out c
            i++
        }
    }
    return out
}

function emit(    id) {
    id = (code != "") ? code : "lint:" lint
    printf "%s\t%s\t%s\t%s\t%s\n", sev, id, sfile, sline, scol
}

{
    if ($0 ~ /^[ \t\r]*$/) next

    line = $0
    n = length(line)

    depth = 0
    inspan = 0
    instr = 0
    esc = 0
    buf = ""

    sev = ""
    code = ""
    lint = ""
    sfile = ""
    sline = ""
    scol = ""

    pend1 = ""
    key1 = ""
    expectval = 0
    pends = ""
    keys = ""
    expectvals = 0
    numbuf = ""
    expectnum = 0

    i = 1
    while (i <= n) {
        c = substr(line, i, 1)
        i++

        if (instr) {
            if (esc) {
                buf = buf c
                esc = 0
            } else if (c == "\\") {
                buf = buf c
                esc = 1
            } else if (c == "\"") {
                instr = 0
                if (depth == 1) {
                    if (expectval) {
                        if      (key1 == "severity") sev = unescape(buf)
                        else if (key1 == "code")     code = unescape(buf)
                        else if (key1 == "lint")     lint = unescape(buf)
                        expectval = 0
                    } else {
                        pend1 = buf
                    }
                } else if (depth == 2 && inspan) {
                    if (expectvals) {
                        if      (keys == "file") sfile = unescape(buf)
                        else if (keys == "line") sline = unescape(buf)
                        else if (keys == "col")  scol = unescape(buf)
                        expectvals = 0
                    } else {
                        pends = buf
                    }
                }
                buf = ""
            } else {
                buf = buf c
            }
            continue
        }

        if (expectnum) {
            if (c ~ /[0-9.eE+-]/) {
                numbuf = numbuf c
                continue
            }
            expectnum = 0
            if      (keys == "line") sline = numbuf
            else if (keys == "col")  scol = numbuf
            numbuf = ""
        }

        if (c == "\"") {
            instr = 1
            buf = ""
            esc = 0
            continue
        }

        if (c == "{") {
            if (depth == 1 && key1 == "span" && expectval) {
                inspan = 1
                expectval = 0
            }
            depth++
            continue
        }

        if (c == "}") {
            if (depth == 2 && inspan) {
                inspan = 0
                expectvals = 0
            }
            depth--
            if (depth == 0) {
                emit()
                sev = ""; code = ""; lint = ""
                sfile = ""; sline = ""; scol = ""
                pend1 = ""; key1 = ""; expectval = 0
                pends = ""; keys = ""; expectvals = 0
                numbuf = ""; expectnum = 0
            }
            continue
        }

        if (c == ":") {
            if (depth == 1 && pend1 != "") {
                key1 = unescape(pend1)
                pend1 = ""
                expectval = 1
            } else if (depth == 2 && inspan && pends != "") {
                keys = unescape(pends)
                pends = ""
                expectvals = 1
            }
            continue
        }

        if (c == " " || c == "\t" || c == "\r") continue

        if ((expectval && depth == 1) || (expectvals && depth == 2 && inspan)) {
            if (c ~ /[0-9.-]/) {
                numbuf = c
                expectnum = 1
                if (expectval) expectval = 0
                else expectvals = 0
                continue
            }
            if (c == "n" || c == "t" || c == "f") {
                if (expectval) expectval = 0
                else expectvals = 0
                continue
            }
        }

        # any other character (array brackets, literal remnants) is ignored
    }
}