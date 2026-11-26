#include "TestHarness.hpp"
#include "String.cppm"

#include <cstring>
#include <utility>
#include <vector>

TEST_CASE(MemorySafety, RepeatedSubStringCallsDoNotLeak)
{
    const String base { "0123456789abcdefghijklmnopqrstuvwxyz" };
    for (int i { 0 }; i < 200; ++i)
    {
        String sub = base.subString(2, 10);
        EXPECT_EQ(sub.length(), size_t { 10 });
        EXPECT_STREQ(sub.cStr(), "23456789ab");
    }
}

TEST_CASE(MemorySafety, VectorReallocationExercisesCopyMoveAndDestruction)
{
    std::vector<String> items;
    for (int i { 0 }; i < 32; ++i)
    {
        String s { "item-" };
        s.append(static_cast<char>('A' + (i % 26)));
        items.push_back(std::move(s));
    }

    EXPECT_EQ(items.size(), size_t { 32 });
    EXPECT_STREQ(items[0].cStr(), "item-A");
    EXPECT_STREQ(items[25].cStr(), "item-Z");

    std::vector<String> copy { items };
    copy[0].setCharAt(0, 'X');
    EXPECT_STREQ(copy[0].cStr(), "Xtem-A");
    EXPECT_STREQ(items[0].cStr(), "item-A");
}

TEST_CASE(MemorySafety, RepeatedMutationCyclesMaintainInvariants)
{
    String s;
    for (int i { 0 }; i < 20; ++i)
    {
        s.append("abc");
        s.insert(1, "Z");
        s.remove(0, 2);
        s.replace(0, 1, "Q");
    }

    EXPECT_EQ(s.length(), std::strlen(s.cStr()));
    s.clear();
    EXPECT_EQ(s.length(), size_t { 0 });
    EXPECT_STREQ(s.cStr(), "");
}

int main()
{
    return test_harness::runAllTests("Memory Safety & Stress Tests");
}
