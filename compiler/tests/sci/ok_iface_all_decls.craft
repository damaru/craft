// dump: sci
// Every declaration kind an M2c interface records: a public const and var,
// a struct with public fields, an enum with an underlying type, free and
// generic functions, a method, a foreign body-less function, and two
// private top-level items that the interface lists as hidden exports.

pub const ANSWER: i32 = 42;
pub var counter: u64 = 0;

pub struct Point { pub x: i32, pub y: i32 }

pub enum Mode: u8 { Idle = 0, Run = 1, Sleep = 3 }

pub fn add(a: i32, b: i32) -> i32 { return a + b; }

pub fn ident(T: type, x: T) -> T { return x; }

pub fn many(const N: usize, var x: i32, y: i32) -> i32 { return x; }

pub fn Point.origin() -> Point { return Point { x: 0, y: 0 }; }

pub unsafe fn raw(p: ptr u8) -> void { }

struct Secret { key: u32 }

unsafe fn external(s: ptr u8) -> i32;
