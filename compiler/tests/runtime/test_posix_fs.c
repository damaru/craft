/* Runtime tests for the POSIX filesystem binding (spec/lib/fs.md §9,
   spec/bindings.md §3): a temp-directory round trip covering open, write,
   read, positional I/O, seek, stat, truncate, dup, sync, metadata, rename,
   copy, directory iteration, symlinks, links, realpath, recursive removal and
   the mapped error kinds.  Every directory created here is removed again. */
#define _POSIX_C_SOURCE 200809L

#include "rt.h"

#include "safec_os.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

#define FK_FILE 0
#define FK_DIR 1
#define FK_SYMLINK 2

static const uint8_t *u8(const char *s)
{
    return (const uint8_t *)s;
}

static size_t u8len(const char *s)
{
    return strlen(s);
}

static int path_join(char *dst, size_t cap, const char *dir, const char *name)
{
    int n = snprintf(dst, cap, "%s/%s", dir, name);

    return n > 0 && (size_t)n < cap;
}

static int path_ok(const char *p)
{
    return p != NULL && p[0] != '\0';
}

static int make_temp_root(char *root, size_t cap)
{
    uint8_t tmp[512];
    size_t need = 0;
    int attempt;

    if (sc_os_temp_dir(tmp, sizeof tmp, &need) != SC_OK || need == 0 ||
        need >= sizeof tmp)
        return 0;
    tmp[need] = '\0';
    for (attempt = 0; attempt < 32; attempt++) {
        uint8_t rnd[8];
        char suffix[40];
        int n;

        if (sc_os_entropy(rnd, sizeof rnd) != SC_OK)
            return 0;
        n = snprintf(suffix, sizeof suffix, "%lx-%02x%02x%02x%02x%02x%02x",
                     (unsigned long)sc_os_pid(),
                     (unsigned)rnd[0], (unsigned)rnd[1], (unsigned)rnd[2],
                     (unsigned)rnd[3], (unsigned)rnd[4], (unsigned)rnd[5]);
        if (n <= 0 || (size_t)n >= sizeof suffix)
            return 0;
        if (!path_join(root, cap, (const char *)tmp, "safec-rt-fs-"))
            return 0;
        {
            size_t base = strlen(root);
            int w = snprintf(root + base, cap - base, "%s", suffix);

            if (w <= 0 || (size_t)w >= cap - base)
                return 0;
        }
        if (sc_fs_mkdir(u8(root), strlen(root), 0700) == SC_OK)
            return 1;
        if (sc_fs_mkdir(u8(root), strlen(root), 0700) != -SC_E_EXISTS)
            return 0;
    }
    return 0;
}

static int create_file(const char *path, const void *data, size_t len)
{
    sc_handle_t h = -1;
    size_t sent = 0;
    int r;

    r = sc_fs_open(u8(path), u8len(path),
                   SC_O_WRITE | SC_O_CREATE | SC_O_TRUNC | SC_O_EXCL,
                   0600, &h);
    if (r != SC_OK)
        return r;
    r = sc_fs_write(h, data, len, &sent, 0);
    if (r == SC_OK && len != 0 && sent != len)
        r = -SC_E_OTHER;
    if (sc_fs_close(h) != SC_OK && r == SC_OK)
        r = -SC_E_OTHER;
    return r;
}

static int read_file(const char *path, void *buf, size_t cap, size_t *got)
{
    sc_handle_t h = -1;
    int r;

    *got = 0;
    r = sc_fs_open(u8(path), u8len(path), SC_O_READ, 0, &h);
    if (r != SC_OK)
        return r;
    r = sc_fs_read(h, buf, cap, got, 0);
    if (sc_fs_close(h) != SC_OK && r == SC_OK)
        r = -SC_E_OTHER;
    return r;
}

