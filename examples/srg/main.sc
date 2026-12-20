// srg — a safe SafeC port of ripgrep.
//
// Entry point, CLI parsing, recursive directory traversal and the filtering
// layers (hidden files, ignore files, globs, file types, max-depth/size).
// All code in this crate stays in the safe SafeC subset: no raw pointers, no
// foreign C declarations, no low-level escape hatches; OS/IO access goes
// through std/{os,fs,io,rw}.
use io = include(std/io.sc);
use fs = include(std/fs.sc);
use os = include(std/os.sc);
use text = include(std/str.sc);
use vec = include(std/vec.sc);
use rw = include(std/rw.sc);
use glob = include("glob.sc");
use igmod = include("ignore.sc");
use opts = include("opts.sc");
use rx = include("regex.sc");
use pr = include("printer.sc");
use sr = include("searcher.sc");
use u = include("util.sc");

fn version_str() -> str {
    return "srg 0.1.0 (SafeC port of ripgrep)";
}

fn usage() -> void {
    io.println("usage: srg [OPTIONS] PATTERN [PATH ...]");
    io.println("       srg [OPTIONS] -e PATTERN ... [PATH ...]");
    io.println("       srg [OPTIONS] -f FILE ... [PATH ...]");
    io.println("       srg [OPTIONS] --files [PATH ...]");
    io.println("Common options: -i -s -S -F -w -x -v -n -N -c -l -L -o -q -a");
    io.println("  -A N -B N -C N -m N -r REPL -e PAT -f FILE -g GLOB --iglob GLOB");
    io.println("  --hidden --no-ignore --no-ignore-vcs --follow --max-depth N");
    io.println("  --files --files-with-matches --files-without-match --count");
    io.println("  --multiline --multiline-dotall --only-matching --column --heading");
    io.println("  --no-heading --with-filename --no-filename --null --passthru");
}

fn eprintln2(a: str, b: str) -> void {
    io.eprint(a);
    io.eprint(": ");
    io.eprintln(b);
}

fn parse_size(s: str) -> i64 {
    if s.len == 0 { return -1; }
    var v: i64 = 0;
    var i: usize = 0;
    while i < s.len {
        const c = s[i];
        if c >= 48 && c <= 57 {
            if v > 900000000000000000 { return -1; }
            v = v * 10 + (c - 48) as i64;
            i = i + 1;
        } else { break; }
    }
    if i == 0 { return -1; }
    if i < s.len {
        const c = s[i];
        var mult: i64 = 1;
        if c == 75 { mult = 1024; }
        else if c == 77 { mult = 1024 * 1024; }
        else if c == 71 { mult = 1024 * 1024 * 1024; }
        else { return -1; }
        i = i + 1;
        if i < s.len {
            const c2 = s[i];
            if c2 == 66 || c2 == 98 { i = i + 1; }
        }
        if i != s.len { return -1; }
        if v > 900000000000000000 / mult { return -1; }
        v = v * mult;
    }
    return v;
}

fn eq_pos(s: str) -> usize {
    var i: usize = 0;
    while i < s.len {
        if s[i] == 61 { return i; }
        i = i + 1;
    }
    return s.len;
}

fn colon_pos(s: str) -> usize {
    var i: usize = 0;
    while i < s.len {
        if s[i] == 58 { return i; }
        i = i + 1;
    }
    return s.len;
}

fn escape_regex(pat: str) -> text.String {
    var out: text.String = text.String.with_capacity(pat.len + 8);
    var i: usize = 0;
    while i < pat.len {
        const c = pat[i];
        var special: bool = false;
        if c == 92 || c == 46 || c == 43 || c == 42 || c == 63 || c == 40
           || c == 41 || c == 124 || c == 91 || c == 93 || c == 123
           || c == 125 || c == 94 || c == 36 {
            special = true;
        }
        if special { out.push_byte(92); }
        out.push_byte(c);
        i = i + 1;
    }
    return out;
}

