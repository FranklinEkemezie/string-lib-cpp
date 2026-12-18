#include "TestHarness.hpp"
#include "String.cppm"

#include <compare>
#include <print>
#include <sstream>
#include <string>

TEST_CASE(Comparison, EqualityAndInequalityContentBased)
{
    const String empty1;
    const String empty2 { "" };
    const String a1 { "alpha" };
    const String a2 { "alpha" };
    const String prefix { "alp" };
    const String different { "aloha" };

    EXPECT_TRUE(empty1 == empty2);
    EXPECT_FALSE(empty1 != empty2);

    EXPECT_TRUE(a1 == a2);
    EXPECT_FALSE(a1 != a2);

    EXPECT_FALSE(a1 == prefix);
    EXPECT_TRUE(a1 != prefix);

    EXPECT_FALSE(a1 == different);
    EXPECT_TRUE(a1 != different);

    EXPECT_FALSE(empty1 == a1);
    EXPECT_TRUE(empty1 != a1);
}

TEST_CASE(Comparison, EqualityAfterMutationsAndClear)
{
    String s { "World" };
    s.clear();
    EXPECT_TRUE(s == String { "" });

    String r { "abracadabra" };
    r.remove({ 3, 7 });
    EXPECT_TRUE(r == String { "abrabra" });
}

TEST_CASE(Operators, LogicalNotOperator)
{
    String empty;
    EXPECT_TRUE(!empty);

    String nonEmpty { "x" };
    EXPECT_FALSE(!nonEmpty);

    nonEmpty.clear();
    EXPECT_TRUE(!nonEmpty);
}

TEST_CASE(Operators, AdditionMatchesConcatAndAppend)
{
    const String a { "Hello" };
    const String b { ", C++!" };

    String plus = a + b;
    String concat = String::concat(a, b);
    String appended { a };
    appended.append(b);

    EXPECT_TRUE(plus == concat);
    EXPECT_TRUE(plus == appended);
    EXPECT_STREQ(plus.cStr(), "Hello, C++!");
}

TEST_CASE(Comparison, EqualityPreservesInteriorNullCharacters)
{
    String a { "abc" };
    String b { "abd" };
    String same { "axc" };

    a.setCharAt(1, '\0');
    b.setCharAt(1, '\0');
    same.setCharAt(1, '\0');

    EXPECT_EQ(a.length(), size_t { 3 });
    EXPECT_EQ(a.getCharAt(0), 'a');
    EXPECT_EQ(a.getCharAt(1), '\0');
    EXPECT_EQ(a.getCharAt(2), 'c');

    EXPECT_FALSE(a == b);
    EXPECT_TRUE(a != b);

    EXPECT_TRUE(a == same);
    EXPECT_FALSE(a != same);

    String copy { a };
    EXPECT_TRUE(copy == a);
    EXPECT_EQ(copy.length(), size_t { 3 });
    EXPECT_EQ(copy.getCharAt(2), 'c');
}

TEST_CASE(Ordering, DistinctStringsUseLexicographicalOrder)
{
    const String apple { "apple" };
    const String banana { "banana" };
    const String same { "apple" };

    EXPECT_TRUE((apple <=> banana) == std::strong_ordering::less);
    EXPECT_TRUE((banana <=> apple) == std::strong_ordering::greater);
    EXPECT_TRUE((apple <=> same) == std::strong_ordering::equal);

    EXPECT_TRUE(apple < banana);
    EXPECT_TRUE(apple <= banana);
    EXPECT_FALSE(apple > banana);
    EXPECT_FALSE(apple >= banana);

    EXPECT_FALSE(banana < apple);
    EXPECT_FALSE(banana <= apple);
    EXPECT_TRUE(banana > apple);
    EXPECT_TRUE(banana >= apple);

    EXPECT_FALSE(apple < same);
    EXPECT_TRUE(apple <= same);
    EXPECT_FALSE(apple > same);
    EXPECT_TRUE(apple >= same);
}

