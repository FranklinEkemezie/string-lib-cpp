/**
 * @file String.cppm
 * @brief Public interface of the custom dynamically allocated String type.
 *
 * This header is intentionally included as a header (rather than imported as
 * a compiled C++20 module unit) by the current build. It declares the complete
 * public API of @ref String together with the small set of free functions that
 * operate on strings.
 *
 * @note The class owns its character storage through a @c std::unique_ptr and
 * never wraps @c std::string. Copies are deep copies; moves transfer ownership
 * and leave the source in a valid, empty state.
 *
 * @warning Pointers returned by @ref String::cStr() are owned by the string and
 * may be invalidated by any operation that reallocates or modifies the string.
 */

#include <compare>
#include <cstddef>
#include <memory>
#include <optional>
#include <ostream>
#include <stdexcept>
#include <utility>

#pragma once

/**
 * @brief A dynamically allocated, null-terminated string with value semantics.
 *
 * @par Ownership model
 * The object owns a single heap buffer of @c capacity_ bytes. The buffer always
 * contains a null terminator after the last meaningful character when it is
 * non-null. Empty default-constructed strings deliberately keep @c data_ null
 * and @ref cStr() returns a pointer to a static empty string.
 *
 * @par Range convention
 * Operations that accept a @c std::pair<size_t, size_t> interpret it as the
 * half-open range <tt>[first, second)</tt>. The @c first index must be strictly
 * less than the current length, and @c second must not exceed the length.
 *
 * @par Exception policy
 * Invalid indices, invalid ranges, and null C-string pointers are reported by
 * throwing standard exceptions. The exact exception type is documented on each
 * member function. Allocation failures propagate as @c std::bad_alloc.
 *
 * @par Thread safety
 * Distinct @c String objects may be used concurrently. Concurrent mutation of
 * the same object is not supported.
 */
class String
{

    public:

        // String Construction and Initialisation

        /**
         * @brief Constructs an empty string.
         *
         * No heap buffer is allocated eagerly. @ref cStr() returns a pointer to
         * a static empty string and @ref length() returns zero.
         *
         * @throws Nothing.
         */
        String();

        /**
         * @brief Constructs a string by copying a null-terminated C string.
         *
         * @param str Null-terminated character sequence to copy.
         *
         * @throws std::invalid_argument If @p str is null.
         * @throws std::bad_alloc If storage allocation fails.
         */
        String(const char *str);

        /**
         * @brief Destroys the string and releases its owned buffer.
         *
         * The destructor is non-virtual because inheritance is outside the
         * project's core requirements and the type is used as a value type.
         */
        ~String() = default;

        /**
         * @brief Constructs an independent deep copy of @p src.
         *
         * @param src String to copy.
         *
         * @throws std::bad_alloc If storage allocation fails.
         */
        String(const String& src);

        /**
         * @brief Copy-assigns @p src into this string.
         *
         * Uses the copy-and-swap idiom and therefore provides the strong
         * exception-safety guarantee: if allocation fails, @c *this is unchanged.
         *
         * @param src String to copy.
         * @return A reference to @c *this.
         *
         * @throws std::bad_alloc If storage allocation fails.
         */
        String& operator=(const String& src);

        /**
         * @brief Replaces the contents with a copy of a C string.
         *
         * @param src Null-terminated character sequence to copy.
         * @return A reference to @c *this.
         *
         * @note The implementation may reuse the existing buffer when it is
         * large enough for @p src.
         *
         * @throws std::invalid_argument If @p src is null.
         * @throws std::bad_alloc If storage allocation fails.
         */
        String& operator=(const char *src);

        /**
         * @brief Move-constructs a string from @p src.
         *
         * Ownership of the buffer is transferred. The moved-from object remains
         * valid, empty, and safely destructible.
         *
         * @param src String to move from.
         */
        String(String&& src) noexcept;

        /**
         * @brief Move-assigns @p src into this string.
         *
         * The previous contents are released. The moved-from object remains
         * valid, empty, and safely destructible.
         *
         * @param src String to move from.
         * @return A reference to @c *this.
         */
        String& operator=(String&& src) noexcept;

        /**
         * @brief Exchanges the contents of two strings.
         *
         * @param other String to exchange with.
         *
         * @post Both objects remain valid and own the other's former contents.
         */
        void swap(String& other) noexcept;

        // Core String Information

        /**
         * @brief Returns the number of meaningful characters, excluding the
         * terminating null character.
         *
         * @return Current string length.
         */
        size_t length() const;

