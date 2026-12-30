//
//Disclaimer: I'm not a cryptography master. This was redone in C, following a program written in Csharp, which was redone to mimic the assembly code of a Nintendo
//Pokemon game in an emulator project. And I didn't understand all of the code so I improvised and added stuff. Lots of stuff. Now this code has very little in common with whatever I was trying to copy.
//Yes, I know writing my own crypto is pretty much asking for trouble... but it's fun and the iOS keychain is the first line of defense here anyway, not my encryption.

#include <limits.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

unsigned char* rackyEncrypt(unsigned const char* plaintext, unsigned const char* key, int in_length, int* out_length) {
    int i = 0, q = 0;
    uint32_t rand_seed = 0, rand_mult = 0, rand_add = 0, rand_mask = 0;
    uint32_t checksum = 0, step1, step2, step3;
    uint32_t in_len_u;
    unsigned char* buf;
    size_t key_length;
    int pad_len;

    if (out_length) {
        *out_length = 0;
    }
    if (!plaintext || !key || !out_length || in_length < 1) {
        return NULL;
    }
    key_length = strlen((const char*)key);
    if (key_length < 36) {
        return NULL;
    }

    for (q = 0; q < in_length; q++) {
        checksum += plaintext[q];
    }
    pad_len = (int)(checksum & 0xFu);
    if (in_length > INT_MAX - 12 - pad_len) {
        return NULL;
    }
    *out_length = in_length + 12 + pad_len;
    buf = malloc((size_t)*out_length);
    if (!buf) {
        *out_length = 0;
        return NULL;
    }

    rand_seed = checksum | (checksum << 16);
    for (q = 0; q < 6; q++) {
        rand_mult = (rand_mult << 8) + (uint32_t)(int8_t)(key[i] + key[i + 1]);
        i += 2;
    }
    for (q = 0; q < 6; q++) {
        rand_add = (rand_add << 8) + (uint32_t)(int8_t)(key[i] + key[i + 1]);
        i += 2;
    }
    for (q = 0; q < 6; q++) {
        rand_mask = (rand_mask << 8) + (uint32_t)(int8_t)(key[i] + key[i + 1]);
        i += 2;
    }
    step1 = rand_seed * rand_mult;
    step2 = step1 + rand_add;
    step3 = ((step2 & ~rand_mask) >> 16) & 0xffu;

    //I wish someone told me decades ago that I could cast a char* into an int* and access 4 bytes at a time.
    //Easily the most valuable lesson I gained from writing this.
    in_len_u = (uint32_t)in_length;
    {
        uint32_t k0, k1, k2;
        uint32_t h0, h1, h2;
        memcpy(&k0, key, 4);
        memcpy(&k1, key + 4, 4);
        memcpy(&k2, key + 8, 4);
        h0 = checksum ^ k0;
        h1 = in_len_u ^ k1;
        h2 = step3 ^ k2;
        memcpy(buf, &h0, 4);
        memcpy(buf + 4, &h1, 4);
        memcpy(buf + 8, &h2, 4);
    }
    for (q = 0; (size_t)q < key_length; q++) {
        buf[q % 12] ^= key[q];
    }
    for (q = 0; q < in_length + pad_len; q++) {
        unsigned char plain_byte = (q < in_length) ? plaintext[q] : 0;
        buf[q + 12] = plain_byte ^ (unsigned char)(step3 >> (q % 32)) ^ key[(size_t)q % key_length] ^ (unsigned char)(checksum >> (q % 32));
        step3++;
        checksum--;
    }
    return buf;
}

unsigned char* rackyDecrypt(unsigned const char* ciphertext, unsigned const char* key, int in_length, int* out_length) {
    int q, decoded_len;
    uint32_t checksum = 0, finalstep = 0;
    unsigned char header[12];
    unsigned char* buf;
    size_t key_length;

    if (out_length) {
        *out_length = 0;
    }
    if (!ciphertext || !key || !out_length || in_length < 13) {
        return NULL;
    }
    key_length = strlen((const char*)key);
    if (key_length < 36) {
        return NULL;
    }

    memcpy(header, ciphertext, 12);
    for (q = 0; (size_t)q < key_length; q++) {
        header[q % 12] ^= key[q];
    }
    {
        uint32_t k0, k1, k2;
        uint32_t h0, h1, h2;
        memcpy(&k0, key, 4);
        memcpy(&k1, key + 4, 4);
        memcpy(&k2, key + 8, 4);
        memcpy(&h0, header, 4);
        memcpy(&h1, header + 4, 4);
        memcpy(&h2, header + 8, 4);
        checksum = h0 ^ k0;
        decoded_len = (int)(h1 ^ k1);
        finalstep = h2 ^ k2;
    }
    if (decoded_len < 1 || decoded_len > in_length - 12) {
        *out_length = 0;
        return NULL;
    }
    buf = malloc((size_t)decoded_len);
    if (!buf) {
        *out_length = 0;
        return NULL;
    }
    *out_length = decoded_len;
    for (q = 0; q < decoded_len; q++) {
        buf[q] = ciphertext[q + 12] ^ (unsigned char)(finalstep >> (q % 32)) ^ key[(size_t)q % key_length] ^ (unsigned char)(checksum >> (q % 32));
        finalstep++;
        checksum--;
    }
    return buf;
}