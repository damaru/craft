enum Dir {
    North,
    South,
    East,
    West,
}

fn opposite(d: Dir) -> Dir {
    match d {
        Dir.North => { return Dir.South; }
        Dir.South => { return Dir.North; }
        Dir.East => { return Dir.West; }
        Dir.West => { return Dir.East; }
    }
}

law opposite_involution(d: Dir) -> eq(Dir, opposite(opposite(d)), d) by proof;

comptime fn opposite_involution(d: Dir) -> eq(Dir, opposite(opposite(d)), d) {
    match d {
        Dir.North => { return refl(); }
        Dir.South => { return refl(); }
        Dir.East => { return refl(); }
        Dir.West => { return refl(); }
    }
}

fn main() -> i32 {
    match opposite(opposite(Dir.North)) {
        Dir.North => { return 0; }
        Dir.South => { return 1; }
        Dir.East => { return 1; }
        Dir.West => { return 1; }
    }
}