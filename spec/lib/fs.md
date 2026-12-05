# std/fs: files, directories and file metadata

Date: 2026-12-05
Status: Candidate (the module file is the full proposal until approved)
Tier: 2 (it allocates: `String`, `Vec(DirEntry)`; Q171). Every item that reaches the OS is binding-backed (OS family `sc_fs_*`, `spec/bindings.md` §3); importing the module is never E214, using such an item without the OS binding is E214 at the call. The filesystem-touching items of `std/path` (`canonicalize`, `exists`) live here, not there (`path.md`)
Anchor: none
Depends on: `std/rw` (`Reader`, `Writer`, `IoErr`, Q171), `std/os` (`OsEntropy`; the binding contract is `spec/bindings.md` §3), `std/rand` (`seed_u64`), `std/str` (`String`), `std/vec` (`Vec`), `std/path` (`PathBuf`), `std/time` (`SystemTime`), `std/target`
Replaces: `<stdio.h>` (`fopen`, `fread`, `fwrite`, `fseek`, `fclose`, `remove`, `rename`, `tmpfile`), POSIX `open`/`stat`/`mkdir`/`opendir`/`unlink`/`fsync`/`symlink`

## 2. Purpose and scope

`std/fs` is the file-system view: an owned `File` handle that satisfies `Reader` and `Writer` of `std/rw`, open options, metadata, directory creation, listing and removal, rename, copy and links, and a self-removing temporary directory.

Out of scope: whole-file helpers (`read_file`, `write_file` stay in `std/io`, `spec/modules-and-tooling.md` §2); buffering (`BufReader`/`BufWriter` of `std/io` wrap a `File`); path manipulation (`std/path`); file locking, memory maps, change notification, extended attributes, ACLs, users and groups; recursive directory walking and globbing (L-fs-6).

## 3. Import

```
use fs = include(std/fs.sc);
```

`fs.File`, `fs.OpenOptions`, `fs.Metadata`, `fs.FileKind`, `fs.ReadDir`, `fs.DirEntry`, `fs.TempDir`, `fs.SeekFrom`, `fs.Permissions` and the free functions below are in scope under `fs`. A `pub` item whose capability is absent on the target is not declared (`std/os` §9.3); using it is E200.

## 4. Types

```
pub struct File { h: isize }                   // private field; owner
pub struct OpenOptions { pub read: bool, pub write: bool, pub append: bool, pub truncate: bool,
                         pub create: bool, pub create_new: bool, pub mode: u32 }
pub enum SeekFrom { Start(u64), End(i64), Current(i64) }
pub enum FileKind { File, Dir, Symlink, Other }
pub struct Permissions { pub mode: u32 }
pub struct Metadata { pub len: u64, pub kind: FileKind, pub perm: Permissions,
                      pub modified: Option(SystemTime), pub accessed: Option(SystemTime),
                      pub created: Option(SystemTime) }
pub struct DirEntry { pub name: String, pub path: PathBuf, pub kind: FileKind }
pub struct ReadDir { d: sc_dir }               // private; owner
pub struct TempDir { path: PathBuf }           // private field; owner
```

- `File`: an owner; satisfies `Drop` (closes the handle, ignores the error; use `File.close` to see it). Not `Copy`, not `Zeroable` (a zero handle is a valid descriptor, so an all-zero `File` would close stdin). `Send` (it may be moved to another task) and `Sync`: every operation reachable through `&File` (`read_at`, `write_at`, `metadata`, `len`, `sync_*`, `try_clone`) is thread-safe at the OS level. Not GC-carrying. Lowers to `struct { ptrdiff_t h; }` (POSIX descriptor, Windows `HANDLE`, or the `FILE *` of the `stdc` profile, §9).
- `OpenOptions`: plain struct, `Copy`, `Zeroable` (all false, `mode` 0 meaning "default"), `Send`, `Sync`, C layout of its fields in order. Not GC-carrying.
- `Metadata`, `Permissions`, `DirEntry`: plain structs. `Metadata` and `Permissions` are `Copy`; `DirEntry` owns a `String` and a `PathBuf`, so it is an owner (not `Copy`). `FileKind` and `SeekFrom` are `Copy` enums.
- `ReadDir`, `TempDir`: owners with `Drop` (`ReadDir` closes the directory stream; `TempDir` removes the directory tree, ignoring errors, §6.6). Both `Send`, not `Sync`.
- None is GC-carrying; none is C-ABI-compatible by value.