static void test_file_round_trip(const char *root)
{
    static const char original[] = "hello world";
    static const char patched[] = "hello there";
    char path[1024] = { 0 };
    unsigned char buf[64];
    sc_handle_t h = -1;
    sc_handle_t h2 = -1;
    sc_stat st;
    size_t sent = 0;
    size_t got = 0;
    uint64_t pos = 0;
    int r;

    if (!path_join(path, sizeof path, root, "file.txt")) {
        CHECK(0);
        return;
    }

    r = sc_fs_open(u8(path), u8len(path),
                   SC_O_READ | SC_O_WRITE | SC_O_CREATE | SC_O_EXCL,
                   0600, &h);
    CHECK_EQ_INT(r, SC_OK);
    CHECK(h >= 0);
    if (r != SC_OK)
        return;

    memset(&st, 0, sizeof st);
    r = sc_fs_write(h, original, sizeof original - 1u, &sent, 0);
    CHECK_EQ_INT(r, SC_OK);
    CHECK_EQ_U64(sent, sizeof original - 1u);

    r = sc_fs_fstat(h, &st);
    CHECK_EQ_INT(r, SC_OK);
    CHECK_EQ_U64(st.len, sizeof original - 1u);
    CHECK_EQ_INT(st.kind, FK_FILE);
    CHECK(st.has_m == 1);
    CHECK(st.has_a == 1);

    /* Positional I/O leaves the file offset alone. */
    memset(buf, 0, sizeof buf);
    r = sc_fs_pread(h, buf, 5, 0, &got, 0);
    CHECK_EQ_INT(r, SC_OK);
    CHECK_EQ_U64(got, 5);
    CHECK_EQ_MEM(buf, "hello", 5);
    r = sc_fs_seek(h, SEEK_CUR, 0, &pos);
    CHECK_EQ_INT(r, SC_OK);
    CHECK_EQ_U64(pos, sizeof original - 1u);

    r = sc_fs_pwrite(h, "there", 5, 6, &sent, 0);
    CHECK_EQ_INT(r, SC_OK);
    CHECK_EQ_U64(sent, 5);
    r = sc_fs_seek(h, SEEK_CUR, 0, &pos);
    CHECK_EQ_INT(r, SC_OK);
    CHECK_EQ_U64(pos, sizeof original - 1u);

    r = sc_fs_seek(h, SEEK_SET, 0, &pos);
    CHECK_EQ_INT(r, SC_OK);
    CHECK_EQ_U64(pos, 0);
    memset(buf, 0, sizeof buf);
    r = sc_fs_read(h, buf, sizeof patched - 1u, &got, 0);
    CHECK_EQ_INT(r, SC_OK);
    CHECK_EQ_U64(got, sizeof patched - 1u);
    CHECK_EQ_MEM(buf, patched, sizeof patched - 1u);

    r = sc_fs_seek(h, SEEK_CUR, -5, &pos);
    CHECK_EQ_INT(r, SC_OK);
    CHECK_EQ_U64(pos, 6);
    memset(buf, 0, sizeof buf);
    r = sc_fs_read(h, buf, 5, &got, 0);
    CHECK_EQ_INT(r, SC_OK);
    CHECK_EQ_U64(got, 5);
    CHECK_EQ_MEM(buf, "there", 5);

    r = sc_fs_seek(h, SEEK_END, 0, &pos);
    CHECK_EQ_INT(r, SC_OK);
    CHECK_EQ_U64(pos, sizeof patched - 1u);
    r = sc_fs_seek(h, SEEK_END, -4, &pos);
    CHECK_EQ_INT(r, SC_OK);
    CHECK_EQ_U64(pos, 7);
    memset(buf, 0, sizeof buf);
    r = sc_fs_read(h, buf, 4, &got, 0);
    CHECK_EQ_INT(r, SC_OK);
    CHECK_EQ_U64(got, 4);
    CHECK_EQ_MEM(buf, "here", 4);

    /* End of file, zero-length read and a bad whence. */
    r = sc_fs_read(h, buf, sizeof buf, &got, 0);
    CHECK_EQ_INT(r, SC_OK);
    CHECK_EQ_U64(got, 0);
    r = sc_fs_read(h, NULL, 0, &got, 0);
    CHECK_EQ_INT(r, SC_OK);
    CHECK_EQ_U64(got, 0);
    r = sc_fs_seek(h, 12345, 0, &pos);
    CHECK_EQ_INT(r, -SC_E_INVAL);
    r = sc_fs_seek(h, SEEK_SET, -1, &pos);
    CHECK_EQ_INT(r, -SC_E_INVAL);

    r = sc_fs_truncate(h, 5);
    CHECK_EQ_INT(r, SC_OK);
    memset(&st, 0, sizeof st);
    CHECK_EQ_INT(sc_fs_fstat(h, &st), SC_OK);
    CHECK_EQ_U64(st.len, 5);
    CHECK_EQ_INT(sc_fs_seek(h, SEEK_SET, 0, &pos), SC_OK);
    memset(buf, 0, sizeof buf);
    CHECK_EQ_INT(sc_fs_read(h, buf, 5, &got, 0), SC_OK);
    CHECK_EQ_U64(got, 5);
    CHECK_EQ_MEM(buf, "hello", 5);
    CHECK_EQ_INT(sc_fs_read(h, buf, sizeof buf, &got, 0), SC_OK);
    CHECK_EQ_U64(got, 0);

    r = sc_fs_dup(h, &h2);
    CHECK_EQ_INT(r, SC_OK);
    CHECK(h2 >= 0);
    if (r == SC_OK) {
        CHECK_EQ_INT(sc_fs_seek(h2, SEEK_SET, 0, &pos), SC_OK);
        memset(buf, 0, sizeof buf);
        CHECK_EQ_INT(sc_fs_read(h2, buf, 5, &got, 0), SC_OK);
        CHECK_EQ_U64(got, 5);
        CHECK_EQ_MEM(buf, "hello", 5);
        /* The duplicate shares the file description and its offset. */
        CHECK_EQ_INT(sc_fs_seek(h, SEEK_CUR, 0, &pos), SC_OK);
        CHECK_EQ_U64(pos, 5);
        CHECK_EQ_INT(sc_fs_close(h2), SC_OK);
        h2 = -1;
    }
    CHECK_EQ_INT(sc_fs_dup(h, NULL), -SC_E_INVAL);

    CHECK_EQ_INT(sc_fs_chmod(u8(path), u8len(path), 0640), SC_OK);
    CHECK_EQ_INT(sc_fs_sync(h, 0), SC_OK);
    CHECK_EQ_INT(sc_fs_sync(h, 1), SC_OK);
    CHECK_EQ_INT(sc_fs_close(h), SC_OK);
    h = -1;

    memset(&st, 0, sizeof st);
    r = sc_fs_stat(u8(path), u8len(path), 1, &st);
    CHECK_EQ_INT(r, SC_OK);
    CHECK_EQ_U64(st.len, 5);
    CHECK_EQ_INT(st.kind, FK_FILE);
    CHECK_EQ_U64(st.mode & 0777u, 0640u);
    CHECK(st.has_m == 1);
    CHECK(st.has_a == 1);

    /* Append, then truncate through open. */
    r = sc_fs_open(u8(path), u8len(path), SC_O_WRITE | SC_O_APPEND, 0, &h);
    CHECK_EQ_INT(r, SC_OK);
    if (r == SC_OK) {
        CHECK_EQ_INT(sc_fs_write(h, "!", 1, &sent, 0), SC_OK);
        CHECK_EQ_U64(sent, 1);
        CHECK_EQ_INT(sc_fs_close(h), SC_OK);
        h = -1;
    }
    memset(buf, 0, sizeof buf);
    r = read_file(path, buf, sizeof buf, &got);
    CHECK_EQ_INT(r, SC_OK);
    CHECK_EQ_U64(got, 6);
    CHECK_EQ_MEM(buf, "hello!", 6);
    CHECK_EQ_INT(sc_fs_stat(u8(path), u8len(path), 1, &st), SC_OK);
    CHECK_EQ_U64(st.len, 6);

    r = sc_fs_open(u8(path), u8len(path),
                   SC_O_READ | SC_O_WRITE | SC_O_TRUNC, 0, &h);
    CHECK_EQ_INT(r, SC_OK);
    if (r == SC_OK) {
        CHECK_EQ_INT(sc_fs_close(h), SC_OK);
        h = -1;
    }
    CHECK_EQ_INT(sc_fs_stat(u8(path), u8len(path), 1, &st), SC_OK);
    CHECK_EQ_U64(st.len, 0);

    CHECK_EQ_INT(sc_fs_remove_file(u8(path), u8len(path)), SC_OK);
    CHECK_EQ_INT(sc_fs_stat(u8(path), u8len(path), 1, &st),
                 -SC_E_NOTFOUND);
}

