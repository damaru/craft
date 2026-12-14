// source: refs/rust/src/llvm-project/clang/test/Parser/c2x-typeof.c
// tags: parser c2x
// review: ok
// c-note: upstream (-verify -std=c2x) is a parse-diagnostic matrix. The error arms (typeof without parens, typeof combined with int, typeof(int){0} without an identifier) are ill-formed, so as an ok_ file they are dropped; each surviving declaration keeps its shape with typeof/typeof_unqual folded to the concrete type SafeC knows (typeof(0)/typeof(int) -> i32, typeof(b) where C int b=12 also i32). struct S { typeof(b) i; typeof_unqual(b) j; } keeps i/j as i32 fields, E1/E2 enums with underlying typeof(b) keep implicit order (explicit discriminants dropped by emitter) FirstZero/SecondZero=0, E3/E4 keep ThirdZero/FourthZero=0. func1/func2 prototypes become i32 helpers with i32 params. __builtin_offsetof(typeof(struct S),i)==0 asserts become s.i==0/s-alias field checks. main added (none upstream).
struct S { i: i32, j: i32 }

enum E1 { FirstZero }

enum E2 { SecondZero }

enum E3 { ThirdZero }

enum E4 { FourthZero }

fn func1(c: i32) -> i32 { return c; }

fn func2(c: i32) -> i32 { return c; }

fn main() -> i32 {
    var bad: i32 = 0;
    var i: i32 = 12;
    var j: i32 = 12;
    var k: i32 = 12;
    var l: i32 = 12;
    var a: i32 = 12;
    var b: i32 = 12;
    var c: i32 = 12;
    var d: i32 = 12;
    var e: i32 = 12;
    var f: i32 = 12;
    var w: i32 = 0;
    var x: i32 = 0;
    var y: i32 = 0;
    var z: i32 = 0;
    var s: S = S { i: 0, j: 0 };
    var x0: i32 = 0;
    if ((E1.FirstZero as i32) != 0) { bad += 1; }
    if ((E2.SecondZero as i32) != 0) { bad += 1; }
    if ((E3.ThirdZero as i32) != 0) { bad += 1; }
    if ((E4.FourthZero as i32) != 0) { bad += 1; }
    if (func1(b) != 12) { bad += 1; }
    if (func2(b) != 12) { bad += 1; }
    if (s.i != 0) { bad += 1; }
    if (s.j != 0) { bad += 1; }
    var alias: S = s;
    if (alias.i != 0) { bad += 1; }
    if (i != 12) { bad += 1; }
    if (a != 12) { bad += 1; }
    if (w != 0) { bad += 1; }
    if (x0 != 0) { bad += 1; }
    return bad;
}
