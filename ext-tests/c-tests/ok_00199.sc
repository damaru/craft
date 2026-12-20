// source: refs/c-testsuite/tests/single-exec/00199.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: In fred()
// run: At end
// run: In joe()
// run: c = 1234
// run: done
// run: In henry()
// run: b = 1234
// run: done
// c-note: the three functions keep C's goto/label structure, including
// henry's jump into the block past the declaration of b; SafeC labels are
// plain identifiers at statement position
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn fred() -> void { unsafe {
    var r1: c_int = printf("In fred()\n");
    goto done;
    var r2: c_int = printf("In middle\n");
done:
    var r3: c_int = printf("At end\n");
} }
fn joe() -> void { unsafe {
    var b: i32 = 5678;
    var r4: c_int = printf("In joe()\n");
    {
        var c: i32 = 1234;
        var r5: c_int = printf("c = %d\n", c);
        goto outer;
        var r6: c_int = printf("uh-oh\n");
    }
outer:
    var r7: c_int = printf("done\n");
} }
fn henry() -> void { unsafe {
    var a: i32 = 0;
    var r8: c_int = printf("In henry()\n");
    goto inner;
    {
        var b: i32 = 0;
inner:
        b = 1234;
        var r9: c_int = printf("b = %d\n", b);
    }
    var r10: c_int = printf("done\n");
} }
fn main() -> i32 {
    fred();
    joe();
    henry();
    return 0;
}