static void test_directories_and_links(const char *root)
{
    char dir[1024] = { 0 };
    char sub[1024] = { 0 };
    char a[1024] = { 0 };
    char b[1024] = { 0 };
    char c[1024] = { 0 };
    char linkp[1024] = { 0 };
    char hardp[1024] = { 0 };
    char empty[1024] = { 0 };
    char realbuf[1024] = { 0 };
    unsigned char linkbuf[64];
    sc_dir_t d;
    sc_dirent ent;
    sc_stat st;
    size_t need = 0;
    size_t got = 0;
    int done = 0;
    int seen = 0;
    int loops;
    int r;

    CHECK(path_join(dir, sizeof dir, root, "dir"));
    CHECK(path_join(sub, sizeof sub, dir, "sub"));
    CHECK(path_join(a, sizeof a, dir, "a.txt"));
    CHECK(path_join(b, sizeof b, dir, "b.txt"));
    CHECK(path_join(c, sizeof c, sub, "c.txt"));
    CHECK(path_join(linkp, sizeof linkp, dir, "link"));
    CHECK(path_join(hardp, sizeof hardp, dir, "hard"));
    CHECK(path_join(empty, sizeof empty, dir, "empty"));
    if (!path_ok(dir) || !path_ok(a) || !path_ok(b) || !path_ok(c) ||
        !path_ok(linkp) || !path_ok(hardp) || !path_ok(empty))
        return;

    CHECK_EQ_INT(sc_fs_mkdir(u8(dir), u8len(dir), 0700), SC_OK);
    CHECK_EQ_INT(sc_fs_mkdir(u8(dir), u8len(dir), 0700), -SC_E_EXISTS);
    CHECK_EQ_INT(sc_fs_mkdir(u8(sub), u8len(sub), 0700), SC_OK);
    CHECK_EQ_INT(create_file(a, "alpha", 5), SC_OK);
    CHECK_EQ_INT(create_file(b, "beta", 4), SC_OK);
    CHECK_EQ_INT(create_file(c, "gamma", 5), SC_OK);

    memset(&st, 0, sizeof st);
    CHECK_EQ_INT(sc_fs_stat(u8(dir), u8len(dir), 1, &st), SC_OK);
    CHECK_EQ_INT(st.kind, FK_DIR);

    CHECK_EQ_INT(sc_fs_symlink(u8("a.txt"), u8len("a.txt"),
                               u8(linkp), u8len(linkp)), SC_OK);
    CHECK_EQ_INT(sc_fs_link(u8(a), u8len(a), u8(hardp), u8len(hardp)),
                 SC_OK);

    CHECK_EQ_INT(sc_fs_stat(u8(linkp), u8len(linkp), 0, &st), SC_OK);
    CHECK_EQ_INT(st.kind, FK_SYMLINK);
    CHECK_EQ_INT(sc_fs_stat(u8(linkp), u8len(linkp), 1, &st), SC_OK);
    CHECK_EQ_INT(st.kind, FK_FILE);
    CHECK_EQ_U64(st.len, 5);

    CHECK_EQ_INT(sc_fs_readlink(u8(linkp), u8len(linkp), NULL, 0, &need),
                 SC_OK);
    CHECK_EQ_U64(need, 5);
    memset(linkbuf, 0, sizeof linkbuf);
    CHECK_EQ_INT(sc_fs_readlink(u8(linkp), u8len(linkp), linkbuf, 2, &need),
                 SC_OK);
    CHECK_EQ_U64(need, 5);
    CHECK_EQ_MEM(linkbuf, "a.", 2);
    memset(linkbuf, 0, sizeof linkbuf);
    CHECK_EQ_INT(sc_fs_readlink(u8(linkp), u8len(linkp), linkbuf,
                                sizeof linkbuf, &need), SC_OK);
    CHECK_EQ_U64(need, 5);
    CHECK_EQ_MEM(linkbuf, "a.txt", 5);
    CHECK_EQ_INT(linkbuf[5], 0);

    need = 0;
    CHECK_EQ_INT(sc_fs_realpath(u8(a), u8len(a), NULL, 0, &need), SC_OK);
    CHECK(need > 0);
    CHECK(need < sizeof realbuf);
    if (need > 0 && need < sizeof realbuf) {
        memset(realbuf, 0, sizeof realbuf);
        r = sc_fs_realpath(u8(a), u8len(a), (uint8_t *)realbuf,
                           sizeof realbuf, &got);
        CHECK_EQ_INT(r, SC_OK);
        CHECK_EQ_U64(got, need);
        CHECK_EQ_U64(strlen(realbuf), need);
        CHECK_EQ_INT(realbuf[need], 0);
        CHECK(need >= 6 && strcmp(realbuf + need - 6, "/a.txt") == 0);
        CHECK_EQ_INT(sc_fs_stat((uint8_t *)realbuf, need, 1, &st), SC_OK);
        CHECK_EQ_INT(st.kind, FK_FILE);
        CHECK_EQ_U64(st.len, 5);
    }

    CHECK_EQ_INT(sc_fs_chmod(u8(a), u8len(a), 0644), SC_OK);
    CHECK_EQ_INT(sc_fs_stat(u8(a), u8len(a), 1, &st), SC_OK);
    CHECK_EQ_U64(st.mode & 0777u, 0644u);

    memset(&d, 0, sizeof d);
    r = sc_fs_dir_open(u8(dir), u8len(dir), &d);
    CHECK_EQ_INT(r, SC_OK);
    if (r == SC_OK) {
        int saw_a = 0, saw_b = 0, saw_sub = 0, saw_link = 0, saw_hard = 0;

        for (loops = 0; loops < 32; loops++) {
            done = 0;
            memset(&ent, 0, sizeof ent);
            r = sc_fs_dir_next(&d, &ent, &done);
            CHECK_EQ_INT(r, SC_OK);
            if (r != SC_OK || done)
                break;
            seen++;
            if (ent.nlen == 5 && memcmp(ent.name, "a.txt", 5) == 0) {
                saw_a++;
                CHECK_EQ_INT(ent.kind, FK_FILE);
            } else if (ent.nlen == 5 && memcmp(ent.name, "b.txt", 5) == 0) {
                saw_b++;
                CHECK_EQ_INT(ent.kind, FK_FILE);
            } else if (ent.nlen == 3 && memcmp(ent.name, "sub", 3) == 0) {
                saw_sub++;
                CHECK_EQ_INT(ent.kind, FK_DIR);
            } else if (ent.nlen == 4 && memcmp(ent.name, "link", 4) == 0) {
                saw_link++;
                CHECK_EQ_INT(ent.kind, FK_SYMLINK);
            } else if (ent.nlen == 4 && memcmp(ent.name, "hard", 4) == 0) {
                saw_hard++;
                CHECK_EQ_INT(ent.kind, FK_FILE);
            } else {
                CHECK(0);
            }
        }
        CHECK_EQ_INT(done, 1);
        CHECK_EQ_INT(seen, 5);
        CHECK_EQ_INT(saw_a, 1);
        CHECK_EQ_INT(saw_b, 1);
        CHECK_EQ_INT(saw_sub, 1);
        CHECK_EQ_INT(saw_link, 1);
        CHECK_EQ_INT(saw_hard, 1);
        done = 0;
        CHECK_EQ_INT(sc_fs_dir_next(&d, &ent, &done), SC_OK);
        CHECK_EQ_INT(done, 1);
        sc_fs_dir_close(&d);
    }

    CHECK_EQ_INT(sc_fs_remove_file(u8(linkp), u8len(linkp)), SC_OK);
    CHECK_EQ_INT(sc_fs_readlink(u8(linkp), u8len(linkp), linkbuf,
                                sizeof linkbuf, &need), -SC_E_NOTFOUND);
    CHECK_EQ_INT(sc_fs_remove_file(u8(hardp), u8len(hardp)), SC_OK);
    CHECK_EQ_INT(sc_fs_stat(u8(a), u8len(a), 1, &st), SC_OK);

    CHECK_EQ_INT(sc_fs_mkdir(u8(empty), u8len(empty), 0700), SC_OK);
    CHECK_EQ_INT(sc_fs_remove_file(u8(empty), u8len(empty)), -SC_E_ISDIR);
    CHECK_EQ_INT(sc_fs_remove_dir(u8(dir), u8len(dir)), -SC_E_NOTEMPTY);
    CHECK_EQ_INT(sc_fs_remove_dir(u8(empty), u8len(empty)), SC_OK);
    CHECK_EQ_INT(sc_fs_stat(u8(empty), u8len(empty), 1, &st),
                 -SC_E_NOTFOUND);

    /* Clean the tree so later tests see only their own entries. */
    CHECK_EQ_INT(sc_fs_remove_file(u8(a), u8len(a)), SC_OK);
    CHECK_EQ_INT(sc_fs_remove_file(u8(b), u8len(b)), SC_OK);
    CHECK_EQ_INT(sc_fs_remove_file(u8(c), u8len(c)), SC_OK);
    CHECK_EQ_INT(sc_fs_remove_dir(u8(sub), u8len(sub)), SC_OK);
    CHECK_EQ_INT(sc_fs_remove_dir(u8(dir), u8len(dir)), SC_OK);
}

