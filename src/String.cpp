#include <compare>
#include <cstring>
#include <format>
#include <utility>

#include <print> // remove later

#include "String.cppm"


String::String()
{
    resize(0);
}

String::String(const char* str)
{
    resize(std::strlen(str));
    std::strcpy(data_.get(), str);
}

String::String(const String& src)
{
    resize(src.length_);
    std::strcpy(data_.get(), src.cStr());
}

String& String::operator=(const String& src)
{
    auto temp { src };
    swap(temp);

    return *this;
}

String& String::operator=(const char *src)
{
    String temp { src };
    swap(temp);

    return *this;
}

String::String(String&& src) noexcept
{
    swap(src);
}

String& String::operator=(String&& src) noexcept
{
    auto temp { std::move(src) };
    swap(temp);

    return *this;
}

void String::swap(String& other) noexcept
{
    other.length_   = std::exchange(this->length_, other.length_);
    other.capacity_ = std::exchange(this->capacity_, other.capacity_);

    this->data_.swap(other.data_);
}

size_t String::length() const
{
    return length_;
}

bool String::isEmpty() const
{
    return length_ == 0;
}

const char* String::cStr() const
{
    return data_ ? data_.get() : "";
}

char String::getCharAt(size_t index) const
{

    checkIndex(index);


    return data_[index];
}

void String::setCharAt(size_t index, char c)
{
    checkIndex(index);

    data_[index] = c;
}

char String::first() const
{
    if (isEmpty()) throw std::logic_error { "String is empty" };

    return getCharAt(0);
}

char String::last() const
{
    return getCharAt(length_ - 1);
}

void String::clear()
{
    length_     = 0;
    capacity_   = 1;
}

void String::replace(const String& str)
{
    operator=(str);
}

String& String::append(const String& str)
{
    return append(str.cStr());
}

String& String::append(const char *str)
{
    auto strLength { std::strlen(str) };

    if (! strLength) return *this;

    auto oldLength { resize(length_ + strLength) };
    std::strcpy(data_.get() + oldLength, str);

    return *this;
}

String& String::append(const char c)
{
    char str[] { c, '\0' };
    return append(str);
}

String String::concat(const String& a, const String& b)
{
    return (String { }).append(a).append(b);
}

String& String::operator+=(const String& str)
{
    return append(str);
}

String& String::insert(size_t index, const String& str)
{

    if (! str) return *this;

    auto oldLength { resize(length_ + str.length()) };

    // create space to insert
    std::memmove(
        data_.get() + index + str.length(),
        data_.get() + index,
        oldLength - index
    );

    // copy string in the space
    std::strncpy(data_.get() + index, str.cStr(), str.length());

    return *this;
}

String& String::remove(std::pair<size_t, size_t> range)
{
    if (isEmpty()) return *this;

    checkIndexRange(range);

    auto [start, end] = range;

    // The string is divided into three sections:
    // [0, start - 1]; [start, end]; [end + 1, length]

    // Shift section [end + 1, length] forward to overwrite [start + 1, end]
    auto shiftLength { length() - end + 2 };
    std::memmove(data_.get() + start, data_.get() + end + 1, shiftLength);

    // Resize to length of first and last section, 
    // with the middle section omitted and overwritten
    resize(start + shiftLength);

    return *this;
}

String& String::remove(size_t start, size_t length)
{
    return remove(getRangeFromStartAndLength(start, length));
}

String& String::remove(size_t start)
{
    return remove(start, length());
}

String& String::replace(std::pair<size_t, size_t> range, const String& str)
{
    checkIndexRange(range);

    if (isEmpty() || str.isEmpty()) return *this;

    remove(range);
    insert(range.first, str);

    return *this;
}

String& String::replace(size_t start, size_t length, const String& str)
{
    return replace(getRangeFromStartAndLength(start, length), str);
}

String& String::replace(size_t start, const String& str)
{
    return replace(start, str.length(), str);
}

std::optional<size_t> String::search(char c) const
{
    for (size_t i { 0 }; i < length(); i++)
    {
        if (getCharAt(i) == c) return i;
    }

    return { 0 };
}

