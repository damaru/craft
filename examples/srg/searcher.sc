// searcher.sc — line/multiline search of a file, including binary detection,
// context, replacements, count and list modes (port of grep-searcher +
// grep-printer behavior used by ripgrep).
use io = include(std/io.sc);
use text = include(std/str.sc);
use vec = include(std/vec.sc);
use opts = include("opts.sc");
use rx = include("regex.sc");
use pr = include("printer.sc");
use u = include("util.sc");

struct Line {
    off0: usize,
    end: usize,
}

pub struct Summary {
    pub hit: bool,
    pub matched_lines: usize,
    pub total_matches: usize,
    pub output: bool,
}

fn make_summary() -> Summary {
    return Summary { hit: false, matched_lines: 0, total_matches: 0, output: false };
}

fn split_lines(data: str) -> vec.Vec(Line) {
    var lines: vec.Vec(Line) = vec.Vec.new();
    var i: usize = 0;
    while i < data.len {
        const off0: usize = i;
        while i < data.len && data[i] != 10 { i = i + 1; }
        lines.push(Line { off0: off0, end: i });
        if i < data.len { i = i + 1; }
    }
    return lines;
}

fn line_of(lines: ref(vec.Vec(Line)), off: usize) -> usize {
    if lines.len() == 0 { return 0; }
    var lo: usize = 0;
    var hi: usize = lines.len();
    while lo + 1 < hi {
        const mid: usize = (lo + hi) / 2;
        const ln: ref(Line) = lines.get_ref(mid);
        if ln.off0 <= off { lo = mid; } else { hi = mid; }
    }
    return lo;
}

fn accepted(opt: ref(opts.Opts), s: usize, e: usize, text0: str) -> bool {
    if opt.line_re && !opt.multiline {
        if s != 0 || e != text0.len { return false; }
    }
    if opt.word {
        if s > 0 && u.is_word(text0[s - 1]) { return false; }
        if e < text0.len && u.is_word(text0[e]) { return false; }
    }
    return true;
}

struct LineCount {
    count: usize,
    first_s: i64,
}

fn count_line(re: ref(rx.Regex), line: str, opt: ref(opts.Opts)) -> LineCount {
    var caps: vec.Vec(i64) = vec.Vec.new();
    var count: usize = 0;
    var first_s: i64 = -1;
    var pos: usize = 0;
    while pos <= line.len {
        const sp = re.find_from(line, pos, ^caps);
        if !sp.found { break; }
        if accepted(opt, sp.s, sp.e, line) {
            count = count + 1;
            if first_s < 0 { first_s = sp.s as i64; }
        }
        if sp.e > sp.s {
            pos = sp.e;
        } else {
            pos = sp.s + 1;
        }
        if pos > line.len { break; }
    }
    return LineCount { count: count, first_s: first_s };
}

fn has_any_match(data: str, re: ref(rx.Regex), opt: ref(opts.Opts)) -> bool {
    var caps: vec.Vec(i64) = vec.Vec.new();
    var pos: usize = 0;
    while pos <= data.len {
        const sp = re.find_from(data, pos, ^caps);
        if !sp.found { return false; }
        if accepted(opt, sp.s, sp.e, data) { return true; }
        if sp.e > sp.s { pos = sp.e; } else { pos = sp.s + 1; }
        if pos > data.len { break; }
    }
    return false;
}

// Collect all accepted spans of a multiline search.
fn collect_spans(data: str, re: ref(rx.Regex), opt: ref(opts.Opts)) -> vec.Vec(rx.Span) {
    var spans: vec.Vec(rx.Span) = vec.Vec.new();
    var caps: vec.Vec(i64) = vec.Vec.new();
    var pos: usize = 0;
    var nmatch: usize = 0;
    while pos <= data.len {
        const sp = re.find_from(data, pos, ^caps);
        if !sp.found { break; }
        if accepted(opt, sp.s, sp.e, data) {
            spans.push(sp);
            nmatch = nmatch + 1;
            if opt.max_count >= 0 && nmatch >= (opt.max_count as usize) { break; }
        }
        if sp.e > sp.s { pos = sp.e; } else { pos = sp.s + 1; }
        if pos > data.len { break; }
    }
    return spans;
}

// ---- replacement expansion ----

