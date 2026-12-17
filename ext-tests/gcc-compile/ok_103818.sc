// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/103818.c
// tags: portable c89
// c-note: C octal indexes 053 and 024 are spelled as decimal 43 and 20
// c-note: (SafeC reads leading-zero integers as decimal). The huge LL
// c-note: indexes are held in c_longlong locals, then cast to usize inside
// c-note: unsafe, avoiding E313 on the literals. The second expression is
// c-note: sequenced through temps with C precedence made explicit:
// c-note: ((A+B) & (C*D+E)) ^ ((F+G+(H%I)+J+K) & L).
struct A { b: [1]i32 }
fn foo(d: ptr A) -> void {
    var idx_neg: c_longlong = -144115188075855873;
    var idx_pos: c_longlong = 144678138029277184;
    var neg3: c_longlong = -3;
    var neg9: c_longlong = -9;
    var a1: i32 = 0;
    var b1: i32 = 0;
    var c1: i32 = 0;
    var d1: i32 = 0;
    var e1: i32 = 0;
    var f1: i32 = 0;
    var g1: i32 = 0;
    var h1: i32 = 0;
    var i1: i32 = 0;
    var j1: i32 = 0;
    var k1: i32 = 0;
    var l1: i32 = 0;
    unsafe {
        (*d).b[0 as usize] = (*d).b[idx_neg as usize] + (*d).b[11 as usize] * (*d).b[2 as usize] + (*d).b[0 as usize] % (*d).b[1025 as usize] + (*d).b[5 as usize];
        a1 = (*d).b[idx_pos as usize];
        b1 = (*d).b[0 as usize];
        c1 = (*d).b[neg3 as usize];
        d1 = (*d).b[43 as usize];
        e1 = (*d).b[7 as usize];
        f1 = (*d).b[neg9 as usize];
        g1 = (*d).b[14 as usize];
        h1 = (*d).b[9 as usize];
        i1 = (*d).b[49 as usize];
        j1 = (*d).b[20 as usize];
        k1 = (*d).b[82 as usize];
        l1 = (*d).b[4096 as usize];
        (*d).b[0 as usize] = ((a1 + b1) & (c1 * d1 + e1)) ^ ((f1 + g1 + (h1 % i1) + j1 + k1) & l1);
    }
}
