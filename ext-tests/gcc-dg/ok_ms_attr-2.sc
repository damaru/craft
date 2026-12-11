// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_attr-2.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat; tests use of
// c-note: __attribute__((format(...))) and format_arg in all MS
// c-note: spellings (ms_printf/__ms_printf__, ms_scanf/__ms_scanf__,
// c-note: ms_strftime/__ms_strftime__, strfmon/__strfmon__).
// c-note: #define DONT_GNU_PROTOTYPE and #include "format.h" are
// c-note: hand-resolved (no SafeC preprocessor); all attributes have
// c-note: no SafeC equivalent and are dropped, leaving plain extern
// c-note: "C" declarations: (ptr const c_char, ...) -> void for the
// c-note: printf/scanf/strfmon forms, (ptr const c_char) -> void for
// c-note: the strftime forms, and (ptr const c_char) -> ptr c_char
// c-note: for the two format_arg forms. foo's calls are kept form-
// c-note: for-form; every "%" call carries a dg-warning "format" in
// c-note: C and drops with the attribute. Literal strings pass
// c-note: straight to ptr const c_char parameters; tformat_arg
// c-note: results are bound to ptr c_char places and cast to ptr
// c-note: const c_char. C int*/double params become ptr i32 and f64.
extern "C" {
    fn tformatprintf(fmt: ptr const c_char, ...) -> void;
    fn tformat__printf__(fmt: ptr const c_char, ...) -> void;
    fn tformatscanf(fmt: ptr const c_char, ...) -> void;
    fn tformat__scanf__(fmt: ptr const c_char, ...) -> void;
    fn tformatstrftime(fmt: ptr const c_char) -> void;
    fn tformat__strftime__(fmt: ptr const c_char) -> void;
    fn tformatstrfmon(fmt: ptr const c_char, ...) -> void;
    fn tformat__strfmon__(fmt: ptr const c_char, ...) -> void;
    fn t__format__printf(fmt: ptr const c_char, ...) -> void;
    fn t__format____printf__(fmt: ptr const c_char, ...) -> void;
    fn t__format__scanf(fmt: ptr const c_char, ...) -> void;
    fn t__format____scanf__(fmt: ptr const c_char, ...) -> void;
    fn t__format__strftime(fmt: ptr const c_char) -> void;
    fn t__format____strftime__(fmt: ptr const c_char) -> void;
    fn t__format__strfmon(fmt: ptr const c_char, ...) -> void;
    fn t__format____strfmon__(fmt: ptr const c_char, ...) -> void;
    fn tformat_arg(s: ptr const c_char) -> ptr c_char;
    fn t__format_arg__(s: ptr const c_char) -> ptr c_char;
}
fn foo(i: i32, ip: ptr i32, d: f64) -> void {
    tformatprintf("%d", i);
    tformatprintf("%");
    tformat__printf__("%d", i);
    tformat__printf__("%");
    tformatscanf("%d", ip);
    tformatscanf("%");
    tformat__scanf__("%d", ip);
    tformat__scanf__("%");
    tformatstrftime("%a");
    tformatstrftime("%");
    tformat__strftime__("%a");
    tformat__strftime__("%");
    tformatstrfmon("%n", d);
    tformatstrfmon("%");
    tformat__strfmon__("%n", d);
    tformat__strfmon__("%");
    t__format__printf("%d", i);
    t__format__printf("%");
    t__format____printf__("%d", i);
    t__format____printf__("%");
    t__format__scanf("%d", ip);
    t__format__scanf("%");
    t__format____scanf__("%d", ip);
    t__format____scanf__("%");
    t__format__strftime("%a");
    t__format__strftime("%");
    t__format____strftime__("%a");
    t__format____strftime__("%");
    t__format__strfmon("%n", d);
    t__format__strfmon("%");
    t__format____strfmon__("%n", d);
    t__format____strfmon__("%");
    var a1: ptr c_char = tformat_arg("%d");
    tformatprintf(a1 as ptr const c_char, i);
    var a2: ptr c_char = tformat_arg("%");
    tformatprintf(a2 as ptr const c_char);
    var a3: ptr c_char = t__format_arg__("%d");
    tformatprintf(a3 as ptr const c_char, i);
    var a4: ptr c_char = t__format_arg__("%");
    tformatprintf(a4 as ptr const c_char);
    return;
}
fn main() -> i32 {
    return 0;
}