## 5. Requirements

`File` provides the satisfactions of `std/rw` (operation shapes of `rw.md` §Requirements: `read(self: mut(R), buf: ^[]u8) -> Result(usize, IoErr)`, `write(self: mut(W), buf: []u8) -> Result(usize, IoErr)`, `flush(self: mut(W)) -> Result(void, IoErr)`):

```
satisfy Reader(File) { const read = File.read; }
satisfy Writer(File) { const write = File.write; const flush = File.flush; }
```

`ReadDir` satisfies the prelude `Iterator(ReadDir, DirEntry or IoErr)` (`spec/language.md` §8.5):

```
satisfy Iterator(ReadDir, DirEntry or IoErr) { const next = ReadDir.next; }
```

Laws: none beyond those of `Reader`/`Writer`. `FileKind` and `SeekFrom` get `PartialEq`/`Eq` from the plain-enum rule (`spec/generics.md` §4); `SeekFrom` has a payload and is not provided one.

## 6. Functions and methods

All paths are `str`: bytes interpreted by the platform (§9). A path containing a NUL byte, or (Windows) bytes that are not valid WTF-8, fails with `InvalidInput` at the call, never reaches the OS. `std/path` produces such strings (`PathBuf.as_str`). Relative paths are relative to the process working directory (`os.cwd`), shared by all tasks. Every function that returns `... or IoErr` reports failures as `IoErr` with a kind from the table of §7; none traps, except on out-of-memory in allocating functions, which traps as `box` does (`spec/language.md` §11.2). **Cancellation:** unless stated, nothing in this module is a cancellation point (`spec/concurrency.md` §4); the binding rule is `std/os` §9.2.

### 6.1 Opening

```
pub fn OpenOptions.new() -> OpenOptions;
pub fn OpenOptions.read_only() -> OpenOptions;
pub fn OpenOptions.create_write() -> OpenOptions;
pub fn File.open(path: str) -> File or IoErr;
pub fn File.create(path: str) -> File or IoErr;
pub fn File.open_with(path: str, opts: OpenOptions) -> File or IoErr;
pub fn File.create_new(path: str) -> File or IoErr;
```

- `OpenOptions.new()` is all-false. `read_only()` is `read`. `create_write()` is `write`, `create`, `truncate`. Fields are set directly: `var o = fs.OpenOptions.new(); o.read = true; o.append = true;`.
- `File.open(p)` is `read_only`. `File.create(p)` is `create_write`: create if missing, truncate if present, mode `0o666` minus the process umask. `File.create_new(p)` is `write` plus `create_new`: fails with `AlreadyExists` if the path exists (an atomic test-and-create; for a symlink it fails and does not follow it).
- `open_with` validity: at least one of `read`, `write`, `append` must be set; `truncate`, `create` and `create_new` need `write` or `append`; `truncate` with `append` is rejected; `create_new` supersedes `create` and `truncate`. A violation is `Err(InvalidInput)` (a value-level check, not a trap: the options may come from input). `mode` is the POSIX permission bits for a created file (`0` means `0o666`), ignored on Windows.
- Opening a directory for reading succeeds on POSIX and fails with `IsDirectory` on the first `read`; opening for writing fails with `IsDirectory`. The handle is **not inheritable** by child processes (`O_CLOEXEC`, no `HANDLE_FLAG_INHERIT`), so `std/process` pipes are the only inheritance route.
- Cost: one OS call; allocation: none (path copy on the stack up to 4096 bytes, else one heap buffer).

### 6.2 Reading, writing, positioning

