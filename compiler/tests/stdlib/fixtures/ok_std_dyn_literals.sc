// Runtime test for pragma(dynamic) list/map literals and their boxing into
// the Dyn ABI, including nested list values and string keys.
pragma(dynamic);
include(std/dyn.sc);
include(std/str.sc);

fn main() -> i32 {
    const xs = list[1, 2, 3];
    const m = map{ "vals": xs, "name": "ok" };
    const a: Dyn = Dyn.get(&xs, Dyn.from_i64(1));
    const vals: Dyn = Dyn.get(&m, Dyn.str_copy("vals"));
    const c: Dyn = Dyn.get(&vals, Dyn.from_i64(2));
    const name: Dyn = Dyn.get(&m, Dyn.str_copy("name"));
    if a.as_i64() != 2 { return 1; }
    if c.as_i64() != 3 { return 2; }
    if name.as_str() != "ok" { return 3; }
    const empty = map{};
    if Dyn.len(empty) != 0 { return 4; }
    return 0;
}
