// source: refs/rust/src/llvm-project/clang/test/Sema/attr-cpuspecific-cpus.c
// tags: sema x86
// review: ok
// c-note: expected-no-diagnostics upstream: every CPU name listed as a
// cpu_specific target is accepted (34 overloads of CPU plus 43 alias CPUs
// CPU0..CPU42, the sandybridge alias differing only by name). SafeC has no
// cpu_specific/multiversioning and no overloaded fn names, so the attribute
// is dropped and each distinct CPU target becomes a distinctly named fn
// (CPU_generic, CPU_pentium, ...) returning a distinct small i32 so main
// really calls them; the repeated CPU overloads collapse into those names
// and the final novalake alias is CPU42_novalake. main is added for run
// mode; the C test has none (definitions only, -fsyntax-only).
fn CPU_generic() -> i32 { return 0; }
fn CPU_pentium() -> i32 { return 1; }
fn CPU_pentium_pro() -> i32 { return 2; }
fn CPU_pentium_mmx() -> i32 { return 3; }
fn CPU_pentium_ii() -> i32 { return 4; }
fn CPU_pentium_iii() -> i32 { return 5; }
fn CPU_pentium_4() -> i32 { return 6; }
fn CPU_pentium_m() -> i32 { return 7; }
fn CPU_pentium_4_sse3() -> i32 { return 8; }
fn CPU_core_2_duo_ssse3() -> i32 { return 9; }
fn CPU_core_2_duo_sse4_1() -> i32 { return 10; }
fn CPU_atom() -> i32 { return 11; }
fn CPU_atom_sse4_2() -> i32 { return 12; }
fn CPU_core_i7_sse4_2() -> i32 { return 13; }
fn CPU_core_aes_pclmulqdq() -> i32 { return 14; }
fn CPU_atom_sse4_2_movbe() -> i32 { return 15; }
fn CPU_goldmont() -> i32 { return 16; }
fn CPU_sandybridge() -> i32 { return 17; }
fn CPU_ivybridge() -> i32 { return 18; }
fn CPU_haswell() -> i32 { return 19; }
fn CPU_core_4th_gen_avx_tsx() -> i32 { return 20; }
fn CPU_broadwell() -> i32 { return 21; }
fn CPU_core_5th_gen_avx_tsx() -> i32 { return 22; }
fn CPU_knl() -> i32 { return 23; }
fn CPU_skylake() -> i32 { return 24; }
fn CPU_skylake_avx512() -> i32 { return 25; }
fn CPU_cannonlake() -> i32 { return 26; }
fn CPU_knm() -> i32 { return 27; }
fn CPU_cascadelake() -> i32 { return 28; }
fn CPU_cooperlake() -> i32 { return 29; }
fn CPU_icelake_client() -> i32 { return 30; }
fn CPU_tigerlake() -> i32 { return 31; }
fn CPU_alderlake() -> i32 { return 32; }
fn CPU_sapphirerapids() -> i32 { return 33; }
fn CPU_diamondrapids() -> i32 { return 34; }

fn CPU0_pentium_iii_no_xmm_regs() -> i32 { return 35; }
fn CPU1_core_2nd_gen_avx() -> i32 { return 36; }
fn CPU2_core_3rd_gen_avx() -> i32 { return 37; }
fn CPU3_core_4th_gen_avx() -> i32 { return 38; }
fn CPU4_core_5th_gen_avx() -> i32 { return 39; }
fn CPU5_mic_avx512() -> i32 { return 40; }
fn CPU6_pentiumpro() -> i32 { return 41; }
fn CPU7_pentium3() -> i32 { return 42; }
fn CPU8_pentium3m() -> i32 { return 43; }
fn CPU9_pentium4() -> i32 { return 44; }
fn CPU10_pentium4m() -> i32 { return 45; }
fn CPU11_yonah() -> i32 { return 46; }
fn CPU12_prescott() -> i32 { return 47; }
fn CPU13_nocona() -> i32 { return 48; }
fn CPU14_core2() -> i32 { return 49; }
fn CPU15_penryn() -> i32 { return 50; }
fn CPU16_bonnell() -> i32 { return 51; }
fn CPU17_silvermont() -> i32 { return 52; }
fn CPU18_slm() -> i32 { return 53; }
fn CPU19_goldmont_plus() -> i32 { return 54; }
fn CPU20_tremont() -> i32 { return 55; }
fn CPU21_nehalem() -> i32 { return 56; }
fn CPU22_corei7() -> i32 { return 57; }
fn CPU23_westmere() -> i32 { return 58; }
fn CPU24_sandybridge() -> i32 { return 59; }
fn CPU25_skx() -> i32 { return 60; }
fn CPU26_rocketlake() -> i32 { return 61; }
fn CPU27_raptorlake() -> i32 { return 62; }
fn CPU28_meteorlake() -> i32 { return 63; }
fn CPU29_sierraforest() -> i32 { return 64; }
fn CPU30_grandridge() -> i32 { return 65; }
fn CPU31_graniterapids() -> i32 { return 66; }
fn CPU32_emeraldrapids() -> i32 { return 67; }
fn CPU33_graniterapids_d() -> i32 { return 68; }
fn CPU34_arrowlake() -> i32 { return 69; }
fn CPU35_arrowlake_s() -> i32 { return 70; }
fn CPU36_lunarlake() -> i32 { return 71; }
fn CPU37_gracemont() -> i32 { return 72; }
fn CPU38_pantherlake() -> i32 { return 73; }
fn CPU39_clearwaterforest() -> i32 { return 74; }
fn CPU40_wildcatlake() -> i32 { return 75; }
fn CPU41_novalake() -> i32 { return 76; }
fn CPU42_novalake() -> i32 { return 77; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (CPU_generic() != 0) { bad += 1; }
    if (CPU_pentium() != 1) { bad += 1; }
    if (CPU_haswell() != 19) { bad += 1; }
    if (CPU_diamondrapids() != 34) { bad += 1; }
    if (CPU0_pentium_iii_no_xmm_regs() != 35) { bad += 1; }
    if (CPU5_mic_avx512() != 40) { bad += 1; }
    if (CPU24_sandybridge() != 59) { bad += 1; }
    if (CPU42_novalake() != 77) { bad += 1; }
    return bad;
}
