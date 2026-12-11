// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ext-2.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile -std=gnu99 -Wformat; the scanf counterpart of
// c-note: ext-1: BSD %q lengths, %L on integers, and the glibc ' and I
// c-note: flags on scanf formats. SafeC has no format checking, so the
// c-note: warned-about forms type-check as written. #include
// c-note: "format.h" resolved by hand: quad_t/u_quad_t become
// c-note: c_longlong/c_ulonglong, wchar_t is c_int.
extern "C" {
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(qp: ptr c_longlong, uqp: ptr c_ulonglong, qn: ptr c_longlong, llp: ptr c_longlong, ullp: ptr c_ulonglong, fp: ptr f32, s: ptr c_char, pp: ptr (ptr void), ls: ptr c_int, ip: ptr i32, up: ptr c_uint) -> void {
    var r0: c_int = scanf("%qd%qi%qo%qu%qx%qX%qn", qp, qp, uqp, uqp, uqp, uqp, qn);
    var r1: c_int = scanf("%qf", fp);
    var r2: c_int = scanf("%qF", fp);
    var r3: c_int = scanf("%qe", fp);
    var r4: c_int = scanf("%qE", fp);
    var r5: c_int = scanf("%qg", fp);
    var r6: c_int = scanf("%qG", fp);
    var r7: c_int = scanf("%qa", fp);
    var r8: c_int = scanf("%qA", fp);
    var r9: c_int = scanf("%qs", s);
    var r10: c_int = scanf("%q[abc]", s);
    var r11: c_int = scanf("%qc", s);
    var r12: c_int = scanf("%qp", pp);
    var r13: c_int = scanf("%qC", ls);
    var r14: c_int = scanf("%qS", ls);
    var r15: c_int = scanf("%Ld%Li%Lo%Lu%Lx%LX", llp, llp, ullp, ullp, ullp, ullp);
    var r16: c_int = scanf("%'d%'i%'u%'a%'A%'e%'E%'f%'F%'g%'G", ip, ip, up, fp, fp, fp, fp, fp, fp, fp, fp);
    var r17: c_int = scanf("%'o", up);
    var r18: c_int = scanf("%'x", up);
    var r19: c_int = scanf("%'X", up);
    var r20: c_int = scanf("%'n", ip);
    var r21: c_int = scanf("%'s", s);
    var r22: c_int = scanf("%'[abc]", s);
    var r23: c_int = scanf("%'c", s);
    var r24: c_int = scanf("%'p", pp);
    var r25: c_int = scanf("%'C", ls);
    var r26: c_int = scanf("%'S", ls);
    var r27: c_int = scanf("%Id%Ii%Iu", ip, ip, up);
    var r28: c_int = scanf("%Ia", fp);
    var r29: c_int = scanf("%IA", fp);
    var r30: c_int = scanf("%Ie", fp);
    var r31: c_int = scanf("%IE", fp);
    var r32: c_int = scanf("%If", fp);
    var r33: c_int = scanf("%IF", fp);
    var r34: c_int = scanf("%Ig", fp);
    var r35: c_int = scanf("%IG", fp);
    var r36: c_int = scanf("%Io", up);
    var r37: c_int = scanf("%Ix", up);
    var r38: c_int = scanf("%IX", up);
    var r39: c_int = scanf("%In", ip);
    var r40: c_int = scanf("%Is", s);
    var r41: c_int = scanf("%I[abc]", s);
    var r42: c_int = scanf("%Ic", s);
    var r43: c_int = scanf("%Ip", pp);
    var r44: c_int = scanf("%IC", ls);
    var r45: c_int = scanf("%IS", ls);
    return;
}
fn main() -> i32 {
    return 0;
}
