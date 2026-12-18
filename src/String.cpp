/**
 * @file String.cpp
 * @brief Implementation of the custom dynamically allocated String type.
 *
 * The implementation owns a single @c char array through a
 * @c std::unique_ptr<char[]> and performs all storage growth through the
 * private @ref String::reallocate helper family. See @c docs/DESIGN.md for the
 * ownership model, invariants, and exception-safety guarantees.
 */

#include <compare>
#include <cstring>
#include <limits>
#include <format>


#include "String.cppm"


/**
 * @brief Constructs an empty string without allocating a heap buffer.
 */
String::String()
{
}

/**
 * @brief Constructs a string by taking ownership of @p str.
 *
 * @param str Null-terminated buffer allocated with @c new[]; ownership is
 * transferred to the new string.
 *
 * @note The stored capacity is <tt>std::strlen(str) + 1</tt> bytes.
 *
 * @throws std::invalid_argument If @p str is null.
 *
 * @warning The caller must not free or reuse @p str after this call.
 */
String::String(char *str)
{
    checkStrPtr(str);

    auto strLen { std::strlen(str) };

    setCapacity(strLen + 1);
    setLength(strLen);

    data_.reset(str);
}

/**
 * @brief Constructs a string by copying a null-terminated C string.
 *
 * @param str Null-terminated character sequence to copy.
 *
 * @throws std::invalid_argument If @p str is null.
 * @throws std::bad_alloc If storage allocation fails.
 */
String::String(const char *str)
{
    checkStrPtr(str);

    auto strLen { std::strlen(str) };

    reallocateAndUpdateLength(strLen);
    std::memcpy(data_.get(), str, strLen);
}

/**
 * @brief Constructs an independent deep copy of @p src.
 *
 * @param src String to copy.
 *
 * @throws std::bad_alloc If storage allocation fails.
 */
String::String(const String& src)
{
    auto srcLength { src.length() };

    reallocateAndUpdateLength(srcLength);
    std::memcpy(data_.get(), src.cStr(), srcLength);
}

/**
 * @brief Copy-assigns @p src using the copy-and-swap idiom.
 *
 * @param src String to copy.
 * @return A reference to @c *this.
 *
 * @throws std::bad_alloc If storage allocation fails. In that case @c *this is
 * unchanged (strong guarantee).
 */
String& String::operator=(const String& src)
{
    auto temp { src };
    swap(temp);

    return *this;
}

/**
 * @brief Replaces the contents with a copy of a C string.
 *
 * @param src Null-terminated character sequence to copy.
 * @return A reference to @c *this.
 *
 * @note The existing buffer is reused when it is large enough for @p src.
 *
 * @throws std::invalid_argument If @p src is null.
 * @throws std::bad_alloc If storage allocation fails.
 */
String& String::operator=(const char *src)
{
    checkStrPtr(src);

    auto srcLength { std::strlen(src) };

    if (data_ && capacity() >= srcLength + 1)
    {
        std::memmove(data_.get(), src, srcLength);
        data_[srcLength] = '\0';

        setLength(srcLength);
    }
    else
    {
        String temp { src };
        swap(temp);
    }

    return *this;
}

/**
 * @brief Move-constructs a string, transferring ownership from @p src.
 *
 * @param src String to move from. It is left valid and empty.
 */
String::String(String&& src) noexcept
{
    swap(src);
}

/**
 * @brief Move-assigns a string, transferring ownership from @p src.
 *
 * @param src String to move from. It is left valid and empty.
 * @return A reference to @c *this.
 */
String& String::operator=(String&& src) noexcept
{
    auto temp { std::move(src) };
    swap(temp);

    return *this;
}

/**
 * @brief Exchanges the contents of this string and @p other.
 *
 * @param other String to exchange with.
 */
void String::swap(String& other) noexcept
{
    other.length_   = std::exchange(this->length_, other.length_);
    other.capacity_ = std::exchange(this->capacity_, other.capacity_);

    this->data_.swap(other.data_);
}

/**
 * @brief Returns the number of meaningful characters.
 *
 * @return Current string length, excluding the null terminator.
 */
size_t String::length() const
{
    return length_;
}

/**
 * @brief Reports whether the string is empty.
 *
 * @return @c true when @ref length() is zero.
 */
