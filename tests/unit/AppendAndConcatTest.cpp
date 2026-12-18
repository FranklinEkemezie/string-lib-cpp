#include "TestHarness.hpp"
#include "String.cppm"

#include <stdexcept>

TEST_CASE(Append, AppendStringCStringAndCharToEmptyAndNonEmpty)
{
    String s;
    s.append(String { "Hello" })
     .append(", ")
     .append(String { "World" })
     .append('!');

    EXPECT_EQ(s.length(), size_t { 13 });
    EXPECT_STREQ(s.cStr(), "Hello, World!");

    // Appending empty values must not corrupt content
    s.append(String { "" }).append("");
    EXPECT_EQ(s.length(), size_t { 13 });
    EXPECT_STREQ(s.cStr(), "Hello, World!");
}

TEST_CASE(Append, AppendToEmptyString)
{
    String a;
    a.append('A');
    EXPECT_EQ(a.length(), size_t { 1 });
    EXPECT_STREQ(a.cStr(), "A");

    String b;
    b.append("xyz");
    EXPECT_EQ(b.length(), size_t { 3 });
    EXPECT_STREQ(b.cStr(), "xyz");

    String c;
    c.append(String { "abc" });
    EXPECT_EQ(c.length(), size_t { 3 });
    EXPECT_STREQ(c.cStr(), "abc");
}

TEST_CASE(Append, SelfAppendDoesNotUseAfterFree)
{
    // "hello" (len 5, cap 8) -> "hellohello" (len 10) triggers reallocation.
    // append(str.cStr()) must not read freed data_ after resize()!
    String s { "hello" };
    s.append(s);
    EXPECT_EQ(s.length(), size_t { 10 });
    EXPECT_STREQ(s.cStr(), "hellohello");

    String s2 { "abcd" };
    s2 += s2;
    EXPECT_EQ(s2.length(), size_t { 8 });
    EXPECT_STREQ(s2.cStr(), "abcdabcd");
}

ISOLATED_TEST_CASE(Append, NullCStringAppendDoesNotCrashWithUB)
{
    String s { "base" };
    EXPECT_THROW(s.append(static_cast<const char*>(nullptr)), std::invalid_argument);
    EXPECT_STREQ(s.cStr(), "base");
}

TEST_CASE(Append, AppendPreservesInteriorNullCharacters)
{
    String source { "abc" };
    source.setCharAt(1, '\0');

    String target { "x" };
    target.append(source);

    EXPECT_EQ(target.length(), size_t { 4 });
    EXPECT_EQ(target.getCharAt(0), 'x');
    EXPECT_EQ(target.getCharAt(1), 'a');
    EXPECT_EQ(target.getCharAt(2), '\0');
    EXPECT_EQ(target.getCharAt(3), 'c');
}

TEST_CASE(Append, RepeatedGrowthAcrossPowerOfTwoBoundaries)
{
    String s;
    for (int i { 0 }; i < 65; ++i)
    {
        s.append('a');
        EXPECT_EQ(s.length(), static_cast<size_t>(i + 1));
        EXPECT_EQ(s.cStr()[i], 'a');
        EXPECT_EQ(s.cStr()[i + 1], '\0');
    }
}

TEST_CASE(Concat, StaticConcatAndPlusOperator)
{
    const String a { "dog" };
    const String b { "world" };
    const String empty;

    String c1 = String::concat(a, b);
    EXPECT_STREQ(c1.cStr(), "dogworld");
    EXPECT_EQ(c1.length(), size_t { 8 });

    String c2 = a + b;
    EXPECT_TRUE(c2 == c1);
    EXPECT_TRUE(c2 == (String { a }.append(b)));

    String aPlusEmpty = a + empty;
    String emptyPlusB = empty + b;
    String emptyPlusEmpty = empty + empty;
    EXPECT_STREQ(aPlusEmpty.cStr(), "dog");
    EXPECT_STREQ(emptyPlusB.cStr(), "world");
    EXPECT_STREQ(emptyPlusEmpty.cStr(), "");
    EXPECT_STREQ(a.cStr(), "dog");
    EXPECT_STREQ(b.cStr(), "world");
}

TEST_CASE(Concat, CompoundAssignmentOperator)
{
    String s { "Forever" };
    s += String { "dog" };
    EXPECT_EQ(s.length(), size_t { 10 });
    EXPECT_STREQ(s.cStr(), "Foreverdog");

    s += String { "" };
    EXPECT_EQ(s.length(), size_t { 10 });
    EXPECT_STREQ(s.cStr(), "Foreverdog");
}

int main()
{
    return test_harness::runAllTests("Appending & Concatenation Tests");
}
