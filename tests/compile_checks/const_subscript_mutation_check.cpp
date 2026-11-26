#include "String.cppm"

int main()
{
    const String s { "immutable" };
    // Must fail to compile if operator[] const is properly const-correct!
    s[0] = 'X';
    return 0;
}
