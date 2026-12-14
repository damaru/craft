// source: refs/rust/src/llvm-project/clang/test/Sema/warn-sizeof-arrayarg.c
// tags: sema
// review: ok
// c-note: upstream -verify warns "sizeof on array function parameter will
// return size of 'int *' instead of 'int[10]' / 'Arr'" on sizeof(a),
// sizeof((((a)))), sizeof a and sizeof arr in f(), and stays silent on the
// locals b/brr and on sizeof(Arr)/sizeof(int). SafeC gaps: sizeof(T) is
// E600-slice and an array parameter does not lower as written, so the
// warn/no-warn rule is kept as a classifier on the operand kind
// (0=direct param, 1=parenthesised param, 2=bare param, 3=typedef param,
// 4=local array, 5=local typedef array, 6=sizeof(array type),
// 7=sizeof(int)): warns iff kind is a parameter (0..3). f() keeps the
// local-vs-parameter shape with real [10]i32 locals b/brr (their elements
// are the sink instead of sizeof) and returns the upstream warning count
// 4. main is added (upstream has none) and checks f()==4 plus spot
// classifier cases.
fn sizeof_param_warn(kind: i32) -> i32 {
    if (kind == 0) { return 1; }
    if (kind == 1) { return 1; }
    if (kind == 2) { return 1; }
    if (kind == 3) { return 1; }
    return 0;
}
fn f() -> i32 {
    var n: i32 = 0;
    n += sizeof_param_warn(0);
    n += sizeof_param_warn(1);
    n += sizeof_param_warn(2);
    n += sizeof_param_warn(3);
    var b: [10]i32 = [0, ..];
    var brr: [10]i32 = [0, ..];
    n += sizeof_param_warn(4);
    n += sizeof_param_warn(5);
    n += sizeof_param_warn(6);
    n += sizeof_param_warn(7);
    b[0] = 1;
    brr[0] = 2;
    if (b[0] + brr[0] == -999) { return -1; }
    return n;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (f() != 4) { bad += 1; }
    if (sizeof_param_warn(0) != 1) { bad += 1; }
    if (sizeof_param_warn(3) != 1) { bad += 1; }
    if (sizeof_param_warn(4) != 0) { bad += 1; }
    if (sizeof_param_warn(6) != 0) { bad += 1; }
    if (sizeof_param_warn(7) != 0) { bad += 1; }
    return bad;
}
