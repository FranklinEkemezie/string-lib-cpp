#include "TestHarness.hpp"
#include "String.cppm"

#include <limits>
#include <stdexcept>

TEST_CASE(Search, SearchCharFoundAndNotFound)
{
    const String s { "Hallo" };

    auto foundFirst = s.search('H');
    EXPECT_TRUE(foundFirst.has_value());
    if (foundFirst) EXPECT_EQ(*foundFirst, size_t { 0 });

    auto foundDup = s.search('l');
    EXPECT_TRUE(foundDup.has_value());
    if (foundDup) EXPECT_EQ(*foundDup, size_t { 2 });

    auto foundLast = s.search('o');
    EXPECT_TRUE(foundLast.has_value());
    if (foundLast) EXPECT_EQ(*foundLast, size_t { 4 });

    // Not found must return std::nullopt, NOT engaged optional{0}!
    auto notFound = s.search('z');
    EXPECT_FALSE(notFound.has_value());

    const String empty;
    EXPECT_THROW({
        auto inEmpty = empty.search('a');
        EXPECT_FALSE(inEmpty.has_value());
    }, std::out_of_range);
}

TEST_CASE(Search, SearchSubstringFoundAndNotFound)
{
    const String s { "Everyone" };

    auto found = s.search("yon");
    EXPECT_TRUE(found.has_value());
    if (found) EXPECT_EQ(*found, size_t { 4 });

    auto foundStr = s.search(String { "Every" });
    EXPECT_TRUE(foundStr.has_value());
    if (foundStr) EXPECT_EQ(*foundStr, size_t { 0 });

    // Not found must return std::nullopt, NOT engaged optional{0}
    auto notFound = s.search("xyz");
    EXPECT_FALSE(notFound.has_value());

    auto notFoundStr = s.search(String { "xyz" });
    EXPECT_FALSE(notFoundStr.has_value());
}

TEST_CASE(Search, SearchPartialMatchAtEndDoesNotReadOutOfBoundsOrThrow)
{
    const String s { "dog" };
    // Partial match "og" at index 1 followed by mismatch 'x' reaches i+j == length().
    // Must return std::nullopt, not throw std::out_of_range from getCharAt(3)!
    EXPECT_NO_THROW({
        auto res = s.search("ogx");
        EXPECT_FALSE(res.has_value());
    });

    // Needle longer than haystack
    EXPECT_NO_THROW({
        auto res = s.search("doghouse");
        EXPECT_FALSE(res.has_value());
    });
}

TEST_CASE(Search, CharacterSearchFromStartPositionAndBounds)
{
    const String s { "abracadabra" };

    auto first = s.search(0, 'a');
    EXPECT_TRUE(first.has_value());
    if (first) EXPECT_EQ(*first, size_t { 0 });

    auto afterStart = s.search(1, 'a');
    EXPECT_TRUE(afterStart.has_value());
    if (afterStart) EXPECT_EQ(*afterStart, size_t { 3 });

    auto fromMid = s.search(5, 'a');
    EXPECT_TRUE(fromMid.has_value());
    if (fromMid) EXPECT_EQ(*fromMid, size_t { 5 });

    auto fromNearEnd = s.search(9, 'a');
    EXPECT_TRUE(fromNearEnd.has_value());
    if (fromNearEnd) EXPECT_EQ(*fromNearEnd, size_t { 10 });

    auto last = s.search(10, 'a');
    EXPECT_TRUE(last.has_value());
    if (last) EXPECT_EQ(*last, size_t { 10 });

    auto missing = s.search(1, 'z');
    EXPECT_FALSE(missing.has_value());

    EXPECT_THROW(s.search(s.length(), 'a'), std::out_of_range);
    EXPECT_THROW(s.search(std::numeric_limits<size_t>::max(), 'a'), std::out_of_range);
}

TEST_CASE(Search, CharacterSearchTreatsInteriorNullsAsContent)
{
    String s { "abc" };
    s.setCharAt(1, '\0');

    auto afterNull = s.search('c');
    EXPECT_TRUE(afterNull.has_value());
    if (afterNull) EXPECT_EQ(*afterNull, size_t { 2 });

    auto nullChar = s.search('\0');
    EXPECT_TRUE(nullChar.has_value());
    if (nullChar) EXPECT_EQ(*nullChar, size_t { 1 });

    auto afterNullFromOne = s.search(1, 'c');
    EXPECT_TRUE(afterNullFromOne.has_value());
    if (afterNullFromOne) EXPECT_EQ(*afterNullFromOne, size_t { 2 });

    auto nullAfterNull = s.search(2, '\0');
    EXPECT_FALSE(nullAfterNull.has_value());

    auto cFromTwo = s.search(2, 'c');
    EXPECT_TRUE(cFromTwo.has_value());
    if (cFromTwo) EXPECT_EQ(*cFromTwo, size_t { 2 });
}

