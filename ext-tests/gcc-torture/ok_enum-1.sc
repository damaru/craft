// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/enum-1.c
// tags: portable c89 needs-libc
// c-note: tok is kept as an i32 global (C assigns a plain 0 to the enum
// c-note: object, which SafeC forbids) and member comparisons use the
// c-note: discriminant via as i32. Reading/writing tok is inside unsafe.
enum Token { END = -1, EMPTY = 256, BACKREF, BEGLINE, ENDLINE, BEGWORD, ENDWORD, LIMWORD, NOTLIMWORD, QMARK, STAR, PLUS, REPMN, CAT, OR, ORTOP, LPAREN, RPAREN, CSET }
var tok: i32 = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn atom() -> i32 {
    unsafe {
        if (((tok >= 0 && tok < 256) || tok >= (Token.CSET as i32) || tok == (Token.BACKREF as i32) || tok == (Token.BEGLINE as i32) || tok == (Token.ENDLINE as i32) || tok == (Token.BEGWORD as i32) || tok == (Token.ENDWORD as i32) || tok == (Token.LIMWORD as i32) || tok == (Token.NOTLIMWORD as i32))) {
            return 1;
        }
    }
    return 0;
}
fn main() -> i32 {
    unsafe {
        tok = 0;
    }
    if (atom() != 1) {
        abort();
    }
    exit(0);
    return 0;
}