        /**
         * @brief Reports whether the string contains no characters.
         *
         * @return @c true when @ref length() is zero, otherwise @c false.
         */
        bool isEmpty() const;

        /**
         * @brief Returns a pointer to the null-terminated character buffer.
         *
         * For an empty default-constructed string this returns a pointer to a
         * static empty string rather than a null pointer.
         *
         * @return Null-terminated character sequence owned by this string.
         *
         * @warning The returned pointer may be invalidated by any operation that
         * reallocates or modifies the string.
         */
        const char *cStr() const;

        // Character Access and Modification

        /**
         * @brief Returns the character at @p index with bounds checking.
         *
         * @param index Zero-based character index.
         * @return Character stored at @p index.
         *
         * @throws std::out_of_range If @p index is greater than or equal to
         * @ref length().
         */
        char getCharAt(size_t index) const;

        /**
         * @brief Replaces the character at @p index with @p c.
         *
         * @param index Zero-based character index.
         * @param c Replacement character.
         *
         * @throws std::out_of_range If @p index is greater than or equal to
         * @ref length().
         */
        void setCharAt(size_t index, char c);

        /**
         * @brief Returns the first character.
         *
         * @return Character at index zero.
         *
         * @throws std::logic_error If the string is empty.
         */
        char first() const;

        /**
         * @brief Returns the last character.
         *
         * @return Character at index <tt>length() - 1</tt>.
         *
         * @throws std::logic_error If the string is empty.
         */
        char last() const;

        /**
         * @brief Removes all characters while keeping the current storage.
         *
         * @post @ref length() is zero, @ref isEmpty() is @c true, and
         * @ref cStr() points to an empty string.
         */
        void clear();

        /**
         * @brief Replaces the entire contents with @p str.
         *
         * @param str Replacement string.
         */
        void replace(const String& str);

        // Appending and Concatenation

        /**
         * @brief Appends another string.
         *
         * @param str String to append.
         * @return A reference to @c *this.
         *
         * @throws std::bad_alloc If storage allocation fails.
         *
         * @note Appending a string to itself is supported; the source bytes are
         * preserved across reallocation.
         */
        String& append(const String& str);

        /**
         * @brief Appends a null-terminated C string.
         *
         * @param str String to append.
         * @return A reference to @c *this.
         *
         * @throws std::invalid_argument If @p str is null.
         * @throws std::bad_alloc If storage allocation fails.
         */
        String& append(const char *str);

        /**
         * @brief Appends a single character.
         *
         * @param c Character to append.
         * @return A reference to @c *this.
         *
         * @throws std::bad_alloc If storage allocation fails.
         */
        String& append(const char c);

        /**
         * @brief Concatenates two strings into a new string.
         *
         * @param a Left-hand string.
         * @param b Right-hand string.
         * @return A new string containing @p a followed by @p b.
         *
         * @throws std::bad_alloc If storage allocation fails.
         */
        static String concat(const String& a, const String& b);

        /**
         * @brief Appends @p str to this string.
         *
         * @param str String to append.
         * @return A reference to @c *this.
         */
        String& operator+=(const String& str);

        // Insertion, Removal, and Replacement

        /**
         * @brief Inserts @p str before the character at @p index.
         *
         * Insertion at @ref length() is intentionally rejected; use
         * @ref append() or @ref insertOrAppend() to append at the end.
         *
         * @param index Position at which to insert; must be less than
         * @ref length().
         * @param str String to insert.
         * @return A reference to @c *this.
         *
         * @throws std::out_of_range If @p index is greater than or equal to
         * @ref length().
         * @throws std::bad_alloc If storage allocation fails.
         */
        String& insert(size_t index, const String& str);

        /**
         * @brief Inserts @p str at @p pos, or appends it when @p pos is at or
         * beyond the end of the string.
         *
         * @param pos Requested insertion position.
         * @param str String to insert or append.
         * @return A reference to @c *this.
         *
         * @throws std::bad_alloc If storage allocation fails.
         */
        String& insertOrAppend(size_t pos, const String& str);

        /**
         * @brief Removes the half-open range <tt>[range.first, range.second)</tt>.
         *
         * @param range Range to remove.
         * @return A reference to @c *this.
         *
         * @throws std::out_of_range If the range is inverted, if
         * <tt>range.first >= length()</tt>, or if
         * <tt>range.second > length()</tt>.
         */
        String& remove(std::pair<size_t, size_t> range);

