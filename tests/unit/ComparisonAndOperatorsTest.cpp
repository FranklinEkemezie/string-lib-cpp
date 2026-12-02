#include "TestHarness.hpp"
#include "String.cppm"

#include <print>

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

// Note: Ordering operators (<, <=, >, >=, <=>) and stream output (operator<<)
// cannot be included directly in this file because:
//   1. String.cppm declares `auto operator<=>(...)` without a definition in the header,
//      causing a compile error ("use before deduction of auto") in consumers.
//   2. `operator<<(std::ostream&, const String&)` required by TRS 4.7 is not declared.
// See tests/compile_checks/ for dedicated compiler diagnostic checks covering both.

int main()
{
    return test_harness::runAllTests("Comparison & Operator Tests");
}
