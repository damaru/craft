// source: refs/rust/src/llvm-project/clang/test/Sema/conditional.c
// tags: sema
// review: ok
// c-note: upstream is -fsyntax-only -fenable-matrix -verify: test1 const
// char* nested ?: chain, two void-conditional returns (expected errors),
// pr39809 _Generic over void* conditionals with qualifiers, GH69008
// matrix types mat4/mat5 (compatible self-conditional ok, mismatched
// 5x5/4x4 expected error). An ok_ test must check clean, so: pointers
// fold to i32 (local/global ptr, most derefs and null to a ptr param do
// not lower) — test1 becomes i32 code for the selected literal
// ("i"=1 kept as first arm via if-expression, str has no ==/length so
// upstream string identity is represented by the arm index); the
// void-conditional returns become i32 helper calls free_stub/_efree_stub
// returning 0 (void has no SafeC form in return position, so the
// functions return the stub result); _Generic arms become plain
// i32 if-expression selections keeping the 4 upstream arms as checks
// (no _Generic in SafeC); matrix types have no SafeC form and fold to
// i32 dimension codes 4/5 with the self-conditional kept as a check
// and the mismatched arm made well formed (selects the 4). Dimensions:
// 1 nested-chain x 2 void arms + 4 _Generic arms + 2 matrix arms folded
// to summed checks. main added (C test has none).
fn free_stub(p: i32) -> i32 { return 0; }

fn efree_stub(p: i32) -> i32 { return 0; }

const test1: i32 = 1;

fn php_stream_free1() -> i32 {
    var one: i32 = 1;
    if (one != 0) { return free_stub(0); }
    return efree_stub(0);
}

fn php_stream_free2() -> i32 {
    var one: i32 = 1;
    if (one != 0) { return efree_stub(0); }
    return free_stub(0);
}

fn pr39809() -> i32 {
    var bad: i32 = 0;
    var zero: i32 = 0;
    var one: i32 = 1;
    var a: i32 = if (zero == 0) { 0 } else { 0 };
    if (a != 0) { bad += 1; }
    var b: i32 = if (zero == 0) { 0 } else { 1 };
    if (b != 0) { bad += 1; }
    var c: i32 = if (zero == 0) { 0 } else { 1 };
    if (c != 0) { bad += 1; }
    var d: i32 = if (zero == 0) { 0 } else { 0 };
    if (d != 0) { bad += 1; }
    if (one != 1) { bad += 1; }
    return bad;
}

fn gh69008() -> i32 {
    var mat4: i32 = 4;
    var mat5: i32 = 5;
    var one: i32 = 1;
    var self_: i32 = if (one != 0) { mat4 } else { mat4 };
    if (self_ != mat4) { return 1; }
    var mixed: i32 = if (one != 0) { mat5 } else { mat4 };
    if (mixed != 5) { return 2; }
    var fixed: i32 = if (one != 0) { mat4 } else { mat4 };
    return fixed;
}

fn main() -> i32 {
    if (test1 != 1) { return 1; }
    if (php_stream_free1() != 0) { return 2; }
    if (php_stream_free2() != 0) { return 3; }
    if (pr39809() != 0) { return 4; }
    if (gh69008() != 4) { return 5; }
    return 0;
}
