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

- **Reuse path:** when `length() >= srcLength`, the source is copied into the
  existing buffer, a terminator is written, and only `length_` is updated.
- **Growth path:** otherwise a temporary `String` is constructed and swapped in,
  preserving the copy-and-swap guarantee.

The reuse path avoids an allocation when the new content is no longer than the
current content. Its condition is based on the logical length rather than the
owned capacity, which is the source of the regressions tracked in
[issue 08](issues/08-assignment-alias-and-empty-regressions.md). The fallback
path remains safe.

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
a value greater than `length` so the terminator always fits. For lengths below
`2^32` the result is the smallest suitable power of two. For larger lengths the
bit-propagation sequence stops at `length >> 16`, so the result is still large
enough but is not guaranteed to be the smallest power of two
([issue 07](issues/07-review-follow-up-ownership-and-semantics.md)). A request
whose next capacity would exceed `SIZE_MAX` throws `std::overflow_error`.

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

---

## 5. Searching

Character search uses `std::strchr`, which returns a pointer that can be
converted to an index. Substring search walks the requested half-open range and
stops before `end`, so a partial match near the end of the string cannot read
past the valid range. A miss returns `std::nullopt` rather than an engaged
optional containing zero.

Searching an empty haystack through the range-based overloads is treated as an
out-of-range operation and throws `std::out_of_range`, while `search(char)`
returns `std::nullopt`. The difference is documented and tracked as a
consistency gap in
[issue 07](issues/07-review-follow-up-ownership-and-semantics.md).

---

## 6. Null Pointer Policy

Every `const char *` entry point calls `checkStrPtr`. A null pointer throws
`std::invalid_argument` before any dereference. This gives the library one
consistent, documented policy and avoids undefined behaviour.

`String(char *str)` is the ownership-taking overload. It validates the pointer
but deliberately does not copy the buffer: the caller transfers ownership. It
is intended for internal use by `subString`, and its visibility is tracked in
[issue 07](issues/07-review-follow-up-ownership-and-semantics.md).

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
- The in-place C-string assignment avoids a temporary when the new content fits
  in the current length.
- The unused `<print>` include was removed from the implementation.

These changes reduce allocations and repeated linear scans without changing the
public contract. The in-place assignment fast path still needs the edge-case
corrections tracked in
[issue 08](issues/08-assignment-alias-and-empty-regressions.md).

---

## 10. Known Limitations

The following items are known and tracked rather than silently ignored:

1. The in-place C-string assignment dereferences a null buffer for an empty
   default-constructed or moved-from object, and it uses `memcpy` when the
   source may alias the destination
   ([issue 08](issues/08-assignment-alias-and-empty-regressions.md)).
2. `operator<<` is not implemented yet
   ([issue 05](issues/05-api-interface-and-specification-gaps.md)).
3. The implementation uses `std::numeric_limits` without including `<limits>`
   directly ([issue 05](issues/05-api-interface-and-specification-gaps.md)).
4. The ownership-taking constructor is public and easy to misuse
   ([issue 07](issues/07-review-follow-up-ownership-and-semantics.md)).
5. `replace(start, str)` removes `str.length()` characters, which couples the
   removed span to the replacement length
   ([issue 07](issues/07-review-follow-up-ownership-and-semantics.md)).
6. The inverted-range diagnostic writes `(start, end]` instead of the
   half-open `[start, end)`
   ([issue 07](issues/07-review-follow-up-ownership-and-semantics.md)).
7. Capacity results above 32 bits are safe but are not guaranteed to be the
   smallest power of two
   ([issue 07](issues/07-review-follow-up-ownership-and-semantics.md)).
