#include <print>
#include <cstring>
#include <vector>

#include "String.cppm"

// Helper function
void print(int i, String s) 
{ 
    std::print("str{}: [", i);
    for (size_t i { 0 }; i < s.length(); i++)
    {
        std::print("{}", s[i] != '\0' ? s[i] : '#');
    }
    std::println("]");
}

void memorySafetyTestAndStressTests();

// int main()
// {

//     std::println("--- String Lib ---");

//     std::println("-- String Construction and Initialisation");

//     String str1 { };
//     print(1, str1);

//     String str2 { "Hello" };
//     print(2, str2);

//     String str3 { str2 };
//     print(3, str3);

//     str1 = str3;
//     print(1, str1);

//     str3 = "cat";
//     print(3, str3);

//     String str4 { String { "World" } };
//     print(4, str4);

//     str3 = String { "dog" };
//     print(3, str3);

//     String str5 { "Forever" };
//     str1 = std::move(str5);

//     print(1, str1);
//     print(5, str5);

//     str3.swap(str4);
//     print(3, str3);
//     print(4, str4);

//     std::println("-- Core string information");

//     std::println("str1 length: {}", str1.length());
//     std::println("str3 empty: {}", str3.isEmpty());
//     std::println("str4 c-string: {}", str4.cStr());

//     std::println("-- Character Access and Modification");

//     std::println("str3[2] length: {}", str3.getCharAt(2));

//     str2.setCharAt(1, 'a');
//     print(2, str2);

//     std::println("str4 first char: {}", str4.first());
//     std::println("str3 last char: {}", str3.last());

//     str3.clear();
//     print(3, str3);

//     str3.replace("Everyone");
//     print(3, str3);

//     std::println("-- Appending and Concatentation");

//     str5
//         .append(str2)
//         .append(", ")
//         .append(str3)
//         .append('.');

//     print(5, str5);

//     String str6 { String::concat(str4, "world") };
//     print(6, str6);

//     str1 += str4;
//     print(1, str1);

//     std::println("-- Insertion, Removal, and Replacement");

//     str6.insert(3, "-eat-dog ");
//     print(6, str6);

//     str5.remove(4, 2);
//     print(5, str5);

//     String str7 { "abracadabra" };

//     print(7, (String { str7 }).remove({ 3, 6 }));
//     print(7, (String { str7 }).remove(3, 4));
//     print(7, (String { str7 }).remove(4));

//     str1.replace(4, " young");
//     print(1, str1);

//     auto result1 { str2.search('l') };
//     std::println("'l' in str2 ({}): {}", str2.cStr(), result1 ? result1.value() : -1);

//     auto result2 { str3.search(String { "yon" }) };
//     std::println("\"or\" in str3 ({}): {}", str3.cStr(), result2 ? result2.value() : -1);

//     std::println("str4 substring (1, 2): {}", str4.subString(1, 2).cStr());

//     std::println("str6[8] is {}", str6[8]);

//     str7[1] = 'y';
//     print(7, str7);
    
//     std::println("str1 == str2? {}", str1 == str2);

//     String r { "abracadabra" };
//     r.remove({ 3, 6 });
//     std::println("r({}) == abrabra: {}", r.cStr(), r == String { "abrabra" });
//     std::println("r length: {}", r.length());

//     String s { "abra" };
//     s.insert(1, "");

//     std::println("s.length() == 3: {} == 3", s.length());
//     std::println("s == abc", s.cStr());

//     String empty { };
//     std::println("empty is not truthy? {}", ! empty);

//     String nonEmpty { "x" };
//     std::println("nonEmpty is not truthy? {}", ! nonEmpty);

//     nonEmpty.clear();
//     std::println("cleared nonEmpty is not truthy? {}", ! nonEmpty);

//     const String empty1 { };
//     try 
//     {
//         auto result3 { empty1.search("a") };
//         std::println("result: {}", result3.has_value());
//     }
//     catch (const std::exception& e)
//     {
//         std::println("exception: {}", e.what());
//     }

//     const String s1 { "abracadabra" };
//     auto outsideRange { s1.search(std::pair<size_t, size_t> { 0, 5 }, "cad") };

//     std::println("outsideRange: {}", outsideRange.has_value());

//     auto zeroLenSearch { s1.search(2, 0, "r") };
//     if (zeroLenSearch) std::println("zero length search: {}", zeroLenSearch.value());
//     else std::println("no found in zero length search");

//     const String empty2 { };
//     try
//     {
//         std::println("zero substring from empty: [{}]", empty2.subString({ 0, 0 }).cStr());
//     }
//     catch(const std::out_of_range& e)
//     {
//         std::println("failed to get substring from empty2 [{}]: {}", empty2.cStr(), e.what());
//     }
    

//     String s2 { "hello" };
//     std::println("overflow? {}", 2 + std::numeric_limits<size_t>::max());
//     s2.remove(2, std::numeric_limits<size_t>::max());
//     std::println("s2: {}", s2.cStr());

//     String s3 { "abcd" };
//     s3.insert(2, s3);
//     std::println("s3: {}, length: {}", s3.cStr(), s3.length());

//     String s4 { "cot" };
//     s4.insert(2, "un");
//     print(4, s4);

//     std::println("here---");

//     String s5 { "world" };
//     s5.insert(0, "hello ");
//     print(5, s5);

//     return 0;

//     String s6 { "hello world" };
//     s6.replace({ 5, 11 }, String { "" });
//     print(6, s6);

//     auto result3 { s5 <=> s6 };
//     std::println("result3: {}", 
//         std::is_eq(result3) ? "equal" : std::is_gt(result3) ? "greater" : "less");

//     const String str8 { "dog" };
//     const String str9 { "world" };
//     const String str10 { String::concat(str8, str9) };

//     print(10, str10);

//     const String empty3 { };
//     const String empty4 { };

//     std::println("empty3: {}", empty3.cStr());

//     const String empty3PlusEmpty4 { empty3 + empty4 };
//     print(0, empty3PlusEmpty4);
//     std::println("empty 3 plus empty 4: {}", empty3PlusEmpty4.length());

//     String str11 { "abracadabra" };
//     str11.remove({ 3, 7 });
//     print(11, str11);

//     // memorySafetyTestAndStressTests();

//     return 0;

// }

int main()
{

    String s { "world" };
    s.insert(0, "hello ");
    print(1, s);
}

void memorySafetyTestAndStressTests()
{

    const String base { "0123456789abcdefghijklmnopqrstuvwxyz" };
    for (int i { 0 }; i < 200; i++)
    {
        String sub { base.subString(2, 10) };
        std::println("sub: {}; length: {}; correct? {}", 
            sub.cStr(), sub.length(), sub == "23456789ab");
    }

    std::vector<String> items { };
    for (int i { 0 }; i < 32; i++)
    {
        String s { "item-" };
        s.append(static_cast<char>('A' + (i % 26)));
        items.push_back(std::move(s));
    }

    std::println("items size: {}", items.size());
    std::println("items[0]: {}; items[25]: {}", items[0].cStr(), items[0].cStr());

    std::vector<String> copy { items };

    copy[0].setCharAt(0, 'X');
    std::println("copy[0]: {}; items[0]: {}", copy[0].cStr(), items[0].cStr());

    String s { };
    for (int i { 0 }; i < 20; i++)
    {
        s.append("abc");
        s.insert(1, "Z");
        s.remove(0, 2);
        s.replace(0, 1, "Q");
    }

    std::println("s: {}; length: {}", s.cStr(), s.length());
    
    s.clear();

    std::println("s: {}; length: {}", s.cStr(), s.length());

}