```
pub fn File.read(self: ^File, buf: ^[]u8) -> usize or IoErr;
pub fn File.write(self: ^File, data: []u8) -> usize or IoErr;
pub fn File.flush(self: ^File) -> void or IoErr;
pub fn File.read_at(self: &File, buf: ^[]u8, offset: u64) -> usize or IoErr;
pub fn File.write_at(self: &File, data: []u8, offset: u64) -> usize or IoErr;
pub fn File.seek(self: ^File, pos: SeekFrom) -> u64 or IoErr;
pub fn File.len(self: &File) -> u64 or IoErr;
pub fn File.set_len(self: ^File, n: u64) -> void or IoErr;
pub fn File.sync_all(self: &File) -> void or IoErr;
pub fn File.sync_data(self: &File) -> void or IoErr;
pub fn File.try_clone(self: &File) -> File or IoErr;
pub fn File.close(self: File) -> void or IoErr;
```

- `read` reads at most `buf.len` bytes at the current position; `Ok(0)` means end of file (and also `buf.len == 0`). A short count is normal. `write` writes at most `data.len` bytes, returning the count (`>= 1` unless `data.len == 0`); a file opened with `append` writes at the end atomically. `Interrupted` (EINTR) is retried inside the binding and never surfaces (so `IoErrKind.Interrupted` is never returned by this module).
- `flush` is a no-op that returns `Ok`: `File` has no user-space buffer (§9); durability is `sync_all` (data and metadata, `fsync`/`FlushFileBuffers`) or `sync_data` (data, `fdatasync` where present, else `sync_all`).
- The helpers `rw.read_exact`, `rw.write_all` and `rw.copy_all` (`rw.md`) and `io.read_to_end` (`io.md` §6.3) work on a `File` through its `Reader`/`Writer` satisfactions; `File` declares no duplicates. `fmt.write(^f, &v)` formats into a `File` directly (Q171).
- `read_at`/`write_at` do not use or move the cursor (`pread`/`pwrite`, or overlapped I/O with an offset on Windows), so several tasks may share one `&File`. Unsupported on non-seekable files (`Err` kind `Unsupported`).
- `seek` returns the new absolute position. A negative absolute result is `InvalidInput`; seeking past the end is allowed. `len` is the current size in bytes. `set_len` truncates or zero-extends.
- `try_clone` duplicates the handle (`dup`/`DuplicateHandle`); the two handles share one cursor. `close(self)` consumes the file, reports the close error (important after writes on network file systems) and does not run `Drop` again.
- **Cancellation.** `read` and `write` on a **non-regular** file (pipe, FIFO, terminal, character device, opened from a path) are cancellation points: they wait with the binding's wake object and return `Err(kind Cancelled)` when the task is cancelled, as `std/os` §9.2 specifies, with the no-lost-progress rule. On a regular file they are not (the OS gives no way to interrupt them, and they complete in bounded time by assumption); the check of the flag at entry still applies, so `read` in a cancelled task returns `Cancelled` at once for any file kind. Every other function is non-cancellable.
- Complexity: one OS call each.

### 6.3 Metadata and permissions

```
pub fn File.metadata(self: &File) -> Metadata or IoErr;
pub fn metadata(path: str) -> Metadata or IoErr;
pub fn symlink_metadata(path: str) -> Metadata or IoErr;
pub fn try_exists(path: str) -> bool or IoErr;
pub fn exists(path: str) -> bool;
pub fn set_permissions(path: str, perm: Permissions) -> void or IoErr;
pub fn Permissions.readonly(self: Permissions) -> bool;
pub fn Permissions.set_readonly(self: ^Permissions, v: bool) -> void;
```

- `metadata` follows symlinks; `symlink_metadata` does not (a link has `kind == Symlink`). Timestamps are `None` where the platform does not record them (`created` on many Linux file systems). `perm.mode` is the POSIX permission bits (`0o7777`); on Windows it is `0o444` or `0o666` derived from the read-only attribute.
- `try_exists` distinguishes "does not exist" (`Ok(false)`, from `NotFound` and `NotDirectory`) from errors (`Err`, for example `PermissionDenied` on a parent). `exists(p)` is `try_exists(p) or false`: errors read as "absent".
- `set_permissions` sets the full mode on POSIX; on Windows only the read-only attribute is changed (`mode & 0o222 == 0` means read-only).
- Time-of-check/time-of-use: `exists` followed by `open` is a race; use `create_new`, `open_with` and handle the error.

### 6.4 Directories

