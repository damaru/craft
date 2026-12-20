// opts.sc — command-line options shared by the srg modules.
use text = include(std/str.sc);
use vec = include(std/vec.sc);
use glob = include("glob.sc");

pub struct Opts {
    // pattern / matching
    pub fixed: bool,
    pub ic: bool,
    pub smart: bool,
    pub word: bool,
    pub line_re: bool,
    pub multiline: bool,
    pub dotall: bool,
    pub invert: bool,
    // output
    pub line_number: bool,
    pub column: bool,
    pub heading: bool,
    pub path_mode: i32,        // 0 auto, 1 force path, 2 hide path
    pub only_matching: bool,
    pub has_replace: bool,
    pub replace: text.String,
    pub count: bool,
    pub count_matches: bool,
    pub files_with_matches: bool,
    pub files_without_match: bool,
    pub quiet: bool,
    pub include_zero: bool,
    pub files_mode: bool,
    pub null_path: bool,
    pub passthru: bool,
    pub vimgrep: bool,
    pub after: i32,
    pub before: i32,
    pub max_count: i64,        // -1 unlimited
    // traversal
    pub hidden: bool,
    pub no_ignore: bool,
    pub no_ignore_vcs: bool,
    pub no_ignore_parent: bool,
    pub follow: bool,
    pub max_depth: i64,        // -1 unlimited
    pub max_filesize: i64,     // -1 unlimited
    pub binary_mode: i32,      // 0 auto, 1 text (-a), 2 binary (--binary)
    pub no_messages: bool,
    // globs & filters
    pub globs: glob.GlobSet,
    // ignore file patterns are loaded by main before walking
    pub ignore_files: vec.Vec(text.String),
    pub patterns: vec.Vec(text.String),
    pub type_globs: glob.GlobSet,
    pub have_type_filter: bool,
    pub type_not_globs: glob.GlobSet,
    pub type_defs: vec.Vec(text.String),
    pub cleared_types: vec.Vec(text.String),
    pub glob_ic: bool,
}

pub fn Opts.new() -> Opts {
    return Opts {
        fixed: false,
        ic: false,
        smart: false,
        word: false,
        line_re: false,
        multiline: false,
        dotall: false,
        invert: false,
        line_number: false,
        column: false,
        heading: false,
        path_mode: 0,
        only_matching: false,
        has_replace: false,
        replace: text.String.new(),
        count: false,
        count_matches: false,
        files_with_matches: false,
        files_without_match: false,
        quiet: false,
        include_zero: false,
        files_mode: false,
        null_path: false,
        passthru: false,
        vimgrep: false,
        after: 0,
        before: 0,
        max_count: -1,
        hidden: false,
        no_ignore: false,
        no_ignore_vcs: false,
        no_ignore_parent: false,
        follow: false,
        max_depth: -1,
        max_filesize: -1,
        binary_mode: 0,
        no_messages: false,
        globs: glob.GlobSet.new(),
        ignore_files: vec.Vec.new(),
        patterns: vec.Vec.new(),
        type_globs: glob.GlobSet.new(),
        have_type_filter: false,
        type_not_globs: glob.GlobSet.new(),
        type_defs: vec.Vec.new(),
        cleared_types: vec.Vec.new(),
        glob_ic: false,
    };
}

pub fn Opts.effective_ic(self: &Opts, pat: str) -> bool {
    if self.ic { return true; }
    if self.smart {
        // smart case: case-insensitive unless the pattern has an uppercase letter
        var i: usize = 0;
        while i < pat.len {
            const c = pat[i];
            if c >= 65 && c <= 90 { return false; }
            i = i + 1;
        }
        return true;
    }
    return false;
}

// Shared mutable state across files.
pub struct State {
    pub found: bool,
    pub stop: bool,
    pub had_error: bool,
}