fn add_builtin_type(gs: ^glob.GlobSet, name: str) -> bool {
    var ok: bool = true;
    if u.bytes_eq(name, "rust") { gs.add("*.rs", false); }
    else if u.bytes_eq(name, "py") || u.bytes_eq(name, "python") {
        gs.add("*.py", false); gs.add("*.pyi", false); gs.add("*.pyw", false);
    } else if u.bytes_eq(name, "c") { gs.add("*.c", false); gs.add("*.h", false); }
    else if u.bytes_eq(name, "cpp") || u.bytes_eq(name, "c++") {
        gs.add("*.cpp", false); gs.add("*.cc", false); gs.add("*.cxx", false);
        gs.add("*.hpp", false); gs.add("*.hh", false); gs.add("*.hxx", false);
        gs.add("*.h", false);
    } else if u.bytes_eq(name, "js") || u.bytes_eq(name, "javascript") {
        gs.add("*.js", false); gs.add("*.jsx", false); gs.add("*.mjs", false); gs.add("*.cjs", false);
    } else if u.bytes_eq(name, "ts") || u.bytes_eq(name, "typescript") {
        gs.add("*.ts", false); gs.add("*.tsx", false); gs.add("*.mts", false); gs.add("*.cts", false);
    } else if u.bytes_eq(name, "go") { gs.add("*.go", false); }
    else if u.bytes_eq(name, "java") { gs.add("*.java", false); }
    else if u.bytes_eq(name, "json") { gs.add("*.json", false); }
    else if u.bytes_eq(name, "md") || u.bytes_eq(name, "markdown") {
        gs.add("*.md", false); gs.add("*.markdown", false);
    } else if u.bytes_eq(name, "sh") || u.bytes_eq(name, "shell") {
        gs.add("*.sh", false); gs.add("*.bash", false);
    } else if u.bytes_eq(name, "html") { gs.add("*.html", false); gs.add("*.htm", false); }
    else if u.bytes_eq(name, "css") { gs.add("*.css", false); }
    else if u.bytes_eq(name, "xml") { gs.add("*.xml", false); }
    else if u.bytes_eq(name, "toml") { gs.add("*.toml", false); }
    else if u.bytes_eq(name, "yaml") || u.bytes_eq(name, "yml") {
        gs.add("*.yaml", false); gs.add("*.yml", false);
    } else if u.bytes_eq(name, "txt") { gs.add("*.txt", false); }
    else if u.bytes_eq(name, "cmake") { gs.add("CMakeLists.txt", false); gs.add("*.cmake", false); }
    else if u.bytes_eq(name, "make") {
        gs.add("Makefile", false); gs.add("makefile", false); gs.add("GNUmakefile", false); gs.add("*.mk", false);
    } else if u.bytes_eq(name, "sql") { gs.add("*.sql", false); }
    else if u.bytes_eq(name, "swift") { gs.add("*.swift", false); }
    else if u.bytes_eq(name, "kotlin") { gs.add("*.kt", false); gs.add("*.kts", false); }
    else if u.bytes_eq(name, "ruby") { gs.add("*.rb", false); }
    else if u.bytes_eq(name, "perl") { gs.add("*.pl", false); gs.add("*.pm", false); }
    else if u.bytes_eq(name, "php") { gs.add("*.php", false); }
    else if u.bytes_eq(name, "lua") { gs.add("*.lua", false); }
    else if u.bytes_eq(name, "zig") { gs.add("*.zig", false); }
    else if u.bytes_eq(name, "haskell") { gs.add("*.hs", false); }
    else if u.bytes_eq(name, "ocaml") { gs.add("*.ml", false); gs.add("*.mli", false); }
    else if u.bytes_eq(name, "scala") { gs.add("*.scala", false); }
    else if u.bytes_eq(name, "erlang") { gs.add("*.erl", false); gs.add("*.hrl", false); }
    else if u.bytes_eq(name, "elixir") { gs.add("*.ex", false); gs.add("*.exs", false); }
    else if u.bytes_eq(name, "tex") { gs.add("*.tex", false); }
    else if u.bytes_eq(name, "rst") { gs.add("*.rst", false); }
    else if u.bytes_eq(name, "proto") { gs.add("*.proto", false); }
    else if u.bytes_eq(name, "graphql") { gs.add("*.graphql", false); gs.add("*.gql", false); }
    else if u.bytes_eq(name, "vim") { gs.add("*.vim", false); }
    else if u.bytes_eq(name, "docker") { gs.add("Dockerfile", false); gs.add("*.dockerfile", false); }
    else if u.bytes_eq(name, "asciidoc") { gs.add("*.adoc", false); gs.add("*.asciidoc", false); }
    else { ok = false; }
    return ok;
}

fn is_cleared_type(opt: ^opts.Opts, name: str) -> bool {
    var i: usize = 0;
    while i < opt.cleared_types.len() {
        const t: ref(text.String) = opt.cleared_types.get_ref(i);
        if u.bytes_eq(t.as_str(), name) { return true; }
        i = i + 1;
    }
    return false;
}

fn find_type_def(opt: ^opts.Opts, name: str) -> Option(str) {
    // search backwards so later definitions override earlier ones
    var i: usize = opt.type_defs.len();
    while i > 0 {
        i = i - 1;
        const d: ref(text.String) = opt.type_defs.get_ref(i);
        const s: str = d.as_str();
        const colon = colon_pos(s);
        if colon < s.len && u.bytes_eq(s[0..colon], name) {
            return Some(s[colon + 1..s.len]);
        }
    }
    return None;
}

