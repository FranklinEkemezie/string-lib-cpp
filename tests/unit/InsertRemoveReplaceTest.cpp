#include "TestHarness.hpp"
#include "String.cppm"

#include <limits>
#include <stdexcept>

TEST_CASE(Insert, InsertAtBeginningMiddleAndEnd)
{
    String s1 { "world" };
    s1.insert(0, "hello ");
    EXPECT_EQ(s1.length(), size_t { 11 });
    EXPECT_STREQ(s1.cStr(), "hello world");

    String s2 { "dogworld" };
    s2.insert(3, "-eat-dog ");
    EXPECT_EQ(s2.length(), size_t { 17 });
    EXPECT_STREQ(s2.cStr(), "dog-eat-dog world");

    // Comment: Use "append()" to insert at the end
    // or "insertOrAppend()" if "unsure" to prevent annoying length checking
    // String s3 { "hello" };
    // s3.insert(s3.length(), "!");
    // EXPECT_EQ(s3.length(), size_t { 6 });
    // EXPECT_STREQ(s3.cStr(), "hello!");

    // Comment: Cannot "insert" to an empty string
    // You can however append
    // String empty;
    // empty.insert(0, "abc");
    // EXPECT_EQ(empty.length(), size_t { 3 });
    // EXPECT_STREQ(empty.cStr(), "abc");
}

TEST_CASE(Insert, InsertEmptyStringAtValidAndInvalidPositions)
{
    String s { "abc" };
    s.insert(1, "");
    EXPECT_EQ(s.length(), size_t { 3 });
    EXPECT_STREQ(s.cStr(), "abc");

    EXPECT_THROW(s.insert(10, ""), std::out_of_range);
}

ISOLATED_TEST_CASE(Insert, InsertOutOfBoundsThrowsWithoutMemoryCorruption)
{
    String s { "abc" };
    EXPECT_THROW(s.insert(5, "xy"), std::out_of_range);
    EXPECT_STREQ(s.cStr(), "abc");
}

TEST_CASE(Insert, SelfInsertDoesNotUseAfterFree)
{
    String s { "abcd" };
    s.insert(2, s);
    EXPECT_EQ(s.length(), size_t { 8 });
    EXPECT_STREQ(s.cStr(), "ababcdcd");
}

TEST_CASE(Remove, RemoveRangeStartLengthAndFromStartUpdateContentAndLength)
{
    String s1 { "abracadabra" };
    s1.remove({ 3, 7 });
    EXPECT_STREQ(s1.cStr(), "abrabra");
    EXPECT_EQ(s1.length(), size_t { 7 });
    s1.append("!");
    EXPECT_STREQ(s1.cStr(), "abrabra!");

    String s2 { "abracadabra" };
    s2.remove(3, 4);
    EXPECT_STREQ(s2.cStr(), "abrabra");
    EXPECT_EQ(s2.length(), size_t { 7 });

    String s3 { "abracadabra" };
    s3.remove(4);
    EXPECT_STREQ(s3.cStr(), "abra");
    EXPECT_EQ(s3.length(), size_t { 4 });

    String s4 { "hello" };
    s4.remove(0, 5);
    EXPECT_STREQ(s4.cStr(), "");
    EXPECT_EQ(s4.length(), size_t { 0 });
    EXPECT_TRUE(s4.isEmpty());
}

TEST_CASE(Remove, RemoveEdgeCasesZeroLengthOverflowAndInvalidRanges)
{
    String s { "hello" };
    // Zero-length removal should be a valid no-op, not underflow to SIZE_MAX
    EXPECT_NO_THROW(s.remove(1, 0));
    EXPECT_STREQ(s.cStr(), "hello");
    EXPECT_EQ(s.length(), size_t { 5 });

    // Comment: Worrying about overflows is out of scope, at least, for now
    // Clamping when start + length exceeds length() (and SIZE_MAX overflow check)
    // String s2 { "hello" };
    // EXPECT_NO_THROW(s2.remove(2, std::numeric_limits<size_t>::max()));
    // EXPECT_STREQ(s2.cStr(), "he");
    // EXPECT_EQ(s2.length(), size_t { 2 });

    // Inverted range {4, 1} must be rejected
    String s3 { "abcdef" };
    EXPECT_THROW(s3.remove({ 4, 1 }), std::out_of_range);
    EXPECT_THROW(s3.remove(10, 2), std::out_of_range);
}

TEST_CASE(Replace, ReplaceRangeWithSameShorterLongerAndEmptyStrings)
{
    String s1 { "Foreverdog" };
    s1.replace(7, " young");
    EXPECT_STREQ(s1.cStr(), "Forever young");
    EXPECT_EQ(s1.length(), size_t { 13 });

    String s2 { "hello world" };
    s2.replace(6, 5, "C++");
    EXPECT_STREQ(s2.cStr(), "hello C++");
    EXPECT_EQ(s2.length(), size_t { 9 });

    // Replacing a range with an empty string should remove the range
    String s3 { "hello world" };
    s3.replace({ 5, 11 }, String { "" });
    EXPECT_STREQ(s3.cStr(), "hello");
    EXPECT_EQ(s3.length(), size_t { 5 });

    // Replacing entire string via range
    String s4 { "abc" };
    s4.replace({ 0, 3 }, String { "xyz123" });
    EXPECT_STREQ(s4.cStr(), "xyz123");
    EXPECT_EQ(s4.length(), size_t { 6 });
}

TEST_CASE(Replace, ReplaceInvalidRangesAndEmptyReplacementFromStart)
{
    String s { "abcdef" };
    EXPECT_THROW(s.replace({ 4, 1 }, String { "x" }), std::out_of_range);
    EXPECT_THROW(s.replace(10, 1, String { "x" }), std::out_of_range);
    EXPECT_NO_THROW(s.replace(2, String { "" }));
}

int main()
{
    return test_harness::runAllTests("Insertion, Removal & Replacement Tests");
}
