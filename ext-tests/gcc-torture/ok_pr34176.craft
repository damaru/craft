// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr34176.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __SIZE_TYPE__ spells usize and index_ty spells c_uint;
// c-note: the noinline attributes are dropped. The function-local
// c-note: static count becomes the file-scope var foo_count, read
// c-note: and written inside unsafe with the post-increment
// c-note: sequenced explicitly. The inner block is flattened (its
// c-note: break already targets the outer loop) and while(len2--)
// c-note: is sequenced as check-decrement. Pointer subtraction,
// c-note: which is not defined on ptr, casts both pointers to
// c-note: usize inside unsafe and subtracts.
extern "C" {
    fn abort() -> void;
}
struct mult_index {
    index: c_uint,
    count: c_uint
}
struct mult_index_list {
    item: ptr mult_index,
    nitems: usize,
    nitems_max: usize,
    item2: ptr mult_index,
    nitems2_max: usize
}
var foo_count: i32 = 0;
fn hash_find_entry(result: ptr usize) -> i32 {
    var rp: ptr usize = result;
    unsafe {
        *rp = 2 as usize;
    }
    return 0;
}
fn foo(n: usize) -> ptr mult_index {
    var old: i32 = 0;
    unsafe {
        old = foo_count;
        foo_count = foo_count + 1;
    }
    if (old > 0) {
        abort();
    }
    return null;
}
fn main() -> i32 {
    var nitems: usize = 0 as usize;
    while (true) {
        var list: usize = 0 as usize;
        hash_find_entry((&list) as ptr usize);
        var len2: usize = list;
        var destptr: ptr mult_index = null;
        var dest: ptr mult_index = null;
        var new_max: usize = nitems + len2;
        if (new_max != len2) {
            break;
        }
        dest = foo(new_max);
        destptr = dest;
        while (true) {
            if (len2 == (0 as usize)) {
                break;
            }
            len2 = len2 - (1 as usize);
            unsafe {
                destptr = destptr + 1;
            }
        }
        var diff: usize = 0 as usize;
        unsafe {
            diff = (destptr as usize) - (dest as usize);
        }
        nitems = diff;
    }
    return 0;
}
