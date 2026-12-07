
#include <stdio.h>
#include <stdint.h>
#include <string.h>

uint8_t times_x(uint8_t a) {
	uint8_t r = a << 1; 	// shift 1 = multiplying polynomial by x
	if (a & 0x80)			// if a had x⁷, thus r had x⁸
		r ^= 0x1b; 			// xoring 0x1b, that is equivalent to the x⁸ term, because we discard the x⁸ original term (on the shift)
	return r;
}

uint8_t gf_mul(uint8_t a, uint8_t b) {
	uint8_t r = 0;
	for (int i = 0; i < 8; i++) {
		if (b & 1) r ^= a;	// if bit i of b == 1, sum a*x^i to accumulator
		a = times_x(a);		// a <- a*x, preparying for next iter
		b >>= 1;			// advances to next bit of b
	}
	return r;
}

uint8_t gf_inv(uint8_t a) {					// naive impl
	if (a == 0) return 0;					// inv 0 = 0
	for (int b = 1; b < 256; b++)			// tests each number
		if (gf_mul(a, (uint8_t)b) == 1)		// tests if mul is 1
			return (uint8_t)b;				// if so, its inv
	return 0;								// unreachable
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


void sub_bytes(uint8_t* text) {
	for (int i = 0; i < 16; i++)
		text[i] = sbox[text[i]]; 
}

void roundi(uint8_t* text, uint8_t round_key) {
	sub_bytes(text);
}

void main() {

	build_sbox(sbox);
	build_inv_sbox(sbox, invbox);

	uint8_t plaintext[16] = "Hello, world!\n";
	uint8_t text[16]; 
	strcpy(text, plaintext);

	sub_bytes(text);

	for (int i = 0; i < 16; i++)
		printf("%02x ", text[i]);
	

}