bool String::isEmpty() const
{
    return length_ == 0;
}

/**
 * @brief Returns a null-terminated pointer to the owned buffer.
 *
 * @return Pointer to the character data, or a pointer to a static empty string
 * when no buffer is owned.
 *
 * @warning The pointer may be invalidated by any modifying or reallocating
 * operation.
 */
const char *String::cStr() const
{
    return data_ ? data_.get() : "";
}

/**
 * @brief Returns the character at @p index with bounds checking.
 *
 * @param index Zero-based character index.
 * @return Character at @p index.
 *
 * @throws std::out_of_range If @p index is not less than @ref length().
 */
char String::getCharAt(size_t index) const
{
    checkIndex(index);

    return data_[index];
}

/**
 * @brief Replaces the character at @p index with @p c.
 *
 * @param index Zero-based character index.
 * @param c Replacement character.
 *
 * @throws std::out_of_range If @p index is not less than @ref length().
 */
void String::setCharAt(size_t index, char c)
{
    checkIndex(index);

    data_[index] = c;
}

/**
 * @brief Returns the first character.
 *
 * @return Character at index zero.
 *
 * @throws std::logic_error If the string is empty.
 */
char String::first() const
{
    if (isEmpty()) throw std::logic_error { "String is empty" };

    return getCharAt(0);
}

/**
 * @brief Returns the last character.
 *
 * @return Character at index <tt>length() - 1</tt>.
 *
 * @throws std::logic_error If the string is empty.
 */
char String::last() const
{
    if (isEmpty()) throw std::logic_error { "String is empty" };

    return getCharAt(length_ - 1);
}

/**
 * @brief Removes all characters while retaining the current storage.
 *
 * @post @ref length() is zero and @ref cStr() points to an empty string.
 */
void String::clear()
{
    resizeAndUpdateLength(0);
}

/**
 * @brief Replaces the entire contents with @p str.
 *
 * @param str Replacement string.
 */
void String::replace(const String& str)
{
    operator=(str);
}

/**
 * @brief Appends another string.
 *
 * @param str String to append.
 * @return A reference to @c *this.
 *
 * @throws std::bad_alloc If storage allocation fails.
 *
 * @note Self-append is supported because the source bytes are preserved across
 * reallocation.
 */
String& String::append(const String& str)
{
    if (!! str)
    {

        auto strLength { str.length() };
        auto oldLength { resizeAndUpdateLength(length() + strLength) };

        std::memcpy(data_.get() + oldLength, str.cStr(), strLength);
    }

    return *this;
}

/**
 * @brief Appends a null-terminated C string.
 *
 * @param str String to append.
 * @return A reference to @c *this.
 *
 * @throws std::invalid_argument If @p str is null.
 * @throws std::bad_alloc If storage allocation fails.
 */
String& String::append(const char *str)
{
    return append(String { str });
}

/**
 * @brief Appends a single character.
 *
 * @param c Character to append.
 * @return A reference to @c *this.
 *
 * @throws std::bad_alloc If storage allocation fails.
 */
String& String::append(const char c)
{
    char str[] { c, '\0' };
    return append(str);
}

/**
 * @brief Concatenates two strings into a new string.
 *
 * The result reserves the combined length once before appending both inputs.
 *
 * @param a Left-hand string.
 * @param b Right-hand string.
 * @return A new string containing @p a followed by @p b.
 *
 * @throws std::bad_alloc If storage allocation fails.
 */
String String::concat(const String& a, const String& b)
{
    String result { };
    result.resize(a.length() + b.length());

    return result.append(a).append(b);
}

/**
 * @brief Appends @p str to this string.
 *
 * @param str String to append.
 * @return A reference to @c *this.
 */
String& String::operator+=(const String& str)
{
    return append(str);
}

