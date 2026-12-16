// std/target: the target configuration as compile-time constants (spec/lib/target.md §3).
//
// Every `pub const` here is an intrinsic constant: the compiler supplies its
// value from the build's target configuration (`TargetCfg`/`target_caps`;
// see ct/ct_target.c).  The declarations are legal only because this file is
// a compiler-provided unit.  The values are fixed before any unit is lexed and
// are the same in every unit of the program, so they may be used in `when`,
// array lengths, `const` initialisers, `comptime fn` code and patterns.

pub enum Arch   { X86, X86_64, Arm32, Aarch64, Riscv32, Riscv64, Wasm32, Other }
pub enum Os     { Freestanding, Linux, Macos, Windows, Freebsd, Netbsd, Openbsd, Other }
pub enum Endian { Little, Big }

pub const ARCH:        Arch;
pub const OS:          Os;
pub const ENDIAN:      Endian;
pub const PTR_BITS:    u32;
pub const USIZE_BITS:  u32;
pub const HAS_GC:      bool;
pub const HAS_THREADS: bool;
pub const HAS_CLOCK:   bool;
pub const HAS_LOCK_FREE_ATOMIC64: bool;
pub const HOSTED:      bool;
pub const DEBUG:       bool;
pub const HAS_C_SETJMP: bool;
pub const HAS_C_STDIO:  bool;
pub const HAS_C_STDLIB: bool;
pub const HAS_C_TIME:   bool;
pub const HAS_C_MEM:    bool;

// OS-binding capabilities: the value of the `SC_HAS_<NAME>` macro of the
// selected OS binding; all false when HOSTED is false.
pub const HAS_ARGS:          bool;
pub const HAS_ENV_READ:      bool;
pub const HAS_ENV:           bool;
pub const HAS_CWD:           bool;
pub const HAS_SIGNALS:       bool;
pub const HAS_SIGNALS_POSIX: bool;
pub const HAS_ENTROPY:       bool;
pub const HAS_FS_STDC:       bool;
pub const HAS_FS:            bool;
pub const HAS_SYMLINK:       bool;
pub const HAS_PROCESS:       bool;
pub const HAS_SHELL:         bool;
pub const HAS_CLOCK_MONO:    bool;
pub const HAS_CLOCK_WALL:    bool;
pub const HAS_LOCAL_TZ:      bool;
pub const HAS_NET:           bool;