```
pub fn mkdir(path: str) -> void or IoErr;
pub fn mkdir_all(path: str) -> void or IoErr;
pub fn remove_file(path: str) -> void or IoErr;
pub fn remove_dir(path: str) -> void or IoErr;
pub fn remove_dir_all(path: str) -> void or IoErr;
pub fn read_dir(path: str) -> ReadDir or IoErr;
pub fn ReadDir.next(self: ^ReadDir) -> Option(DirEntry or IoErr);
pub fn list_dir(path: str) -> Vec(DirEntry) or IoErr;
```

- `mkdir` creates one directory, mode `0o777` minus umask: `AlreadyExists`, `NotFound` (missing parent). `mkdir_all` creates every missing component and succeeds if the final directory already exists; it fails with `AlreadyExists` if the path exists as a non-directory.
- `remove_file` removes a file or symlink (never the target of a link). `remove_dir` removes an **empty** directory (`DirectoryNotEmpty` otherwise). `remove_dir_all` removes a tree; it does not follow symlinks (a link is unlinked, its target untouched) and the binding uses `openat`/`unlinkat` relative to a held directory handle (or `FindFirstFileEx` with reparse-point checks), so replacing a subdirectory by a link during the removal cannot redirect it. It stops at the first error; entries already removed stay removed. Not a cancellation point (L-fs-4).
- `read_dir` opens a directory stream. `next` yields each entry once in **unspecified order**, never `.` or `..`, and `None` at the end; an `Err` item is a per-entry or read failure, after which the iterator may continue. `DirEntry.kind` comes from the directory record when the platform provides it, else from one `lstat`; a link is `Symlink`, never followed. Entries created or removed during iteration may or may not appear. Dropping the iterator closes the stream. Allocates one `String` and one `PathBuf` per entry; O(1) per entry. `read_dir` for a regular file is `NotDirectory`.
- `list_dir` collects every entry and sorts by `name` in byte order, so its result is deterministic across platforms; an error on any entry fails the whole call. Allocates O(n); O(n log n).

### 6.5 Rename, copy, links

```
pub fn rename(from: str, to: str) -> void or IoErr;
pub fn copy(from: str, to: str) -> u64 or IoErr;
pub fn hard_link(original: str, link: str) -> void or IoErr;
pub fn symlink(target: str, link: str) -> void or IoErr;
pub fn read_link(path: str) -> String or IoErr;
pub fn canonicalize(path: str) -> String or IoErr;
```

- `rename` is atomic within one file system on every binding and replaces an existing destination file (`rename`, `MoveFileExW` with `MOVEFILE_REPLACE_EXISTING`); replacing a non-empty directory fails (`DirectoryNotEmpty`/`AlreadyExists`); across file systems it fails (`Other`, raw code kept), it does not copy. The C99 `rename` of the `stdc` profile has the same name but leaves the replace behaviour implementation-defined (C99 7.19.4.2).
- `copy` copies contents and permission bits, creating or truncating `to`, and returns the byte count; it is not atomic (the destination can be observed partial). It may use `copy_file_range`/`CopyFileEx`. Not a cancellation point (L-fs-4).
- `symlink` creates a link at `link` pointing to `target` (`HAS_SYMLINK`; on Windows needs the symlink privilege, else `PermissionDenied`). `read_link` returns the link's target text. `canonicalize` returns the absolute path with every symlink, `.` and `..` resolved; the path must exist (`NotFound`); on Windows without the `\\?\` prefix.

### 6.6 Temporary directories

```
pub fn TempDir.create(prefix: str) -> TempDir or IoErr;
pub fn TempDir.path(a: lifetime, self: ref(a, TempDir)) -> str(a);
pub fn TempDir.into_path(self: TempDir) -> PathBuf;
```

- `create` makes a fresh, uniquely named directory under `os.temp_dir()` named `prefix` plus a random suffix (`os.OsEntropy` through `rand.seed_u64`, `std/os` §6.7, `std/rand`; the suffix is not a security token), mode `0o700`, retrying on `AlreadyExists`. `prefix` must not contain a separator (`InvalidInput`).
- `Drop` runs `remove_dir_all` on the directory and ignores errors. `into_path` consumes the value and disarms the removal. `Drop` does not run after a trap or `os.exit` (`std/os` §6.4), so a crash leaves the directory behind.

## 7. Errors