fn resolve_type(opt: ^opts.Opts, gs: ^glob.GlobSet, name: str, depth: i32, ic: bool) -> bool {
    if depth > 8 { return false; }
    if is_cleared_type(opt, name) { return false; }
    match find_type_def(opt, name) {
        Some(def) => {
            const d: str = def;
            if d.len >= 8 && u.starts_with_at(d, "include:", 0, false) {
                var okall: bool = true;
                var pos: usize = 8;
                while pos < d.len {
                    const comma = u.find_byte_from(d, 44, pos);
                    var pe: usize = d.len;
                    if comma >= 0 { pe = comma as usize; }
                    if pe > pos {
                        const part: str = d[pos..pe];
                        if !resolve_type(opt, gs, part, depth + 1, ic) { okall = false; }
                    }
                    if comma < 0 { break; }
                    pos = pe + 1;
                }
                return okall;
            }
            // comma-separated glob list
            var pos2: usize = 0;
            while pos2 < d.len {
                const comma2 = u.find_byte_from(d, 44, pos2);
                var pe2: usize = d.len;
                if comma2 >= 0 { pe2 = comma2 as usize; }
                if pe2 > pos2 {
                    const part2: str = d[pos2..pe2];
                    gs.add(part2, ic);
                }
                if comma2 < 0 { break; }
                pos2 = pe2 + 1;
            }
            return true;
        }
        None => { }
    }
    if u.bytes_eq(name, "all") {
        const names: [40]str = [
            "rust", "py", "c", "cpp", "js", "ts", "go", "java", "json", "md",
            "sh", "html", "css", "xml", "toml", "yaml", "txt", "cmake", "make",
            "sql", "swift", "kotlin", "ruby", "perl", "php", "lua", "zig",
            "haskell", "ocaml", "scala", "erlang", "elixir", "tex", "rst",
            "proto", "graphql", "vim", "docker", "asciidoc", "rust"
        ];
        var ai: usize = 0;
        while ai < names.len {
            const _ = add_builtin_type(gs, names[ai]);
            ai = ai + 1;
        }
        return true;
    }
    return add_builtin_type(gs, name);
}

fn add_type_opt(opt: ^opts.Opts, for_not: bool, name: str) -> bool {
    var ok: bool = false;
    if for_not {
        ok = resolve_type(opt, ^opt.type_not_globs, name, 0, false);
    } else {
        ok = resolve_type(opt, ^opt.type_globs, name, 0, false);
    }
    return ok;
}

fn add_glob_not(opt: ^opts.Opts, val: str) -> void {
    if val.len > 0 && val[0] == 33 {
        opt.globs.add(val[1..val.len], opt.glob_ic);
    } else {
        var s: text.String = text.String.with_capacity(val.len + 1);
        s.push_byte(33);
        s.push_str(val);
        opt.globs.add(s.as_str(), opt.glob_ic);
    }
}

fn read_pattern_file(path: str, pset: ^vec.Vec(text.String)) -> bool {
    if u.bytes_eq(path, "-") { return true; }
    match io.read_file(path) {
        Err(_) => { return false; }
        Ok(content0) => {
            var content: text.String = content0;
            const s: str = content.as_str();
            var i: usize = 0;
            while i < s.len {
                const ls: usize = i;
                while i < s.len && s[i] != 10 { i = i + 1; }
                var le: usize = i;
                if le > ls && s[le - 1] == 13 { le = le - 1; }
                if i < s.len { i = i + 1; }
                const p = u.dup_slice(s, ls, le);
                pset.push(p);
            }
            return true;
        }
    }
}

