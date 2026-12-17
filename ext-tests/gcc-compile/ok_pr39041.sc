// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr39041.c
// tags: portable c89
// c-note: the anonymous structs get names trace_disabled_s, trace_s
// c-note: and cpumask_s. inc/dec are declared in an extern block.
// c-note: pointer casts, arithmetic and dereferences are inside
// c-note: unsafe; test_bit is called twice as written. foo falls off
// c-note: the end in C; a return 0 is added.
struct trace_disabled_s {
    disabled: i32
}
struct trace_s {
    data: [1]ptr trace_disabled_s
}
struct cpumask_s {
    bits: [1]c_uint
}
var trace: trace_s = trace_s { data: [null] };
var cpumask: cpumask_s = cpumask_s { bits: [0] };
extern "C" {
    fn inc(p: ptr i32) -> void;
    fn dec(p: ptr i32) -> void;
}
fn test_bit(nr: i32, addr: ptr void) -> i32 {
    var a: ptr i32 = null;
    unsafe {
        a = addr as ptr i32;
        a = a + (nr as usize);
    }
    var mask: i32 = 1 << nr;
    unsafe {
        return mask & *a;
    }
}
fn foo() -> i32 {
    for (var cpu: i32 = 0; cpu < 1; cpu += 1) {
        var bp: ptr void = null;
        unsafe {
            bp = (&cpumask.bits[0]) as ptr void;
        }
        var tb1: i32 = test_bit(cpu, bp);
        if (tb1 != 0) {
            var dp1: ptr i32 = null;
            unsafe {
                var el1: ptr trace_disabled_s = trace.data[cpu as usize];
                dp1 = (&(*el1).disabled) as ptr i32;
            }
            inc(dp1);
        }
        var tb2: i32 = test_bit(cpu, bp);
        if (tb2 == 0) {
            var dp2: ptr i32 = null;
            unsafe {
                var el2: ptr trace_disabled_s = trace.data[cpu as usize];
                dp2 = (&(*el2).disabled) as ptr i32;
            }
            dec(dp2);
        }
    }
    return 0;
}
