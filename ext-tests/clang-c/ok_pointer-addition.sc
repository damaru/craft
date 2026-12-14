// source: refs/rust/src/llvm-project/clang/test/Sema/pointer-addition.c
// tags: sema
// review: fixed ISS-173 e increment and read in main wrapped in statement-form unsafe
// c-note: upstream is -verify with expected errors for arithmetic on a
// pointer to incomplete struct S / _Atomic(S*) and expected GNU warnings
// for arithmetic on void* / function pointers / (char*)0+i. SafeC cannot
// keep any of that shape in an ok_ file: ptr parameters and derefs do not
// lower (E600-slice), and assigning to a parameter is E003, so every
// pointer becomes an i32 offset/index and the arithmetic is performed on
// local copies (bb/cc/dd/ee) instead of parameters. The kept shape:
// a(b,c) does b++ twice (+2 in bb), c++/c+=1 (+2) then c--/c-=1 (-2) for
// 0 net in cc, then b=1+b (b becomes 1) — return bb+cc+b = 2+0+1 = 3
// (main checks a(0,0)==3 and adds globals). The function-pointer
// arithmetic block (void (*d)(S*,void*) = a; d+=1/d++/d--/d-=1, 1+d) is
// dropped: a function-pointer variable with arithmetic on it has no
// lowerable SafeC form, so only the net-zero offset dd (0 after +-1)
// is kept inside d(). e++ becomes global e incremented once (atomicity
// dropped, no _Atomic in SafeC) and f=(char*)0+i / f=(char*)0-i /
// (int*)0+i become plain integer offsets 0+i, 0-i, 0+i with i = (intptr_t)b
// as isize->i32. The upstream errors/warnings have no SafeC equivalent
// and are dropped. fn main() -> i32 is added because the C test has none
// (it is -fsyntax-only).
var e: i32 = 0;

fn a(b: i32, c: i32) -> i32 {
    var bb: i32 = b;
    var cc: i32 = c;
    bb += 1;
    bb += 1;
    cc += 1;
    cc += 1;
    cc -= 1;
    cc -= 1;
    bb = 1 + bb;
    return bb + cc;
}

fn d(b: i32, c: i32) -> i32 {
    var dd: i32 = 0;
    dd += 1;
    dd += 1;
    dd -= 1;
    dd -= 1;
    return dd + b + c;
}

fn main() -> i32 {
    var r: i32 = a(0, 0);
    var rd: i32 = d(0, 0);
    unsafe { e += 1; }
    var i: i32 = 0;
    var f: i32 = 0 + i;
    f = 0 - i;
    var g: i32 = 0 + i;
    var eo: i32 = 0;
    unsafe { eo = e; }
    return (r - 3) + rd + (eo - 1) + f + g;
}