fn lookup_group(rep_out: ^text.String, g: i32, data: str, caps: ref(vec.Vec(i64)), re: ref(rx.Regex)) -> void {
    var gi: i32 = g;
    if gi < 0 || gi > re.ngroups { return; }
    const a: i64 = caps.get((gi * 2) as usize);
    const b: i64 = caps.get((gi * 2 + 1) as usize);
    if a < 0 || b < a { return; }
    const ai: usize = a as usize;
    const bi: usize = b as usize;
    if bi > data.len { return; }
    var k: usize = ai;
    while k < bi {
        rep_out.push_byte(data[k]);
        k = k + 1;
    }
}

fn expand_replacement(rep: str, data: str, caps: ref(vec.Vec(i64)), re: ref(rx.Regex)) -> text.String {
    var out: text.String = text.String.new();
    var i: usize = 0;
    while i < rep.len {
        const c = rep[i];
        if c != 36 { // '$'
            out.push_byte(c);
            i = i + 1;
            continue;
        }
        if i + 1 >= rep.len {
            out.push_byte(36);
            i = i + 1;
            continue;
        }
        const n1 = rep[i + 1];
        if n1 == 36 {
            out.push_byte(36);
            i = i + 2;
            continue;
        }
        var name_start: usize = i + 1;
        var name_end: usize = i + 1;
        var braced: bool = false;
        if n1 == 123 { // '{'
            braced = true;
            name_start = i + 2;
            name_end = name_start;
            while name_end < rep.len && rep[name_end] != 125 { name_end = name_end + 1; }
        } else {
            name_end = name_start;
            while name_end < rep.len {
                const ch = rep[name_end];
                const is_name = (ch >= 48 && ch <= 57) || (ch >= 65 && ch <= 90)
                             || (ch >= 97 && ch <= 122) || ch == 95;
                if !is_name { break; }
                name_end = name_end + 1;
            }
        }
        if name_end == name_start {
            out.push_byte(36);
            i = i + 1;
            continue;
        }
        const nm: str = rep[name_start..name_end];
        var all_digits: bool = true;
        var k: usize = 0;
        while k < nm.len {
            if nm[k] < 48 || nm[k] > 57 { all_digits = false; }
            k = k + 1;
        }
        var g: i32 = -1;
        if all_digits {
            var num: i32 = 0;
            k = 0;
            while k < nm.len {
                num = num * 10 + (nm[k] - 48) as i32;
                k = k + 1;
            }
            g = num;
        } else {
            g = re.group_index(nm);
        }
        lookup_group(^out, g, data, caps, re);
        if braced {
            i = name_end + 1;
        } else {
            i = name_end;
        }
    }
    return out;
}

// ---- line-mode printing helpers ----

fn print_only_line(re: ref(rx.Regex), line: str, opt: ref(opts.Opts),
                   printer: ^pr.Printer, path: str, show_path: bool,
                   lineno: usize) -> bool {
    var caps: vec.Vec(i64) = vec.Vec.new();
    var pos: usize = 0;
    var any: bool = false;
    while pos <= line.len {
        const sp = re.find_from(line, pos, ^caps);
        if !sp.found { break; }
        if accepted(opt, sp.s, sp.e, line) {
            var piece: text.String = text.String.new();
            if opt.has_replace {
                piece = expand_replacement(opt.replace.as_str(), line, &caps, re);
            } else {
                piece = u.dup_slice(line, sp.s, sp.e);
            }
            printer.print_only(opt, path, show_path, lineno, piece.as_str(), sp.s + 1);
            any = true;
        }
        if sp.e > sp.s { pos = sp.e; } else { pos = sp.s + 1; }
        if pos > line.len { break; }
    }
    return any;
}

fn replace_line(re: ref(rx.Regex), line: str, opt: ref(opts.Opts)) -> text.String {
    var caps: vec.Vec(i64) = vec.Vec.new();
    var out: text.String = text.String.with_capacity(line.len + 16);
    var pos: usize = 0;
    var cursor: usize = 0;
    while pos <= line.len {
        const sp = re.find_from(line, pos, ^caps);
        if !sp.found { break; }
        if accepted(opt, sp.s, sp.e, line) {
            var k: usize = cursor;
            while k < sp.s {
                out.push_byte(line[k]);
                k = k + 1;
            }
            const rep = expand_replacement(opt.replace.as_str(), line, &caps, re);
            out.push_str(rep.as_str());
            cursor = sp.e;
        }
        if sp.e > sp.s { pos = sp.e; } else { pos = sp.s + 1; }
        if pos > line.len { break; }
    }
    var k2: usize = cursor;
    while k2 < line.len {
        out.push_byte(line[k2]);
        k2 = k2 + 1;
    }
    return out;
}

