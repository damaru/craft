// source: refs/rust/src/llvm-project/clang/test/Sema/alloc-size.c
// tags: sema
// review: fixed E401 migration: 1 read-only global `fail10` became const; 1 access wrapped in the statement form `unsafe { ... }`; var globals `PR31453`, `func_ptr1`, `func_ptr2`, ... (+2 more) kept mutable
// c-note: The upstream file checks `alloc_size` attribute diagnostics (wrong
// arity, out-of-bounds parameter index, non-integer / non-constant arguments,
// and uses on non-function types). SafeC has no attributes, so every
// alloc_size spelling is dropped and only the declared shapes are kept. `void *`
// and pointer locals do not lower, so every pointer result or parameter is a
// usize. The duplicate `fail12` declarations collapse to one fn. The C name
// `fn` is a SafeC keyword, so the two pointer targets are `fn_` and `fn2`. The
// GH199407 macro's invalid function field is modelled as an integer field and
// its `char gbuf[sizeof(Ty)]` as a fixed [16]i8. main is added for the
// run-mode area.
fn fail1(a: i32) -> usize { return 0; }
fn fail2(a: i32) -> usize { return 0; }
fn fail3(a: i32) -> usize { return 0; }
fn fail4(a: i32) -> usize { return 0; }
fn fail5(a: i32, b: i32) -> usize { return 0; }
fn fail6(a: i32, b: i32) -> usize { return 0; }
fn fail7(a: i32, b: i32) -> usize { return 0; }
fn fail8(a: i32, b: i32) -> usize { return 0; }
fn fail9(a: i32) -> i32 { return 0; }
const fail10: i32 = 0;
fn fail11(a: usize) -> usize { return 0; }
fn fail12(a: i32) -> usize { return 0; }
fn fail13(a: i32) -> usize { return 0; }

type alloc_fn = (i32) -> usize;

fn no_alloc(n: i32) -> usize { return 0; }

var PR31453: alloc_fn = no_alloc;

fn kr() -> usize { return 0; }

var func_ptr1: alloc_fn = no_alloc;
var func_ptr2: alloc_fn = no_alloc;
var ptr_to_func_ptr: alloc_fn = no_alloc;
var ptr_to_func_ptr2: alloc_fn = no_alloc;

type allocator_function_typedef = alloc_fn;
type allocator_function_typedef2 = alloc_fn;
type allocator_function_typedef3 = alloc_fn;
type allocator_function_typedef4 = alloc_fn;

type my_malloc_fn_pointer_type = alloc_fn;
type my_other_malloc_fn_pointer_type = alloc_fn;

fn fn_(i: i32) -> usize { return 0; }
fn fn2(i: i32) -> usize { return 0; }

struct GH199407S { f: usize }
var gbuf: [16]i8 = [0, ..];

fn main() -> i32 {
    var f: my_malloc_fn_pointer_type = fn_;
    var f2: my_other_malloc_fn_pointer_type = fn_;
    var f3: my_malloc_fn_pointer_type = fn2;
    var f4: my_other_malloc_fn_pointer_type = fn2;
    unsafe { return (f(0) + f2(0) + f3(0) + f4(0) + PR31453(0)
          + func_ptr1(0) + func_ptr2(0) + ptr_to_func_ptr(0) + ptr_to_func_ptr2(0)) as i32; }
}
