#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "sema/fsutil.h"

#include <stdlib.h>
#include <string.h>

int main(void) {
    char dir[] = "/tmp/fsutil-XXXXXX";
    char *base;
    char *path;
    char *data;
    size_t len = 0;
    char sha[65];

    CHECK(mkdtemp(dir) != NULL);
    path = fs_join(dir, "a.txt");
    {
        FILE *f = fopen(path, "wb");

        CHECK(f != NULL);
        fputs("hello\n", f);
        fclose(f);
    }

    data = fs_read_all(path, &len);
    CHECK(data != NULL);
    CHECK_EQ_INT((int)len, 6);
    CHECK_EQ_STR(data, "hello\n");
    free(data);

    CHECK(fs_is_regular(path));
    CHECK_EQ_INT((int)fs_size(path), 6);
    CHECK(fs_mtime(path) > 0);
    CHECK(fs_exists(path));
    CHECK(!fs_exists("/nonexistent/safec/file"));

    base = fs_dirname(path);
    CHECK_EQ_STR(base, dir);
    free(base);

    {
        char *sub = fs_join(dir, "x/y");
        char *real;

        CHECK_EQ_INT(fs_mkdirs(sub), 0);
        CHECK(fs_exists(sub));
        real = fs_realpath(sub);
        CHECK(real != NULL);
        free(real);
        free(sub);
    }

    fs_sha256_hex("", 0, sha);
    CHECK_EQ_STR(sha, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");

    free(path);
    TEST_MAIN_END()
}
