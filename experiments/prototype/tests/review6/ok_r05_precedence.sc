// R6-05 (spec 7.1): bitwise operators bind tighter than comparisons, shifts sit between bitwise
// and +, & | ^ share one level but never mix without parentheses (Q105, E108; G3), and ~ is a
// prefix operator.
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    if argc & 3 != 1 {
        return 1;
    }
    if (1 << 2 + 1) != 8 {
        return 2;
    }
    const z: i32 = (1 | 2) ^ 3;
    if z != 0 {
        return 3;
    }
    if ~argc != 0 - 2 {
        return 4;
    }
    if (argc << 3 | 1) != 9 {
        return 5;
    }
    return 0;
}
