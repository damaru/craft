// llm-train-cuda.sc: Craft front-end for the CUDA GPT-2 training backend in
// llm_train_cuda.cu. Same checkpoint/token-shard formats as llm-train.sc.
//
// Build: sh examples/tensor/build_llm_train_cuda.sh
// Run:   llm-train-cuda <model_in.bin> <model_out.bin> [tokens.bin|-] [steps] [B] [T] [lr]
//        llm-train-cuda generate <model.bin> <tokenizer.bin> <prompt> [max_new]

use io = include(std/io.craft);
use num = include(std/num.craft);
use os = include(std/os.craft);
use text = include(std/str.craft);
use vec = include(std/vec.craft);
use tk = include("tokenizer.sc");

extern "C" {
    fn llm_cuda_train(model_in: ptr const u8, in_len: usize,
                      model_out: ptr const u8, out_len: usize,
                      tokens_path: ptr const u8, tok_len: usize,
                      steps: usize, B: usize, T: usize, lr: f32) -> c_int;
    fn llm_cuda_generate(model_path: ptr const u8, model_len: usize,
                         prompt_ids: ptr const u32, prompt_len: usize,
                         out_ids: ptr u32, max_new: usize, eot: u32) -> c_int;
}

fn usage() -> void {
    io.println("usage: llm-train-cuda <model_in.bin> <model_out.bin> [tokens.bin|-] [steps] [B] [T] [lr]");
    io.println("       llm-train-cuda generate <model.bin> <tokenizer.bin> <prompt> [max_new]");
    io.println("  train defaults: tokens=- steps=40 B=4 T=64 lr=1e-4");
}

fn cmd_generate(model_path: str, tok_path: str, prompt: str, max_new: usize) -> i32 {
    const t = tk.load(tok_path);
    var prompt_ids: vec.Vec(u32) = t.encode(prompt);
    if prompt_ids.len() == 0 {
        prompt_ids.push(t.eot_id());
    }
    if max_new == 0 {
        return 0;
    }
    var out_ids: vec.Vec(u32) = vec.Vec(u32).with_capacity(max_new);
    var i: usize = 0;
    while i < max_new {
        out_ids.push(0);
        i = i + 1;
    }
    const prompt_slice: []u32 = prompt_ids[..];
    var out_slice: ^[]u32 = ^out_ids[..];
    var rc: c_int = 0;
    unsafe {
        rc = llm_cuda_generate(raw_ptr(model_path) as ptr const u8, model_path.len,
                               raw_ptr(prompt_slice) as ptr const u32, prompt_ids.len(),
                               raw_ptr(out_slice) as ptr u32, max_new, t.eot_id());
    }
    if rc < 0 {
        io.eprintln("llm-train-cuda: generation failed");
        return 1;
    }
    const n: usize = rc as usize;
    io.print(prompt);
    const bytes: vec.Vec(u8) = t.decode_bytes(out_ids[0..n]);
    io.print(str.from_bytes(bytes[..]));
    io.println("");
    return 0;
}

fn main() -> i32 {
    const args = os.args();
    if args.len() >= 2 {
        const sub: str = match args.get(1) { Some(s) => { s } None => { "" } };
        if sub == "generate" {
            if args.len() < 5 {
                usage();
                return 2;
            }
            const mp: str = match args.get(2) { Some(s) => { s } None => { return 2; } };
            const tp: str = match args.get(3) { Some(s) => { s } None => { return 2; } };
            const pr: str = match args.get(4) { Some(s) => { s } None => { return 2; } };
            var mx: usize = 16;
            if args.len() >= 6 {
                const sm: str = match args.get(5) { Some(s) => { s } None => { "" } };
                mx = match num.parse_usize(sm) { Ok(v) => { v } Err(_) => { usage(); return 2; } };
            }
            return cmd_generate(mp, tp, pr, mx);
        }
    }
    if args.len() < 3 {
        usage();
        return 2;
    }
    const model_in: str = match args.get(1) { Some(s) => { s } None => { usage(); return 2; } };
    const model_out: str = match args.get(2) { Some(s) => { s } None => { usage(); return 2; } };
    var tokens_path: str = "-";
    var steps: usize = 40;
    var B: usize = 4;
    var T: usize = 64;
    var lr: f32 = 1e-4;
    if args.len() >= 4 {
        tokens_path = match args.get(3) { Some(s) => { s } None => { "-" } };
    }
    if args.len() >= 5 {
        const s: str = match args.get(4) { Some(v) => { v } None => { "" } };
        steps = match num.parse_usize(s) { Ok(v) => { v } Err(_) => { usage(); return 2; } };
    }
    if args.len() >= 6 {
        const s: str = match args.get(5) { Some(v) => { v } None => { "" } };
        B = match num.parse_usize(s) { Ok(v) => { v } Err(_) => { usage(); return 2; } };
    }
    if args.len() >= 7 {
        const s: str = match args.get(6) { Some(v) => { v } None => { "" } };
        T = match num.parse_usize(s) { Ok(v) => { v } Err(_) => { usage(); return 2; } };
    }
    if args.len() >= 8 {
        const s: str = match args.get(7) { Some(v) => { v } None => { "" } };
        lr = match num.parse_f32(s) { Ok(v) => { v } Err(_) => { usage(); return 2; } };
    }
    var rc: c_int = 0;
    unsafe {
        rc = llm_cuda_train(raw_ptr(model_in) as ptr const u8, model_in.len,
                            raw_ptr(model_out) as ptr const u8, model_out.len,
                            raw_ptr(tokens_path) as ptr const u8, tokens_path.len,
                            steps, B, T, lr);
    }
    return rc as i32;
}
