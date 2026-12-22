// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr71083.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __extension__ typedef of uint32_t becomes c_uint
// c-note: directly; the bit-fields (2/6/24 bits) are plain c_uint
// c-note: fields (only zero copies move through base, layout is
// c-note: not observed) and __attribute__((packed)) is dropped;
// c-note: the global arrays test/test1 are renamed test_arr/
// c-note: test1_arr (test is reserved); noinline dropped.
extern "C" {
    fn abort() -> void;
}
struct lock_chain { irq_context: c_uint, depth: c_uint, base: c_uint }
struct lock_chain1 { x: c_char, base: c_ushort }
var test_arr: [101]lock_chain = [lock_chain { irq_context: 0, depth: 0, base: 0 }, ..];
var test1_arr: [101]lock_chain1 = [lock_chain1 { x: 0, base: 0 }, ..];
fn foo(chain: ptr lock_chain) -> ptr lock_chain {
    unsafe {
        var i1: i32 = 0;
        while (i1 < 100) {
            var dst: ptr lock_chain = chain + (((i1 + 1) as isize));
            var src: ptr lock_chain = chain + ((i1 as isize));
            (*dst).base = (*src).base;
            i1 += 1;
        }
        return chain;
    }
}
fn bar(chain: ptr lock_chain1) -> ptr lock_chain1 {
    unsafe {
        var i1: i32 = 0;
        while (i1 < 100) {
            var dst: ptr lock_chain1 = chain + (((i1 + 1) as isize));
            var src: ptr lock_chain1 = chain + ((i1 as isize));
            (*dst).base = (*src).base;
            i1 += 1;
        }
        return chain;
    }
}
fn main() -> i32 {
    unsafe {
        foo((&test_arr[0]) as ptr lock_chain);
        bar((&test1_arr[0]) as ptr lock_chain1);
        return 0;
    }
}
