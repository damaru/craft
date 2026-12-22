// source: refs/c-testsuite/tests/single-exec/00132.c
// tags: portable c99 needs-libc needs-cpp
// review: ok
// run: Hello world
// run: Count = -5
// run: Count = -4
// run: Count = -3
// run: Count = -2
// run: Count = -1
// run: Count = 0
// run: Count = 1
// run: Count = 2
// run: Count = 3
// run: Count = 4
// run: Count = 5
// run: String 'hello', 'there' is 'hello', 'there'
// run: Character 'A' is 'A'
// run: Character 'a' is 'a'
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var r1: c_int = printf("Hello world\n");
    for (var count: i32 = -5; count <= 5; count += 1) {
        var r: c_int = printf("Count = %d\n", count);
    }
    var r3: c_int = printf("String 'hello', 'there' is '%s', '%s'\n", "hello", "there");
    var r4: c_int = printf("Character 'A' is '%c'\n", 65);
    var r5: c_int = printf("Character 'a' is '%c'\n", 'a' as i32);
    return 0;
} }