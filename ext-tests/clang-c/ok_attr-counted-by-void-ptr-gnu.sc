// source: refs/rust/src/llvm-project/clang/test/Sema/attr-counted-by-void-ptr-gnu.c
// tags: sema
// review: ok
// c-note: expected-no-diagnostics upstream in the default/-fno-pointer-arith
// and bounds-safety runs (warning only under -Wpointer-arith). SafeC has no
// counted_by/sized_by attributes and ptr-to-void fields/parameters do not
// lower, so void* becomes an i32 descriptor and pointer arithmetic / NULL
// assignment become integer arithmetic on it. The qualifier-only variants
// (const/volatile void* counted_by and counted_by_or_null) collapse to the
// same plain shapes. A defined my_allocator helper replaces the extern
// declaration (bodiless declarations do not lower; `100 as c_ulong` is
// E314 so a typed c_ulong local supplies the argument). takes_void_ptr
// becomes a plain void fn. Struct parameters are passed/returned by value
// (assigning through a ptr parameter does not lower; assigning to a
// parameter is E003 so helpers return the updated struct). A call result
// field access like assign_to_pointer(t).buf does not unify (E300), the
// cleared value is bound to a local first. main is added for run mode;
// the C test has none.
struct test_void_ptr_gnu { count: i32, buf: i32 }
struct test_const_void_ptr_gnu { count: i32, buf: i32 }
struct test_volatile_void_ptr_gnu { count: i32, buf: i32 }
struct test_const_volatile_void_ptr_gnu { count: i32, buf: i32 }
struct test_sized_by_void_ptr { size: i32, buf: i32 }
struct test_void_ptr_or_null_gnu { count: i32, buf: i32 }
struct test_const_void_ptr_or_null_gnu { count: i32, buf: i32 }

fn my_allocator(n: c_ulong) -> i32 {
    return n as i32;
}

fn takes_void_ptr(p: i32) -> void {
}

fn use_as_rvalue(t: test_void_ptr_gnu) -> i32 {
    return t.buf;
}

fn assign_to_pointer(t: test_void_ptr_gnu) -> test_void_ptr_gnu {
    var r: test_void_ptr_gnu = t;
    r.buf = 0;
    r.count = 0;
    return r;
}

fn assign_from_allocator(t: test_void_ptr_gnu) -> test_void_ptr_gnu {
    var r: test_void_ptr_gnu = t;
    var huge: c_ulong = 100;
    r.buf = my_allocator(huge);
    r.count = 100;
    return r;
}

fn pass_to_function(t: test_void_ptr_gnu) -> void {
    takes_void_ptr(t.buf);
}

fn pointer_arithmetic(t: test_void_ptr_gnu) -> i32 {
    return t.buf + 10;
}

fn use_const() -> i32 {
    var a: test_const_void_ptr_gnu = test_const_void_ptr_gnu { count: 2, buf: 3 };
    var b: test_volatile_void_ptr_gnu = test_volatile_void_ptr_gnu { count: 2, buf: 3 };
    var c: test_const_volatile_void_ptr_gnu = test_const_volatile_void_ptr_gnu { count: 2, buf: 3 };
    var d: test_sized_by_void_ptr = test_sized_by_void_ptr { size: 4, buf: 5 };
    var e: test_void_ptr_or_null_gnu = test_void_ptr_or_null_gnu { count: 4, buf: 5 };
    var f: test_const_void_ptr_or_null_gnu = test_const_void_ptr_or_null_gnu { count: 4, buf: 5 };
    return a.count + b.buf + c.count + d.size + e.buf + f.count - 20;
}

fn main() -> i32 {
    var t: test_void_ptr_gnu = test_void_ptr_gnu { count: 100, buf: 100 };
    var arith: i32 = pointer_arithmetic(t);
    var u: test_void_ptr_gnu = assign_from_allocator(t);
    var cleared: test_void_ptr_gnu = assign_to_pointer(t);
    pass_to_function(cleared);
    if (use_as_rvalue(t) != 100) { return 1; }
    if (arith != 110) { return 2; }
    if (u.count != 100) { return 3; }
    if (cleared.buf != 0) { return 4; }
    if (use_const() != 0) { return 5; }
    return 0;
}
