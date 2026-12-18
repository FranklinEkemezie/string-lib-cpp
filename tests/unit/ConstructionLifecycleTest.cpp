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
    // TRS 4.1: Construction from a null pointer must throw std::invalid_argument
    // rather than dereferencing the pointer.
    EXPECT_THROW({
        String s { static_cast<const char*>(nullptr) };
        (void)s;
    }, std::invalid_argument);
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
    EXPECT_THROW(s = static_cast<const char*>(nullptr), std::invalid_argument);
    EXPECT_STREQ(s.cStr(), "initial");
}

TEST_CASE(Lifecycle, EmptyCStringAssignmentToDefaultMovedFromAndClearedStrings)
{
    String defaultString;
    defaultString = "";
    EXPECT_EQ(defaultString.length(), size_t { 0 });
    EXPECT_TRUE(defaultString.isEmpty());
    EXPECT_STREQ(defaultString.cStr(), "");
    defaultString = "reusable";
    EXPECT_STREQ(defaultString.cStr(), "reusable");

    String movedFrom { "owned" };
    String movedInto { std::move(movedFrom) };
    movedFrom = "";
    EXPECT_TRUE(movedFrom.isEmpty());
    EXPECT_STREQ(movedFrom.cStr(), "");
    movedFrom = "restored";
    EXPECT_STREQ(movedFrom.cStr(), "restored");
    EXPECT_STREQ(movedInto.cStr(), "owned");

    String cleared { "temporary" };
    cleared.clear();
    cleared = "";
    EXPECT_TRUE(cleared.isEmpty());
    EXPECT_STREQ(cleared.cStr(), "");
}

TEST_CASE(Lifecycle, CStringAssignmentReusesOwnedBufferWhenCapacitySuffices)
{
    String s { "abcdefgh" };
    const char* initialBuffer = s.cStr();

    s = "short";
    EXPECT_STREQ(s.cStr(), "short");
    EXPECT_EQ(s.cStr(), initialBuffer);

    // A value of length capacity - 1 must still leave room for the terminator.
    String exact { "abc" };
    const char* exactBuffer = exact.cStr();
    exact = "xyz";
    EXPECT_STREQ(exact.cStr(), "xyz");
    EXPECT_EQ(exact.cStr(), exactBuffer);
    EXPECT_EQ(exact.cStr()[3], '\0');

    // Growth assignment still updates content and terminator.
    exact = "wxyz";
    EXPECT_STREQ(exact.cStr(), "wxyz");
    EXPECT_EQ(exact.length(), size_t { 4 });
    EXPECT_EQ(exact.cStr()[4], '\0');

    const char* grownBuffer = exact.cStr();
    exact = "ab";
    EXPECT_STREQ(exact.cStr(), "ab");
    EXPECT_EQ(exact.cStr(), grownBuffer);
}

ISOLATED_TEST_CASE(Lifecycle, OverlappingCStringAssignmentUsesMemmove)
{
    String suffix { "hello" };
    suffix = suffix.cStr() + 2;
    EXPECT_STREQ(suffix.cStr(), "llo");
    EXPECT_EQ(suffix.length(), size_t { 3 });

    String exact { "hello" };
    exact = exact.cStr();
    EXPECT_STREQ(exact.cStr(), "hello");
    EXPECT_EQ(exact.length(), size_t { 5 });
}

TEST_CASE(Lifecycle, SubStringResultRecordsOwnedCapacityForReuse)
{
    const String base { "0123456789" };
    String slice = base.subString(2, 5);
    EXPECT_STREQ(slice.cStr(), "23456");

    const char* sliceBuffer = slice.cStr();
    slice = "abcde";
    EXPECT_STREQ(slice.cStr(), "abcde");
    EXPECT_EQ(slice.cStr(), sliceBuffer);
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
