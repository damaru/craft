// mode: run
// exit: 1
// q: Q84
// Function-value / raw-pointer / integer / function-pointer casts inside `unsafe`.
fn foo(x: i32) -> i32 { return x + 1; }

fn main() -> i32 {
    unsafe {
        var vp: ptr void = foo as ptr void;
        var fp: (i32) -> i32 = vp as (i32) -> i32;
        var ip: usize = foo as usize;
        var fp2: (i32) -> i32 = ip as (i32) -> i32;
        var fp3: (i64) -> i64 = foo as (i64) -> i64;
        if fp3 == null { return 1; }
        return fp(1) + fp2(2) - 5;
    }
}
