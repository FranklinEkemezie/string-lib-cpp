#include <compare>
#include <optional>
#include <print>
#include <stdexcept>
#include <utility>
#include <vector>

#include "String.cppm"

namespace
{

/** @brief Prints a section heading so the demo output stays readable. */
void section(const char* title)
{
    std::println("\n--- {} ---", title);
}

/** @brief Prints a labelled string, its length, and its C-string contents. */
void show(const char* label, const String& value)
{
    std::println("{:<28} [{}]  length={}", label, value.cStr(), value.length());
}

/** @brief Prints a search result in a consistent format. */
void showIndex(const char* label, const std::optional<size_t>& position)
{
    if (position)
    {
        std::println("{:<28} found at index {}", label, *position);
    }
    else
    {
        std::println("{:<28} not found", label);
    }
}

} // namespace

int main()
{
    section("Construction, copying, moving, and assignment");

    String empty { };
    String greeting { "Hello" };
    String copy { greeting };

    show("empty", empty);
    show("greeting", greeting);
    show("copy", copy);

    copy.setCharAt(0, 'J');
    show("copy after mutation", copy);
    show("greeting is independent", greeting);

    String assigned { };
    assigned = greeting;
    show("assigned = greeting", assigned);

    String fromLiteral { };
    fromLiteral = "program";
    show("fromLiteral = \"program\"", fromLiteral);

    String moved { std::move(fromLiteral) };
    show("moved from fromLiteral", moved);
    show("fromLiteral after move", fromLiteral);

    section("Core information");

    std::println("greeting.length()          = {}", greeting.length());
    std::println("empty.isEmpty()            = {}", empty.isEmpty());
    std::println("greeting.cStr()            = {}", greeting.cStr());
    std::println("!empty                     = {}", !empty);

    section("Character access and modification");

    show("greeting", greeting);
    std::println("getCharAt(1)               = {}", greeting.getCharAt(1));

    greeting.setCharAt(1, 'a');
    show("after setCharAt(1, 'a')", greeting);

    greeting[1] = 'e';
    show("after greeting[1] = 'e'", greeting);

    std::println("first()                    = {}", greeting.first());
    std::println("last()                     = {}", greeting.last());

    section("Appending and concatenation");

    String sentence { "Hello" };
    sentence.append(", ").append("world").append('!');
    show("append chain", sentence);

    String left { "String" };
    String right { " library" };
    show("String::concat(left, right)", String::concat(left, right));
    show("left + right", left + right);

    left += " demo";
    show("left += \" demo\"", left);

    String echo { "ha" };
    echo.append(echo);
    show("self-append", echo);

    section("Insertion, removal, and replacement");

    String text { "The fox jumps" };
    text.insert(4, "quick ");
    show("insert(4, \"quick \")", text);

    text.insertOrAppend(text.length(), " over the dog");
    show("insertOrAppend(end, ...)", text);

    text.remove({ 4, 10 });
    show("remove({4, 10})", text);

    text.remove(0, 4);
    show("remove(0, 4)", text);

    text.remove(9);
    show("remove(9)", text);

    String replaced { "I like tea" };
    replaced.replace({ 2, 6 }, "love");
    show("replace({2, 6}, \"love\")", replaced);

    replaced.replace(2, 4, "enjoy");
    show("replace(2, 4, \"enjoy\")", replaced);

    replaced.replace(2, "really like");
    show("replace(2, \"really like\")", replaced);

    section("Searching");

    String haystack { "abracadabra" };
    show("haystack", haystack);

    showIndex("search('c')", haystack.search('c'));
    showIndex("search(\"abra\")", haystack.search("abra"));
    showIndex("search({0, 4}, \"cad\")",
        haystack.search(std::pair<size_t, size_t> { 0, 4 }, "cad"));
    showIndex("search(2, 3, \"rac\")", haystack.search(2, 3, "rac"));
    showIndex("search(String { \"dab\" })", haystack.search(String { "dab" }));
    showIndex("search('z')", haystack.search('z'));

    section("Substrings");

    String title { "The quick brown fox" };
    show("title", title);
    show("subString({4, 9})", title.subString({ 4, 9 }));
    show("subString(10, 5)", title.subString(10, 5));
    show("subString(16, 99)", title.subString(16, 99));

    section("Comparison");

    String apple { "apple" };
    String banana { "banana" };

    std::println("apple == apple             = {}", apple == String { "apple" });
    std::println("apple != banana            = {}", apple != banana);
    std::println("apple < banana             = {}", apple < banana);

    auto order { apple <=> banana };
    std::println("apple <=> banana           = {}",
        std::is_lt(order) ? "less" : std::is_gt(order) ? "greater" : "equal");

    section("Value semantics with std::vector");

    std::vector<String> words { "alpha", "beta", "gamma", "delta" };
    for (size_t i { 0 }; i < words.size(); ++i)
    {
        show("words[i]", words[i]);
    }

    std::vector<String> wordsCopy { words };
    wordsCopy[0].setCharAt(0, 'A');

    show("words[0] unchanged", words[0]);
    show("wordsCopy[0] changed", wordsCopy[0]);

    section("Swap and clear");

    String first { "left" };
    String second { "right" };
    first.swap(second);
    show("first after swap", first);
    show("second after swap", second);

    String blank { "temporary contents" };
    blank.clear();
    show("blank after clear()", blank);

    section("Error handling");

    try
    {
        String s { "abc" };
        std::println("{}", s.getCharAt(10));
    }
    catch (const std::out_of_range& error)
    {
        std::println("out_of_range:              {}", error.what());
    }

    try
    {
        String s { static_cast<const char*>(nullptr) };
        show("unreachable", s);
    }
    catch (const std::invalid_argument& error)
    {
        std::println("invalid_argument:          {}", error.what());
    }

    try
    {
        String s { };
        std::println("{}", s.first());
    }
    catch (const std::logic_error& error)
    {
        std::println("logic_error:               {}", error.what());
    }

    return 0;
}
