// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr42708-1.c
// tags: portable c89 needs-libc
// c-note: __SIZE_TYPE__ size_t becomes usize. malloc is a
// c-note: declaration-only extern "C" fn. The (YYSTYPE) cast of the
// c-note: pointer becomes the union id field (single-member union).
// c-note: The extern yylval becomes a var global written in unsafe.
union YYSTYPE {
    id: ptr c_char
}
var yylval: YYSTYPE = YYSTYPE { id: null };
extern "C" {
    fn malloc(n: usize) -> ptr void;
}
fn yylex(b: i32) -> void {
    var p: ptr c_char = null;
    if (b == 0) {
        var mv: ptr void = malloc(4);
        unsafe {
            p = mv as ptr c_char;
        }
    }
    unsafe {
        yylval.id = p;
    }
}
