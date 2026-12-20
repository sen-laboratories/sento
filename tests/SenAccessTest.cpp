/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 SEN Labs e.U.
 */

/** Tests of SenAccess.h: the access levels and how a stored text is read. Plain C++, no Haiku API. */

#include "TestHarness.h"
#include "../src/cpp/include/SenAccess.h"

using namespace sen::access;

TEST(NoValueIsPublic)
{
	CHECK_EQ(Parse(""), kPublic);
	CHECK_EQ(Parse("public"), kPublic);
	CHECK_EQ(Parse(" Public \n"), kPublic);
}

TEST(TheThreeLevelsAreRead)
{
	CHECK_EQ(Parse("restricted"), kRestricted);
	CHECK_EQ(Parse("private"), kPrivate);
}

TEST(TermsOfTheEuAreRead)
{
	CHECK_EQ(Parse("PUBLIC"), kPublic);
	CHECK_EQ(Parse("RESTRICTED"), kRestricted);
	CHECK_EQ(Parse("NON_PUBLIC"), kPrivate);
	CHECK_EQ(Parse("http://publications.europa.eu/resource/authority/access-right/NON_PUBLIC"), kPrivate);
	CHECK_EQ(Parse("http://publications.europa.eu/resource/authority/access-right/PUBLIC"), kPublic);
}

TEST(WhatNobodyCanPlaceIsPrivate)
{
	CHECK_EQ(Parse("secret"), kPrivate);
	CHECK_EQ(Parse("1"), kPrivate);
}

TEST(KeysAndTermsRoundTrip)
{
	for (Level level : {kPublic, kRestricted, kPrivate})
		CHECK_EQ(Parse(Key(level)), level);
	CHECK_STR(Term(kPrivate), "NON_PUBLIC");
	CHECK_STR(Term(kRestricted), "RESTRICTED");
	CHECK_STR(Term(kPublic), "PUBLIC");
}

TEST(SetsOfLevels)
{
	CHECK(Allowed(kOnlyPublic, kPublic));
	CHECK(!Allowed(kOnlyPublic, kRestricted));
	CHECK(!Allowed(kOnlyPublic, kPrivate));
	CHECK(Allowed(kAllLevels, kPrivate));
	CHECK(Allowed(Bit(kPublic) | Bit(kRestricted), kRestricted));
	CHECK(!Allowed(Bit(kPublic) | Bit(kRestricted), kPrivate));
}

TEST_MAIN()
