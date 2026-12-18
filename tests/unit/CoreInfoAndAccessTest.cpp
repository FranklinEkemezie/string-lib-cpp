#include "TestHarness.hpp"
#include "String.cppm"

#include <stdexcept>
#include <type_traits>
#include <utility>

TEST_CASE(CoreInfo, LengthEmptyAndCStrOnConstString)
{
    const String empty;
    EXPECT_EQ(empty.length(), size_t { 0 });
    EXPECT_TRUE(empty.isEmpty());
    EXPECT_TRUE(!empty);
    EXPECT_STREQ(empty.cStr(), "");

    const String text { "Const text!" };
    EXPECT_EQ(text.length(), size_t { 11 });
    EXPECT_FALSE(text.isEmpty());
    EXPECT_FALSE(!text);
    EXPECT_STREQ(text.cStr(), "Const text!");
}

TEST_CASE(Access, GetAndSetCharAtValidIndices)
{
    String s { "Hello" };
    EXPECT_EQ(s.getCharAt(0), 'H');
    EXPECT_EQ(s.getCharAt(4), 'o');

    s.setCharAt(1, 'a');
    EXPECT_STREQ(s.cStr(), "Hallo");
    EXPECT_EQ(s.getCharAt(1), 'a');
}

TEST_CASE(Access, GetAndSetCharAtOutOfBoundsThrow)
{
    String empty;
    EXPECT_THROW(empty.getCharAt(0), std::out_of_range);
    EXPECT_THROW(empty.setCharAt(0, 'x'), std::out_of_range);

    String s { "abc" };
    EXPECT_THROW(s.getCharAt(3), std::out_of_range);
    EXPECT_THROW(s.getCharAt(100), std::out_of_range);
    EXPECT_THROW(s.setCharAt(3, 'z'), std::out_of_range);
    EXPECT_STREQ(s.cStr(), "abc");
}

TEST_CASE(Access, FirstAndLastValidAndEmptyBehavior)
{
    const String single { "X" };
    EXPECT_EQ(single.first(), 'X');
    EXPECT_EQ(single.last(), 'X');

    const String multi { "World" };
    EXPECT_EQ(multi.first(), 'W');
    EXPECT_EQ(multi.last(), 'd');

    const String empty;
    EXPECT_THROW(empty.first(), std::logic_error);
    // last() on empty string should consistently throw logic_error, not underflow length_ - 1
    EXPECT_THROW(empty.last(), std::logic_error);
}

TEST_CASE(Access, SubscriptOperatorReadWriteBoundsAndConstCorrectness)
{
    String s { "abracadabra" };
    EXPECT_EQ(s[0], 'a');
    EXPECT_EQ(s[10], 'a');
    s[1] = 'y';
    EXPECT_STREQ(s.cStr(), "ayracadabra");

    EXPECT_THROW(s[11], std::out_of_range);

    // TRS 6: Read-only access paths must prevent modification on const String objects.
    constexpr bool constSubscriptReturnsMutableRef =
        std::is_same_v<decltype(std::declval<const String&>()[0]), char&>;
    EXPECT_FALSE(constSubscriptReturnsMutableRef);
}

TEST_CASE(Modification, ClearResetsContentAndNullTerminator)
{
    String s { "World" };
    s.clear();

    EXPECT_EQ(s.length(), size_t { 0 });
    EXPECT_TRUE(s.isEmpty());
    EXPECT_STREQ(s.cStr(), "");
    EXPECT_TRUE(s == String { "" });

    // Reusing after clear must preserve valid storage and capacity
    s.append("New longer content after clear");
    EXPECT_EQ(s.length(), size_t { 30 });
    EXPECT_STREQ(s.cStr(), "New longer content after clear");
}

TEST_CASE(Modification, ClearAlreadyEmptyString)
{
    String empty;
    EXPECT_NO_THROW(empty.clear());
    EXPECT_TRUE(empty.isEmpty());
    EXPECT_STREQ(empty.cStr(), "");
}

TEST_CASE(Modification, ReplaceEntireContent)
{
    String s { "Original" };
    s.replace(String { "Replaced" });
    EXPECT_STREQ(s.cStr(), "Replaced");

    s.replace(String { "" });
    EXPECT_TRUE(s.isEmpty());
    EXPECT_STREQ(s.cStr(), "");
}

TEST_CASE(CoreInfo, StringDestructorIsNonVirtualValueType)
{
    EXPECT_FALSE(std::has_virtual_destructor_v<String>);
}

int main()
{
    return test_harness::runAllTests("Core Info & Character Access Tests");
}