std::optional<size_t> String::search(const char* str) const
{
    return search(0, str);
}

std::optional<size_t> String::search(std::pair<size_t, size_t> range, const char* str) const
{
    checkIndexRange(range);

    if (isEmpty()) return { 0 };

    auto [start, end] = range;
    for (size_t i { start }; i <= end; i++)
    {
        size_t j { 0 };
        for ( ; str[j] != '\0' && getCharAt(i + j) == str[j]; j++);

        if (str[j] == '\0') return i;
    }

    return { 0 };
}

std::optional<size_t> String::search(size_t start, size_t length, const char* str) const
{
    return search(getRangeFromStartAndLength(start, length), str);
}

std::optional<size_t> String::search(size_t start, const char* str) const
{
    return search(getRangeFromStartAndLength(start, length()), str);
}

std::optional<size_t> String::search(const String& str) const
{
    return search(str.cStr());
}

std::optional<size_t> String::search(std::pair<size_t, size_t> range, const String& str) const
{
    return search(range, str.cStr());
}

std::optional<size_t> String::search(size_t start, size_t length, const String& str) const
{
    return search(getRangeFromStartAndLength(start, length), str);
}

std::optional<size_t> String::search(size_t start, const String& str) const
{
    return search(getRangeFromStartAndLength(start, length()), str);
}

String String::subString(std::pair<size_t, size_t> range) const
{
    checkIndexRange(range);

    auto [start, end] = range;

    auto subStrLength { end - start + 1 };
    char *subStr { new char[subStrLength + 1] };
    subStr[subStrLength] = '\0';
    std::strncpy(subStr, cStr() + start, subStrLength);

    return String { subStr };
}

String String::subString(size_t start, size_t length) const
{
    return subString(getRangeFromStartAndLength(start, length));
}

const char& String::operator[](size_t index) const
{
    checkIndex(index);
    return data_[index];
}

char& String::operator[](size_t index)
{
    return const_cast<char&>(std::as_const(*this)[index]);
}

bool String::operator!() const
{
    return isEmpty();
}

constexpr size_t String::findNextCapacity(size_t length)
{
    if (length <= 1) return 1;

    length--;

    for (
        size_t shift { 1 }; 
        shift < sizeof(size_t) * 8; 
        length |= length >> shift, shift <<= 1
    );

    return length + 1;
}

void String::checkIndex(size_t index) const
{
    if (index >= length_)
    {
        throw std::invalid_argument { std::format("Index [{}] is out of range", index) };
    }
}

void String::checkIndexRange(std::pair<size_t, size_t> range) const
{
    try
    {
        checkIndex(range.first);
        checkIndex(range.second);
    }
    catch(const std::exception& e)
    {
        throw std::invalid_argument { std::format("Invalid range: {}", e.what()) };
    }
    
}

size_t String::resize(size_t length)
{
    auto oldLength { length_ };
    length_ = length;

    auto newCapacity { findNextCapacity(length_) };
    if (capacity_ < newCapacity)
    {
        char *data { new char[newCapacity] };
        std::strcpy(data, cStr());

        capacity_ = newCapacity;
        data_.reset(data);
    }

    data_[length_] = '\0';
    return oldLength;
}

std::pair<size_t, size_t> String::getRangeFromStartAndLength(size_t start, size_t length) const
{
    auto end { start + length - 1 };
    return { start, end < length_ ? end : length_ - 1 };
}

void swap(String& first, String& second) noexcept
{
    first.swap(second);
}

bool operator==(const String& lhs, const String& rhs)
{
    if (lhs.length() != rhs.length()) return false;

    return std::strcmp(lhs.cStr(), rhs.cStr()) == 0;
}

std::strong_ordering operator<=>(const String& lhs, const String& rhs)
{
    auto cmp { std::strcmp(lhs.cStr(), rhs.cStr()) };

    if (cmp == 0) return std::strong_ordering::equal;

    return cmp < 0 
        ? std::strong_ordering::less 
        : std::strong_ordering::greater;
}

String operator+(const String& lhs, const String& rhs)
{
    return String::concat(lhs, rhs);
}