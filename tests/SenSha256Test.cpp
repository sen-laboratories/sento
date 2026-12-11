/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 SEN Labs e.U.
 */

/** Tests of SenSha256.h with the vectors of FIPS 180-4. Plain C++, no Haiku API. */

#include "TestHarness.h"
#include "../src/cpp/include/SenSha256.h"

using sen::hash::Sha256;

TEST(TheVectorsOfTheStandard)
{
	CHECK_STR(Sha256::Of(""), "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
	CHECK_STR(Sha256::Of("abc"), "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
	CHECK_STR(Sha256::Of("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq"), "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
}

TEST(AMillionAsInPieces)
{
	// a million times "a", fed in pieces of every size that cross the blocks of 64 bytes
	Sha256 hasher;
	const std::string piece(997, 'a');
	size_t left = 1000000;
	while (left > 0) {
		const size_t take = left < piece.size() ? left : piece.size();
		hasher.Update(piece.data(), take);
		left -= take;
	}
	CHECK_STR(hasher.Finish(), "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
	// the hasher can be used again after Finish
	hasher.Update("abc", 3);
	CHECK_STR(hasher.Finish(), "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
}

TEST_MAIN()
