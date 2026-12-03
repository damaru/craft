// R6-05 (spec 7.1, Q35): shifts and bitwise operators are evaluated in laws, not rejected.
law shl_then_shr over u8 {
    ((x << 1) >> 1) == (x & 127)
}

law xor_twice over i8 {
    ((x ^ 5) ^ 5) == x && (~~x) == x
}

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    return argc - 1;
}
