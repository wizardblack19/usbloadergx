/****************************************************************************
 * Minimal MD4 / MD5 / HMAC-MD5 for NTLMv2
 ***************************************************************************/
#include <stdlib.h>
#include <string.h>
#include "NasCrypto.h"

#define ROTL(x, n) (((x) << (n)) | ((x) >> (32 - (n))))

static u32 rd32(const u8 *p)
{
	return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24);
}

static void wr32(u8 *p, u32 v)
{
	p[0] = (u8)(v);
	p[1] = (u8)(v >> 8);
	p[2] = (u8)(v >> 16);
	p[3] = (u8)(v >> 24);
}

static void md4_transform(u32 state[4], const u8 block[64])
{
	u32 a = state[0], b = state[1], c = state[2], d = state[3];
	u32 x[16];
	for (int i = 0; i < 16; i++)
		x[i] = rd32(block + i * 4);

#define F(x, y, z) (((x) & (y)) | ((~(x)) & (z)))
#define G(x, y, z) (((x) & (y)) | ((x) & (z)) | ((y) & (z)))
#define H(x, y, z) ((x) ^ (y) ^ (z))
#define R1(a, b, c, d, k, s) a = ROTL(a + F(b, c, d) + x[k], s)
#define R2(a, b, c, d, k, s) a = ROTL(a + G(b, c, d) + x[k] + 0x5a827999u, s)
#define R3(a, b, c, d, k, s) a = ROTL(a + H(b, c, d) + x[k] + 0x6ed9eba1u, s)

	R1(a, b, c, d, 0, 3);  R1(d, a, b, c, 1, 7);  R1(c, d, a, b, 2, 11); R1(b, c, d, a, 3, 19);
	R1(a, b, c, d, 4, 3);  R1(d, a, b, c, 5, 7);  R1(c, d, a, b, 6, 11); R1(b, c, d, a, 7, 19);
	R1(a, b, c, d, 8, 3);  R1(d, a, b, c, 9, 7);  R1(c, d, a, b, 10, 11); R1(b, c, d, a, 11, 19);
	R1(a, b, c, d, 12, 3); R1(d, a, b, c, 13, 7); R1(c, d, a, b, 14, 11); R1(b, c, d, a, 15, 19);

	R2(a, b, c, d, 0, 3);  R2(d, a, b, c, 4, 5);  R2(c, d, a, b, 8, 9);  R2(b, c, d, a, 12, 13);
	R2(a, b, c, d, 1, 3);  R2(d, a, b, c, 5, 5);  R2(c, d, a, b, 9, 9);  R2(b, c, d, a, 13, 13);
	R2(a, b, c, d, 2, 3);  R2(d, a, b, c, 6, 5);  R2(c, d, a, b, 10, 9); R2(b, c, d, a, 14, 13);
	R2(a, b, c, d, 3, 3);  R2(d, a, b, c, 7, 5);  R2(c, d, a, b, 11, 9); R2(b, c, d, a, 15, 13);

	R3(a, b, c, d, 0, 3);  R3(d, a, b, c, 8, 9);  R3(c, d, a, b, 4, 11); R3(b, c, d, a, 12, 15);
	R3(a, b, c, d, 2, 3);  R3(d, a, b, c, 10, 9); R3(c, d, a, b, 6, 11); R3(b, c, d, a, 14, 15);
	R3(a, b, c, d, 1, 3);  R3(d, a, b, c, 9, 9);  R3(c, d, a, b, 5, 11); R3(b, c, d, a, 13, 15);
	R3(a, b, c, d, 3, 3);  R3(d, a, b, c, 11, 9); R3(c, d, a, b, 7, 11); R3(b, c, d, a, 15, 15);

#undef F
#undef G
#undef H
#undef R1
#undef R2
#undef R3

	state[0] += a;
	state[1] += b;
	state[2] += c;
	state[3] += d;
}

void NasMD4(const u8 *data, u32 len, u8 out[16])
{
	u32 state[4] = {0x67452301u, 0xefcdab89u, 0x98badcfeu, 0x10325476u};
	u8 block[64];
	u32 i;

	for (i = 0; i + 64 <= len; i += 64)
		md4_transform(state, data + i);

	u32 rem = len - i;
	memset(block, 0, 64);
	memcpy(block, data + i, rem);
	block[rem] = 0x80;

	if (rem >= 56)
	{
		md4_transform(state, block);
		memset(block, 0, 64);
	}

	wr32(block + 56, len << 3);
	wr32(block + 60, len >> 29);
	md4_transform(state, block);

	wr32(out, state[0]);
	wr32(out + 4, state[1]);
	wr32(out + 8, state[2]);
	wr32(out + 12, state[3]);
}

