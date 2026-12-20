// printer.sc — output formatting (standard, heading, context, counts, lists).
use io = include(std/io.sc);
use text = include(std/str.sc);
use opts = include("opts.sc");
use u = include("util.sc");

pub struct Printer {
    pub first_file: bool,
    pub cur_started: bool,
    pub last_line: i64,
}

pub fn Printer.new() -> Printer {
    return Printer { first_file: true, cur_started: false, last_line: 0 };
}

pub fn write_byte(b: u8) -> void {
    var s: text.String = text.String.with_capacity(1);
    s.push_byte(b);
    io.print(s.as_str());
}

pub fn write_line_bytes(s: str) -> void {
    io.print(s);
    write_byte(10);
}

// Start output for one file.  In heading mode this prints the title (with a
// blank line separating consecutive heading blocks).
pub fn Printer.begin_file(self: ^Printer, path: str, show_path: bool, heading: bool) -> void {
    self.cur_started = true;
    self.last_line = 0;
    if heading && show_path {
        if !self.first_file {
            write_byte(10);
        }
        write_line_bytes(path);
    }
    self.first_file = false;
}

fn path_prefix(path: str, sep: u8, opt: ref(opts.Opts)) -> void {
    io.print(path);
    if opt.null_path { write_byte(0); } else { write_byte(sep); }
}

// Print one line (match or context).  `show_path` means "prefix lines with
// the path" (false in heading mode, where the title was already printed).
pub fn Printer.print_line(self: ^Printer, opt: ref(opts.Opts), path: str,
                          show_path: bool, lineno: usize, content: str,
                          col: usize, is_context: bool) -> void {
    if !is_context && !opt.only_matching && !opt.count && !opt.count_matches {
        // header is opened by caller before the first line
    }
    const ctx_sep: bool = (opt.before > 0 || opt.after > 0) && !opt.only_matching;
    const ln_i: i64 = lineno as i64;
    if ctx_sep && self.last_line > 0 && ln_i > self.last_line + 1 {
        write_line_bytes("--");
    }
    const sep: u8 = if is_context { 45 } else { 58 }; // '-' or ':'
    if show_path {
        path_prefix(path, sep, opt);
    }
    if opt.line_number {
        const ls: text.String = u.usize_string(lineno);
        io.print(ls.as_str());
        write_byte(if opt.line_number { sep } else { 58 });
    }
    if opt.column {
        const cs: text.String = u.usize_string(col);
        io.print(cs.as_str());
        write_byte(sep);
    }
    io.print(content);
    write_byte(10);
    self.last_line = ln_i;
}

// Print one only-matching span (already possibly replaced).
pub fn Printer.print_only(self: ^Printer, opt: ref(opts.Opts), path: str,
                          show_path: bool, lineno: usize, content: str,
                          col: usize) -> void {
    const ctx_sep: bool = (opt.before > 0 || opt.after > 0) && !opt.only_matching;
    const ln_i: i64 = lineno as i64;
    if ctx_sep && self.last_line > 0 && ln_i > self.last_line + 1 {
        write_line_bytes("--");
    }
    const sep: u8 = 58;
    if show_path {
        path_prefix(path, sep, opt);
    }
    if opt.line_number {
        const ls: text.String = u.usize_string(lineno);
        io.print(ls.as_str());
        write_byte(sep);
    }
    if opt.column {
        const cs: text.String = u.usize_string(col);
        io.print(cs.as_str());
        write_byte(sep);
    }
    io.print(content);
    write_byte(10);
    self.last_line = ln_i;
}

pub fn Printer.print_path_only(self: ^Printer, path: str, opt: ref(opts.Opts)) -> void {
    self.first_file = false;
    self.cur_started = true;
    io.print(path);
    if opt.null_path { write_byte(0); } else { write_byte(10); }
}

pub fn Printer.print_count(self: ^Printer, path: str, show_path: bool,
                           opt: ref(opts.Opts), n: usize) -> void {
    self.first_file = false;
    self.cur_started = true;
    if show_path {
        path_prefix(path, 58, opt);
    }
    const ns: text.String = u.usize_string(n);
    io.print(ns.as_str());
    write_byte(10);
}

pub fn Printer.print_binary_message(path: str, show_path: bool, opt: ref(opts.Opts), off: usize) -> void {
    if show_path {
        io.print(path);
        io.print(if opt.null_path { "" } else { ": " });
    }
    io.print("binary file matches (found \"\\0\" byte around offset ");
    const os: text.String = u.usize_string(off);
    io.print(os.as_str());
    write_byte(41);
    write_byte(10);
}