static void test_rename_and_copy(const char *root)
{
    static const char payload[] = "payload-123";
    char src[1024] = { 0 };
    char dst[1024] = { 0 };
    char moved[1024] = { 0 };
    char dir[1024] = { 0 };
    char missing[1024] = { 0 };
    unsigned char buf[64];
    sc_stat st;
    uint64_t copied = 0;
    size_t got = 0;
    int r;

    CHECK(path_join(src, sizeof src, root, "copy_src"));
    CHECK(path_join(dst, sizeof dst, root, "copy_dst"));
    CHECK(path_join(moved, sizeof moved, root, "moved_dst"));
    CHECK(path_join(dir, sizeof dir, root, "copy_dir"));
    CHECK(path_join(missing, sizeof missing, root, "copy_missing"));
    if (!path_ok(src) || !path_ok(dst) || !path_ok(moved) || !path_ok(dir) ||
        !path_ok(missing))
        return;

    CHECK_EQ_INT(create_file(src, payload, sizeof payload - 1u), SC_OK);
    copied = 0;
    r = sc_fs_copy(u8(src), u8len(src), u8(dst), u8len(dst), &copied);
    CHECK_EQ_INT(r, SC_OK);
    CHECK_EQ_U64(copied, sizeof payload - 1u);
    CHECK_EQ_INT(sc_fs_stat(u8(dst), u8len(dst), 1, &st), SC_OK);
    CHECK_EQ_U64(st.len, sizeof payload - 1u);
    memset(buf, 0, sizeof buf);
    CHECK_EQ_INT(read_file(dst, buf, sizeof buf, &got), SC_OK);
    CHECK_EQ_U64(got, sizeof payload - 1u);
    CHECK_EQ_MEM(buf, payload, sizeof payload - 1u);

    CHECK_EQ_INT(sc_fs_rename(u8(dst), u8len(dst), u8(moved), u8len(moved)),
                 SC_OK);
    CHECK_EQ_INT(sc_fs_stat(u8(dst), u8len(dst), 1, &st), -SC_E_NOTFOUND);
    memset(buf, 0, sizeof buf);
    CHECK_EQ_INT(read_file(moved, buf, sizeof buf, &got), SC_OK);
    CHECK_EQ_U64(got, sizeof payload - 1u);
    CHECK_EQ_MEM(buf, payload, sizeof payload - 1u);

    CHECK_EQ_INT(sc_fs_mkdir(u8(dir), u8len(dir), 0700), SC_OK);
    copied = 99;
    CHECK_EQ_INT(sc_fs_copy(u8(dir), u8len(dir), u8(dst), u8len(dst),
                            &copied), -SC_E_ISDIR);
    CHECK_EQ_U64(copied, 0);
    CHECK_EQ_INT(sc_fs_copy(u8(src), u8len(src), u8(dst), u8len(dst), NULL),
                 -SC_E_INVAL);
    CHECK_EQ_INT(sc_fs_rename(u8(missing), u8len(missing),
                              u8(dst), u8len(dst)), -SC_E_NOTFOUND);

    CHECK_EQ_INT(sc_fs_remove_file(u8(src), u8len(src)), SC_OK);
    CHECK_EQ_INT(sc_fs_remove_file(u8(moved), u8len(moved)), SC_OK);
    CHECK_EQ_INT(sc_fs_remove_dir(u8(dir), u8len(dir)), SC_OK);
}

