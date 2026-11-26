#include "String.cppm"
#include <sstream>

int main()
{
    String s { "hello" };
    std::ostringstream oss;
    oss << s;
    return oss.str() == "hello" ? 0 : 1;
}
