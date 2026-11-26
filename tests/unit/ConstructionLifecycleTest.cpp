#include "TestHarness.hpp"
#include "String.cppm"

#include <cstring>
#include <memory>
#include <stdexcept>
#include <utility>

TEST_CASE(Construction, DefaultConstructionProducesValidEmptyString)
{
    String s;
    EXPECT_EQ(s.length(), size_t { 0 });
    EXPECT_TRUE(s.isEmpty());
    EXPECT_TRUE(!s);
    EXPECT_STREQ(s.cStr(), "");
}

TEST_CASE(Construction, CStringConstructionEmptyAndStandard)
{
    String empty { "" };
    EXPECT_EQ(empty.length(), size_t { 0 });
    EXPECT_TRUE(empty.isEmpty());
    EXPECT_STREQ(empty.cStr(), "");

    String hello { "Hello, World! 123\t\n" };
    EXPECT_EQ(hello.length(), size_t { 19 });
    EXPECT_FALSE(hello.isEmpty());
    EXPECT_FALSE(!hello);
    EXPECT_STREQ(hello.cStr(), "Hello, World! 123\t\n");
}

TEST_CASE(Construction, CStringConstructionPowerOfTwoBoundaryLengths)
{
    const char* samples[] { "a", "ab", "abcd", "abcdefgh", "0123456789abcdef" };
    const size_t lengths[] { 1, 2, 4, 8, 16 };

    for (size_t i { 0 }; i < 5; ++i)
    {
        String s { samples[i] };
        EXPECT_EQ(s.length(), lengths[i]);
        EXPECT_STREQ(s.cStr(), samples[i]);
        EXPECT_EQ(s.cStr()[lengths[i]], '\0');
    }
}

ISOLATED_TEST_CASE(Construction, NullCStringPolicyDoesNotCrashWithUB)
{
    // TRS 4.1: Construction from a null pointer must have a clearly documented policy
    // and must not result in undefined behaviour through accidental dereferencing.
    try
    {
        String s { static_cast<const char*>(nullptr) };
        EXPECT_EQ(s.length(), size_t { 0 });
        EXPECT_TRUE(s.isEmpty());
        EXPECT_STREQ(s.cStr(), "");
    }
    catch (const std::exception&)
    {
        // Throwing a well-defined exception is also a valid documented policy.
    }
}

TEST_CASE(Lifecycle, CopyConstructionProvidesIndependentOwnership)
{
    String original { "abcdef" };
    String copy { original };

    EXPECT_EQ(copy.length(), original.length());
    EXPECT_STREQ(copy.cStr(), "abcdef");

    copy.setCharAt(0, 'Z');
    EXPECT_STREQ(copy.cStr(), "Zbcdef");
    EXPECT_STREQ(original.cStr(), "abcdef");

    original.append("gh");
    EXPECT_STREQ(original.cStr(), "abcdefgh");
    EXPECT_STREQ(copy.cStr(), "Zbcdef");
}

TEST_CASE(Lifecycle, DestructionOrderDoesNotInvalidateOtherCopies)
{
    auto p1 = std::make_unique<String>("independent");
    auto p2 = std::make_unique<String>(*p1);

    p1.reset();
    EXPECT_EQ(p2->length(), size_t { 11 });
    EXPECT_STREQ(p2->cStr(), "independent");
    p2->append("!");
    EXPECT_STREQ(p2->cStr(), "independent!");
}

TEST_CASE(Lifecycle, CopyAssignmentOverExistingAndSelfAssignment)
{
    String a { "short" };
    String b { "much longer string value" };

    a = b;
    EXPECT_STREQ(a.cStr(), "much longer string value");
    EXPECT_EQ(a.length(), size_t { 24 });

    b = "tiny";
    EXPECT_STREQ(b.cStr(), "tiny");
    EXPECT_STREQ(a.cStr(), "much longer string value");

    // Self-copy assignment (via alias to avoid -Wself-assign-overloaded)
    String& alias = a;
    a = alias;
    EXPECT_STREQ(a.cStr(), "much longer string value");
    EXPECT_EQ(a.length(), size_t { 24 });
}

ISOLATED_TEST_CASE(Lifecycle, NullCStringAssignmentDoesNotCrashWithUB)
{
    String s { "initial" };
    try
    {
        s = static_cast<const char*>(nullptr);
        EXPECT_TRUE(s.isEmpty());
        EXPECT_STREQ(s.cStr(), "");
    }
    catch (const std::exception&)
    {
    }
}

TEST_CASE(Lifecycle, MoveConstructionTransfersOwnershipAndLeavesSourceValid)
{
    String src { "movable payload" };
    String dst { std::move(src) };

    EXPECT_STREQ(dst.cStr(), "movable payload");
    EXPECT_EQ(dst.length(), size_t { 15 });

    // Moved-from object must remain valid and safely usable/destructible
    EXPECT_EQ(src.length(), size_t { 0 });
    EXPECT_TRUE(src.isEmpty());
    EXPECT_STREQ(src.cStr(), "");

    String copyOfMoved { src };
    EXPECT_TRUE(copyOfMoved.isEmpty());
    EXPECT_STREQ(copyOfMoved.cStr(), "");

    src = "reassigned";
    EXPECT_STREQ(src.cStr(), "reassigned");
}

TEST_CASE(Lifecycle, MoveAssignmentAndSelfMoveAssignment)
{
    String src { "resource" };
    String dst { "previous content" };

    dst = std::move(src);
    EXPECT_STREQ(dst.cStr(), "resource");
    EXPECT_TRUE(src.isEmpty());
    EXPECT_STREQ(src.cStr(), "");

    // Self-move assignment
    String& alias = dst;
    dst = std::move(alias);
    EXPECT_STREQ(dst.cStr(), "resource");
    EXPECT_EQ(dst.length(), size_t { 8 });
}

ISOLATED_TEST_CASE(Lifecycle, ClearAndReuseOnMovedFromObjectRemainsSafe)
{
    String src { "owned" };
    String dst { std::move(src) };
    (void)dst;

    // Moved-from string has data_ == nullptr, capacity_ == 0.
    // clear() sets capacity_ = 1 without allocating, causing append("x") to dereference nullptr!
    src.clear();
    src.append("x");
    EXPECT_EQ(src.length(), size_t { 1 });
    EXPECT_STREQ(src.cStr(), "x");
}

TEST_CASE(Lifecycle, MemberAndFreeSwap)
{
    String a { "alpha" };
    String b { "beta-gamma" };

    a.swap(b);
    EXPECT_STREQ(a.cStr(), "beta-gamma");
    EXPECT_STREQ(b.cStr(), "alpha");

    swap(a, b);
    EXPECT_STREQ(a.cStr(), "alpha");
    EXPECT_STREQ(b.cStr(), "beta-gamma");

    a.swap(a);
    EXPECT_STREQ(a.cStr(), "alpha");
}

int main()
{
    return test_harness::runAllTests("Construction & Lifecycle Tests");
}
