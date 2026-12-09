
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <sys/types.h>

uint8_t key[16] = "0000000000a00001";

uint8_t round_keys[176];

uint8_t mul2(uint8_t a) {
	uint8_t r = a << 1; 	// shift 1 = multiplying polynomial by x
	if (a & 0x80)			// if a had x⁷, thus r had x⁸
		r ^= 0x1b; 			// xoring 0x1b, that is equivalent to the x⁸ term, because we discard the x⁸ original term (on the shift)
	return r;
}

uint8_t mul3(uint8_t a) {
    return mul2(a) ^ a;
}

uint8_t mul8(uint8_t a) {
    return mul2(mul2(mul2(a)));
}

uint8_t mul9(uint8_t a) {
    return mul8(a) ^ a;
}

uint8_t mul11(uint8_t a) {
    return mul9(a) ^ mul2(a);
}

uint8_t mul13(uint8_t a) {
    return mul9(a) ^ mul2(mul2(a));
}

uint8_t mul14(uint8_t a) {
    return mul13(a) ^ mul3(a);
}


uint8_t gf_mul(uint8_t a, uint8_t b) {
	uint8_t r = 0;
	for (int i = 0; i < 8; i++) {
		if (b & 1) r ^= a;	// if bit i of b == 1, sum a*x^i to accumulator
		a = mul2(a);		// a <- a*x, preparying for next iter
		b >>= 1;			// advances to next bit of b
	}
	return r;
}

uint8_t gf_inv(uint8_t a) {
    if (a == 0) return 0;
    uint8_t r = a;                      // a¹
    r = gf_mul(r, r); r = gf_mul(r, a); // a³
    r = gf_mul(r, r); r = gf_mul(r, a); // a⁷
    r = gf_mul(r, r); r = gf_mul(r, a); // a¹⁵
    r = gf_mul(r, r); r = gf_mul(r, a); // a³¹
    r = gf_mul(r, r); r = gf_mul(r, a); // a⁶³
    r = gf_mul(r, r); r = gf_mul(r, a); // a¹²⁷
    r = gf_mul(r, r);                   // a²⁵⁴
    return r;
}

uint8_t rotl(uint8_t a, int n) {
	return (uint8_t)((a << n) | (a >> (8 - n)));
}

uint8_t affine(uint8_t a) {
	return a ^ rotl(a, 1) ^ rotl(a, 2) ^ rotl(a, 3) ^ rotl(a, 4) ^ 0x63;
}

void build_sbox(uint8_t* sbox) {
	for (int i = 0; i < 256; i++) {
		uint8_t a = gf_inv((uint8_t)i);
		sbox[i] = affine(a);
	}
}

void build_inv_sbox(uint8_t* s, uint8_t* invbox) {
	for (int i = 0; i < 256; i++) {
		invbox[s[i]] = (uint8_t)i;
	}
}


uint8_t sbox[256];
uint8_t invbox[256];


uint8_t sub_byte(uint8_t byte) {
    return sbox[byte];
}

void sub_bytes(uint8_t* text) {
	for (int i = 0; i < 16; i++)
	    text[i] = sub_byte(text[i]);
}

void inv_sub_bytes(uint8_t* text) {
    for (int i = 0; i < 16; i++)
        text[i] = invbox[text[i]];
}

void shift_rows(uint8_t* text) {
    uint8_t temp[16];
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
            temp[r + 4*c] = text[r + 4*((c + r) & 3)];
    memcpy(text, temp, 16);
}

void inv_shift_rows(uint8_t* text) {
    uint8_t temp[16];
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
            temp[r + 4*c] = text[r + 4*((c - r + 4) & 3)];
    memcpy(text, temp, 16);
}

void mix_columns(uint8_t* text) {
    for (int c = 0; c < 4; c++) {
        uint8_t
            a0 = text[4*c],
            a1 = text[4*c + 1],
            a2 = text[4*c + 2],
            a3 = text[4*c + 3];
        text[4*c] = mul2(a0) ^ mul3(a1) ^ a2 ^ a3;
        text[4*c + 1] = a0 ^ mul2(a1) ^ mul3(a2) ^ a3;
        text[4*c + 2] = a0 ^ a1 ^ mul2(a2) ^ mul3(a3);
        text[4*c + 3] = mul3(a0) ^ a1 ^ a2 ^ mul2(a3);
    }
}

void inv_mix_columns(uint8_t* text) {
    for (int c = 0; c < 4; c++) {
        uint8_t
            a0 = text[4*c],
            a1 = text[4*c + 1],
            a2 = text[4*c + 2],
            a3 = text[4*c + 3];
        text[4*c] = mul14(a0) ^ mul11(a1) ^ mul13(a2) ^ mul9(a3);
        text[4*c + 1] = mul9(a0) ^ mul14(a1) ^ mul11(a2) ^ mul13(a3);
        text[4*c + 2] = mul13(a0) ^ mul9(a1) ^ mul14(a2) ^ mul11(a3);
        text[4*c + 3] = mul11(a0) ^ mul13(a1) ^ mul9(a2) ^ mul14(a3);
    }
}

uint8_t next_rcon(uint8_t rcon) {
    return mul2(rcon);
}

void apply_g(uint8_t word[4], uint8_t rcon) {
    uint8_t temp = word[0];
    word[0] = word[1];
    word[1] = word[2];
    word[2] = word[3];
    word[3] = temp;

    for (int i = 0; i < 4; i++)
        word[i] = sub_byte(word[i]);

    word[0] ^= rcon;

}

void key_expansion() {
    for (int i = 0; i < 16; i++) {
        round_keys[i] = key[i];
    }

    uint8_t rcon = 0x1;

    for (int i = 4; i < 44; i++) {
        uint8_t temp[4];

        for (int j = 0; j < 4; j++) {
            temp[j] = round_keys[(i - 1) * 4 + j];
        }

        if (i % 4 == 0) {
            apply_g(temp, rcon);
            rcon = next_rcon(rcon);
        }

        for (int j = 0; j < 4; j++) {
            round_keys[i * 4 + j] = round_keys[(i - 4) * 4 + j] ^ temp[j];
        }
    }
}

void add_round_key(uint8_t* text, int round_n) {
    for (int i = 0; i < 16; i++) {
        text[i] ^= round_keys[16 * round_n + i];
    }
}


void roundi(uint8_t* text, int round_n) {
	sub_bytes(text);
	shift_rows(text);
	if (round_n != 10)
	    mix_columns(text);
	add_round_key(text, round_n);
}

void aes_encrypt(uint8_t* text) {
    add_round_key(text, 0);

    for (int round_n = 1; round_n <= 10; round_n++) {
        roundi(text, round_n);
    }
}

void aes_decrypt(uint8_t* text) {
    add_round_key(text, 10);

    for (int round_n = 9; round_n >= 0; round_n--) {
        inv_shift_rows(text);
        inv_sub_bytes(text);
        add_round_key(text, round_n);
        if (round_n != 0)
            inv_mix_columns(text);
    }

}

void main() {

	build_sbox(sbox);
	build_inv_sbox(sbox, invbox);

	key_expansion();


	uint8_t plaintext[16] = "ta funcionante";
	uint8_t text[16];
	memcpy(text, plaintext, 16);

	aes_encrypt(text);

	printf("Encrypted: ");
	for (int i = 0; i < 16; i++)
		printf("%02x ", text[i]);
	printf("\n");

	aes_decrypt(text);

	printf("Decrypted: ");
	printf(text);
	printf("\n");

}