static void md5_transform(u32 state[4], const u8 block[64])
{
	static const u32 K[64] = {
		0xd76aa478,0xe8c7b756,0x242070db,0xc1bdceee,0xf57c0faf,0x4787c62a,0xa8304613,0xfd469501,
		0x698098d8,0x8b44f7af,0xffff5bb1,0x895cd7be,0x6b901122,0xfd987193,0xa679438e,0x49b40821,
		0xf61e2562,0xc040b340,0x265e5a51,0xe9b6c7aa,0xd62f105d,0x02441453,0xd8a1e681,0xe7d3fbc8,
		0x21e1cde6,0xc33707d6,0xf4d50d87,0x455a14ed,0xa9e3e905,0xfcefa3f8,0x676f02d9,0x8d2a4c8a,
		0xfffa3942,0x8771f681,0x6d9d6122,0xfde5380c,0xa4beea44,0x4bdecfa9,0xf6bb4b60,0xbebfbc70,
		0x289b7ec6,0xeaa127fa,0xd4ef3085,0x04881d05,0xd9d4d039,0xe6db99e5,0x1fa27cf8,0xc4ac5665,
		0xf4292244,0x432aff97,0xab9423a7,0xfc93a039,0x655b59c3,0x8f0ccc92,0xffeff47d,0x85845dd1,
		0x6fa87e4f,0xfe2ce6e0,0xa3014314,0x4e0811a1,0xf7537e82,0xbd3af235,0x2ad7d2bb,0xeb86d391
	};
	static const u8 S[64] = {
		7,12,17,22,7,12,17,22,7,12,17,22,7,12,17,22,
		5,9,14,20,5,9,14,20,5,9,14,20,5,9,14,20,
		4,11,16,23,4,11,16,23,4,11,16,23,4,11,16,23,
		6,10,15,21,6,10,15,21,6,10,15,21,6,10,15,21
	};

	u32 a = state[0], b = state[1], c = state[2], d = state[3];
	u32 m[16];
	for (int i = 0; i < 16; i++)
		m[i] = rd32(block + i * 4);

	for (int i = 0; i < 64; i++)
	{
		u32 f, g;
		if (i < 16) { f = (b & c) | ((~b) & d); g = i; }
		else if (i < 32) { f = (d & b) | ((~d) & c); g = (5 * i + 1) % 16; }
		else if (i < 48) { f = b ^ c ^ d; g = (3 * i + 5) % 16; }
		else { f = c ^ (b | (~d)); g = (7 * i) % 16; }
		f = f + a + K[i] + m[g];
		a = d;
		d = c;
		c = b;
		b = b + ROTL(f, S[i]);
	}
	state[0] += a;
	state[1] += b;
	state[2] += c;
	state[3] += d;
}

void NasMD5(const u8 *data, u32 len, u8 out[16])
{
	u32 state[4] = {0x67452301u, 0xefcdab89u, 0x98badcfeu, 0x10325476u};
	u8 block[64];
	u32 i;

	for (i = 0; i + 64 <= len; i += 64)
		md5_transform(state, data + i);

	u32 rem = len - i;
	memset(block, 0, 64);
	memcpy(block, data + i, rem);
	block[rem] = 0x80;
	if (rem >= 56)
	{
		md5_transform(state, block);
		memset(block, 0, 64);
	}
	wr32(block + 56, len << 3);
	wr32(block + 60, len >> 29);
	md5_transform(state, block);

	wr32(out, state[0]);
	wr32(out + 4, state[1]);
	wr32(out + 8, state[2]);
	wr32(out + 12, state[3]);
}

void NasHmacMD5(const u8 *key, u32 keyLen, const u8 *data, u32 dataLen, u8 out[16])
{
	u8 k[64];
	memset(k, 0, sizeof(k));
	if (keyLen > 64)
		NasMD5(key, keyLen, k);
	else
		memcpy(k, key, keyLen);

	u8 o_key[64], i_key[64];
	for (int i = 0; i < 64; i++)
	{
		o_key[i] = (u8)(k[i] ^ 0x5c);
		i_key[i] = (u8)(k[i] ^ 0x36);
	}

	u8 *inner = (u8 *)malloc(64 + dataLen);
	if (!inner)
	{
		memset(out, 0, 16);
		return;
	}
	memcpy(inner, i_key, 64);
	if (dataLen)
		memcpy(inner + 64, data, dataLen);
	u8 innerHash[16];
	NasMD5(inner, 64 + dataLen, innerHash);
	free(inner);

	u8 outer[80];
	memcpy(outer, o_key, 64);
	memcpy(outer + 64, innerHash, 16);
	NasMD5(outer, 80, out);
}
