#include <compare>
#include <cstring>
#include <format>
#include <utility>


#include "String.cppm"


String::String()
{
}

/**
 * The newly created `String` takes ownership of the `str` pointer
 */
String::String(char *str)
{
    checkStrPtr(str);

    auto strLen { std::strlen(str) };

    setCapacity(strLen);
    setLength(strLen);

    data_.reset(str);
}

String::String(const char *str)
{
    checkStrPtr(str);

    resizeAndUpdateLength(std::strlen(str));
    std::strcpy(data_.get(), str);
}

String::String(const String& src)
{
    reallocateAndUpdateLength(src.length_);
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

const char *String::cStr() const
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
    resizeAndUpdateLength(0);
}

void String::replace(const String& str)
{
    operator=(str);
}

String& String::append(const String& str)
{
    if (!! str)
    {
        auto oldLength { resizeAndUpdateLength(length_ + str.length()) };
        std::strcpy(data_.get() + oldLength, str.cStr());
    }

    return *this;
}

String& String::append(const char *str)
{
    return append(String { str });
}

String& String::append(const char c)
{
    char str[] { c, '\0' };
    return append(str);
}

String String::concat(const String& a, const String& b)
{
    String result { };
    result.resize(a.length() + b.length());

    return result.append(a).append(b);
}

String& String::operator+=(const String& str)
{
    return append(str);
}

String& String::insert(size_t index, const String& str)
{
    checkIndex(index);

    if (!! str)
    {

        if (this == &str)
        {
            auto strCopy { str };
            return insert(index, strCopy);
        }

        auto strLength { str.length() };
        auto oldLength { length() };
        auto newLength { oldLength + strLength };

        auto oldData { reallocateAndUpdateLength(newLength) };

        if (oldData)
        {            

            // copy first section
            std::strncpy(data_.get(), oldData, index);

            // copy middle section
            std::strncpy(data_.get() + index, str.cStr(), strLength);

            // copy last section
            std::strncpy(data_.get() + index + strLength, oldData + index, oldLength - index);

            delete[] oldData;
        }
        else
        {
            // create space to insert
            std::memmove(
                data_.get() + index + str.length(),
                data_.get() + index,
                oldLength - index
            );

            // copy string in the space
            std::strncpy(data_.get() + index, str.cStr(), str.length());
        }

    }

    return *this;
}

String& String::insertOrAppend(size_t pos, const String& str)
{
    return pos >= length() ? append(str) : insert(pos, str);
}

String& String::remove(std::pair<size_t, size_t> range)
{
    checkIndexRange(range);

    auto [start, end] = range;

    // The string is divided into three sections:
    // [0, start); [start, end); [end, length)

    // Shift section [end + 1, length) forward to overwrite [start, end)
    // Length of section [x, y) = y - x

    auto shiftLength { length() - end };
    std::memmove(data_.get() + start, data_.get() + end, shiftLength);

    // Resize to length of first and last section, 
    // with the middle section omitted and overwritten
    resizeAndUpdateLength(start + shiftLength);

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
    return remove(range).insertOrAppend(range.first, str);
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
    const auto str { cStr() };
    const auto result { std::strchr(cStr(), c) };

    if (! result) return std::nullopt;

    return static_cast<size_t>(result - str);
}

std::optional<size_t> String::search(const char *str) const
{
    return search(0, str);
}

std::optional<size_t> String::search(std::pair<size_t, size_t> range, const char *str) const
{
    checkIndexRange(range);
    checkStrPtr(str);

    auto [start, end] = range;
    const auto strLength { std::strlen(str) };

    if (! isEmpty() && strLength <= length())
    { 
        for (size_t i { start }; i < end; i++)
        {
            size_t j { 0 };

            while (
                j < strLength && 
                i + j < end &&
                data_[i + j] == str[j]
            ) j++;

            if (j == strLength) return i;
        }
    }

    return std::nullopt;
}

std::optional<size_t> String::search(size_t start, size_t length, const char *str) const
{
    return search(getRangeFromStartAndLength(start, length), str);
}

std::optional<size_t> String::search(size_t start, const char *str) const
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

    auto subStrLength { end - start };

    auto subStr { new char[subStrLength + 1] };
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

void String::checkStrPtr(const char* str) const
{
    if (str) return;

    throw std::invalid_argument { "Invalid pointer: string pointer cannot be null" };
}

void String::checkIndex(size_t index) const
{
    if (index >= length())
    {
        throw std::out_of_range{ std::format("Index [{}] must be less than string length", index) };
    }
}

void String::checkIndexRange(std::pair<size_t, size_t> range) const
{
    auto [start, end] = range;

    if (start > end)
    {
        throw std::out_of_range { std::format(
            "Inverted range {}: "
            "a must be greater than b for range (a, b)",
            range
        ) };
    }

    if (start >= length())
    {
        throw std::out_of_range { std::format(
            "Invalid range {}: "
            "`start` must be less than the string length",
            range
        ) };
    }

    if (end > length())
    {
        throw std::out_of_range { std::format(
            "Invalid range {}: "
            "`end` must be less than or equal to string length",
            range
        ) };
    }
}

/**
 * Create a range from specified `start`, and of the given `length`
 * @param start The start of the range (inclusive)
 * @param length The length of the range
 * 
 * @return The half-closed range [`start`, `end`), where `end = start + length`.
 * When `end` exceeds the length of the string or may overflow, it is capped to
 * to the length of the string.
 */
std::pair<size_t, size_t> String::getRangeFromStartAndLength(size_t start, size_t length) const
{
    checkIndex(start);

    auto isOverflow { start > std::numeric_limits<size_t>::max() - length };
    auto end { ! isOverflow ? start + length : length_ };

    return { start, end <= length_ ? end : length_ };
}

size_t String::capacity() const
{
    return capacity_;
}

size_t String::setCapacity(size_t capacity)
{
    return std::exchange(capacity_, capacity);
}

size_t String::setLength(size_t length)
{
    return std::exchange(length_, length);
}

/**
 * Allocates enough memory for the given new length.
 * 
 * @returns Pointer to the previous data if reallocation occurred, otherwise `nullptr`.
 */
char *String::reallocate(size_t newLength)
{
    char *oldData { nullptr };
    auto newCapacity { findNextCapacity(newLength) };

    if (capacity() < newCapacity)
    {
        char *newData { new char[newCapacity] };

        oldData = data_.release();
        data_.reset(newData);

        setCapacity(newCapacity);
    }

    data_[newLength] = '\0';

    return oldData;
}

/**
 * Allocates enough memory for the given length, and updates the length.
 * 
 * @returns The pointer to the previous data if reallocation occurred, otherwise `nullptr`.
 */
char *String::reallocateAndUpdateLength(size_t newLength)
{
    auto oldData { reallocate(newLength) };
    setLength(newLength);

    return oldData;
}

/**
 * Resizes the string capacity.
 * 
 * This allocates enough memory for the new length, and copies the
 * previous data over.
 */
String& String::resize(size_t newLength)
{
    auto oldData { reallocate(newLength) };
    if (oldData != nullptr && length() != 0)
    {
        std::strcpy(data_.get(), oldData);
    }

    delete[] oldData;

    return *this;
}

/**
 * Resizes the string capacity, and updates the length.
 * 
 * This allocates enough memory for the new length, copies the previous
 * data over, and updates the string length to the new length.
 * 
 * @returns The old length
 */
size_t String::resizeAndUpdateLength(size_t newLength)
{
    return resize(newLength).setLength(newLength);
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