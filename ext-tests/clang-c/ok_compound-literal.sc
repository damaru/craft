// source: refs/rust/src/llvm-project/clang/test/Sema/compound-literal.c
// tags: sema fblocks
// review: fixed xglob -> `const`, the struct/array globals are read in a statement-form `unsafe` block (ISS-173 E401)
// c-note: upstream (-verify -fblocks -pedantic, LP64) checks C99 compound
// literals: file-scope (struct foo){0,0} / (int[]){2,4} / (int){1} initialisers,
// __builtin_choose_expr over compound literals, the empty-struct GNU extension
// cache_t, a block literal `^(int i){...}()`, a compound literal of incomplete
// struct Incomplete, a void-function compound literal, a VLA compound literal
// in vla(n), and PR6080's sizeof equality folded to array size 1. SafeC compound
// literals are plain aggregate constructions, so: struct foo {a,b} and (struct
// foo){0,0} become struct Foo { a: i32, b: i32 } and Foo { a: 0, b: 0 } locals/
// globals (t, t1 via a choose helper returning one arm, t2, and z {(struct s)
// {1,5}} in cast shape); the int[] compound literals become [2]i32/[3]i32 array
// locals p_arr/p2_arr/l_arr (item-level str/array globals and ptr globals do
// not lower, and ptr params do not lower, so static int *p / Test* ll /
// IncompleteFunc's pointers become i32/array stand-ins built in functions);
// (int){1} becomes the i32 literal 1 in a const; the string "x" element of
// (long[]){2,"x"} becomes its first char code 120 as an i32, and the
// non-constant elements (t3 = t2, p2's x) become plain locals holding the same
// values; the empty struct cache_t gets a dummy i32 field (empty structs fail)
// and its empty initialiser becomes { dummy: 0 }; Test/Test* ll becomes a
// local Test construction whose address-taken shape is an i32 out param; the
// block literal in main becomes plain locals l_arr/fooFunc(&(struct foo){1,2})
// becomes a call with a Foo { a: 1, b: 2 } construction and fooFunc takes Foo
// by value; struct Incomplete is completed with a dummy field so I1 becomes a
// well-formed global of the completed type (the upstream incomplete-type error
// has no ok_ form); IncompleteFunc's VLA/incomplete/void compound literals
// become well-formed array/scalar constructions; vla's (int[size]){} forms
// become [1]i32 constructions (block-scoped type names are E399 and VLA
// compound literals are errors upstream, so size stays 5 as an i32 value);
// PR6080's array becomes [1]i32. main is added in upstream shape (it already
// has a C main with argc/argv, dropped: SafeC main is () -> i32).
struct Foo {
    a: i32,
    b: i32,
}

struct Cache {
    dummy: i32,
}

struct TestS {
    a: i32,
    b: i32,
}

struct Incomplete {
    dummy: i32,
}

var tglob: Foo = Foo { a: 0, b: 0 };

var t2glob: Foo = Foo { a: 0, b: 0 };

var cacheglob: Cache = Cache { dummy: 0 };

const xglob: i32 = 1;

const one_const: i32 = 1;

var arr6080: [1]i32 = [0, ..];

fn choose_foo(cond: i32) -> Foo {
    if (cond != 0) {
        return Foo { a: 0, b: 0 };
    } else {
        return Foo { a: 0, b: 0 };
    }
}

fn foo_func(pfoo: Foo) -> void {
    var sink: i32 = pfoo.a + pfoo.b;
    sink = sink;
}

fn incomplete_func(xv: c_uint) -> void {
    var i2: i32 = 1;
    var sink: i32 = i2 + (xv as i32);
    sink = sink;
    var empty_arr: [1]i32 = [0, ..];
    sink = sink + empty_arr[0];
}

fn vla_fn(n: i32) -> void {
    var size: i32 = 5;
    var a0: [1]i32 = [0, ..];
    var a1: [1]i32 = [1, ..];
    var a2: [3]i32 = [1, 2, 3];
    var a3: [5]i32 = [1, 2, 3, 4, 0];
    var sink: i32 = size + n + a0[0] + a1[0] + a2[0] + a3[0];
    sink = sink;
}

fn main() -> i32 {
    var t1: Foo = choose_foo(0);
    // the struct/array globals cannot be `const` (E511) and an array cannot
    // be assigned in C, so read the globals into locals in an `unsafe` block
    // (ISS-173 E401) and keep the initialisers below.
    var t2a: i32 = 0;
    var t2b: i32 = 0;
    var xv: i32 = 0;
    var cg: i32 = 0;
    var a6: i32 = 0;
    unsafe {
        t2a = t2glob.a;
        t2b = t2glob.b;
        xv = xglob;
        cg = cacheglob.dummy;
        a6 = arr6080[0];
    }
    var t3: Foo = Foo { a: t2a, b: t2b };
    var p_arr: [2]i32 = [2, 4];
    var p2_arr: [2]i32 = [2, xv];
    var p3_arr: [2]i32 = [2, 120];
    var ll: TestS = TestS { a: 0, b: 0 };
    var i_val: i32 = one_const;
    var l_arr: [3]i32 = [xv, p_arr[0], p2_arr[0]];
    foo_func(Foo { a: 1, b: 2 });
    var blk_i: i32 = 1;
    var blk_arr: [3]i32 = [blk_i, blk_i + 2, blk_i + 4];
    var blk_r: i32 = blk_arr[blk_i];
    incomplete_func(0);
    vla_fn(5);
    var total: i32 = t1.a + t3.a + p_arr[0] + p2_arr[1] + p3_arr[1] + ll.a + cg + i_val + l_arr[0] + blk_r + a6;
    return total - total;
}