TEST_CASE(Ordering, PrefixesOrderShorterFirst)
{
    const String shorter { "abc" };
    const String longer { "abcd" };

    EXPECT_TRUE((shorter <=> longer) == std::strong_ordering::less);
    EXPECT_TRUE((longer <=> shorter) == std::strong_ordering::greater);

    EXPECT_TRUE(shorter < longer);
    EXPECT_TRUE(shorter <= longer);
    EXPECT_FALSE(shorter > longer);
    EXPECT_FALSE(shorter >= longer);

    EXPECT_FALSE(longer < shorter);
    EXPECT_FALSE(longer <= shorter);
    EXPECT_TRUE(longer > shorter);
    EXPECT_TRUE(longer >= shorter);
}

TEST_CASE(Ordering, EmptyStringOrdersBeforeNonEmpty)
{
    const String empty;
    const String empty2 { "" };
    const String nonEmpty { "a" };

    EXPECT_TRUE((empty <=> empty2) == std::strong_ordering::equal);
    EXPECT_TRUE((empty <=> nonEmpty) == std::strong_ordering::less);
    EXPECT_TRUE((nonEmpty <=> empty) == std::strong_ordering::greater);

    EXPECT_TRUE(empty < nonEmpty);
    EXPECT_TRUE(empty <= nonEmpty);
    EXPECT_FALSE(empty > nonEmpty);
    EXPECT_FALSE(empty >= nonEmpty);

    EXPECT_FALSE(nonEmpty < empty);
    EXPECT_FALSE(nonEmpty <= empty);
    EXPECT_TRUE(nonEmpty > empty);
    EXPECT_TRUE(nonEmpty >= empty);
}

TEST_CASE(Ordering, OrderingAgreesWithEquality)
{
    const String values[] {
        String {},
        String { "a" },
        String { "ab" },
        String { "abc" },
        String { "abd" },
        String { "b" },
        String { "ba" },
    };

    for (const auto& lhs : values)
    {
        for (const auto& rhs : values)
        {
            const auto ordering = lhs <=> rhs;
            EXPECT_TRUE((ordering == std::strong_ordering::equal) == (lhs == rhs));
            EXPECT_TRUE((ordering != std::strong_ordering::equal) == (lhs != rhs));
        }
    }
}

TEST_CASE(Ordering, InteriorNullCharactersParticipateInOrdering)
{
    String a { "abc" };
    String b { "abd" };
    String same { "abc" };

    a.setCharAt(1, '\0');
    b.setCharAt(1, '\0');
    same.setCharAt(1, '\0');

    EXPECT_TRUE((a <=> b) == std::strong_ordering::less);
    EXPECT_TRUE(a < b);
    EXPECT_TRUE((b <=> a) == std::strong_ordering::greater);
    EXPECT_TRUE(b > a);
    EXPECT_TRUE((a <=> same) == std::strong_ordering::equal);
    EXPECT_TRUE(a == same);
}

TEST_CASE(Operators, StreamOutputWritesContentAndSupportsChaining)
{
    const String hello { "Hello" };
    const String world { "world" };

    std::ostringstream oss;
    oss << hello << ", " << world << '!';

    EXPECT_FALSE(oss.fail());
    EXPECT_EQ(oss.str(), std::string { "Hello, world!" });
}

TEST_CASE(Operators, StreamOutputPreservesInteriorNullCharacters)
{
    String s { "abc" };
    s.setCharAt(1, '\0');

    std::ostringstream oss;
    oss << s;

    const std::string output = oss.str();
    EXPECT_EQ(output.size(), size_t { 3 });
    if (output.size() == 3)
    {
        EXPECT_EQ(output[0], 'a');
        EXPECT_EQ(output[1], '\0');
        EXPECT_EQ(output[2], 'c');
    }
}

int main()
{
    return test_harness::runAllTests("Comparison & Operator Tests");
}