fn parse_args(args: os.Args, opt: ^opts.Opts, paths: ^vec.Vec(text.String)) -> i32 {
    var have_pat_opt: bool = false;
    var have_pat_pos: bool = false;
    var end_opts: bool = false;
    var ucount: i32 = 0;
    var i: usize = 1;
    while i < args.len() {
        var a: str = "";
        match args.get(i) {
            Some(v) => { a = v; }
            None => { i = i + 1; continue; }
        }
        if end_opts {
            if opt.files_mode {
                paths.push(text.String.from_str(a));
            } else if !have_pat_opt && !have_pat_pos {
                opt.patterns.push(text.String.from_str(a));
                have_pat_pos = true;
            } else {
                paths.push(text.String.from_str(a));
            }
            i = i + 1;
            continue;
        }
        if a.len == 2 && a[0] == 45 && a[1] == 45 {
            end_opts = true;
            i = i + 1;
            continue;
        }
        if a.len >= 2 && a[0] == 45 && a[1] == 45 {
            const ep = eq_pos(a);
            const nm: str = if ep < a.len { a[2..ep] } else { a[2..a.len] };
            var hasv: bool = ep < a.len;
            var val: str = if hasv { a[ep + 1..a.len] } else { "" };
            var need_val: bool = false;
            if u.bytes_eq(nm, "replace") || u.bytes_eq(nm, "max-depth") || u.bytes_eq(nm, "max-filesize")
               || u.bytes_eq(nm, "max-count") || u.bytes_eq(nm, "after-context") || u.bytes_eq(nm, "before-context")
               || u.bytes_eq(nm, "context") || u.bytes_eq(nm, "glob") || u.bytes_eq(nm, "iglob") || u.bytes_eq(nm, "glob-not")
               || u.bytes_eq(nm, "ignore-file") || u.bytes_eq(nm, "type") || u.bytes_eq(nm, "type-not")
               || u.bytes_eq(nm, "type-add") || u.bytes_eq(nm, "type-clear")
               || u.bytes_eq(nm, "threads") || u.bytes_eq(nm, "color") || u.bytes_eq(nm, "encoding") {
                need_val = true;
            }
            if need_val && !hasv {
                i = i + 1;
                match args.get(i) {
                    Some(v) => { val = v; hasv = true; }
                    None => { eprintln2("srg", "missing value for option"); return 2; }
                }
            }
            var bad_val: bool = false;
            if u.bytes_eq(nm, "help") { usage(); return 100; }
            else if u.bytes_eq(nm, "version") { io.println(version_str()); return 100; }
            else if u.bytes_eq(nm, "ignore-case") { opt.ic = true; opt.smart = false; }
            else if u.bytes_eq(nm, "case-sensitive") { opt.ic = false; opt.smart = false; }
            else if u.bytes_eq(nm, "smart-case") { opt.smart = true; opt.ic = false; }
            else if u.bytes_eq(nm, "fixed-strings") { opt.fixed = true; }
            else if u.bytes_eq(nm, "word-regexp") { opt.word = true; }
            else if u.bytes_eq(nm, "line-regexp") { opt.line_re = true; }
            else if u.bytes_eq(nm, "invert-match") { opt.invert = true; }
            else if u.bytes_eq(nm, "multiline") { opt.multiline = true; }
            else if u.bytes_eq(nm, "multiline-dotall") { opt.dotall = true; opt.multiline = true; }
            else if u.bytes_eq(nm, "line-number") { opt.line_number = true; }
            else if u.bytes_eq(nm, "no-line-number") { opt.line_number = false; }
            else if u.bytes_eq(nm, "column") { opt.column = true; opt.line_number = true; }
            else if u.bytes_eq(nm, "heading") { opt.heading = true; }
            else if u.bytes_eq(nm, "no-heading") { opt.heading = false; }
            else if u.bytes_eq(nm, "with-filename") { opt.path_mode = 1; }
            else if u.bytes_eq(nm, "no-filename") { opt.path_mode = 2; }
            else if u.bytes_eq(nm, "only-matching") { opt.only_matching = true; }
            else if u.bytes_eq(nm, "count") { opt.count = true; }
            else if u.bytes_eq(nm, "count-matches") { opt.count_matches = true; }
            else if u.bytes_eq(nm, "files-with-matches") { opt.files_with_matches = true; }
            else if u.bytes_eq(nm, "files-without-match") { opt.files_without_match = true; }
            else if u.bytes_eq(nm, "quiet") { opt.quiet = true; }
            else if u.bytes_eq(nm, "include-zero") { opt.include_zero = true; }
            else if u.bytes_eq(nm, "files") { opt.files_mode = true; }
            else if u.bytes_eq(nm, "hidden") { opt.hidden = true; }
            else if u.bytes_eq(nm, "no-ignore") { opt.no_ignore = true; }
            else if u.bytes_eq(nm, "no-ignore-vcs") { opt.no_ignore_vcs = true; }
            else if u.bytes_eq(nm, "no-ignore-parent") { opt.no_ignore_parent = true; }
            else if u.bytes_eq(nm, "follow") { opt.follow = true; }
            else if u.bytes_eq(nm, "null") { opt.null_path = true; }
            else if u.bytes_eq(nm, "passthru") { opt.passthru = true; }
            else if u.bytes_eq(nm, "no-messages") { opt.no_messages = true; }
            else if u.bytes_eq(nm, "binary") { opt.binary_mode = 2; }
            else if u.bytes_eq(nm, "text") { opt.binary_mode = 1; }
            else if u.bytes_eq(nm, "no-mmap") || u.bytes_eq(nm, "mmap") || u.bytes_eq(nm, "no-unicode")
                    || u.bytes_eq(nm, "unicode") || u.bytes_eq(nm, "no-ignore-global")
                    || u.bytes_eq(nm, "no-ignore-dot") || u.bytes_eq(nm, "no-ignore-exclude") { }
            else if u.bytes_eq(nm, "color") || u.bytes_eq(nm, "threads") || u.bytes_eq(nm, "colors") { }
            else if u.bytes_eq(nm, "vimgrep") {
                opt.vimgrep = true; opt.column = true; opt.line_number = true; opt.path_mode = 1;
            }
            else if u.bytes_eq(nm, "replace") {
                opt.has_replace = true;
                opt.replace = text.String.from_str(val);
            }
            else if u.bytes_eq(nm, "max-depth") {
                const v = u.parse_usize(val);
                if v < 0 { bad_val = true; } else { opt.max_depth = v; }
            }
            else if u.bytes_eq(nm, "max-filesize") {
                const v = parse_size(val);
                if v < 0 { bad_val = true; } else { opt.max_filesize = v; }
            }
            else if u.bytes_eq(nm, "max-count") {
                const v = u.parse_usize(val);
                if v < 0 { bad_val = true; } else { opt.max_count = v; }
            }
            else if u.bytes_eq(nm, "after-context") {
                const v = u.parse_usize(val);
                if v < 0 { bad_val = true; } else { opt.after = v as i32; }
            }
            else if u.bytes_eq(nm, "before-context") {
                const v = u.parse_usize(val);
                if v < 0 { bad_val = true; } else { opt.before = v as i32; }
            }
            else if u.bytes_eq(nm, "context") {
                const v = u.parse_usize(val);
                if v < 0 { bad_val = true; } else { opt.after = v as i32; opt.before = v as i32; }
            }
            else if u.bytes_eq(nm, "glob") { opt.globs.add(val, opt.glob_ic); }
            else if u.bytes_eq(nm, "iglob") { opt.globs.add(val, true); }
            else if u.bytes_eq(nm, "glob-not") { add_glob_not(opt, val); }
            else if u.bytes_eq(nm, "glob-case-insensitive") { opt.glob_ic = true; }
            else if u.bytes_eq(nm, "no-glob-case-insensitive") { opt.glob_ic = false; }
            else if u.bytes_eq(nm, "no-column") { opt.column = false; }
            else if u.bytes_eq(nm, "no-include-zero") { opt.include_zero = false; }
            else if u.bytes_eq(nm, "type-add") {
                const colon = colon_pos(val);
                if colon >= val.len { bad_val = true; }
                else { opt.type_defs.push(text.String.from_str(val)); }
            }
            else if u.bytes_eq(nm, "type-clear") {
                opt.cleared_types.push(text.String.from_str(val));
            }
            else if u.bytes_eq(nm, "ignore-file") { opt.ignore_files.push(text.String.from_str(val)); }
            else if u.bytes_eq(nm, "type") {
                if !add_type_opt(opt, false, val) {
                    eprintln2("srg", "unrecognized file type");
                    return 2;
                }
                opt.have_type_filter = true;
            }
            else if u.bytes_eq(nm, "type-not") {
                if !add_type_opt(opt, true, val) {
                    eprintln2("srg", "unrecognized file type");
                    return 2;
                }
            }
            else if u.bytes_eq(nm, "encoding") {
                eprintln2("srg", "encoding transcoding is not supported by srg yet");
                return 2;
            }
            else if u.bytes_eq(nm, "json") {
                eprintln2("srg", "--json output is not supported by srg yet");
                return 2;
            }
            else {
                io.eprint("srg: unrecognized flag ");
                io.eprintln(a);
                return 2;
            }
            if bad_val {
                io.eprint("srg: invalid value for option ");
                io.eprintln(nm);
                return 2;
            }
            i = i + 1;
            continue;
        }
        if a.len >= 2 && a[0] == 45 && a[1] != 45 {
            var j: usize = 1;
            var consumed_next: bool = false;
            while j < a.len && !consumed_next {
                const c = a[j];
                var vopt: bool = false;
                if c == 101 || c == 102 || c == 103 || c == 114 || c == 65 || c == 66
                   || c == 67 || c == 109 || c == 116 || c == 84 || c == 69 || c == 106 {
                    vopt = true;
                    var vval: str = "";
                    if j + 1 < a.len {
                        vval = a[j + 1..a.len];
                    } else {
                        i = i + 1;
                        match args.get(i) {
                            Some(v) => { vval = v; }
                            None => { eprintln2("srg", "missing value for option"); return 2; }
                        }
                        consumed_next = true;
                    }
                    if c == 101 { opt.patterns.push(text.String.from_str(vval)); have_pat_opt = true; }
                    else if c == 102 {
                        if !read_pattern_file(vval, ^opt.patterns) {
                            eprintln2("srg", "could not read pattern file");
                            return 2;
                        }
                        have_pat_opt = true;
                    }
                    else if c == 103 { opt.globs.add(vval, opt.glob_ic); }
                    else if c == 114 {
                        opt.has_replace = true;
                        opt.replace = text.String.from_str(vval);
                    }
                    else if c == 65 {
                        const v = u.parse_usize(vval);
                        if v < 0 { eprintln2("srg", "invalid context length"); return 2; }
                        opt.after = v as i32;
                    }
                    else if c == 66 {
                        const v = u.parse_usize(vval);
                        if v < 0 { eprintln2("srg", "invalid context length"); return 2; }
                        opt.before = v as i32;
                    }
                    else if c == 67 {
                        const v = u.parse_usize(vval);
                        if v < 0 { eprintln2("srg", "invalid context length"); return 2; }
                        opt.after = v as i32;
                        opt.before = v as i32;
                    }
                    else if c == 109 {
                        const v = u.parse_usize(vval);
                        if v < 0 { eprintln2("srg", "invalid max count"); return 2; }
                        opt.max_count = v;
                    }
                    else if c == 116 {
                        if !add_type_opt(opt, false, vval) {
                            eprintln2("srg", "unrecognized file type");
                            return 2;
                        }
                        opt.have_type_filter = true;
                    }
                    else if c == 84 {
                        if !add_type_opt(opt, true, vval) {
                            eprintln2("srg", "unrecognized file type");
                            return 2;
                        }
                    }
                    else if c == 69 {
                        eprintln2("srg", "encoding transcoding is not supported by srg yet");
                        return 2;
                    }
                    else if c == 106 { }
                    j = a.len;
                    continue;
                }
                if c == 105 { opt.ic = true; opt.smart = false; }
                else if c == 115 { opt.ic = false; opt.smart = false; }
                else if c == 83 { opt.smart = true; opt.ic = false; }
                else if c == 70 { opt.fixed = true; }
                else if c == 119 { opt.word = true; }
                else if c == 120 { opt.line_re = true; }
                else if c == 118 { opt.invert = true; }
                else if c == 110 { opt.line_number = true; }
                else if c == 78 { opt.line_number = false; }
                else if c == 72 { opt.path_mode = 1; }
                else if c == 73 { opt.path_mode = 2; }
                else if c == 99 { opt.count = true; }
                else if c == 108 { opt.files_with_matches = true; }
                else if c == 111 { opt.only_matching = true; }
                else if c == 113 { opt.quiet = true; }
                else if c == 97 { opt.binary_mode = 1; }
                else if c == 76 { opt.follow = true; }
                else if c == 85 { opt.multiline = true; }
                else if c == 71 {
                    // -G GLOB (glob-not, value may be attached or next)
                    var gval: str = "";
                    if j + 1 < a.len { gval = a[j + 1..a.len]; }
                    else {
                        i = i + 1;
                        match args.get(i) { Some(v) => { gval = v; } None => { eprintln2("srg", "missing value for -G"); return 2; } }
                        consumed_next = true;
                    }
                    add_glob_not(opt, gval);
                    j = a.len;
                    continue;
                }
                else if c == 117 {
                    ucount = ucount + 1;
                    if ucount >= 1 { opt.no_ignore = true; }
                    if ucount >= 2 { opt.hidden = true; }
                    if ucount >= 3 { opt.binary_mode = 2; }
                }
                else if c == 104 { usage(); return 100; }
                else if c == 86 { io.println(version_str()); return 100; }
                else {
                    io.eprint("srg: unrecognized flag -");
                    pr.write_byte(c);
                    io.println("");
                    return 2;
                }
                j = j + 1;
            }
            i = i + 1;
            continue;
        }
        // positional argument
        if opt.files_mode {
            paths.push(text.String.from_str(a));
        } else if !have_pat_opt && !have_pat_pos {
            opt.patterns.push(text.String.from_str(a));
            have_pat_pos = true;
        } else {
            paths.push(text.String.from_str(a));
        }
        i = i + 1;
    }
    return 0;
}

