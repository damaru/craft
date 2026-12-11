// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/strfmon-1.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile (-std=gnu99 -Wformat); the test checks strfmon
// c-note: format checking: valid %n/%i formats (Austin Group + GNU L
// c-note: extension) are clean, wrong types (%Ln with double, %n with
// c-note: long double), combined +/( flags, empty precision, bogus %%
// c-note: with flags/width, too-few-args, empty/NULL/trailing-%/
// c-note: embedded-NUL formats and repeated flags warn. SafeC has no
// c-note: preprocessor, no format checker and no long double, so
// c-note: #include "format.h" is hand-resolved to strfmon's prototype
// c-note: (ssize_t -> isize, char * -> ptr c_char, size_t -> usize),
// c-note: long double ld becomes f64 (ok_00204.sc precedent, also
// c-note: used for ASM fptrint in ok_asm_fprintf-1.sc), NULL becomes a
// c-note: null-initialized ptr const c_char var (bare null aborts
// c-note: checker E399), the embedded-NUL format keeps its \0 inside
// c-note: the str literal, and every call is kept verbatim in force:
// format literals are bound in named const str values (raw_ptr of
// c-note: a literal needs a place, E306) and passed as
// c-note: raw_ptr(s) as ptr const c_char; SafeC does not validate
// c-note: format strings against variadic arguments, so warned and
// c-note: clean calls alike type-check as written. foo becomes a
// c-note: SafeC fn (no main in C, none added).
extern "C" {
    fn strfmon(s: ptr c_char, m: usize, fmt: ptr const c_char, ...) -> isize;
}
const f_n: str = "%n";
const f_n11: str = "%11n";
const f_n_hash5: str = "%#5n";
const f_n_star: str = "%=*#5n";
const f_n_star0: str = "%=0#5n";
const f_n_caret: str = "%^#5n";
const f_n_caret0: str = "%^#5.0n";
const f_n_caret4: str = "%^#5.4n";
const f_n_paren: str = "%(#5n";
const f_n_bang: str = "%!(#5n";
const f_n_minus: str = "%-14#5.4n";
const f_n_w14: str = "%14#5.4n";
const f_abc: str = "abc%-11ndef%==i%%";
const f_pct: str = "%%abc%-11ndef%==Li%=%i";
const f_Li: str = "%Li";
const f_Li11: str = "%11Li";
const f_Li_hash: str = "%#5Li";
const f_Li_star: str = "%=*#5Li";
const f_Li_star0: str = "%=0#5Li";
const f_Li_caret: str = "%^#5Li";
const f_Li_caret0: str = "%^#5.0Li";
const f_Li_caret4: str = "%^#5.4Li";
const f_Li_paren: str = "%(#5Li";
const f_Li_bang: str = "%!(#5Li";
const f_Li_minus: str = "%-14#5.4Li";
const f_Li_w14: str = "%14#5.4Li";
const f_Ln: str = "%Ln";
const f_plus_paren: str = "%+(i";
const f_paren_plus: str = "%(+i";
const f_hashdot5: str = "%#.5n";
const f_hash5dot: str = "%#5.n";
const f_zero: str = "%0#0.0n";
const f_caret_pct: str = "%^%";
const f_bang_pct: str = "%!%\n";
const f_5pct: str = "%5%\n";
const f_dot5pct: str = "%.5%\n";
const f_hash5pct: str = "%#5%\n";
const f_nn: str = "%n%n";
const f_empty: str = "";
const f_trail: str = "%";
const f_nul: str = "%n\0";
const f_caret2: str = "%^^n";
fn foo(s: ptr c_char, m: usize, d: f64, ld: f64) -> void {
    var vnull: ptr const c_char = null;
    strfmon(s, m, raw_ptr(f_n) as ptr const c_char, d);
    strfmon(s, m, raw_ptr(f_n11) as ptr const c_char, d);
    strfmon(s, m, raw_ptr(f_n_hash5) as ptr const c_char, d);
    strfmon(s, m, raw_ptr(f_n_star) as ptr const c_char, d);
    strfmon(s, m, raw_ptr(f_n_star0) as ptr const c_char, d);
    strfmon(s, m, raw_ptr(f_n_caret) as ptr const c_char, d);
    strfmon(s, m, raw_ptr(f_n_caret0) as ptr const c_char, d);
    strfmon(s, m, raw_ptr(f_n_caret4) as ptr const c_char, d);
    strfmon(s, m, raw_ptr(f_n_paren) as ptr const c_char, d);
    strfmon(s, m, raw_ptr(f_n_bang) as ptr const c_char, d);
    strfmon(s, m, raw_ptr(f_n_minus) as ptr const c_char, d);
    strfmon(s, m, raw_ptr(f_n_w14) as ptr const c_char, d);
    strfmon(s, m, raw_ptr(f_abc) as ptr const c_char, d, d);
    strfmon(s, m, raw_ptr(f_pct) as ptr const c_char, d, ld, d);
    strfmon(s, m, raw_ptr(f_Li) as ptr const c_char, ld);
    strfmon(s, m, raw_ptr(f_Li11) as ptr const c_char, ld);
    strfmon(s, m, raw_ptr(f_Li_hash) as ptr const c_char, ld);
    strfmon(s, m, raw_ptr(f_Li_star) as ptr const c_char, ld);
    strfmon(s, m, raw_ptr(f_Li_star0) as ptr const c_char, ld);
    strfmon(s, m, raw_ptr(f_Li_caret) as ptr const c_char, ld);
    strfmon(s, m, raw_ptr(f_Li_caret0) as ptr const c_char, ld);
    strfmon(s, m, raw_ptr(f_Li_caret4) as ptr const c_char, ld);
    strfmon(s, m, raw_ptr(f_Li_paren) as ptr const c_char, ld);
    strfmon(s, m, raw_ptr(f_Li_bang) as ptr const c_char, ld);
    strfmon(s, m, raw_ptr(f_Li_minus) as ptr const c_char, ld);
    strfmon(s, m, raw_ptr(f_Li_w14) as ptr const c_char, ld);
    strfmon(s, m, raw_ptr(f_Ln) as ptr const c_char, d);
    strfmon(s, m, raw_ptr(f_n) as ptr const c_char, ld);
    strfmon(s, m, raw_ptr(f_plus_paren) as ptr const c_char, d);
    strfmon(s, m, raw_ptr(f_paren_plus) as ptr const c_char, d);
    strfmon(s, m, raw_ptr(f_hashdot5) as ptr const c_char, d);
    strfmon(s, m, raw_ptr(f_hash5dot) as ptr const c_char, d);
    strfmon(s, m, raw_ptr(f_zero) as ptr const c_char, d);
    strfmon(s, m, raw_ptr(f_caret_pct) as ptr const c_char);
    strfmon(s, m, raw_ptr(f_bang_pct) as ptr const c_char);
    strfmon(s, m, raw_ptr(f_5pct) as ptr const c_char);
    strfmon(s, m, raw_ptr(f_dot5pct) as ptr const c_char);
    strfmon(s, m, raw_ptr(f_hash5pct) as ptr const c_char);
    strfmon(s, m, raw_ptr(f_nn) as ptr const c_char, d);
    strfmon(s, m, raw_ptr(f_empty) as ptr const c_char);
    strfmon(s, m, vnull);
    strfmon(s, m, raw_ptr(f_trail) as ptr const c_char);
    strfmon(s, m, raw_ptr(f_nul) as ptr const c_char, d);
    strfmon(s, m, raw_ptr(f_caret2) as ptr const c_char, d);
    return;
}
