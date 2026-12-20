// Runtime test for generic std/hash helpers: log_of (Hash(T) requirement
// call with an operation-owned type argument), hash_with, write_u64/write_str
// and a Hasher-constrained generic bound function.
use hash = include(std/hash.sc);

fn main() -> i32 {
    const x: i64 = 42;
    const y: i64 = 42;
    const z: i64 = 43;
    const lx = hash.log_of(i64, &x);
    const ly = hash.log_of(i64, &y);
    const lz = hash.log_of(i64, &z);
    if !hash.ByteLog.equals(&lx, &ly) { return 1; }
    if hash.ByteLog.equals(&lx, &lz) { return 2; }

    var data: [3]u8;
    data[0] = 1; data[1] = 2; data[2] = 3;
    const a: u64 = hash.hash_with(hash.Fnv1a64, hash.Fnv1a64.new(), data[0..3]);
    if a != hash.fnv1a64(data[0..3]) { return 3; }

    var hs: hash.Fnv1a64 = hash.Fnv1a64.new();
    hash.write_u64(hash.Fnv1a64, ^hs, 42);
    if hs.finish() == 0 { return 4; }
    var hs2: hash.Fnv1a64 = hash.Fnv1a64.new();
    hash.write_str(hash.Fnv1a64, ^hs2, "ab");
    if hs2.finish() == 0 { return 5; }

    // Direct Hash.hash(ByteLog, ...) with the operation's own H argument.
    var log: hash.ByteLog = hash.ByteLog.new();
    hash.Hash.hash(hash.ByteLog, &x, ^log);
    if log.equals(&lx) != true { return 6; }
    return 0;
}