fn build_pattern(opt: ref(opts.Opts)) -> Result(rx.Regex, text.String) {
    var combined: text.String = text.String.new();
    var i: usize = 0;
    while i < opt.patterns.len() {
        const p: ref(text.String) = opt.patterns.get_ref(i);
        if i > 0 { combined.push_byte(124); } // '|'
        combined.push_str("(?:");
        if opt.fixed {
            const esc = escape_regex(p.as_str());
            combined.push_str(esc.as_str());
        } else {
            combined.push_str(p.as_str());
        }
        combined.push_byte(41);
        i = i + 1;
    }
    const ic: bool = opt.effective_ic(combined.as_str());
    return rx.compile(combined.as_str(), ic, opt.dotall);
}

fn read_stdin_all() -> text.String {
    var out: text.String = text.String.new();
    var inp: io.Stdin = io.stdin();
    var buf: [4096]u8;
    while true {
        var n: usize = 0;
        var done: bool = false;
        match inp.read(^buf[0..4096]) {
            Ok(got) => { n = got; if n == 0 { done = true; } }
            Err(_) => { done = true; }
        }
        if done { break; }
        var i: usize = 0;
        while i < n {
            out.push_byte(buf[i]);
            i = i + 1;
        }
    }
    return out;
}

fn search_one(actual: str, display: str, show_path: bool, explicit: bool,
              re: ref(rx.Regex), opt: ref(opts.Opts), printer: ^pr.Printer,
              st: ^opts.State) -> void {
    match io.read_file(actual) {
        Err(_) => {
            if !opt.no_messages {
                io.eprint("srg: ");
                io.eprint(actual);
                io.eprintln(": No such file or directory (or unreadable)");
            }
            st.had_error = true;
        }
        Ok(c0) => {
            var c: text.String = c0;
            sr.search_file(c.as_str(), display, re, opt, printer, st, show_path, explicit);
        }
    }
}

