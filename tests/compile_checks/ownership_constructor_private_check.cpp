#include "String.cppm"

int main()
{
    char* buffer { new char[2] { 'x', '\0' } };
    String s { buffer }; // Must fail: ownership-taking constructor is private.
    (void)s;
    delete[] buffer;
    return 0;
}