// ---- multiline only-matching ----

fn print_multiline_only(data: str, lines: ref(vec.Vec(Line)), re: ref(rx.Regex),
                        opt: ref(opts.Opts), printer: ^pr.Printer, path: str,
                        show_path: bool) -> bool {
    var caps: vec.Vec(i64) = vec.Vec.new();
    var pos: usize = 0;
    var any: bool = false;
    var nmatch: usize = 0;
    while pos <= data.len {
        const sp = re.find_from(data, pos, ^caps);
        if !sp.found { break; }
        if accepted(opt, sp.s, sp.e, data) {
            var piece: text.String = text.String.new();
            if opt.has_replace {
                piece = expand_replacement(opt.replace.as_str(), data, &caps, re);
            } else {
                piece = u.dup_slice(data, sp.s, sp.e);
            }
            const ps: str = piece.as_str();
            var off: usize = sp.s;
            var seg_start: usize = 0;
            var j: usize = 0;
            while j <= ps.len {
                if j == ps.len || ps[j] == 10 {
                    if !(j == ps.len && j == seg_start && seg_start > 0) {
                        const li = line_of(lines, off);
                        const lnref: ref(Line) = lines.get_ref(li);
                        const col: usize = if off >= lnref.off0 { off - lnref.off0 + 1 } else { 1 };
                        printer.print_only(opt, path, show_path, li + 1, ps[seg_start..j], col);
                        any = true;
                    }
                    off = off + (j - seg_start) + 1;
                    seg_start = j + 1;
                }
                j = j + 1;
            }
            nmatch = nmatch + 1;
            if opt.max_count >= 0 && nmatch >= (opt.max_count as usize) { break; }
        }
        if sp.e > sp.s { pos = sp.e; } else { pos = sp.s + 1; }
        if pos > data.len { break; }
    }
    return any;
}

// ---- core search over text ----

