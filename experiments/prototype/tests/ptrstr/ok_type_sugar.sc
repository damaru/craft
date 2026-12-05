// exit: 7
// grammar 2.5: &T = ref(T), ^T = mut(T), ptr T and ref(_, T) prefix and call forms mean the same
fn get(p: &i32) -> i32 {
    return *p;
}

fn set(p: ^i32, v: i32) -> void {
    *p = v;
}

fn get2(p: ref(_, i32)) -> i32 {
    return *p;
}

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var x: i32 = 3;
    set(^x, 4);
    const a: i32 = get(&x);
    const b: i32 = get2(&x);
    const c: i32 = a as i32 - 1;
    return a + b + c - 4;
}