/**
 * @brief Inserts @p str before the character at @p index.
 *
 * Insertion at @ref length() is rejected; use @ref append() or
 * @ref insertOrAppend() for end insertion. Self-insertion is handled by
 * copying the source before reallocation.
 *
 * @param index Position at which to insert; must be less than @ref length().
 * @param str String to insert.
 * @return A reference to @c *this.
 *
 * @throws std::out_of_range If @p index is not less than @ref length().
 * @throws std::bad_alloc If storage allocation fails.
 */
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
            std::memcpy(data_.get(), oldData.get(), index);
            std::memcpy(data_.get() + index, str.cStr(), strLength);
            std::memcpy(data_.get() + index + strLength, oldData.get() + index, oldLength - index);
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
            std::memcpy(data_.get() + index, str.cStr(), str.length());
        }

    }

    return *this;
}

/**
 * @brief Inserts @p str at @p pos, or appends it when @p pos is at or beyond
 * the end of the string.
 *
 * @param pos Requested insertion position.
 * @param str String to insert or append.
 * @return A reference to @c *this.
 *
 * @throws std::bad_alloc If storage allocation fails.
 */
String& String::insertOrAppend(size_t pos, const String& str)
{
    return pos >= length() ? append(str) : insert(pos, str);
}

/**
 * @brief Removes the half-open range <tt>[range.first, range.second)</tt>.
 *
 * @param range Range to remove.
 * @return A reference to @c *this.
 *
 * @throws std::out_of_range If the range is inverted, if the start is not less
 * than @ref length(), or if the end exceeds @ref length().
 */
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

/**
 * @brief Removes up to @p length characters starting at @p start.
 *
 * @param start First character to remove.
 * @param length Maximum number of characters to remove.
 * @return A reference to @c *this.
 *
 * @throws std::out_of_range If @p start is not less than @ref length().
 */
String& String::remove(size_t start, size_t length)
{
    return remove(getRangeFromStartAndLength(start, length));
}

/**
 * @brief Removes every character from @p start to the end.
 *
 * @param start First character to remove.
 * @return A reference to @c *this.
 *
 * @throws std::out_of_range If @p start is not less than @ref length().
 */
String& String::remove(size_t start)
{
    return remove(start, length());
}

/**
 * @brief Replaces a half-open range with @p str.
 *
 * @param range Range to replace.
 * @param str Replacement string.
 * @return A reference to @c *this.
 *
 * @throws std::out_of_range If the range is invalid.
 * @throws std::bad_alloc If storage allocation fails.
 */
String& String::replace(std::pair<size_t, size_t> range, const String& str)
{
    return remove(range).insertOrAppend(range.first, str);
}

/**
 * @brief Replaces up to @p length characters starting at @p start.
 *
 * @param start First character to replace.
 * @param length Maximum number of characters to replace.
 * @param str Replacement string.
 * @return A reference to @c *this.
 *
 * @throws std::out_of_range If @p start is not less than @ref length().
 * @throws std::bad_alloc If storage allocation fails.
 */
String& String::replace(size_t start, size_t length, const String& str)
{
    return replace(getRangeFromStartAndLength(start, length), str);
}

/**
 * @brief Replaces <tt>str.length()</tt> characters starting at @p start.
 *
 * @param start First character to replace.
 * @param str Replacement string; its length determines the removed range.
 * @return A reference to @c *this.
 *
 * @throws std::out_of_range If @p start is not less than @ref length().
 * @throws std::bad_alloc If storage allocation fails.
 */
String& String::replace(size_t start, const String& str)
{
    return replace(start, str.length(), str);
}

/**
 * @brief Searches for @p c starting at @p start.
 *
 * @param start First index to search.
 * @param c Character to find.
 * @return Index of the first occurrence at or after @p start, or
 * @c std::nullopt if absent.
 *
 * @throws std::out_of_range If @p start is not less than @ref length().
 */
std::optional<size_t> String::search(size_t start, char c) const
{
    checkIndex(start);

    for (size_t i { start }; i < length(); i++)
    {
        if (getCharAt(i) == c) return i;
    }

    return std::nullopt;
}

/**
 * @brief Searches for the first occurrence of @p c.
 *
 * @param c Character to find.
 * @return Index of the first occurrence, or @c std::nullopt if absent.
 *
 * @throws std::out_of_range If the string is empty.
 */
std::optional<size_t> String::search(char c) const
{
    return search(0, c);
}

/**
 * @brief Searches the whole string for @p str.
 *
 * @param str Null-terminated target sequence.
 * @return Index of the first occurrence, or @c std::nullopt if absent.
 *
 * @throws std::invalid_argument If @p str is null.
 * @throws std::out_of_range If the string is empty.
 */