        /**
         * @brief Removes up to @p length characters starting at @p start.
         *
         * The end of the removed range is clamped to the current string length.
         *
         * @param start First character to remove.
         * @param length Maximum number of characters to remove.
         * @return A reference to @c *this.
         *
         * @throws std::out_of_range If @p start is not less than
         * @ref length().
         */
        String& remove(size_t start, size_t length);

        /**
         * @brief Removes every character from @p start to the end of the string.
         *
         * @param start First character to remove.
         * @return A reference to @c *this.
         *
         * @throws std::out_of_range If @p start is not less than
         * @ref length().
         */
        String& remove(size_t start);

        /**
         * @brief Replaces a half-open range with @p str.
         *
         * An empty replacement deletes the range. When the range ends at the
         * end of the string, the replacement is appended.
         *
         * @param range Range to replace.
         * @param str Replacement string.
         * @return A reference to @c *this.
         *
         * @throws std::out_of_range If the range is invalid.
         * @throws std::bad_alloc If storage allocation fails.
         */
        String& replace(std::pair<size_t, size_t> range, const String& str);

        /**
         * @brief Replaces up to @p length characters starting at @p start.
         *
         * @param start First character to replace.
         * @param length Maximum number of characters to replace.
         * @param str Replacement string.
         * @return A reference to @c *this.
         *
         * @throws std::out_of_range If @p start is not less than
         * @ref length().
         * @throws std::bad_alloc If storage allocation fails.
         */
        String& replace(size_t start, size_t length, const String& str);

        /**
         * @brief Replaces a number of characters equal to <tt>str.length()</tt>
         * starting at @p start.
         *
         * @param start First character to replace.
         * @param str Replacement string; its length also determines how many
         * characters are removed.
         * @return A reference to @c *this.
         *
         * @throws std::out_of_range If @p start is not less than
         * @ref length().
         * @throws std::bad_alloc If storage allocation fails.
         */
        String& replace(size_t start, const String& str);

        // Searching and Substrings

        /**
         * @brief Searches for @p c starting at @p start.
         *
         * @param start First index to search.
         * @param c Character to find.
         * @return Index of the first occurrence at or after @p start, or
         * @c std::nullopt if absent.
         *
         * @throws std::out_of_range If @p start is not less than
         * @ref length().
         */
        std::optional<size_t> search(size_t start, char c) const;

        /**
         * @brief Searches for the first occurrence of @p c.
         *
         * @param c Character to find.
         * @return Index of the first occurrence, or @c std::nullopt if absent.
         *
         * @throws std::out_of_range If the string is empty.
         */
        std::optional<size_t> search(char c) const;

        /**
         * @brief Searches the whole string for @p str.
         *
         * @param str Null-terminated target sequence.
         * @return Index of the first occurrence, or @c std::nullopt if absent.
         *
         * @throws std::invalid_argument If @p str is null.
         * @throws std::out_of_range If the string is empty.
         */
        std::optional<size_t> search(const char* str) const;

        /**
         * @brief Searches a half-open range for @p str.
         *
         * A match must be fully contained in <tt>[range.first, range.second)</tt>.
         *
         * @param range Range to search.
         * @param str Null-terminated target sequence.
         * @return Index of the first occurrence, or @c std::nullopt if absent.
         *
         * @throws std::invalid_argument If @p str is null.
         * @throws std::out_of_range If the range is invalid.
         */
        std::optional<size_t> search(std::pair<size_t, size_t> range, const char* str) const;

        /**
         * @brief Searches up to @p length characters starting at @p start.
         *
         * @param start First index to search.
         * @param length Maximum number of characters to search.
         * @param str Null-terminated target sequence.
         * @return Index of the first occurrence, or @c std::nullopt if absent.
         *
         * @throws std::invalid_argument If @p str is null.
         * @throws std::out_of_range If @p start is not less than
         * @ref length().
         */
        std::optional<size_t> search(size_t start, size_t length, const char* str) const;

        /**
         * @brief Searches from @p start to the end of the string.
         *
         * @param start First index to search.
         * @param str Null-terminated target sequence.
         * @return Index of the first occurrence, or @c std::nullopt if absent.
         *
         * @throws std::invalid_argument If @p str is null.
         * @throws std::out_of_range If @p start is not less than
         * @ref length().
         */
        std::optional<size_t> search(size_t start, const char* str) const;

