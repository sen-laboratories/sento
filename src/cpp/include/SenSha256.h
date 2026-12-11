/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 SEN Labs e.U.
 */
#pragma once

/**
 * @file SenSha256.h
 * @brief SHA-256 (FIPS 180-4) of a stream of bytes, header only, plain C++ (tested on every platform in tests/SenSha256Test.cpp).
 *
 * It names the bytes of a file in an exchange (`urn:sha256:<hex>`, see SenExchange.h): the same bytes are stored once, and a file that was damaged on the way is found.
 */

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace sen {
namespace hash {

class Sha256 {
public:
	Sha256() { Reset(); }

	void
	Reset()
	{
		static const uint32_t start[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
		memcpy(fState, start, sizeof(fState));
		fBytes = 0;
		fFill = 0;
	}

	void
	Update(const void* data, size_t size)
	{
		const uint8_t* bytes = static_cast<const uint8_t*>(data);
		fBytes += size;
		while (size > 0) {
			const size_t take = size < 64 - fFill ? size : 64 - fFill;
			memcpy(fBlock + fFill, bytes, take);
			fFill += take;
			bytes += take;
			size -= take;
			if (fFill == 64) {
				_Block(fBlock);
				fFill = 0;
			}
		}
	}

	/** the digest as 64 lower case hex digits; the hasher is reset */
	std::string
	Finish()
	{
		const uint64_t bits = fBytes * 8;
		const uint8_t one = 0x80;
		Update(&one, 1);
		const uint8_t zero = 0;
		while (fFill != 56)
			Update(&zero, 1);
		uint8_t length[8];
		for (int i = 0; i < 8; i++)
			length[i] = static_cast<uint8_t>(bits >> (56 - 8 * i));
		Update(length, 8);

		static const char digits[] = "0123456789abcdef";
		std::string hex;
		for (int i = 0; i < 8; i++) {
			for (int shift = 28; shift >= 0; shift -= 4)
				hex += digits[(fState[i] >> shift) & 0xf];
		}
		Reset();
		return hex;
	}

	static std::string
	Of(const std::string& text)
	{
		Sha256 hasher;
		hasher.Update(text.data(), text.size());
		return hasher.Finish();
	}

private:
	static uint32_t _Rotate(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }

	void
	_Block(const uint8_t* block)
	{
		static const uint32_t k[64] = {
			0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74,
			0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d,
			0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e,
			0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5,
			0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
		uint32_t w[64];
		for (int i = 0; i < 16; i++)
			w[i] = (uint32_t(block[4 * i]) << 24) | (uint32_t(block[4 * i + 1]) << 16) | (uint32_t(block[4 * i + 2]) << 8) | uint32_t(block[4 * i + 3]);
		for (int i = 16; i < 64; i++) {
			const uint32_t s0 = _Rotate(w[i - 15], 7) ^ _Rotate(w[i - 15], 18) ^ (w[i - 15] >> 3);
			const uint32_t s1 = _Rotate(w[i - 2], 17) ^ _Rotate(w[i - 2], 19) ^ (w[i - 2] >> 10);
			w[i] = w[i - 16] + s0 + w[i - 7] + s1;
		}
		uint32_t a = fState[0], b = fState[1], c = fState[2], d = fState[3], e = fState[4], f = fState[5], g = fState[6], h = fState[7];
		for (int i = 0; i < 64; i++) {
			const uint32_t s1 = _Rotate(e, 6) ^ _Rotate(e, 11) ^ _Rotate(e, 25);
			const uint32_t choice = (e & f) ^ (~e & g);
			const uint32_t t1 = h + s1 + choice + k[i] + w[i];
			const uint32_t s0 = _Rotate(a, 2) ^ _Rotate(a, 13) ^ _Rotate(a, 22);
			const uint32_t majority = (a & b) ^ (a & c) ^ (b & c);
			const uint32_t t2 = s0 + majority;
			h = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
		}
		fState[0] += a; fState[1] += b; fState[2] += c; fState[3] += d; fState[4] += e; fState[5] += f; fState[6] += g; fState[7] += h;
	}

	uint32_t	fState[8];
	uint8_t		fBlock[64];
	size_t		fFill;
	uint64_t	fBytes;
};

}	// namespace hash
}	// namespace sen