std::optional<size_t> String::search(const char *str) const
{
    return search(0, str);
}

/**
 * @brief Searches a half-open range for @p str.
 *
 * @param range Range to search.
 * @param str Null-terminated target sequence.
 * @return Index of the first occurrence, or @c std::nullopt if absent.
 *
 * @throws std::invalid_argument If @p str is null.
 * @throws std::out_of_range If the range is invalid.
 */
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

/**
 * @brief Searches up to @p length characters starting at @p start.
 *
 * @param start First index to search.
 * @param length Maximum number of characters to search.
 * @param str Null-terminated target sequence.
 * @return Index of the first occurrence, or @c std::nullopt if absent.
 *
 * @throws std::invalid_argument If @p str is null.
 * @throws std::out_of_range If @p start is not less than @ref length().
 */
std::optional<size_t> String::search(size_t start, size_t length, const char *str) const
{
    return search(getRangeFromStartAndLength(start, length), str);
}

/**
 * @brief Searches from @p start to the end of the string.
 *
 * @param start First index to search.
 * @param str Null-terminated target sequence.
 * @return Index of the first occurrence, or @c std::nullopt if absent.
 *
 * @throws std::invalid_argument If @p str is null.
 * @throws std::out_of_range If @p start is not less than @ref length().
 */
std::optional<size_t> String::search(size_t start, const char *str) const
{
    return search(getRangeFromStartAndLength(start, length()), str);
}

/**
 * @brief Searches the whole string for another @c String.
 *
 * @param str Target string.
 * @return Index of the first occurrence, or @c std::nullopt if absent.
 *
 * @throws std::out_of_range If the string is empty.
 */
std::optional<size_t> String::search(const String& str) const
{
    return search(str.cStr());
}

/**
 * @brief Searches a half-open range for another @c String.
 *
 * @param range Range to search.
 * @param str Target string.
 * @return Index of the first occurrence, or @c std::nullopt if absent.
 *
 * @throws std::out_of_range If the range is invalid.
 */
std::optional<size_t> String::search(std::pair<size_t, size_t> range, const String& str) const
{
    return search(range, str.cStr());
}

/**
 * @brief Searches up to @p length characters for another @c String.
 *
 * @param start First index to search.
 * @param length Maximum number of characters to search.
 * @param str Target string.
 * @return Index of the first occurrence, or @c std::nullopt if absent.
 *
 * @throws std::out_of_range If @p start is not less than @ref length().
 */
std::optional<size_t> String::search(size_t start, size_t length, const String& str) const
{
    return search(getRangeFromStartAndLength(start, length), str);
}

/**
 * @brief Searches from @p start to the end for another @c String.
 *
 * @param start First index to search.
 * @param str Target string.
 * @return Index of the first occurrence, or @c std::nullopt if absent.
 *
 * @throws std::out_of_range If @p start is not less than @ref length().
 */
std::optional<size_t> String::search(size_t start, const String& str) const
{
    return search(getRangeFromStartAndLength(start, length()), str);
}

/**
 * @brief Extracts the half-open range <tt>[range.first, range.second)</tt>.
 *
 * The returned string takes ownership of a freshly allocated buffer.
 *
 * @param range Range to extract.
 * @return A new string containing the selected characters.
 *
 * @throws std::out_of_range If the range is invalid.
 * @throws std::bad_alloc If storage allocation fails.
 */
String String::subString(std::pair<size_t, size_t> range) const
{
    checkIndexRange(range);

    auto [start, end] = range;

    auto subStrLength { end - start };

    auto subStr { new char[subStrLength + 1] };
    subStr[subStrLength] = '\0';

    std::memcpy(subStr, cStr() + start, subStrLength);

    return String { subStr };
}

/**
 * @brief Extracts up to @p length characters starting at @p start.
 *
 * @param start First character to extract.
 * @param length Maximum number of characters to extract.
 * @return A new string containing the selected characters.
 *
 * @throws std::out_of_range If @p start is not less than @ref length().
 * @throws std::bad_alloc If storage allocation fails.
 */
String String::subString(size_t start, size_t length) const
{
    return subString(getRangeFromStartAndLength(start, length));
}

