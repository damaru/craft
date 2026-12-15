# notes.awk — the notes nested in NDJSON diagnostic records.
#
# Reads one JSON diagnostic object per line from stdin (the same stream
# lib/diags.awk reads) and prints one line per entry of the record's `notes`
# array:
#
#     note<TAB>ID<TAB>FILE<TAB>LINE<TAB>COL
#
# ID is the enclosing record's `code`, or `lint:NAME` when the record is a
# lint; FILE/LINE/COL are the note's own span.  A top-level record with
# severity `note` (a lint at LINT_NOTE) is left to diags.awk, which already
# prints it; this file is only the nested notes.  The message text is skipped,
# but its string escapes and braces are tracked, so message text cannot fool
# the reader.  POSIX awk only.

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

function emit_note(    id) {
    id = (code != "") ? code : (lint != "" ? "lint:" lint : "")
    printf "note\t%s\t%s\t%s\t%s\n", id, nfile, nline, ncol
}

{
    if ($0 ~ /^[ \t\r]*$/) next

    line = $0
    n = length(line)
    depth = 0
    instr = 0
    esc = 0
    buf = ""
    # pending key names and last key per object level (1..3)
    for (i = 1; i <= 4; i++) { pend[i] = ""; key[i] = ""; expv[i] = 0 }
    code = ""; lint = ""
    innote = 0; nspan = 0
    nfile = ""; nline = ""; ncol = ""
    pnum = ""; numlim = 0; numdepth = 0

    for (i = 1; i <= n; i++) {
        c = substr(line, i, 1)

        if (instr) {
            if (esc) { buf = buf c; esc = 0 }
            else if (c == "\\") { buf = buf c; esc = 1 }
            else if (c == "\"") {
                instr = 0
                if (expv[depth]) {
                    expv[depth] = 0
                    if (depth == 1 && key[1] == "code") code = unescape(buf)
                    else if (depth == 1 && key[1] == "lint") lint = unescape(buf)
                    else if (depth == 3 && key[3] == "file") nfile = unescape(buf)
                } else {
                    pend[depth] = buf
                }
                buf = ""
            } else {
                buf = buf c
            }
            continue
        }

        if (numlim) {
            if (c ~ /[0-9-]/) { pnum = pnum c; continue }
            numlim = 0
            if (innote && nspan && numdepth == 3) {
                if (numkey == "line") nline = pnum
                else if (numkey == "col") ncol = pnum
            }
            pnum = ""
        }

        if (c == "\"") { instr = 1; buf = ""; esc = 0; continue }

        if (c == "{") {
            expv[depth] = 0
            depth++
            if (depth == 2 && key[1] == "notes") {
                innote = 1; nspan = 0
                nfile = ""; nline = ""; ncol = ""
                key[2] = ""; pend[2] = ""; expv[2] = 0
                key[3] = ""; pend[3] = ""; expv[3] = 0
            }
            if (depth == 3 && innote && key[2] == "span") nspan = 1
            continue
        }

        if (c == "}") {
            if (depth == 3 && nspan) nspan = 0
            else if (depth == 2) {
                if (innote) { emit_note(); innote = 0 }
                else if (key[1] == "span") key[1] = ""
                else if (key[1] == "fix") key[1] = ""
            }
            depth--
            if (depth == 0) {
                code = ""; lint = ""
                innote = 0; nspan = 0
                nfile = ""; nline = ""; ncol = ""
                pnum = ""; numlim = 0; numdepth = 0; numkey = ""
            }
            continue
        }

        if (c == ":" && pend[depth] != "") {
            key[depth] = unescape(pend[depth])
            pend[depth] = ""
            expv[depth] = 1
            continue
        }

        if (expv[depth] && c ~ /[0-9-]/) {
            pnum = c; numlim = 1; numdepth = depth; numkey = key[depth]
            expv[depth] = 0
            continue
        }

        if (expv[depth] && (c == "n" || c == "t" || c == "f")) {
            expv[depth] = 0
            continue
        }

        if (c == "[") { expv[depth] = 0; continue }
        if (c == " " || c == "\t" || c == "\r" || c == "," || c == "]")
            continue
    }
}