fn search_text(data: str, display: str, re: ref(rx.Regex), opt: ref(opts.Opts),
               printer: ^pr.Printer, st: ^opts.State, show_path: bool) -> Summary {
    var sum = make_summary();
    const lines = split_lines(data);
    const nlines: usize = lines.len();
    if nlines == 0 { return sum; }
    var mcount: vec.Vec(usize) = vec.Vec.new();
    var first_col: vec.Vec(usize) = vec.Vec.new();
    var raw_hit: vec.Vec(u8) = vec.Vec.new();
    var i: usize = 0;
    while i < nlines {
        mcount.push(0);
        first_col.push(1);
        raw_hit.push(0);
        i = i + 1;
    }
    var total_matches: usize = 0;
    var spans: vec.Vec(rx.Span) = vec.Vec.new();
    if opt.multiline {
        spans = collect_spans(data, re, opt);
        var si: usize = 0;
        while si < spans.len() {
            const sp: rx.Span = spans.get(si);
            const ls: usize = line_of(&lines, sp.s);
            var le_off: usize = sp.e;
            if sp.e > sp.s { le_off = sp.e - 1; }
            const le: usize = line_of(&lines, le_off);
            var li: usize = ls;
            while li <= le && li < nlines {
                raw_hit.set(li, 1);
                mcount.set(li, mcount.get(li) + 1);
                if first_col.get(li) == 1 && li == ls {
                    const lnref: ref(Line) = lines.get_ref(li);
                    if sp.s >= lnref.off0 { first_col.set(li, sp.s - lnref.off0 + 1); }
                }
                li = li + 1;
            }
            si = si + 1;
        }
        total_matches = spans.len();
    } else {
        // line-mode pass
        var hit_lines: usize = 0;
        var li: usize = 0;
        while li < nlines {
            const lnref: ref(Line) = lines.get_ref(li);
            const line: str = data[lnref.off0..lnref.end];
            const info = count_line(re, line, opt);
            mcount.set(li, info.count);
            if info.count > 0 { first_col.set(li, (info.first_s + 1) as usize); }
            var is_raw: bool = info.count > 0;
            if opt.invert { is_raw = !is_raw; }
            if is_raw {
                raw_hit.set(li, 1);
                hit_lines = hit_lines + 1;
                if opt.max_count >= 0 && hit_lines >= (opt.max_count as usize) { break; }
            }
            total_matches = total_matches + info.count;
            li = li + 1;
        }
        // linere insertion for invert no matches: done
        if opt.invert { total_matches = hit_lines; }
    }
    // For multiline invert: recompute hit flags as lines not covered.
    if opt.multiline && opt.invert {
        var li2: usize = 0;
        while li2 < nlines {
            raw_hit.set(li2, if raw_hit.get(li2) == 0 { 1 } else { 0 });
            if raw_hit.get(li2) == 1 { mcount.set(li2, 0); }
            li2 = li2 + 1;
        }
    }
    var nhit: usize = 0;
    var li3: usize = 0;
    while li3 < nlines {
        if raw_hit.get(li3) != 0 { nhit = nhit + 1; }
        li3 = li3 + 1;
    }
    sum.hit = nhit > 0;
    sum.matched_lines = nhit;
    sum.total_matches = total_matches;
    if !sum.hit {
        if opt.count || opt.count_matches {
            if opt.include_zero {
                var nz: usize = 0;
                const showz: bool = show_path;
                printer.print_count(display, showz, opt, nz);
                sum.output = true;
            }
        }
        return sum;
    }

    if opt.quiet {
        st.found = true;
        st.stop = true;
        return sum;
    }
    if opt.files_with_matches {
        printer.print_path_only(display, opt);
        st.found = true;
        sum.output = true;
        return sum;
    }
    if opt.files_without_match {
        return sum;
    }
    if opt.count || opt.count_matches {
        var n: usize = nhit;
        if opt.count_matches || opt.only_matching { n = total_matches; }
        const show: bool = show_path;
        if n > 0 || opt.include_zero {
            printer.print_count(display, show, opt, n);
            if n > 0 { st.found = true; }
            sum.output = true;
        }
        return sum;
    }

    // selected[]: 0 none, 1 context, 2 match
    var selected: vec.Vec(u8) = vec.Vec.new();
    var li4: usize = 0;
    while li4 < nlines {
        selected.push(0);
        li4 = li4 + 1;
    }
    if opt.passthru {
        li4 = 0;
        while li4 < nlines {
            selected.set(li4, 1);
            li4 = li4 + 1;
        }
    }
    li4 = 0;
    while li4 < nlines {
        if raw_hit.get(li4) != 0 {
            selected.set(li4, 2);
            var b: i32 = 0;
            while b < opt.before {
                if li4 >= (b + 1) as usize {
                    const idx: usize = li4 - (b + 1) as usize;
                    if selected.get(idx) == 0 { selected.set(idx, 1); }
                }
                b = b + 1;
            }
            var a: i32 = 0;
            while a < opt.after {
                const idx2: usize = li4 + (a + 1) as usize;
                if idx2 < nlines && selected.get(idx2) == 0 { selected.set(idx2, 1); }
                a = a + 1;
            }
        }
        li4 = li4 + 1;
    }
    var any_sel: bool = false;
    li4 = 0;
    while li4 < nlines {
        if selected.get(li4) != 0 { any_sel = true; }
        li4 = li4 + 1;
    }
    if !any_sel { return sum; }

    const line_show: bool = show_path && !opt.heading;
    printer.begin_file(display, show_path, opt.heading);

    if opt.multiline && opt.only_matching && !opt.invert {
        const pany = print_multiline_only(data, &lines, re, opt, printer, display, line_show);
        if pany { st.found = true; sum.output = true; }
        return sum;
    }
    if opt.multiline && opt.vimgrep && !opt.invert {
        var vi: usize = 0;
        while vi < spans.len() {
            const sp: rx.Span = spans.get(vi);
            const li = line_of(&lines, sp.s);
            const lnr: ref(Line) = lines.get_ref(li);
            const ltxt: str = data[lnr.off0..lnr.end];
            const col: usize = if sp.s >= lnr.off0 { sp.s - lnr.off0 + 1 } else { 1 };
            const hshow: bool = show_path && !opt.heading;
            printer.print_line(opt, display, hshow, li + 1, ltxt, col, false);
            sum.output = true;
            st.found = true;
            vi = vi + 1;
        }
        return sum;
    }

    var li5: usize = 0;
    while li5 < nlines {
        const sel: u8 = selected.get(li5);
        if sel == 0 { li5 = li5 + 1; continue; }
        const lnref: ref(Line) = lines.get_ref(li5);
        const line: str = data[lnref.off0..lnref.end];
        if sel == 1 {
            printer.print_line(opt, display, line_show, li5 + 1, line, 1, true);
            sum.output = true;
        } else {
            if opt.only_matching && !opt.invert {
                const pany = print_only_line(re, line, opt, printer, display, line_show, li5 + 1);
                if pany { sum.output = true; }
            } else if opt.vimgrep && !opt.invert {
                var vcaps: vec.Vec(i64) = vec.Vec.new();
                var vpos: usize = 0;
                while vpos <= line.len {
                    const vs = re.find_from(line, vpos, ^vcaps);
                    if !vs.found { break; }
                    if accepted(opt, vs.s, vs.e, line) {
                        printer.print_line(opt, display, line_show, li5 + 1, line, vs.s + 1, false);
                        sum.output = true;
                    }
                    if vs.e > vs.s { vpos = vs.e; } else { vpos = vs.s + 1; }
                    if vpos > line.len { break; }
                }
            } else if opt.has_replace && !opt.invert {
                const replaced = replace_line(re, line, opt);
                printer.print_line(opt, display, line_show, li5 + 1, replaced.as_str(), first_col.get(li5), false);
                sum.output = true;
            } else {
                printer.print_line(opt, display, line_show, li5 + 1, line, first_col.get(li5), false);
                sum.output = true;
            }
            st.found = true;
        }
        li5 = li5 + 1;
    }
    return sum;
}

