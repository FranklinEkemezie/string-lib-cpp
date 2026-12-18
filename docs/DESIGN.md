# Design and Engineering Notes

This document explains the reasoning behind the `String` implementation. It is
intended to be read alongside [SPECIFICATION.md](SPECIFICATION.md) and
[TRS.md](TRS.md).

---

## 1. Storage Model

`String` owns one heap-allocated `char` array:

```cpp
std::unique_ptr<char[]> data_;
size_t length_;
size_t capacity_;
```

- `length_` counts meaningful characters and excludes the terminating `'\0'`.
- `capacity_` records how many bytes are owned by `data_`, including the byte
  reserved for the terminator.
- `data_` is `nullptr` for a default-constructed empty string.

Using `std::unique_ptr<char[]>` gives the class a single owner and makes the
destructor trivial: no manual `delete[]` is needed. The buffer is still a raw
character array, so the implementation demonstrates explicit storage management
without wrapping `std::string`.

`cStr()` returns `data_.get()` when a buffer exists and a pointer to a static
empty string otherwise. This keeps `cStr()` safe to call on moved-from and
default-constructed objects without requiring an eager one-byte allocation.

---

## 2. Copying, Moving, Assignment, and Destruction

### Copy construction

The copy constructor captures `src.length()`, allocates a buffer through
`reallocateAndUpdateLength`, and copies exactly that many bytes with `memcpy`.
The terminator is written by the allocation helper. The result owns an
independent buffer.

### Copy assignment

Copy assignment uses the copy-and-swap idiom:

```cpp
auto temp { src };
swap(temp);
return *this;
```

This provides the strong exception-safety guarantee and handles self-assignment
without a special case. The temporary is destroyed after the swap and releases
the previous contents.

### C-string assignment

`operator=(const char *)` validates the pointer, measures the source once, and
then chooses a path:

- **Reuse path:** when the object owns a buffer with room for `srcLength + 1`
  bytes, the source is copied with `std::memmove`, a terminator is written, and
  only `length_` is updated. `memmove` keeps the copy defined when the source
  aliases the destination.
- **Growth path:** otherwise a temporary `String` is constructed and swapped in,
  preserving the copy-and-swap guarantee.

The guard requires a non-null owned buffer with room for the source and its
terminator. A default-constructed or moved-from object has no buffer, so it
takes the copy-and-swap path and allocates valid storage. Objects that own
enough capacity reuse their buffer through the `memmove` branch, which keeps
exact and overlapping self-assignment defined.

### Move construction and move assignment

Move construction swaps the source into a default-constructed object, leaving
the source empty. Move assignment constructs a temporary from the source and
swaps it into `*this`. Both operations are `noexcept` and leave moved-from
objects valid and empty.

### Destruction

The `std::unique_ptr` member releases the buffer exactly once. The destructor is
non-virtual because `String` is a value type and inheritance is outside the
project's core scope.

---

## 3. Allocation and Capacity

All growth flows through a small set of private helpers:

| Helper | Responsibility |
|--------|----------------|
| `findNextCapacity(length)` | Compute a capacity that holds `length` characters plus a terminator. |
| `reallocate(newLength)` | Allocate if needed, write the terminator, return the old buffer as a `std::unique_ptr<char[]>`. |
| `reallocateAndUpdateLength(newLength)` | Reallocate and update `length_`. |
| `resize(newLength)` | Reallocate and copy the existing content into the new buffer. |
| `resizeAndUpdateLength(newLength)` | Resize and update `length_`. |

`findNextCapacity` returns `1` for a zero-length request and otherwise returns
the smallest power of two greater than or equal to `length + 1`. The bit
propagation runs across the full width of `size_t`, so the result is a power of
two for every representable length, including lengths at or above `2^32` on
64-bit platforms. A request whose next capacity would exceed `SIZE_MAX` throws
`std::overflow_error`.

The helpers commit state only after `new char[]` succeeds. This fixes the
original exception-safety problem where `length_` was updated before allocation.

Ownership-taking construction, used by `subString`, records
`capacity_ = strlen(str) + 1`, so the capacity invariant holds for buffers that
were allocated outside the helper family.

---

## 4. Range-Oriented Operations

The library uses half-open ranges `[start, end)` because they compose cleanly:

- `remove(range)` shifts the suffix `[end, length)` down to `start` and then
  shrinks the logical length to `start + (length - end)`.
- `replace(range, str)` is implemented as
  `remove(range).insertOrAppend(start, str)`. This makes an empty replacement
  delete the range and an end-of-string replacement append naturally.
- `subString(range)` allocates `end - start + 1` bytes, copies the slice, and
  transfers ownership to a new `String` through the ownership-taking
  constructor. This removes the raw-buffer leak from the original implementation.

`getRangeFromStartAndLength` clamps the requested end to `length()` and guards
against `size_t` overflow in `start + length`.

The `replace(start, str)` overload delegates to
`replace(start, str.length(), str)`, so it removes up to `str.length()`
characters before inserting the replacement. This is the documented contract,
not an accident. Likewise, `insertOrAppend` intentionally appends when the
requested position is at or beyond `length()`.

---

## 5. Searching

Character search scans indices from `start` to `length()` and compares them
directly, so an interior `'\0'` is treated as ordinary content. `search(char)`
delegates to `search(0, c)`, and `search(start, char)` validates the start index
like the other start-based overloads. Substring search walks the requested
half-open range and stops before `end`, so a partial match near the end of the
string cannot read past the valid range. A miss returns `std::nullopt` rather
than an engaged optional containing zero.

All search overloads treat an empty haystack or a start index at or beyond
`length()` as an out-of-range operation and throw `std::out_of_range`. Callers
that want a "not found" result should check `isEmpty()` first.

Equality compares `length()` bytes with `std::memcmp`, and stream output writes
`length()` bytes with `ostream::write`, so interior nulls are preserved there
too. Ordering currently compares only the shorter length and falls through to
`greater` when prefix bytes match across different lengths, so shorter prefixes
and empty left-hand strings are misordered; that regression is tracked in
[issue 11](issues/11-ordering-prefix-comparison.md).

---

## 6. Null Pointer Policy

Every `const char *` entry point calls `checkStrPtr`. A null pointer throws
`std::invalid_argument` before any dereference. This gives the library one
consistent, documented policy and avoids undefined behaviour.

`String(char *str)` is the ownership-taking overload. It validates the pointer
but deliberately does not copy the buffer: the caller transfers ownership. It is
now a private constructor used internally by `subString`, so the public API
cannot accidentally take ownership of a stack buffer or string literal.

---

## 7. Const Correctness

The interface provides two checked subscript overloads:

```cpp
const char& operator[](size_t index) const;
char& operator[](size_t index);
```

A `const String` therefore cannot be mutated through `operator[]`. Other
read-only operations (`length`, `isEmpty`, `cStr`, `getCharAt`, `first`,
`last`, `search`, `subString`, comparisons) are `const`-qualified.

---

## 8. Exception-Safety Summary

- **Strong:** copy assignment, C-string assignment, and construction of a new
  result object.
- **Basic:** content-modifying operations that allocate (`append`, `insert`,
  `replace`). The object remains valid but its contents may be unspecified after
  a failed allocation.
- **No-throw:** move construction, move assignment, `swap`, and destruction.

All allocation helpers allocate before mutating member state, so a failed
allocation cannot leave dangling pointers or inconsistent length/capacity
metadata. A capacity that cannot be represented throws `std::overflow_error`.

---

## 9. Performance Decisions

- Default-constructed strings do not allocate.
- `concat` reserves the combined length once before appending.
- `append(const String&)` uses the known `length()` and copies it with `memcpy`
  instead of rescanning with `strlen`.
- Construction, insertion, resize, and substring extraction copy known lengths
  with `memcpy` rather than scanning with `strcpy` / `strncpy`.
- `insert` reallocates once and copies the prefix, middle, and suffix directly.
- `search` indexes the owned buffer directly after validating the range once.
- The in-place C-string assignment reuses owned capacity without a temporary
  when the source and its terminator fit, and otherwise falls back to
  copy-and-swap.
- The unused `<print>` include was removed from the implementation.

These changes reduce allocations and repeated linear scans without changing the
public contract.

---

## 10. Known Limitations

The following items are known and tracked rather than silently ignored:

1. `operator<=>` compares only the shorter length and returns `greater` when
   prefix bytes match across different lengths, so shorter prefixes and empty
   left-hand strings are misordered
   ([issue 11](issues/11-ordering-prefix-comparison.md)).