// Load ignore files from ancestors of a search root (ripgrep's parent ignore
// rules).  Rules from ancestor A apply with a path prefix relative from A to
// the search root.  .gitignore stops at the nearest .git marker; .ignore and
// .rgignore continue upwards.
fn load_parent_ignores(root_actual: str, opt: ref(opts.Opts), ign: ^igmod.Ignore) -> void {
    if opt.no_ignore || opt.no_ignore_parent { return; }
    var abs: text.String = text.String.new();
    match fs.canonicalize(root_actual) {
        Ok(c) => { abs = c; }
        Err(_) => { return; }
    }
    const root_s: str = abs.as_str();
    var cur: text.String = text.String.from_str(u.dirname(root_s));
    var prefix: text.String = text.String.from_str(u.basename(root_s));
    var git_done: bool = false;
    var guard: i32 = 0;
    while guard < 64 {
        guard = guard + 1;
        const cur_s: str = cur.as_str();
        const has_git: bool = fs.exists(u.join_path(cur_s, ".git").as_str());
        if !git_done && !opt.no_ignore_vcs {
            ign.add_file_kind(u.join_path(cur_s, ".gitignore").as_str(), "", prefix.as_str(), 0);
            ign.add_file_kind(u.join_path(cur_s, ".git/info/exclude").as_str(), "", prefix.as_str(), 0);
        }
        ign.add_file_kind(u.join_path(cur_s, ".ignore").as_str(), "", prefix.as_str(), 1);
        ign.add_file_kind(u.join_path(cur_s, ".rgignore").as_str(), "", prefix.as_str(), 2);
        if has_git { git_done = true; }
        const next_raw: str = u.dirname(cur_s);
        if u.bytes_eq(next_raw, cur_s) { break; }
        const nb: str = u.basename(cur_s);
        var np: text.String = text.String.from_str(nb);
        np.push_byte(47);
        np.push_str(prefix.as_str());
        cur = text.String.from_str(next_raw);
        prefix = np;
    }
}