`std/fs` defines **no error type**: every function returns `IoErr` from `std/rw`.

Justification: (1) `File` satisfies `Reader`/`Writer`, whose operations are fixed to `IoErr` (`rw.md`), so stream operations and path operations would otherwise need two types and an `ErrFrom` between them at every `?`; (2) `io.read_file`/`write_file` already open and read files and return `IoErr`, so a program mixing them with `fs` keeps one error type; (3) `IoErr` is a `Copy` struct `{ kind: IoErrKind, os: i32 }` (`rw.md`): the kind is the portable classification of the platform error and `os` keeps the raw code, which is all `fs` has to say. A separate `FsErr` would add nothing but conversions.

**Provided by `std/rw`** (moved from `std/io`, Q171; L-fs-1 resolved): `IoErr`, `IoErrKind`, the public field names `kind` and `os`, `Reader`/`Writer` with `buf: ^[]u8`, the helpers `read_exact`, `write_all`, `write_str` and `copy_all`, and the kinds this module (and `std/os`, `std/process`, `std/net`) produce: `DirectoryNotEmpty`, `TimedOut`, `Unsupported`, `OutOfMemory`, `AddrInUse`, `AddrNotAvailable`, `ConnectionRefused`, `ConnectionReset`. Every status of the binding has a kind (`std/os` §9.2 table); nothing is mapped to `Other` for want of a variant, and `Other` is only for statuses the binding itself reports as `SC_E_OTHER`. Spelling follows `std/rw`: `IsDirectory`, `NotDirectory`.

| Kind | Typical cause here |
|---|---|
| `NotFound` | missing path or parent |
| `PermissionDenied` | access mode, read-only file system, missing symlink privilege |
| `AlreadyExists` | `create_new`, `mkdir`, `mkdir_all` over a file |
| `NotDirectory`, `IsDirectory`, `DirectoryNotEmpty` | wrong kind of object; `remove_dir` on a non-empty directory |
| `InvalidInput` | NUL in a path, invalid `OpenOptions`, negative seek, bad `TempDir` prefix |
| `Unsupported` | operation not available for this file (`read_at` on a pipe) or in the `stdc` profile |
| `OutOfMemory`, `Other` | allocation in the binding failed; every unclassified platform error (`IoErr.os` keeps the raw code) |
| `Cancelled`, `WouldBlock`, `TimedOut`, `BrokenPipe` | non-regular files only (§6.2) |

Compile-time diagnostics: E200 for a name whose capability is absent (§9); E300 for a type mismatch such as passing a `PathBuf` where `str` is expected (write `p.as_str()`); E001/E002 for use of a `File` after `File.close(f)` consumed it, or an exclusive method (`read`, `write`, `seek`) called while a shared borrow of the same `File` is live; E003 for calling `read` through `ref(File)`; E013 for `gc(File)` (`File` needs a drop, `spec/language.md` §11.4).

## 8. Safety

- Everything in the public API is safe. The `unsafe` surface is `File.from_raw(h: isize) -> File` and `File.as_raw(self: &File) -> isize` (`unsafe`, `HAS_FS`): the caller asserts that the descriptor is open, owned by nobody else, and closes it exactly once through the returned `File`. `as_raw` is safe to call but the result may only be used while the borrow is live.
- Invariants the safe API relies on: `File.h` is a valid, open handle for the whole life of the value (the only way to produce one is a successful `open` or `from_raw`); `close(self)` consumes it so there is no double close; the binding never retains the caller's `buf`/`data` after the call returns.
- `unsafe satisfy`: `Send`/`Sync` of `File` is structural (an integer field), so none is written. No raw pointers cross the safe API.

## 9. C lowering and platform

