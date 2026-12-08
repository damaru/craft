// xfail: ported prototype case; parser gap recorded for the M1c fix batch
pragma(dynamic);

pragma(packed) pragma(align(8))
pub struct Packed { pub a: u8, b: u32 }

const N: u32 = 4;
pub const M = 5;
var counter: u32;
pub var limit: i64 = 10;

struct Pair(K: type, V: type) { key: K, value: V }
struct Slot(a: lifetime + b, const N: usize) { x: ref(a, u8) }
enum Color { Red, Green, Blue, }
pub enum Shape(T: type) { Dot, Circle(T), Rect(T, T) }
union Bits { i: u32, f: f32 }
pub type Index = u64;
type Wrap(T: type) = ref(T);

fn plain() { }
pub fn add(a: i32, b: i32) -> i32 { return a + b; }
pub unsafe fn raw(p: ptr u8) -> void { }
unsafe fn read(fd: i32, buf: ptr u8, n: u64) -> i64;
unsafe fn open(path: ptr u8, flags: i32, ...) -> i32;
fn ident(T: type, x: T) -> T { return x; }
fn many(const N: usize, var x: i32, y) -> i32 { return x; }
fn lt(a: lifetime, x: ref(a, u8)) -> ref(a, u8) { return x; }
fn bound(T: type) -> T where Eq(T), U: Copy requires(true) ensures((r) => { return true; }) by proof(p1) { }

fn Pair.swap(self: ref(i32)) -> i32 { return 1; }
pub fn List(T: type).push(self: mut(List(T)), x: T) where Copy(T) { }
pub unsafe fn Pair.hack(self: ref(i32)) { }

extern "C" {
    fn puts(s: ptr u8) -> i32;
    unsafe fn getenv(s: ptr u8) -> ptr u8;
    type FILE;
}
pub extern "C" fn sc_entry(x: i32) -> i32 { return x; }

fn @mk(n: u32) -> u32 { return n; }
pub fn @pk(n: u32) -> u32 { return n; }
pub requirement Hash(T: type) where Eq(T) {
    fn hash(x: ref(T)) -> u64;
    law stable(x: ref(T)) -> hash(x) == hash(x);
}
satisfy Hash(u32) { const hash = hash_u32; }
unsafe satisfy Send(Buf) { }
satisfy(K: type) Index(Map(K), K) where Hash(K) {
    law total by test(all());
    requires by assume("caller checks");
    ensures by check(c1);
}

law sorted(x: u32) -> x >= 0 by proof;
pub law bounded(x: u8) -> x <= 255 by test(0..256);
law within(x: u8) -> x < 200 by test(0..=199);
law sampled(x: u8) -> true by test(sample(100));
law assumed(x: u8) -> true by assume("trusted");
law checked(x: u8) -> true by check(chk);
law old_style over u8 in 0..10 { x < 11 }

test "adds" { const x: u32 = 1; }
