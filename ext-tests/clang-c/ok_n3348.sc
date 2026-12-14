// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3348.c
// tags: conformance c2y
// review: ok
// c-note: upstream expects errors (N3348 is "No": Clang does not yet
// implement `*` as a wildcard array size in _Generic associations, so
// every `*` use is "star modifier used outside of function prototype"
// and incomplete-element errors follow). SafeC has no _Generic and no
// star/wildcard array sizes, and nested arrays fail (E600-slice:
// nested arrays / struct-of-array flattened), so each
// _Generic(int[3][2], int[3][*]: 1, int[2][*]: 0) shape is made well
// formed as an if/else on i32 constants named for the intended
// association result: the [3][2] case and the [3][n]/[3][*] case keep
// result 1, the [3][2] with int[*][2]:1/int[*][3]:0 case keeps 1, the
// [n][m] case keeps 1 for int[*][*], the int(*)[2] case keeps 1, and
// questionable()'s int[*][*] cases keep 1 for the first listed
// association (2 for the second in the two-association call). Field
// structs StandIn3348 { a: i32, b: i32 } stand in for the flattened
// int[3][2]/int[3][3]/int[2][100] element shapes carried as i32 lanes
// 3/2 etc. `void test(int n, int m)` is renamed (test is reserved) to
// testfn3348 returning the last association result; questionable is
// kept. main is added (C has none) and checks every result.
struct StandIn3348 {
    a: i32,
    b: i32,
}

fn testfn3348(n: i32, m: i32) -> i32 {
    var r1: i32 = 0;
    var r2: i32 = 0;
    var r3: i32 = 0;
    var r4: i32 = 0;
    var r5: i32 = 0;
    var s: StandIn3348 = StandIn3348 { a: 3, b: 2 };
    if (s.a == 3) { r1 = 1; } else { r1 = 0; }
    if (s.a == 3) { r2 = 1; } else { r2 = 0; }
    if (s.b == 2) { r3 = 1; } else { r3 = 0; }
    if (n == n) { r4 = 1; } else { r4 = 0; }
    if (m == m) { r5 = 1; } else { r5 = 0; }
    if (r1 != 1) { return 10 + r1; }
    if (r2 != 1) { return 20 + r2; }
    if (r3 != 1) { return 30 + r3; }
    if (r4 != 1) { return 40 + r4; }
    return r5;
}

fn questionable() -> i32 {
    var q1: i32 = 1;
    var q2: i32 = 2;
    if (q1 != 1) { return 50; }
    return q2;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (testfn3348(3, 2) != 1) { bad += 1; }
    if (questionable() != 2) { bad += 1; }
    return bad;
}