        /**
         * @brief Searches the whole string for another @c String.
         *
         * @param str Target string.
         * @return Index of the first occurrence, or @c std::nullopt if absent.
         *
         * @throws std::out_of_range If the string is empty.
         */
        std::optional<size_t> search(const String& str) const;

        /**
         * @brief Searches a half-open range for another @c String.
         *
         * @param range Range to search.
         * @param str Target string.
         * @return Index of the first occurrence, or @c std::nullopt if absent.
         *
         * @throws std::out_of_range If the range is invalid.
         */
        std::optional<size_t> search(std::pair<size_t, size_t> range, const String& str) const;

        /**
         * @brief Searches up to @p length characters for another @c String.
         *
         * @param start First index to search.
         * @param length Maximum number of characters to search.
         * @param str Target string.
         * @return Index of the first occurrence, or @c std::nullopt if absent.
         *
         * @throws std::out_of_range If @p start is not less than
         * @ref length().
         */
        std::optional<size_t> search(size_t start, size_t length, const String& str) const;

        /**
         * @brief Searches from @p start to the end for another @c String.
         *
         * @param start First index to search.
         * @param str Target string.
         * @return Index of the first occurrence, or @c std::nullopt if absent.
         *
         * @throws std::out_of_range If @p start is not less than
         * @ref length().
         */
        std::optional<size_t> search(size_t start, const String& str) const;

        /**
         * @brief Extracts the half-open range <tt>[range.first, range.second)</tt>.
         *
         * @param range Range to extract.
         * @return A new string containing the selected characters.
         *
         * @throws std::out_of_range If the range is inverted, if
         * <tt>range.first >= length()</tt>, or if
         * <tt>range.second > length()</tt>.
         * @throws std::bad_alloc If storage allocation fails.
         */
        String subString(std::pair<size_t, size_t> range) const;

        /**
         * @brief Extracts up to @p length characters starting at @p start.
         *
         * The end of the extracted range is clamped to the current length.
         *
         * @param start First character to extract.
         * @param length Maximum number of characters to extract.
         * @return A new string containing the selected characters.
         *
         * @throws std::out_of_range If @p start is not less than
         * @ref length().
         * @throws std::bad_alloc If storage allocation fails.
         */
        String subString(size_t start, size_t length) const;

        // Comparison and Operators

        /**
         * @brief Read-only checked character access.
         *
         * @param index Zero-based character index.
         * @return Const reference to the character at @p index.
         *
         * @throws std::out_of_range If @p index is greater than or equal to
         * @ref length().
         */
        const char& operator[](size_t index) const;

        /**
         * @brief Mutable checked character access.
         *
         * @param index Zero-based character index.
         * @return Mutable reference to the character at @p index.
         *
         * @throws std::out_of_range If @p index is greater than or equal to
         * @ref length().
         */
        char& operator[](size_t index);

        /**
         * @brief Reports whether the string is empty.
         *
         * @return @c true when the string is empty, otherwise @c false.
         */
        bool operator!() const;

    private:

        /**
         * @brief Constructs a string by taking ownership of an existing buffer.
         *
         * The newly created @c String takes ownership of @p str and will release
         * it with @c delete[] on destruction. The caller must not free or reuse
         * @p str afterwards.
         *
         * @param str Null-terminated buffer allocated with @c new[].
         *
         * @note The stored capacity is <tt>std::strlen(str) + 1</tt> bytes.
         *
         * @throws std::invalid_argument If @p str is null.
         *
         * @warning This constructor is intended for internal ownership transfer
         * (for example, from @ref subString). Prefer the copying constructor for
         * ordinary C-string input.
         */
        String(char *str);

        /**
         * @brief Computes a capacity that can hold @p length characters and a
         * terminator.
         *
         * The result is the smallest power of two greater than or equal to
         * The result is the smallest power of two greater than or equal to
         * <tt>length + 1</tt> for every representable length.
         *
         * @param length Requested character length.
         * @return Capacity in bytes, including space for the null terminator.
         *
         * @throws std::overflow_error If the next power of two is not
         * representable.
         */
        constexpr static size_t findNextCapacity(size_t length);

        /**
         * @brief Validates a C-string pointer.
         *
         * @param str Pointer to validate.
         * @throws std::invalid_argument If @p str is null.
         */
        void checkStrPtr(const char *str) const;