/**
 * @brief Read-only checked character access.
 *
 * @param index Zero-based character index.
 * @return Const reference to the character at @p index.
 *
 * @throws std::out_of_range If @p index is not less than @ref length().
 */
const char& String::operator[](size_t index) const
{
    checkIndex(index);
    return data_[index];
}

/**
 * @brief Mutable checked character access.
 *
 * @param index Zero-based character index.
 * @return Mutable reference to the character at @p index.
 *
 * @throws std::out_of_range If @p index is not less than @ref length().
 */
char& String::operator[](size_t index)
{
    return const_cast<char&>(std::as_const(*this)[index]);
}

/**
 * @brief Reports whether the string is empty.
 *
 * @return @c true when the string is empty.
 */
bool String::operator!() const
{
    return isEmpty();
}

/**
 * @brief Computes a capacity that can hold @p length characters and a terminator.
 *
 * The result is the smallest power of two greater than or equal to
 * <tt>length + 1</tt> for every representable length.
 *
 * @param length Requested character length.
 * @return Capacity in bytes, including space for the null terminator.
 *
 * @throws std::overflow_error If the next power of two is not representable.
 */
constexpr size_t String::findNextCapacity(size_t length)
{
    if (length == 0) return 1;

    constexpr auto max { std::numeric_limits<size_t>::max() };

    if (length >= (max / 2 + 1))
    {
        throw std::overflow_error { "Next power of 2 is not representable" };
    }

    for (
        size_t shift { 1 }; 
        shift <= 4 * sizeof(size_t); 
        length |= length >> shift, shift <<= 1
    );

    return length + 1;
}

/**
 * @brief Validates a C-string pointer.
 *
 * @param str Pointer to validate.
 *
 * @throws std::invalid_argument If @p str is null.
 */
void String::checkStrPtr(const char* str) const
{
    if (str) return;

    throw std::invalid_argument { "Invalid pointer: string pointer cannot be null" };
}

/**
 * @brief Validates a character index.
 *
 * @param index Index to validate.
 *
 * @throws std::out_of_range If @p index is not less than @ref length().
 */
void String::checkIndex(size_t index) const
{
    if (index >= length())
    {
        throw std::out_of_range{ std::format("Index [{}] must be less than string length", index) };
    }
}

/**
 * @brief Validates a half-open range.
 *
 * @param range Range to validate.
 *
 * @throws std::out_of_range If the range is inverted, if the start is not less
 * than @ref length(), or if the end exceeds @ref length().
 */
