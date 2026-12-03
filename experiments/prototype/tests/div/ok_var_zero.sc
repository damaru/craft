fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var z: i32 = 0;
    z = argc;
    return 10 / z - 10;
}