**What is C99.** With the `stdc` binding (`std/os` §9.2, `HAS_FS_STDC`), a `File` wraps a `FILE *` and only these operations exist: `File.open`/`create`/`open_with`, `read`, `write`, `flush` (`fflush`), `seek`/`len` (`fseek`, `ftell`, via `SEEK_END` once), `close`/`Drop` (`fclose`), `remove_file` (`remove`), `rename`, The `OpenOptions` map to `fopen` modes `"rb"`, `"wb"`, `"ab"`, `"r+b"`, `"w+b"`, `"a+b"`; a combination with no mode (`create_new`, `create` without `truncate` on an existing file, `write` without `create` or `truncate`) is `Err(Unsupported)` at run time because it depends on option *values*. In this profile `read_at`, `write_at`, `try_clone`, `sync_*`, `set_len`, `metadata`, `exists`, directories, links, `copy`, `canonicalize`, `TempDir` are not declared (E200). The stream is opened in binary mode, unbuffered at the SafeC level (the C stream buffer is flushed by `flush` and `close`; a `read` after a `write` without an intervening `seek` is undefined by C99 7.19.5.3 and the binding inserts `fflush`/`fseek` itself).

**What needs a binding.** The full `HAS_FS` capability is the `posix` or `windows` binding of `spec/bindings.md` §3 (`sc_fs_*` functions). A target with neither (freestanding, some WASM) has neither capability: the module still imports, and every use of an item is E214 at the call (Q171: the binding is not selected; the link step adds the `none` stub, which checked code can never reach). With a binding selected that lacks one capability (`HAS_SYMLINK` false, the `stdc` profile), the item is not declared and its use is E200 (`spec/bindings.md` §3.6). `HAS_SYMLINK` additionally gates `symlink`, `read_link`, `hard_link`.

| Group | Functions (`int` status per `std/os` §9.2 unless noted) |
|---|---|
| Open and close | `int sc_fs_open(const uint8_t *p, size_t n, unsigned flags, unsigned mode, sc_handle_t *h)` (flags: `SC_O_READ`, `SC_O_WRITE`, `SC_O_APPEND`, `SC_O_TRUNC`, `SC_O_CREATE`, `SC_O_EXCL`; the binding adds close-on-exec); `int sc_fs_close(sc_handle_t h)`; `int sc_fs_dup(sc_handle_t h, sc_handle_t *out)` |
| Data | `int sc_fs_read(sc_handle_t h, void *buf, size_t n, size_t *got, int cancellable)`; `sc_fs_write` (same shape); `sc_fs_pread`, `sc_fs_pwrite` (extra `uint64_t off`); `sc_fs_seek(sc_handle_t, int whence, int64_t off, uint64_t *pos)`; `sc_fs_truncate(sc_handle_t, uint64_t)`; `sc_fs_sync(sc_handle_t, int data_only)`; `sc_fs_is_regular(sc_handle_t)` decides the cancellable path (§6.2) |
| Metadata | `int sc_fs_stat(const uint8_t *p, size_t n, int follow, sc_stat *out)`; `sc_fs_fstat(sc_handle_t, sc_stat *)`; `sc_stat` is a plain C struct: `uint64_t len; int kind; uint32_t mode; int64_t mtime_s, atime_s, ctime_s; uint32_t mtime_ns, atime_ns, ctime_ns; int has_m, has_a, has_c;` (the "created" slot is birth time) |
| Directories | `int sc_fs_mkdir(p, n, unsigned mode)`; `sc_fs_remove_file`, `sc_fs_remove_dir`, `sc_fs_remove_tree(p, n)`; `int sc_fs_dir_open(p, n, sc_dir_t *d)`, `int sc_fs_dir_next(sc_dir_t *d, sc_dirent *e, int *done)` (`sc_dirent`: name bytes in a 1024-byte buffer plus `size_t nlen`, `int kind`), `void sc_fs_dir_close(sc_dir_t *d)` |
| Rename, links | `sc_fs_rename`, `sc_fs_copy`, `sc_fs_link`, `sc_fs_symlink`, `sc_fs_readlink`, `sc_fs_realpath` (buffer protocol of `std/os` §9.2), `sc_fs_chmod(p, n, unsigned mode)` |

`sc_dir_t` is an opaque sized storage type (all-zero is unused), embedded in `ReadDir`. A `ReadDir` yields names as raw bytes (non-UTF-8 names are allowed; Windows names are converted to WTF-8). The generated code never includes `<dirent.h>`, `<sys/stat.h>` or `<windows.h>`.

## 10. Examples