static void test_error_kinds(const char *root)
{
    char missing[1024] = { 0 };
    char file[1024] = { 0 };
    char child[1024] = { 0 };
    char dir[1024] = { 0 };
    char linkp[1024] = { 0 };
    static const uint8_t nulpath[] = { 'b', 'a', 'd', 0, 'p' };
    sc_handle_t h = -1;
    sc_dir_t d;
    sc_dirent ent;
    sc_stat st;
    unsigned char buf[8];
    size_t got = 0;
    int done = 0;

    CHECK(path_join(missing, sizeof missing, root, "no-such-entry"));
    CHECK(path_join(file, sizeof file, root, "err_file"));
    CHECK(path_join(child, sizeof child, file, "child"));
    CHECK(path_join(dir, sizeof dir, root, "err_dir"));
    CHECK(path_join(linkp, sizeof linkp, root, "err_missing_link"));
    if (!path_ok(missing) || !path_ok(file) || !path_ok(child) ||
        !path_ok(dir) || !path_ok(linkp))
        return;

    CHECK_EQ_INT(create_file(file, "x", 1), SC_OK);
    CHECK_EQ_INT(sc_fs_mkdir(u8(dir), u8len(dir), 0700), SC_OK);

    CHECK_EQ_INT(sc_fs_open(u8(missing), u8len(missing), SC_O_READ, 0, &h),
                 -SC_E_NOTFOUND);
    CHECK_EQ_INT(sc_fs_open(u8(file), u8len(file), 0, 0, &h),
                 -SC_E_INVAL);
    CHECK_EQ_INT(sc_fs_open(nulpath, sizeof nulpath, SC_O_READ, 0, &h),
                 -SC_E_INVAL);
    CHECK_EQ_INT(sc_fs_open(u8(file), u8len(file),
                            SC_O_WRITE | SC_O_CREATE | SC_O_EXCL, 0600, &h),
                 -SC_E_EXISTS);
    CHECK_EQ_INT(sc_fs_open(u8(file), u8len(file), SC_O_WRITE, 0, NULL),
                 -SC_E_INVAL);
    CHECK_EQ_INT(sc_fs_open(u8(dir), u8len(dir), SC_O_WRITE, 0, &h),
                 -SC_E_ISDIR);
    CHECK_EQ_INT(sc_fs_open(u8(child), u8len(child), SC_O_READ, 0, &h),
                 -SC_E_NOTDIR);
    CHECK_EQ_INT(sc_fs_open(u8(dir), u8len(dir), SC_O_READ, 0, &h), SC_OK);
    if (h >= 0) {
        CHECK_EQ_INT(sc_fs_read(h, buf, 1, &got, 0), -SC_E_ISDIR);
        CHECK_EQ_INT(sc_fs_close(h), SC_OK);
        h = -1;
    }

    CHECK_EQ_INT(sc_fs_stat(u8(missing), u8len(missing), 1, &st),
                 -SC_E_NOTFOUND);
    CHECK_EQ_INT(sc_fs_stat(nulpath, sizeof nulpath, 1, &st),
                 -SC_E_INVAL);
    CHECK_EQ_INT(sc_fs_stat(u8(file), u8len(file), 1, NULL),
                 -SC_E_INVAL);
    CHECK_EQ_INT(sc_fs_remove_file(u8(missing), u8len(missing)),
                 -SC_E_NOTFOUND);
    CHECK_EQ_INT(sc_fs_remove_dir(u8(missing), u8len(missing)),
                 -SC_E_NOTFOUND);
    CHECK_EQ_INT(sc_fs_remove_tree(u8(missing), u8len(missing)),
                 -SC_E_NOTFOUND);
    CHECK_EQ_INT(sc_fs_mkdir(nulpath, sizeof nulpath, 0700),
                 -SC_E_INVAL);
    CHECK_EQ_INT(sc_fs_readlink(u8(linkp), u8len(linkp),
                                (uint8_t *)buf, sizeof buf, &got),
                 -SC_E_NOTFOUND);
    CHECK_EQ_INT(sc_fs_realpath(u8(linkp), u8len(linkp),
                                (uint8_t *)buf, sizeof buf, &got),
                 -SC_E_NOTFOUND);

    memset(&d, 0, sizeof d);
    CHECK_EQ_INT(sc_fs_dir_open(u8(missing), u8len(missing), &d),
                 -SC_E_NOTFOUND);
    CHECK_EQ_INT(sc_fs_dir_open(u8(file), u8len(file), &d),
                 -SC_E_NOTDIR);
    CHECK_EQ_INT(sc_fs_dir_open(u8(dir), u8len(dir), NULL),
                 -SC_E_INVAL);
    memset(&d, 0, sizeof d);
    CHECK_EQ_INT(sc_fs_dir_next(&d, &ent, &done), -SC_E_INVAL);

    /* A handle that was never opened, and invalid data pointers. */
    h = -1;
    CHECK_EQ_INT(sc_fs_read(h, buf, sizeof buf, &got, 0), -SC_E_OTHER);
    CHECK_EQ_INT(sc_fs_write(h, buf, sizeof buf, &got, 0), -SC_E_OTHER);
    CHECK_EQ_INT(sc_fs_close(h), -SC_E_OTHER);
    CHECK_EQ_INT(sc_fs_stat(u8(file), u8len(file), 1, &st), SC_OK);
    CHECK_EQ_INT(sc_fs_open(u8(file), u8len(file), SC_O_READ, 0, &h), SC_OK);
    if (h >= 0) {
        CHECK_EQ_INT(sc_fs_read(h, NULL, 1, &got, 0), -SC_E_INVAL);
        CHECK_EQ_INT(sc_fs_read(h, buf, sizeof buf, NULL, 0), -SC_E_INVAL);
        CHECK_EQ_INT(sc_fs_write(h, NULL, 1, &got, 0), -SC_E_INVAL);
        CHECK_EQ_INT(sc_fs_write(h, buf, 1, NULL, 0), -SC_E_INVAL);
        CHECK_EQ_INT(sc_fs_pread(h, buf, 1, 0, NULL, 0), -SC_E_INVAL);
        CHECK_EQ_INT(sc_fs_pwrite(h, buf, 1, 0, NULL, 0), -SC_E_INVAL);
        CHECK_EQ_INT(sc_fs_close(h), SC_OK);
        h = -1;
    }

    CHECK_EQ_INT(sc_fs_remove_file(u8(file), u8len(file)), SC_OK);
    CHECK_EQ_INT(sc_fs_remove_dir(u8(dir), u8len(dir)), SC_OK);
}

