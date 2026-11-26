#include <print>

#include "String.cppm"


// Helper function
void print(int i, String s) { std::println("str{}: {}", i, s.cStr()); }


int main()
{

    std::println("--- String Lib ---");

    std::println("-- String Construction and Initialisation");

    String str1 { };
    print(1, str1);

    String str2 { "Hello" };
    print(2, str2);

    String str3 { str2 };
    print(3, str3);

    str1 = str3;
    print(1, str1);

    str3 = "cat";
    print(3, str3);

    String str4 { String { "World" } };
    print(4, str4);

    str3 = String { "dog" };
    print(3, str3);

    String str5 { "Forever" };
    str1 = std::move(str5);

    print(1, str1);
    print(5, str5);

    str3.swap(str4);
    print(3, str3);
    print(4, str4);

    std::println("-- Core string information");

    std::println("str1 length: {}", str1.length());
    std::println("str3 empty: {}", str3.isEmpty());
    std::println("str4 c-string: {}", str4.cStr());

    std::println("-- Character Access and Modification");

    std::println("str3[2] length: {}", str3.getCharAt(2));

    str2.setCharAt(1, 'a');
    print(2, str2);

    std::println("str4 first char: {}", str4.first());
    std::println("str3 last char: {}", str3.last());

    str3.clear();
    print(3, str3);

    str3.replace("Everyone");
    print(3, str3);

    std::println("-- Appending and Concatentation");

    str5
        .append(str2)
        .append(", ")
        .append(str3)
        .append('.');

    print(5, str5);

    String str6 { String::concat(str4, "world") };
    print(6, str6);

    str1 += str4;
    print(1, str1);

    std::println("-- Insertion, Removal, and Replacement");

    str6.insert(3, "-eat-dog ");
    print(6, str6);

    str5.remove(4, 2);
    print(5, str5);

    String str7 { "abracadabra" };

    print(7, (String { str7 }).remove({ 3, 6 }));
    print(7, (String { str7 }).remove(3, 4));
    print(7, (String { str7 }).remove(4));

    str1.replace(7, " young");
    print(1, str1);

    auto result1 { str2.search('l') };
    std::println("'l' in str2 ({}): {}", str2.cStr(), result1 ? result1.value() : -1);

    auto result2 { str3.search(String { "yon" }) };
    std::println("\"or\" in str3 ({}): {}", str3.cStr(), result2 ? result2.value() : -1);

    std::println("str4 substring (1, 2): {}", str4.subString(1, 2).cStr());

    std::println("str6[8] is {}", str6[8]);

    str7[1] = 'y';
    print(7, str7);



    // std::println("str1 == str2? {}", str1 == str2);

    return 0;

}