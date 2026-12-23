// make_tokens.sc: encode a UTF-8 text file with tokenizer.sc and write an
// llm.c token shard (magic 20240520, version 1, u16 little-endian tokens).
//
// Build:
//   compiler/build/craft build --target linux-x86_64 --release \
//       --build-dir /tmp/make-tokens-build examples/tensor/make_tokens.sc \
//       -o examples/tensor/make_tokens
// Run:
//   examples/tensor/make_tokens <tokenizer.bin> <text.txt> <tokens.bin>

use fs = include(std/fs.craft);
use io = include(std/io.craft);
use os = include(std/os.craft);
use rw = include(std/rw.craft);
use vec = include(std/vec.craft);
use tok = include("tokenizer.sc");

fn put_u32le(buf: ^[]u8, off: usize, v: u32) -> void {
    buf[off] = (v & 0xFF) as u8;
    buf[off + 1] = ((v >> 8) & 0xFF) as u8;
    buf[off + 2] = ((v >> 16) & 0xFF) as u8;
    buf[off + 3] = ((v >> 24) & 0xFF) as u8;
}

fn main() -> i32 {
    const args = os.args();
    if args.len() < 4 {
        io.println("usage: make_tokens <tokenizer.bin> <text.txt> <tokens.bin>");
        return 2;
    }
    const tok_path: str = match args.get(1) { Some(s) => { s } None => { return 2; } };
    const text_path: str = match args.get(2) { Some(s) => { s } None => { return 2; } };
    const out_path: str = match args.get(3) { Some(s) => { s } None => { return 2; } };

    const t = tok.load(tok_path);
    const bytes: vec.Vec(u8) = match io.read_file_bytes(text_path) {
        Ok(v) => { v }
        Err(_) => { io.eprintln("make_tokens: cannot read text file"); return 1; }
    };
    const text: str = str.from_bytes(bytes[..]);
    const ids: vec.Vec(u32) = t.encode(text);
    io.println("tokens:", ids.len());

    var file: fs.File = match fs.File.create(out_path) {
        Ok(f) => { f }
        Err(_) => { io.eprintln("make_tokens: cannot create output"); return 1; }
    };
    var hdr: [1024]u8 = [0, ..];
    put_u32le(^hdr[..], 0, 20240520);
    put_u32le(^hdr[..], 4, 1);
    put_u32le(^hdr[..], 8, ids.len() as u32);
    match rw.write_all(^file, hdr[..]) {
        Ok(_) => { }
        Err(_) => { io.eprintln("make_tokens: header write failed"); return 1; }
    }
    var chunk: [65536]u8 = [0, ..];
    var off: usize = 0;
    while off < ids.len() {
        var cnt: usize = ids.len() - off;
        if cnt > 32768 { cnt = 32768; }
        var j: usize = 0;
        while j < cnt {
            const v: u32 = ids[off + j];
            if v >= 65536 { trap("make_tokens: token id too large for u16 shard"); }
            chunk[j * 2] = (v & 0xFF) as u8;
            chunk[j * 2 + 1] = ((v >> 8) & 0xFF) as u8;
            j = j + 1;
        }
        match rw.write_all(^file, chunk[0..cnt * 2]) {
            Ok(_) => { }
            Err(_) => { io.eprintln("make_tokens: token write failed"); return 1; }
        }
        off = off + cnt;
    }
    match file.flush() { Ok(_) => { } Err(_) => { } }
    io.println("wrote", out_path, "bytes", 1024 + ids.len() * 2);
    return 0;
}
