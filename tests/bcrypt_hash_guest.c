#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>

/* Known answers for empty input, "abc" and one MiB of zero bytes. */
static const struct {
    const WCHAR *name;
    ULONG size;
    const char *expected[3];
} cases[] = {
    {L"MD5", 16, {
        "d41d8cd98f00b204e9800998ecf8427e",
        "900150983cd24fb0d6963f7d28e17f72",
        "b6d81b360a5672d80c27430f39153e2c"}},
    {L"SHA1", 20, {
        "da39a3ee5e6b4b0d3255bfef95601890afd80709",
        "a9993e364706816aba3e25717850c26c9cd0d89d",
        "3b71f43ff30f4b15b5cd85dd9e95ebc7e84eb5a3"}},
    {L"SHA256", 32, {
        "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
        "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
        "30e14955ebf1352266dc2ff8067e68104607e750abb9d3b36582b8af909fcb58"}},
    {L"SHA384", 48, {
        "38b060a751ac96384cd9327eb1b1e36a21fdb71114be07434c0cc7bf63f6e1da274edebfe76f65fbd51ad2f14898b95b",
        "cb00753f45a35e8bb5a03d699ac65007272c32ab0eded1631a8b605a43ff5bed8086072ba1e7cc2358baeca134c825a7",
        "3164673a8ac27576ab5fc06b9adc4ce0aca5bd3025384b1cf2128a8795e747c431e882785a0bf8dc70b42995db388575"}},
    {L"SHA512", 64, {
        "cf83e1357eefb8bdf1542850d66d8007d620e4050b5715dc83f4a921d36ce9ce47d0d13c5d85f2b0ff8318d2877eec2f63b931bd47417a81a538327af927da3e",
        "ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a2192992a274fc1a836ba3c23a3feebbd454d4423643ce80e2a9ac94fa54ca49f",
        "d6292685b380e338e025b3415a90fe8f9d39a46e7bdba8cb78c50a338cefca741f69e4e46411c32de1afdedfb268e579a51f81ff85e56f55b0ee7c33fe8c25c9"}},
};

static UCHAR zeros[1024 * 1024];
static UCHAR object[1024];

static int matches(const UCHAR *digest, ULONG size, const char *expected)
{
    const char *hex = "0123456789abcdef";
    for (ULONG i = 0; i < size; ++i) {
        if (hex[digest[i] >> 4] != expected[2 * i] || hex[digest[i] & 15] != expected[2 * i + 1]) return 0;
    }
    return 1;
}

void entry(void)
{
    BCRYPT_ALG_HANDLE alg = NULL;
    UCHAR digest[64];
    if ((ULONG)BCryptOpenAlgorithmProvider(&alg, L"unknown", NULL, 0) != 0xc0000225u) ExitProcess(1);
    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        ULONG size = 0, bytes = 0, length = 0;
        if (BCryptOpenAlgorithmProvider(&alg, cases[i].name, NULL, 0)) ExitProcess(2);
        if (BCryptGetProperty(alg, BCRYPT_HASH_LENGTH, (PUCHAR)&size, 4, &bytes, 0) ||
            bytes != 4 || size != cases[i].size) ExitProcess(3);
        if (BCryptGetProperty(alg, BCRYPT_OBJECT_LENGTH, (PUCHAR)&length, 4, &bytes, 0) ||
            bytes != 4 || !length || length > sizeof(object)) ExitProcess(4);
        for (unsigned j = 0; j < 3; ++j) {
            BCRYPT_HASH_HANDLE hash = NULL;
            if (BCryptCreateHash(alg, &hash, j ? object : NULL, j ? length : 0, NULL, 0, 0)) ExitProcess(5);
            if (j == 1) {
                if (BCryptHashData(hash, (PUCHAR)"a", 1, 0) || BCryptHashData(hash, (PUCHAR)"bc", 2, 0)) ExitProcess(6);
            }
            if (j == 2 && BCryptHashData(hash, zeros, sizeof(zeros), 0)) ExitProcess(7);
            if (!BCryptFinishHash(hash, digest, size - 1, 0)) ExitProcess(8);
            if (BCryptFinishHash(hash, digest, size, 0) || !matches(digest, size, cases[i].expected[j]))
                ExitProcess(10 + 3 * i + j);
            if (!BCryptFinishHash(hash, digest, size, 0) || BCryptDestroyHash(hash)) ExitProcess(25);
            if (!BCryptHashData(hash, (PUCHAR)"a", 1, 0)) ExitProcess(26);
        }
        if (BCryptCloseAlgorithmProvider(alg, 0)) ExitProcess(27);
    }
    ExitProcess(0);
}