static void test_remove_tree(const char *root)
{
    char dir[1024] = { 0 };
    char sub[1024] = { 0 };
    char file[1024] = { 0 };
    char linkp[1024] = { 0 };
    sc_stat st;
    int r;

    CHECK(path_join(dir, sizeof dir, root, "tree"));
    CHECK(path_join(sub, sizeof sub, dir, "sub"));
    CHECK(path_join(file, sizeof file, sub, "leaf"));
    CHECK(path_join(linkp, sizeof linkp, dir, "link"));
    if (!path_ok(dir) || !path_ok(sub) || !path_ok(file) || !path_ok(linkp))
        return;
    CHECK_EQ_INT(sc_fs_mkdir(u8(dir), u8len(dir), 0700), SC_OK);
    CHECK_EQ_INT(sc_fs_mkdir(u8(sub), u8len(sub), 0700), SC_OK);
    CHECK_EQ_INT(create_file(file, "leaf", 4), SC_OK);
    CHECK_EQ_INT(sc_fs_symlink(u8("leaf"), u8len("leaf"),
                               u8(linkp), u8len(linkp)), SC_OK);

    r = sc_fs_remove_tree(u8(root), u8len(root));
    CHECK_EQ_INT(r, SC_OK);
    CHECK_EQ_INT(sc_fs_stat(u8(root), u8len(root), 1, &st),
                 -SC_E_NOTFOUND);
    CHECK_EQ_INT(sc_fs_dir_open(u8(root), u8len(root), &(sc_dir_t){0}),
                 -SC_E_NOTFOUND);
}

int main(void)
{
    char root[1024];
    sc_stat st;

    memset(root, 0, sizeof root);
    if (!make_temp_root(root, sizeof root)) {
        CHECK(0);
        TEST_MAIN_END();
    }

    test_file_round_trip(root);
    test_directories_and_links(root);
    test_rename_and_copy(root);
    test_error_kinds(root);
    test_remove_tree(root);

    /* remove_tree above removes the temp root; if it failed, make sure the
       test does not leave it behind. */
    if (sc_fs_stat(u8(root), u8len(root), 1, &st) == SC_OK)
        (void)sc_fs_remove_tree(u8(root), u8len(root));

    TEST_MAIN_END();
}