TEST_CASE(Search, EmptyStringSearchOverloadsThrowOutOfRange)
{
    const String empty;

    EXPECT_THROW(empty.search('a'), std::out_of_range);
    EXPECT_THROW(empty.search(0, 'a'), std::out_of_range);
    EXPECT_THROW(empty.search("a"), std::out_of_range);
    EXPECT_THROW(empty.search(String { "a" }), std::out_of_range);
    EXPECT_THROW(empty.search(std::pair<size_t, size_t> { 0, 0 }, "a"), std::out_of_range);
    EXPECT_THROW(empty.search(0, 1, "a"), std::out_of_range);
    EXPECT_THROW(empty.search(0, "a"), std::out_of_range);
}

TEST_CASE(Search, SearchEmptyStringAndEmptyTargetAndEndPosition)
{
    // TRS 4.6: Defined behaviour for empty search targets, empty strings,
    // and searches beginning at the end of a string.
    // Comment: You should not search empty strings as any specified range or index
    // is outside of accepted range. You can check if the string is empty before proceeding.
    // In summary, throwing error is the defined/expected behaviour when an index
    // or index range is outside of the accepted range.

    const String empty;
    EXPECT_THROW({
        auto res = empty.search("a");
        EXPECT_FALSE(res.has_value());
    }, std::out_of_range);
    EXPECT_THROW({
        auto res = empty.search("");
        (void)res;
    }, std::out_of_range);

    const String s { "hello" };
    EXPECT_NO_THROW({
        auto res = s.search("");
        EXPECT_TRUE(res.has_value());
        if (res) EXPECT_EQ(*res, size_t { 0 });
    });

    // Comment: This is expected behaviour. The index is out of range,
    // so an exception is thrown
    EXPECT_THROW({
        auto res = s.search(s.length(), "o");
        EXPECT_FALSE(res.has_value());
    }, std::out_of_range);
}

TEST_CASE(Search, SearchWithinRangeRespectsUpperBound)
{
    const String s { "abracadabra" };

    // "cad" is at indices 4..6; searching range {0, 5} must NOT match past index 5
    auto outsideRange = s.search(std::pair<size_t, size_t> { 0, 6 }, "cad");
    EXPECT_FALSE(outsideRange.has_value());

    // Searching range {4, 6} should match at index 4
    auto insideRange = s.search(std::pair<size_t, size_t> { 4, 7 }, "cad");
    EXPECT_TRUE(insideRange.has_value());
    if (insideRange) EXPECT_EQ(*insideRange, size_t { 4 });

    // Zero-length search range must not underflow
    EXPECT_NO_THROW({
        auto zeroLen = s.search(2, 0, "r");
        EXPECT_FALSE(zeroLen.has_value());
    });

    // Inverted range must throw invalid_argument
    EXPECT_THROW(s.search(std::pair<size_t, size_t> { 6, 3 }, "a"), std::out_of_range);

    // Range end beyond the string length must be rejected
    EXPECT_THROW(s.search(std::pair<size_t, size_t> { 0, 12 }, "a"), std::out_of_range);
}

ISOLATED_TEST_CASE(Search, NullCStringSearchDoesNotCrashWithUB)
{
    const String s { "hello" };
    EXPECT_THROW(s.search(static_cast<const char*>(nullptr)), std::invalid_argument);
    EXPECT_THROW(
        s.search(std::pair<size_t, size_t> { 0, 5 }, static_cast<const char*>(nullptr)),
        std::invalid_argument
    );
    EXPECT_THROW(s.search(0, 5, static_cast<const char*>(nullptr)), std::invalid_argument);
    EXPECT_THROW(s.search(0, static_cast<const char*>(nullptr)), std::invalid_argument);
}

TEST_CASE(SubString, ExtractSubstringsValidBoundariesAndClamping)
{
    const String s { "dog" };
    String sub = s.subString(1, 2);
    EXPECT_EQ(sub.length(), size_t { 2 });
    EXPECT_STREQ(sub.cStr(), "og");

    String full = s.subString({ 0, 3 });
    EXPECT_STREQ(full.cStr(), "dog");

    // Clamping past end (and SIZE_MAX overflow check)
    String clamped = s.subString(1, 100);
    EXPECT_STREQ(clamped.cStr(), "og");

    String maxLen = s.subString(1, std::numeric_limits<size_t>::max());
    EXPECT_STREQ(maxLen.cStr(), "og");

    // Zero-length substrings (including at index 0) should produce valid empty string, not underflow
    EXPECT_NO_THROW({
        String zeroAt0 = s.subString(0, 0);
        EXPECT_TRUE(zeroAt0.isEmpty());
        EXPECT_STREQ(zeroAt0.cStr(), "");

        String zero = s.subString(1, 0);
        EXPECT_TRUE(zero.isEmpty());
        EXPECT_STREQ(zero.cStr(), "");
    });
}

TEST_CASE(SubString, InvalidRangesThrowInvalidArgument)
{
    const String s { "abcdef" };
    EXPECT_THROW(s.subString({ 4, 1 }), std::out_of_range);
    EXPECT_THROW(s.subString(10, 2), std::out_of_range);

    // Comment: This is okay. It's an empty range, just like [2, 2) or (5, 5]
    const String empty;
    EXPECT_THROW(empty.subString({ 0, 0 }), std::out_of_range);
}

int main()
{
    return test_harness::runAllTests("Searching & Substring Tests");
}