void String::checkIndexRange(std::pair<size_t, size_t> range) const
{
    auto [start, end] = range;

    if (start > end)
    {
        throw std::out_of_range { std::format(
            "Inverted range {}: "
            "`start` must be less than or equal to `end` for the half-open range [start, end)",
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
 * @brief Converts a start position and length into a half-open range.
 *
 * @param start The start of the range (inclusive).
 * @param length The requested length of the range.
 *
 * @return The half-open range <tt>[start, end)</tt>, where
 * <tt>end = start + length</tt>. When the end exceeds the string length or the
 * addition would overflow, the end is capped to the string length.
 *
 * @throws std::out_of_range If @p start is not less than @ref length().
 */
std::pair<size_t, size_t> String::getRangeFromStartAndLength(size_t start, size_t length) const
{
    checkIndex(start);

    auto isOverflow { start > std::numeric_limits<size_t>::max() - length };
    auto end { ! isOverflow ? start + length : length_ };

    return { start, end <= length_ ? end : length_ };
}

/**
 * @brief Returns the current allocated capacity.
 *
 * @return Number of bytes currently owned by the string.
 */
size_t String::capacity() const
{
    return capacity_;
}

/**
 * @brief Replaces the stored capacity value.
 *
 * @param capacity New capacity value.
 * @return The previous capacity value.
 */
size_t String::setCapacity(size_t capacity)
{
    return std::exchange(capacity_, capacity);
}

/**
 * @brief Replaces the stored length value.
 *
 * @param length New length value.
 * @return The previous length value.
 */
size_t String::setLength(size_t length)
{
    return std::exchange(length_, length);
}

/**
 * @brief Ensures enough storage for @p newLength characters.
 *
 * Allocation is performed before any member state is committed, so a failed
 * allocation leaves the object unchanged. The function writes a null terminator
 * at @p newLength and returns the previously owned buffer when reallocation
 * occurred.
 *
 * @param newLength Required character length.
 * @return A unique pointer to the previously owned buffer when reallocation
 * occurred, otherwise an empty pointer.
 *
 * @throws std::bad_alloc If allocation fails.
 * @throws std::overflow_error If the required capacity is not representable.
 */
std::unique_ptr<char[]> String::reallocate(size_t newLength)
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

    return std::unique_ptr<char[]> { oldData };
}

/**
 * @brief Reallocates storage and updates the stored length.
 *
 * @param newLength New character length.
 * @return A unique pointer to the previously owned buffer when reallocation
 * occurred, otherwise an empty pointer.
 *
 * @throws std::bad_alloc If allocation fails.
 * @throws std::overflow_error If the required capacity is not representable.
 */
std::unique_ptr<char[]> String::reallocateAndUpdateLength(size_t newLength)
{
    auto oldData { reallocate(newLength) };
    setLength(newLength);

    return oldData;
}

/**
 * @brief Resizes storage, preserving existing content.
 *
 * @param newLength New character length.
 * @return A reference to @c *this.
 *
 * @throws std::bad_alloc If allocation fails.
 * @throws std::overflow_error If the required capacity is not representable.
 */
String& String::resize(size_t newLength)
{
    auto oldData { reallocate(newLength) };
    if (oldData.get() != nullptr && length() != 0)
    {
        std::memcpy(data_.get(), oldData.get(), length());
    }

    return *this;
}

/**
 * @brief Resizes storage, preserving content, and updates the length.
 *
 * @param newLength New character length.
 * @return The previous length.
 *
 * @throws std::bad_alloc If allocation fails.
 * @throws std::overflow_error If the required capacity is not representable.
 */
size_t String::resizeAndUpdateLength(size_t newLength)
{
    return resize(newLength).setLength(newLength);
}

/**
 * @brief Exchanges the contents of two strings.
 *
 * @param first First string.
 * @param second Second string.
 */
void swap(String& first, String& second) noexcept
{
    first.swap(second);
}

/**
 * @brief Compares two strings for content equality.
 *
 * @param lhs Left-hand string.
 * @param rhs Right-hand string.
 * @return @c true when both strings have the same length and content.
 */
bool operator==(const String& lhs, const String& rhs)
{
    const auto lhs_length { lhs.length() };
    const auto rhs_length { rhs.length() };

    if (lhs_length != rhs_length) return false;

    const auto min_length { lhs_length < rhs_length ? lhs_length : rhs_length };
    
    return std::memcmp(lhs.cStr(), rhs.cStr(), min_length) == 0;
}

/**
 * @brief Lexicographically orders two strings.
 *
 * @param lhs Left-hand string.
 * @param rhs Right-hand string.
 * @return @c std::strong_ordering::less, @c equal, or @c greater.
 */
std::strong_ordering operator<=>(const String& lhs, const String& rhs)
{
    const auto lhs_length { lhs.length() };
    const auto rhs_length { rhs.length() };

    const auto min_length { lhs_length < rhs_length ? lhs_length : rhs_length };
    auto cmp { std::memcmp(lhs.cStr(), rhs.cStr(), min_length) };

    if (lhs_length == rhs_length && cmp == 0) return std::strong_ordering::equal;

    return cmp < 0
        ? std::strong_ordering::less
        : std::strong_ordering::greater;
}

/**
 * @brief Concatenates two strings into a new string.
 *
 * @param lhs Left-hand string.
 * @param rhs Right-hand string.
 * @return A new string containing @p lhs followed by @p rhs.
 *
 * @throws std::bad_alloc If storage allocation fails.
 */
String operator+(const String& lhs, const String& rhs)
{
    return String::concat(lhs, rhs);
}

/**
 * @brief Writes the string to an output stream.
 * 
 * @param os Output stream.
 * @param str String to write.
 * @return Reference to the output stream.
 */
std::ostream& operator<<(std::ostream& os, const String& str)
{
    return os.write(str.cStr(), static_cast<std::streamsize>(str.length()));
}
