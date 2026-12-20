// q: Q109
// Cross-unit generics: a generic struct and its generic methods come from an
// imported unit (`include("mybag.sc")`), and both the imported unit's own
// non-generic helper and the importer instantiate them.  Generic free functions
// with a `where Copy(T)` clause and an `Option(T)` result do the same across
// the unit boundary.  Every instantiation must be emitted with the same
// symbol the call names, so the program links and runs.
// run: a=5/7 b=-3/100 in=6
// run: wrap=41
// run: unwrap=41 default=9
use bag = include("mybag.sc");
use io = cinclude("stdio.h");

fn main() -> i32 {
    var a: bag.Bag(i32) = bag.Bag(i32).new(7);
    a.bump(5);
    var b: bag.Bag(i32) = bag.Bag(i32).new(100);
    b.bump(-3);
    unsafe {
        io.printf("a=%d/%d b=%d/%d in=%d\n",
                  a.read(), a.value(), b.read(), b.value(),
                  bag.internal_use());
    }
    const o: Option(i32) = bag.wrap(41);
    match o {
        Option.Some(x) => { unsafe { io.printf("wrap=%d\n", x); } }
        Option.None => { unsafe { io.printf("wrap=none\n"); } }
    }
    const n: Option(i32) = None;
    const w: i32 = bag.unwrap_or(o, 9);
    const d: i32 = bag.unwrap_or(n, 9);
    unsafe { io.printf("unwrap=%d default=%d\n", w, d); }
    return 0;
}
