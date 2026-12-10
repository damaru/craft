// q: Q83
enum Opt { None, Some(i32) }

fn pick(o: Opt) -> i32 {
    return match o {
        Opt.Some(x) if x > 0 => { x }
        Opt.Some(x) => { 0 - x }
        Opt.None => { 0 }
    };
}