```
use fs = include(std/fs.sc);
use rw = include(std/rw.sc);
use path = include(std/path.sc);

fn copy_log(dir: str, name: str) -> u64 or rw.IoErr {
    fs.mkdir_all(dir)?;
    var dst = path.PathBuf.from_str(dir);
    dst.push(name);
    var out = fs.File.create(dst.as_str())?;
    var src = fs.File.open("app.log")?;
    var buf: [4096]u8;
    var total: u64 = 0;
    while true {
        const n = src.read(^buf[..])?;
        if n == 0 { break; }
        rw.write_all(fs.File, ^out, &buf[0..n])?;
        total += n as u64;
    }
    out.sync_all()?;
    out.close()?;
    return Ok(total);
}

fn sweep(dir: str) -> usize or rw.IoErr {
    var n: usize = 0;
    for e in fs.read_dir(dir)? {
        const ent = e?;
        if ent.kind == fs.FileKind.File { fs.remove_file(ent.path.as_str())?; n += 1; }
    }
    return Ok(n);
}
```

## 11. Open questions

- **L-fs-1** `IoErr` reuse (decided, §7) depended on `std/io` gaining the eight `IoErrKind` variants (`DirectoryNotEmpty`, `TimedOut`, `Unsupported`, `OutOfMemory`, `AddrInUse`, `AddrNotAvailable`, `ConnectionRefused`, `ConnectionReset`). Resolved in consistency pass: added to `io.md` §3; the `Other` fallback is removed. **Resolved (Q173):** `IoErr` is the one error type of fs, io, os, process and net; its kinds are `pragma(non_exhaustive)` and append-only (`rw.md`). Fallback if refused: `std/fs` declares `FsErr { kind: FsKind, os: c_int }` and the stream methods still return `IoErr` through the requirement, giving two error types, which §7 argues against.
- **L-fs-2** Path parameters are `str`, not `Path`. Alternative: `path: Path(_)` everywhere (more type safety, noisier call sites: `fs.File.open(path.Path.new("x"))`). Recommend `str` while `std/io.read_file(path: str)` does. **Resolved (Q174):** `str` in v1; a later `AsPath` determining requirement (open question C23) keeps calls source-compatible and breaks only uses of an fs function as a value.
- **L-fs-3** Windows UTF-16 paths: UTF-8 (WTF-8) at the SafeC boundary, conversion in the binding (this file) vs a separate `OsStr` type. Recommended: WTF-8; paths with unpaired surrogates survive, other non-UTF-8 byte strings are `InvalidInput`. **Resolved (Q174):** WTF-8 at the Windows boundary (generalized input rule of Q161, `spec/bindings.md` §3.3); there is no `OsStr`, since `str` already carries arbitrary bytes and a lossy conversion is the user's choice through `std/utf8`.
- **L-fs-4** Cancellation of `copy` and `remove_dir_all` (potentially long): make them cancellation points that stop between entries (returns `Cancelled` with partial effects), or keep them atomic-looking. Recommended: stop between entries, document partial effects. **Resolved (Q175):** neither `copy` nor `remove_dir_all` is a cancellation point; `spec/bindings.md` §3.4 is the normative list and every `std/fs` function outside it is not one.
- **L-fs-5** **Deferred (group C):** temporary files; `TempDir` suffices for v1. Temporary files: add `File.create_temp(dir)` (an unnamed `O_TMPFILE`/`tmpfile` file) and a `TempFile` that removes its name on drop. Deferred; `TempDir` suffices for v1.
- **L-fs-6** **Deferred (group C):** `walk_dir` and glob; `list_dir` plus recursion covers v1. Recursive `walk_dir` iterator (depth-first, no link following, optional sort) and glob matching: deferred to a later revision or an `ext/` package; `list_dir` + recursion covers the need.
- **L-fs-7** **Resolved (group C):** `Metadata` timestamps are `Option(SystemTime)`. `Metadata` timestamps as `Option(SystemTime)` makes `std/fs` depend on `std/time`; alternative is raw `i64` seconds + `u32` ns pairs. Recommend `SystemTime` (the dependency is one-way; `std/fs` is Tier 2 and `std/time` Tier 1, Q171).
- **L-fs-8** **Resolved (group C):** `File.flush` stays, only because `Writer` requires it. Whether `File.flush` should be present at all given there is no buffer: kept only because `Writer` requires it (`rw.md`).
