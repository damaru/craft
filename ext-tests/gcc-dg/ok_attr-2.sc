// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/attr-2.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat; tests use of
// __attribute__((format(...))) and format_arg in all spellings
// (format/__format__, printf/__printf__, scanf/__scanf__, strftime/
// __strftime__, strfmon/__strfmon__). #define DONT_GNU_PROTOTYPE and
// #include "format.h" are hand-resolved (no SafeC preprocessor); all
// __attribute__((...)) have no SafeC equivalent and are dropped,
// leaving plain extern "C" declarations: (ptr const c_char, ...) ->
// void for the printf/scanf/strfmon forms, (ptr const c_char) -> void
// for the strftime forms, and (ptr const c_char) -> ptr c_char for the
// two format_arg forms. foo's calls are kept form-for-form; every "%"
// call carries a dg-warning "format" diagnostic in C and drops with
// the attribute. Literal strings pass straight to ptr const c_char
// parameters (corpus printf spelling); tformat_arg results are bound
// to ptr c_char places and cast to ptr const c_char. C int*/double
// params become ptr i32 passthrough and f64.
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
    var f1: ptr c_char = tformat_arg("%d");
    tformatprintf(f1 as ptr const c_char, i);
    var f2: ptr c_char = tformat_arg("%");
    tformatprintf(f2 as ptr const c_char, i);
    var f3: ptr c_char = t__format_arg__("%d");
    tformatprintf(f3 as ptr const c_char, i);
    var f4: ptr c_char = t__format_arg__("%");
    tformatprintf(f4 as ptr const c_char, i);
}