fn walk_root(actual_dir: str, display_dir: str, opt: ref(opts.Opts), ign: ^igmod.Ignore,
             re: ref(rx.Regex), printer: ^pr.Printer, st: ^opts.State) -> void {
    const mark: usize = ign.mark();
    load_parent_ignores(actual_dir, opt, ign);
    walk_dir(actual_dir, display_dir, "", 0, opt, ign, re, printer, st, opt.files_mode);
    ign.truncate(mark);
}

fn walk_dir(actual_dir: str, display_dir: str, rel_dir: str, depth: i32,
            opt: ref(opts.Opts), ign: ^igmod.Ignore, re: ref(rx.Regex),
            printer: ^pr.Printer, st: ^opts.State, show_files: bool) -> void {
    if st.stop { return; }
    if opt.max_depth == 0 { return; }
    ign.push_dir(actual_dir, rel_dir, opt.no_ignore, opt.no_ignore_vcs);
    var entries_res = fs.list_dir(actual_dir);
    var ok: bool = false;
    var entries: vec.Vec(fs.DirEntry) = vec.Vec.new();
    match entries_res {
        Err(_) => {
            if !opt.no_messages {
                io.eprint("srg: ");
                io.eprint(actual_dir);
                io.eprintln(": cannot read directory");
            }
            st.had_error = true;
        }
        Ok(v0) => { entries = v0; ok = true; }
    }
    if !ok {
        ign.pop_dir();
        return;
    }
    var idx: usize = 0;
    while idx < entries.len() {
        if st.stop { break; }
        const ent: ref(fs.DirEntry) = entries.get_ref(idx);
        const nm: text.String = ent.name.clone();
        const full: text.String = ent.full_path.clone();
        var ekind: fs.FileKind = ent.kind;
        idx = idx + 1;
        const name: str = nm.as_str();
        if name.len == 0 { continue; }
        var is_dir: bool = ekind == fs.FileKind.Dir;
        var is_file: bool = ekind == fs.FileKind.File;
        if ekind == fs.FileKind.Symlink || ekind == fs.FileKind.Other {
            if opt.follow {
                match fs.stat(full.as_str()) {
                    Ok(md) => {
                        if md.kind == fs.FileKind.Dir { is_dir = true; }
                        else if md.kind == fs.FileKind.File { is_file = true; }
                    }
                    Err(_) => { }
                }
            }
        }
        if !is_dir && !is_file { continue; }
        const hidden_entry: bool = name[0] == 46;
        if !opt.hidden && hidden_entry { continue; }
        if is_dir && u.bytes_eq(name, ".git") { continue; }
        const rel: text.String = if rel_dir.len > 0 { u.join_path(rel_dir, name) } else { text.String.from_str(name) };
        const disp: text.String = if display_dir.len > 0 { u.join_path(display_dir, name) } else { text.String.from_str(name) };
        if is_dir {
            if opt.max_depth >= 0 && (depth as i64) + 1 >= opt.max_depth { continue; }
            if !opt.no_ignore && ign.is_ignored(rel.as_str(), true) { continue; }
            const g = opt.globs.matches(rel.as_str(), true);
            if g < 0 { continue; }
            walk_dir(full.as_str(), disp.as_str(), rel.as_str(), depth + 1,
                     opt, ign, re, printer, st, show_files);
        } else {
            if !opt.no_ignore && ign.is_ignored(rel.as_str(), false) { continue; }
            const g = opt.globs.matches(rel.as_str(), false);
            if g < 0 { continue; }
            if opt.globs.nincl > 0 && g != 1 { continue; }
            if opt.have_type_filter {
                const tg = opt.type_globs.matches(rel.as_str(), false);
                if tg != 1 { continue; }
            }
            const tng = opt.type_not_globs.matches(rel.as_str(), false);
            if tng == 1 { continue; }
            if opt.max_filesize >= 0 {
                match fs.stat(full.as_str()) {
                    Ok(md) => { if md.len > (opt.max_filesize as u64) { continue; } }
                    Err(_) => { }
                }
            }
            if opt.files_mode {
                printer.print_path_only(disp.as_str(), opt);
                st.found = true;
            } else {
                search_one(full.as_str(), disp.as_str(), true, false, re, opt, printer, st);
            }
        }
    }
    ign.pop_dir();
}

