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
- `capacity_` records how many bytes are owned by `data_`.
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

The copy constructor allocates a buffer for `src.length_` characters and copies
the source bytes. The result owns an independent buffer.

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

### Move construction and move assignment

Move construction swaps the source into a default-constructed object, leaving
the source empty. Move assignment constructs a temporary from the source and
swaps it into `*this`. Both operations are `noexcept` and leave moved-from
objects valid and empty.

### Destruction

The `std::unique_ptr` member releases the buffer exactly once. The destructor is
declared `virtual` so the type can participate in polymorphic hierarchies,
although inheritance is outside the project's core scope.

---

## 3. Allocation and Capacity

All growth flows through a small set of private helpers:

| Helper | Responsibility |
|--------|----------------|
| `findNextCapacity(length)` | Compute the next power-of-two capacity. |
| `reallocate(newLength)` | Allocate if needed, write the terminator, return the old buffer. |
| `reallocateAndUpdateLength(newLength)` | Reallocate and update `length_`. |
| `resize(newLength)` | Reallocate, copy existing content, release the old buffer. |
| `resizeAndUpdateLength(newLength)` | Resize and update `length_`. |

The helpers commit state only after `new char[]` succeeds. This fixes the
original exception-safety problem where `length_` was updated before allocation.

> **Known gap:** `findNextCapacity` returns the length itself for powers of two
> instead of `length + 1`, so the null terminator can be written one byte past
> the allocation. This is tracked in
> [issue 01](issues/01-memory-safety-and-capacity-management.md). The
> documentation describes the intended invariant, not the current defective
> behaviour.

---

## 4. Range-Oriented Operations

The library uses half-open ranges `[start, end)` because they compose cleanly:

- `remove(range)` shifts the suffix `[end, length)` down to `start` and then
  shrinks the logical length to `start + (length - end)`.
- `replace(range, str)` is implemented as `remove(range).insertOrAppend(start, str)`.
  This makes an empty replacement delete the range and an end-of-string
  replacement append naturally.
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

Searching an empty string is treated as an out-of-range operation and throws
`std::out_of_range`. Callers that want a "not found" result for an empty string
should check `isEmpty()` first.

---

## 6. Null Pointer Policy

Every `const char *` entry point calls `checkStrPtr`. A null pointer throws
`std::invalid_argument` before any dereference. This gives the library one
consistent, documented policy and avoids undefined behaviour.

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

- **Strong:** copy assignment, and construction of a new result object.
- **Basic:** content-modifying operations that allocate (`append`, `insert`,
  `replace`). The object remains valid but its contents may be unspecified after
  a failed allocation.
- **No-throw:** move construction, move assignment, `swap`, and destruction.

All allocation helpers allocate before mutating member state, so a failed
allocation cannot leave dangling pointers or inconsistent length/capacity
metadata.

---

## 9. Performance Decisions

- Default-constructed strings do not allocate.
- `concat` reserves the combined length once before appending.
- `append(const String&)` uses the known `length()` instead of calling
  `strlen`.
- `insert` reallocates once and copies the prefix, middle, and suffix directly.
- `search` indexes the owned buffer directly after validating the range once.
- The unused `<print>` include was removed from the implementation.

These changes reduce allocations and repeated linear scans without changing the
public contract. Further optimizations (for example, in-place assignment when
capacity is sufficient) are tracked in
[issue 06](issues/06-performance-and-unnecessary-copying.md).

---

## 10. Known Limitations

The following items are known and tracked rather than silently ignored:

1. Capacity accounting is off by one for power-of-two lengths
   ([issue 01](issues/01-memory-safety-and-capacity-management.md)).
2. Self-append through `append(const String&)` can read a freed buffer when
   reallocation occurs ([issue 02](issues/02-null-pointer-and-lifecycle-edge-cases.md)).
3. `last()` on an empty string reports `std::out_of_range` (a
   `std::logic_error` subtype) with an underflowed index
   ([issue 03](issues/03-bounds-validation-and-mutation-bugs.md)).
4. `operator<<` is not implemented yet
   ([issue 05](issues/05-api-interface-and-specification-gaps.md)).
5. `operator=(const char *)` still allocates a temporary even when the existing
   capacity would suffice
   ([issue 06](issues/06-performance-and-unnecessary-copying.md)).
6. The public header relies on transitive includes for `std::pair`
   ([issue 05](issues/05-api-interface-and-specification-gaps.md)).
