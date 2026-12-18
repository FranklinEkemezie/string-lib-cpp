#include "TestHarness.hpp"
#include "String.cppm"

#include <limits>
#include <stdexcept>
#include <string>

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

TEST_CASE(Insert, InsertAtEndAndIntoEmptyStringAreRejected)
{
    String s { "abc" };
    EXPECT_THROW(s.insert(s.length(), String { "!" }), std::out_of_range);
    EXPECT_THROW(s.insert(s.length(), String { "" }), std::out_of_range);
    EXPECT_STREQ(s.cStr(), "abc");

    String empty;
    EXPECT_THROW(empty.insert(0, String { "abc" }), std::out_of_range);
    EXPECT_THROW(empty.insert(0, String { "" }), std::out_of_range);
    EXPECT_TRUE(empty.isEmpty());
}

TEST_CASE(Insert, InsertOrAppendAtAndPastEndAppends)
{
    String s { "abc" };
    s.insertOrAppend(s.length(), String { "!" });
    EXPECT_STREQ(s.cStr(), "abc!");

    s.insertOrAppend(100, String { "?" });
    EXPECT_STREQ(s.cStr(), "abc!?");

    s.insertOrAppend(1, String { "X" });
    EXPECT_STREQ(s.cStr(), "aXbc!?");

    String empty;
    empty.insertOrAppend(0, String { "abc" });
    EXPECT_STREQ(empty.cStr(), "abc");
    empty.insertOrAppend(10, String { "!" });
    EXPECT_STREQ(empty.cStr(), "abc!");

    String self { "xy" };
    self.insertOrAppend(self.length(), self);
    EXPECT_STREQ(self.cStr(), "xyxy");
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

TEST_CASE(Remove, InvalidRangeDiagnosticsUseHalfOpenNotation)
{
    String s { "abcdef" };
    bool caught = false;
    try
    {
        s.remove({ 4, 1 });
    }
    catch (const std::out_of_range& e)
    {
        caught = true;
        const std::string message { e.what() };
        EXPECT_NE(message.find("[start, end)"), std::string::npos);
        EXPECT_EQ(message.find("(start, end]"), std::string::npos);
        EXPECT_NE(message.find("less than or equal to"), std::string::npos);
    }
    EXPECT_TRUE(caught);

    EXPECT_THROW(s.remove({ 0, 7 }), std::out_of_range);
    EXPECT_THROW(s.remove({ 6, 6 }), std::out_of_range);
    EXPECT_NO_THROW(s.remove({ 2, 2 }));
    EXPECT_STREQ(s.cStr(), "abcdef");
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

TEST_CASE(Replace, StartOverloadRemovesReplacementLengthCharacters)
{
    String s { "abcdef" };
    s.replace(1, String { "XY" });
    EXPECT_STREQ(s.cStr(), "aXYdef");
    EXPECT_EQ(s.length(), size_t { 6 });

    String truncated { "abc" };
    truncated.replace(1, String { "WXYZ" });
    EXPECT_STREQ(truncated.cStr(), "aWXYZ");
    EXPECT_EQ(truncated.length(), size_t { 5 });
}

TEST_CASE(Replace, RangeEndingAtEndAppendsReplacement)
{
    String s { "abc" };
    s.replace({ 2, 3 }, String { "XYZ" });
    EXPECT_STREQ(s.cStr(), "abXYZ");
    EXPECT_EQ(s.length(), size_t { 5 });
}

int main()
{
    return test_harness::runAllTests("Insertion, Removal & Replacement Tests");
}
