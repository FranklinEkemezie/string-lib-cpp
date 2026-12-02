#include <compare>
#include <cstddef>
#include <memory>
#include <optional>
#include <stdexcept>

#pragma once

class String
{

    public:

        // String Construction and Initialisation

        String();
        String(char *str);
        String(const char *str);

        virtual ~String() = default;

        String(const String& src);
        String& operator=(const String& src);
        String& operator=(const char *src);

        String(String&& src) noexcept;
        String& operator=(String&& src) noexcept;

        void swap(String& other) noexcept;

        // Core String Information

        size_t length() const;
        bool isEmpty() const;

        const char *cStr() const;

        // Character Access and Modification

        char getCharAt(size_t index) const;
        void setCharAt(size_t index, char c);
        char first() const;
        char last() const;

        void clear();
        void replace(const String& str);

        // Appending and Concatenation

        String& append(const String& str);
        String& append(const char *str);
        String& append(const char c);
        static String concat(const String& a, const String& b);
        String& operator+=(const String& str);

        // Insertion, Removal, and Replacement

        String& insert(size_t index, const String& str);
        String& insertOrAppend(size_t pos, const String& str);
        String& remove(std::pair<size_t, size_t> range);
        String& remove(size_t start, size_t length);
        String& remove(size_t start);
        String& replace(std::pair<size_t, size_t> range, const String& str);
        String& replace(size_t start, size_t length, const String& str);
        String& replace(size_t start, const String& str);

        // Searching and Substrings

        std::optional<size_t> search(char c) const;
        std::optional<size_t> search(const char* str) const;
        std::optional<size_t> search(std::pair<size_t, size_t> range, const char* str) const;
        std::optional<size_t> search(size_t start, size_t length, const char* str) const;
        std::optional<size_t> search(size_t start, const char* str) const;
        std::optional<size_t> search(const String& str) const;
        std::optional<size_t> search(std::pair<size_t, size_t> range, const String& str) const;
        std::optional<size_t> search(size_t start, size_t length, const String& str) const;
        std::optional<size_t> search(size_t start, const String& str) const;
        String subString(std::pair<size_t, size_t> range) const;
        String subString(size_t start, size_t length) const;

        // Comparison and Operators

        const char& operator[](size_t index) const;
        char& operator[](size_t index);
        bool operator!() const;

    private:
        constexpr static size_t findNextCapacity(size_t length);

        void checkStrPtr(const char *str) const;
        void checkIndex(size_t index) const;
        void checkIndexRange(std::pair<size_t, size_t> range) const;
        std::pair<size_t, size_t> getRangeFromStartAndLength(size_t start, size_t length) const;

        size_t capacity() const;
        size_t setCapacity(size_t capacity);
        size_t setLength(size_t length);

        char *reallocate(size_t newLength);
        char *reallocateAndUpdateLength(size_t newLength);
        String& resize(size_t newLength);
        size_t resizeAndUpdateLength(size_t length);

    private:

        size_t length_ { 0 };
        size_t capacity_ { 0 };
        std::unique_ptr<char[]> data_ { nullptr };
};

void swap(String& first, String& second) noexcept;

bool operator==(const String& lhs, const String &rhs);
std::strong_ordering operator<=>(const String& lhs, const String &rhs);
String operator+(const String& lhs, const String &rhs);
