unsafe fn puts(s: ptr u8) -> i32;
fn f() { unsafe { puts(0); } }
