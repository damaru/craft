#include "harness.h"
#include "hash.h"

static void hex_of(const void *p, size_t n, char out[65]) {
    Sha256 c;
    uint8_t d[32];

    sha256_init(&c);
    sha256_update(&c, p, n);
    sha256_final(&c, d);
    sha256_hex(d, out);
}

int main(void) {
    char hex[65];
    char million[1000];
    Sha256 c;
    uint8_t d1[32], d2[32];
    size_t done;

    hex_of("", 0, hex);
    CHECK_EQ_STR(hex, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");

    hex_of("abc", 3, hex);
    CHECK_EQ_STR(hex, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");

    hex_of("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq", 56, hex);
    CHECK_EQ_STR(hex, "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");

    for (size_t i = 0; i < sizeof million; i++)
        million[i] = 'a';
    sha256_init(&c);
    for (done = 0; done < 1000000; done += sizeof million)
        sha256_update(&c, million, sizeof million);
    sha256_final(&c, d1);
    sha256_hex(d1, hex);
    CHECK_EQ_STR(hex, "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");

    sha256_init(&c);
    sha256_update(&c, "abcdbcdecdefdefgefghfghighijhijk", 32);
    sha256_update(&c, "ijkljklmklmnlmnomnopnopq", 24);
    sha256_final(&c, d2);
    hex_of("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq", 56, hex);
    sha256_hex(d2, hex);
    CHECK_EQ_STR(hex, "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");

    CHECK_EQ_U64(hash_bytes("", 0), 1469598103934665603ULL);
    CHECK_EQ_U64(hash_bytes("abc", 3), 16242233503745875709ULL);
    CHECK_EQ_U64(hash_bytes("abc", 3), hash_bytes("abc", 3));
    CHECK(hash_u64(0) != hash_u64(1));
    CHECK(hash_combine(1, 2) != hash_combine(2, 1));

    TEST_MAIN_END()
}