        /**
         * @brief Validates a character index.
         *
         * @param index Index to validate.
         * @throws std::out_of_range If @p index is not less than
         * @ref length().
         */
        void checkIndex(size_t index) const;

        /**
         * @brief Validates a half-open range.
         *
         * @param range Range to validate.
         * @throws std::out_of_range If the range is inverted, if the start is
         * not less than @ref length(), or if the end exceeds @ref length().
         */
        void checkIndexRange(std::pair<size_t, size_t> range) const;

        /**
         * @brief Converts a start position and length into a half-open range.
         *
         * @param start First index of the range.
         * @param length Requested range length.
         * @return The half-open range <tt>[start, min(start + length, length()))</tt>.
         *
         * @throws std::out_of_range If @p start is not less than
         * @ref length().
         */
        std::pair<size_t, size_t> getRangeFromStartAndLength(size_t start, size_t length) const;

        /**
         * @brief Returns the current allocated capacity.
         *
         * @return Number of bytes currently owned by the string.
         */
        size_t capacity() const;

        /**
         * @brief Replaces the stored capacity value.
         *
         * @param capacity New capacity value.
         * @return The previous capacity value.
         */
        size_t setCapacity(size_t capacity);

        /**
         * @brief Replaces the stored length value.
         *
         * @param length New length value.
         * @return The previous length value.
         */
        size_t setLength(size_t length);

        /**
         * @brief Ensures enough storage for @p newLength characters.
         *
         * The function allocates a new buffer when the requested capacity is
         * larger than the current one, writes a null terminator at
         * @p newLength, and returns the previous buffer (if any). The returned
         * pointer owns the old buffer, so it is released automatically.
         *
         * @param newLength Required character length.
         * @return A unique pointer to the previously owned buffer when
         * reallocation occurred, otherwise an empty pointer.
         *
         * @throws std::bad_alloc If allocation fails.
         * @throws std::overflow_error If the required capacity is not
         * representable.
         */
        std::unique_ptr<char[]> reallocate(size_t newLength);

        /**
         * @brief Reallocates storage and updates the stored length.
         *
         * @param newLength New character length.
         * @return A unique pointer to the previously owned buffer when
         * reallocation occurred, otherwise an empty pointer.
         *
         * @throws std::bad_alloc If allocation fails.
         * @throws std::overflow_error If the required capacity is not
         * representable.
         */
        std::unique_ptr<char[]> reallocateAndUpdateLength(size_t newLength);

        /**
         * @brief Resizes storage, preserving existing content.
         *
         * @param newLength New character length.
         * @return A reference to @c *this.
         *
         * @throws std::bad_alloc If allocation fails.
         */
        String& resize(size_t newLength);

        /**
         * @brief Resizes storage, preserving content, and updates the length.
         *
         * @param length New character length.
         * @return The previous length.
         *
         * @throws std::bad_alloc If allocation fails.
         */
        size_t resizeAndUpdateLength(size_t length);

    private:

        /** @brief Number of meaningful characters, excluding the null terminator. */
        size_t length_ { 0 };

        /** @brief Number of bytes owned by @c data_. */
        size_t capacity_ { 0 };

        /** @brief Owned null-terminated character buffer, or null when empty. */
        std::unique_ptr<char[]> data_ { nullptr };
};

/**
 * @brief Exchanges the contents of two strings.
 *
 * @param first First string.
 * @param second Second string.
 */
void swap(String& first, String& second) noexcept;

/**
 * @brief Compares two strings for content equality.
 *
 * @param lhs Left-hand string.
 * @param rhs Right-hand string.
 * @return @c true when both strings have the same length and content.
 */
bool operator==(const String& lhs, const String &rhs);

/**
 * @brief Lexicographically orders two strings.
 *
 * @param lhs Left-hand string.
 * @param rhs Right-hand string.
 * @return @c std::strong_ordering::less, @c equal, or @c greater.
 */
std::strong_ordering operator<=>(const String& lhs, const String &rhs);

/**
 * @brief Concatenates two strings into a new string.
 *
 * @param lhs Left-hand string.
 * @param rhs Right-hand string.
 * @return A new string containing @p lhs followed by @p rhs.
 *
 * @throws std::bad_alloc If storage allocation fails.
 */
String operator+(const String& lhs, const String &rhs);

/**
 * @brief Writes the string to an output stream.
 * 
 * @param os Output stream.
 * @param str String to write.
 * @return Reference to the output stream.
 */
std::ostream& operator<<(std::ostream& os, const String& str);