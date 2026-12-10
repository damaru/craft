// dump: hir
// q: Q35 Q104
fn u8l(a: u8, n: u32) -> u8 { return a << n; }
fn u8r(a: u8, n: u32) -> u8 { return a >> n; }
fn i64l(a: i64, n: u8) -> i64 { return a << n; }
fn i64r(a: i64, n: u8) -> i64 { return a >> n; }
fn edge(a: u8) -> u8 { return a << 7; }
