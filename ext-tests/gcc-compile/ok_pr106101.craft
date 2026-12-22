// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr106101.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: yyreduce is an unused label in C and is dropped; the
// c-note: switch becomes a match. __builtin_strncmp is an extern
// c-note: "C" declaration; the __builtin_free call is dropped
// c-note: (TI-20: free is unusable for ptr void and dropping it has
// c-note: no observable effect here). globerr is a defined var
// c-note: global (TI-43: extern data cannot be declared). yyn,
// c-note: yyresult and yyval are zero-initialised (uninitialised
// c-note: in C). Storing through (char **)&yyval_pun is kept with
// c-note: an explicit punned pointer inside unsafe. The ternary
// c-note: with both arms 0 is kept as a sequenced if.
extern "C" {
    fn __builtin_strncmp(s1: ptr const c_char, s2: ptr const c_char, n: usize) -> c_int;
    fn ftpglob(s: ptr c_char) -> ptr ptr c_char;
}
var globerr: ptr c_char = null;
const yypgoto: [4]i32 = [-82, -82, -82, -82];
const yydefgoto: [4]i32 = [0, 1, 36, 37];
const yytable: [4]i32 = [43, 129, 88, 89];
const yycheck: [4]i32 = [8, 82, 4, 5];
fn yyparse(yyvsp: ptr ptr c_char, var yyvsp1: ptr c_char) -> i32 {
    var yystate: i32 = 0;
    var yyn: i32 = 0;
    var yyresult: i32 = 0;
    var yyval: i32 = 0;
    match yyn {
        72 => {
            var yv0: ptr c_char = null;
            unsafe {
                yv0 = yyvsp[0];
            }
            var yv0c: ptr const c_char = null;
            unsafe {
                yv0c = yv0 as ptr const c_char;
            }
            if (__builtin_strncmp(yv0c, "~", 1) == 0) {
                var fg: ptr ptr c_char = ftpglob(yv0);
                var pp: ptr ptr c_char = null;
                unsafe {
                    pp = (&yyval) as ptr ptr c_char;
                    *pp = *fg;
                }
                var ge: ptr c_char = null;
                unsafe {
                    ge = globerr;
                }
                if (ge != null) {
                    yyval = 0;
                }
            }
        }
        default => { }
    }
    unsafe {
        yyvsp1 = yyvsp1 + 1;
        *yyvsp1 = yyval as c_char;
    }
    var sp1: c_char = 0;
    unsafe {
        sp1 = *yyvsp1;
    }
    var yyi: i32 = yypgoto[0] + (sp1 as i32);
    var chk: i32 = yycheck[yyi as usize];
    var eqb: bool = chk == (sp1 as i32);
    var t: i32 = 0;
    if (eqb) {
        t = 0;
    } else {
        t = 0;
    }
    yystate = t;
    return yyresult;
}