// Public entry point: search one file (or stdin data) into the printer.
pub fn search_file(data: str, display: str, re: ref(rx.Regex), opt: ref(opts.Opts),
                   printer: ^pr.Printer, st: ^opts.State, show_path: bool, explicit: bool) -> void {
    const nul_pos = u.find_byte_from(data, 0, 0);
    if nul_pos < 0 || opt.binary_mode == 1 {
        const sm0 = search_text(data, display, re, opt, printer, st, show_path);
        if opt.files_without_match && !sm0.hit {
            printer.print_path_only(display, opt);
            st.found = true;
        }
        return;
    }
    // binary data (contains a NUL byte)
    if opt.count || opt.count_matches || opt.files_with_matches || opt.files_without_match {
        const sm = search_text(data, display, re, opt, printer, st, show_path);
        if opt.files_without_match && !sm.hit {
            printer.print_path_only(display, opt);
            st.found = true;
        }
        return;
    }
    if opt.quiet {
        if has_any_match(data, re, opt) {
            st.found = true;
            st.stop = true;
        }
        return;
    }
    if opt.binary_mode == 0 && !explicit {
        // implicit binary file: search complete lines before the NUL, warn if hit
        const np: usize = nul_pos as usize;
        var cut: usize = 0;
        var k: usize = np;
        while k > 0 {
            if data[k - 1] == 10 { cut = k; break; }
            k = k - 1;
        }
        var prefix_hit: bool = false;
        if cut > 0 {
            const sm = search_text(data[0..cut], display, re, opt, printer, st, show_path);
            prefix_hit = sm.hit;
        }
        if prefix_hit {
            if opt.null_path {
                io.print(display);
                pr.write_byte(0);
            } else {
                io.print(display);
                io.print(": ");
            }
            io.print("WARNING: stopped searching binary file after match (found \"\\0\" byte around offset ");
            const os: text.String = u.usize_string(np);
            io.print(os.as_str());
            io.println(")");
            st.found = true;
        }
        return;
    }
    // explicit auto or --binary: search complete lines before NUL, then message
    const np2: usize = nul_pos as usize;
    var cut2: usize = 0;
    var k2: usize = np2;
    while k2 > 0 {
        if data[k2 - 1] == 10 { cut2 = k2; break; }
        k2 = k2 - 1;
    }
    var prefix_hit2: bool = false;
    if cut2 > 0 {
        const sm2 = search_text(data[0..cut2], display, re, opt, printer, st, show_path);
        prefix_hit2 = sm2.hit;
    }
    const full_hit: bool = has_any_match(data, re, opt);
    if full_hit || prefix_hit2 {
        if explicit || opt.binary_mode == 0 {
            if opt.null_path {
                io.print(display);
                pr.write_byte(0);
            }
            io.print("binary file matches (found \"\\0\" byte around offset ");
            const os2: text.String = u.usize_string(np2);
            io.print(os2.as_str());
            io.println(")");
        } else {
            // implicit --binary: path-prefixed binary message
            io.print(display);
            io.print(": binary file matches (found \"\\0\" byte around offset ");
            const os3: text.String = u.usize_string(np2);
            io.print(os3.as_str());
            io.println(")");
        }
        st.found = true;
    }
}