fn search_explicit_file(path: str, show_path: bool, re: ref(rx.Regex),
                        opt: ref(opts.Opts), printer: ^pr.Printer, st: ^opts.State) -> void {
    if opt.files_mode {
        printer.print_path_only(path, opt);
        st.found = true;
        return;
    }
    search_one(path, path, show_path, true, re, opt, printer, st);
}

fn main() -> i32 {
    const args = os.args();
    var opt: opts.Opts = opts.Opts.new();
    var paths: vec.Vec(text.String) = vec.Vec.new();
    const prc = parse_args(args, ^opt, ^paths);
    if prc == 100 { return 0; }
    if prc != 0 { return 2; }

    if !opt.files_mode && opt.patterns.len() == 0 {
        eprintln2("srg", "regex pattern required");
        return 2;
    }

    var re_res = build_pattern(&opt);
    var re = rx.Regex.empty();
    if !opt.files_mode {
        match re_res {
            Ok(r0) => { re = r0; }
            Err(msg) => {
                io.eprint("srg: regex parse error: ");
                io.eprintln(msg.as_str());
                return 2;
            }
        }
    }

    var ign: igmod.Ignore = igmod.Ignore.new();
    if !opt.no_ignore {
        var ii: usize = 0;
        while ii < opt.ignore_files.len() {
            const fp: ref(text.String) = opt.ignore_files.get_ref(ii);
            if !fs.exists(fp.as_str()) {
                io.eprint("srg: ");
                io.eprint(fp.as_str());
                io.eprintln(": ignore file does not exist");
                return 2;
            }
            ign.add_file(fp.as_str(), "");
            ii = ii + 1;
        }
    }

    var st: opts.State = opts.State { found: false, stop: false, had_error: false };
    var printer: pr.Printer = pr.Printer.new();

    if paths.len() == 0 {
        const implicit_dir: str = ".";
        const empty: str = "";
        walk_root(implicit_dir, empty, &opt, ^ign, &re, ^printer, ^st);
    } else {
        // Determine default filename display.
        var n_dirs: usize = 0;
        var n_files: usize = 0;
        var any_bad: bool = false;
        var pi: usize = 0;
        while pi < paths.len() {
            const pp: ref(text.String) = paths.get_ref(pi);
            if u.bytes_eq(pp.as_str(), "-") { n_files = n_files + 1; pi = pi + 1; continue; }
            match fs.stat(pp.as_str()) {
                Ok(md) => {
                    if md.kind == fs.FileKind.Dir { n_dirs = n_dirs + 1; }
                    else { n_files = n_files + 1; }
                }
                Err(_) => {
                    any_bad = true;
                    n_files = n_files + 1;
                }
            }
            pi = pi + 1;
        }
        var show_files: bool = (n_dirs > 0) || (n_files > 1);
        if opt.path_mode == 1 { show_files = true; }
        if opt.path_mode == 2 { show_files = false; }

        pi = 0;
        while pi < paths.len() {
            if st.stop { break; }
            const pp: ref(text.String) = paths.get_ref(pi);
            const pstr: str = pp.as_str();
            if u.bytes_eq(pstr, "-") {
                if opt.files_mode {
                    // ripgrep --files does not list stdin
                } else {
                    const stdin_data = read_stdin_all();
                    sr.search_file(stdin_data.as_str(), "-", &re, &opt, ^printer, ^st, show_files, true);
                }
                pi = pi + 1;
                continue;
            }
            var handled: bool = false;
            match fs.stat(pstr) {
                Err(_) => {
                    io.eprint("srg: ");
                    io.eprint(pstr);
                    io.eprintln(": No such file or directory");
                    st.had_error = true;
                    pi = pi + 1;
                    continue;
                }
                Ok(md) => {
                    if md.kind == fs.FileKind.Dir {
                        walk_root(pstr, pstr, &opt, ^ign, &re, ^printer, ^st);
                    } else {
                        search_explicit_file(pstr, show_files, &re, &opt, ^printer, ^st);
                    }
                    handled = true;
                }
            }
            const _ = handled;
            pi = pi + 1;
        }
    }
    if st.had_error { return 2; }
    if st.found { return 0; }
    return 1;
}
