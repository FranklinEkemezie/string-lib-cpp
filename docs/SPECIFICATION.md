# String Library Specification

This document records the public contract of `string-lib-cpp` and the design
decisions that refine or clarify the original [Technical Requirements
Specification](TRS.md). It is the reference used by the implementation, tests,
and issue reports.

---

## 1. Scope

The library provides a single value type, `String`, that owns a dynamically
allocated null-terminated character buffer. It does not wrap `std::string`, and
it does not use templates in its public interface.

The following features are explicitly out of scope, in line with TRS §12:

- Unicode grapheme clusters, normalization, and locale-aware collation.
- Regular expressions.
- Custom allocators.
- Thread-safe concurrent mutation of one object.
- Small-string optimization (SSO).
- A complete reproduction of the `std::string` API.

---

## 2. Ownership and Lifetime

| Operation | Ownership behaviour |
|-----------|---------------------|
| Default construction | Owns no heap buffer; `cStr()` returns a static empty string. |
| C-string construction | Deep-copies the source into a newly allocated buffer. |
| Copy construction | Deep-copies the source; both objects are independent. |
| Move construction | Transfers the buffer; the source becomes valid and empty. |
| Copy assignment | Copy-and-swap; the previous contents are released. |
| C-string assignment | Copies the source; reuses the existing buffer when it is large enough, otherwise copy-and-swap. |
| Move assignment | Releases the previous contents and takes the source buffer. |
| Destruction | Releases the owned buffer with `delete[]`. |

A moved-from object is valid, empty, and safely destructible. It may be reused
by assignment, `append`, or any other mutating operation.

The `String(char *str)` constructor is a private ownership-taking constructor
used internally by `subString`. It records the buffer capacity as
`strlen(str) + 1`. Callers pass buffers through the public copying constructor
instead.

---

## 3. Internal Invariants

For every valid `String` object:

1. `length_` is the number of meaningful characters, excluding the null
   terminator.
2. If `data_` is non-null, `data_[length_] == '\0'`.
3. `capacity_` describes the number of bytes owned by `data_`. It includes room
   for the terminator.
4. `length_ < capacity_` whenever `data_` is non-null.
5. An empty default-constructed object has `data_ == nullptr`,
   `length_ == 0`, and `capacity_ == 0`.

Capacity growth always allocates at least `length + 1` bytes.
`findNextCapacity` returns the smallest power of two that can hold the content
and its terminator for every representable length, and throws
`std::overflow_error` when that capacity cannot be represented.

---

## 4. Range Convention

All APIs that accept `std::pair<size_t, size_t>` interpret the pair as a
**half-open range** `[first, second)`:

- `first` is inclusive.
- `second` is exclusive.
- `first` must be strictly less than `length()`.
- `second` must be less than or equal to `length()`.
- `first <= second` must hold.

The helper `getRangeFromStartAndLength(start, length)` converts a start and a
requested length into `[start, min(start + length, length()))`. A zero length
therefore produces an empty range `[start, start)`.

### End insertion

`insert(index, str)` requires `index < length()`. To insert at the end, use
`append(str)` or `insertOrAppend(index, str)`. `insertOrAppend` appends when
`index >= length()` and otherwise delegates to `insert`. The
append-at-or-past-end behaviour is intentional; use `insert` when a bounds
error is preferred.

### Replacement length

`replace(start, str)` replaces up to `str.length()` characters beginning at
`start`. This is intentional: when the replacement fits in the remainder of the
string, the total length is unchanged. Use `replace(start, length, str)` when
the removed span must be specified independently.

---

## 5. Error Policy

| Condition | Exception |
|-----------|-----------|
| Null `const char *` argument | `std::invalid_argument` |
| Character index `>= length()` | `std::out_of_range` |
| Inverted range (`first > second`) | `std::out_of_range` |
| Range start `>= length()` | `std::out_of_range` |
| Range end `> length()` | `std::out_of_range` |
| Search on an empty string or from a start `>= length()` | `std::out_of_range` |
| `first()` or `last()` on an empty string | `std::logic_error` |
| Allocation failure | `std::bad_alloc` |
| Capacity request that cannot be represented | `std::overflow_error` |

`std::out_of_range` derives from `std::logic_error`, so code that catches
`std::logic_error` for empty-string access remains correct.
`std::overflow_error` derives from `std::runtime_error` and is raised only when
the next capacity would exceed `SIZE_MAX`.

### Null C-string policy

Every public entry point that accepts a `const char *` validates the pointer and
throws `std::invalid_argument` when it is null. This includes construction,
assignment, `append`, and `search`. The library never dereferences a null
pointer.

---

## 6. Searching

- `search(char)` searches from index zero and returns the first matching index
  or `std::nullopt`.
- Character search scans indices in `[start, length())` and treats an interior
  null character as ordinary content.
- `search(start, char)` searches from `start` and returns the first matching
  index at or after it, or `std::nullopt`.
- Character and substring searches validate their start index. A search on an
  empty string, or from an index at or beyond `length()`, throws
  `std::out_of_range`.
- Substring searches return the first index whose full match lies inside the
  requested half-open range, or `std::nullopt`.
- An empty needle matches at the range start for a non-empty string.
- A match may not extend past the range end, even if it starts before it.

---

## 7. Exception Safety

| Operation | Guarantee |
|-----------|-----------|
| Copy assignment | Strong (copy-and-swap). |
| C-string assignment | Strong: in-place copies cannot throw, and the growth path uses copy-and-swap. |
| Move assignment | `noexcept`; cannot throw. |
| `append` / `insert` / `replace` | Basic: the object remains valid, but a failed allocation may leave its contents unspecified. |
| `subString` | Strong for the source; returns a new object or throws. |
| `clear` | `noexcept` in practice; does not allocate when a buffer already exists. |
| Destructor | `noexcept`. |

Allocation is committed only after `new char[]` succeeds, so a failed
allocation does not leave dangling pointers or mismatched length/capacity state.
The reallocation helpers return the previous buffer through a
`std::unique_ptr<char[]>`, which releases it automatically and removes the
possibility of a manual `delete[]` leak.

---

## 8. Pointer Invalidation

`cStr()` returns a pointer owned by the string. The pointer is invalidated by:

- any operation that reallocates the buffer (`append`, `insert`, `replace`,
  growth during assignment, `clear` on a moved-from object);
- destruction of the string;
- move assignment of another string into the object.

Read-only operations (`length`, `isEmpty`, `getCharAt`, `first`, `last`,
`search`, `subString`, comparisons) do not invalidate the pointer.

---

## 9. Approved Changes and Clarifications

The following decisions refine the original TRS and are reflected in the tests:

1. Ranges are half-open. Earlier inclusive-range behaviour was ambiguous and
   caused off-by-one errors in `remove`, `replace`, `subString`, and `search`.
2. `insert` rejects end insertion; `insertOrAppend` provides the explicit
   append-at-end behaviour. Positions at or beyond `length()` append by design.
3. Index and range violations throw `std::out_of_range`; null C-string pointers
   throw `std::invalid_argument`.
4. Character and substring searches validate their start index. A search on an
   empty string or from an invalid start throws `std::out_of_range`; callers
   should check `isEmpty()` first when a defined "not found" result is desired.
5. Capacity growth reserves the byte for the null terminator, so the allocation
   always has room for `data_[length_]`. `findNextCapacity` propagates the
   highest set bit across the full width of `size_t`.
6. `operator=(const char *)` tests `data_` and the owned capacity before
   reusing storage, and uses `memmove` for the in-place copy, so overlapping
   source pointers are defined. Objects without owned storage take the
   copy-and-swap path.
7. The destructor is non-virtual because `String` is a value type and
   inheritance is out of scope.
8. `replace(start, str)` removes `str.length()` characters. This is the
   documented, intentional semantics of the overload.
9. The ownership-taking constructor `String(char *)` is private and reserved for
   internal buffer transfer.
10. Stream output (`operator<<`) writes `length()` bytes with `ostream::write`
    and returns the stream, so interior null characters are preserved and
    output expressions can be chained.
11. Character search scans the valid index range and equality compares stored
    bytes, so interior null characters are ordinary content. Ordering still
    mishandles different lengths; see
    [issue 11](issues/11-ordering-prefix-comparison.md).

---

## 10. Known Gaps

These items are outside the contract above or are still being addressed:

| Area | Status | Reference |
|------|--------|-----------|
| `operator<=>` returns `greater` when prefix bytes match across different lengths, misordering shorter prefixes and empty left-hand strings | Open bug | [issue 11](issues/11-ordering-prefix-comparison.md) |

---

## 11. Related Documents

- [Technical Requirements Specification](TRS.md)
- [Design and Engineering Notes](DESIGN.md)
- [Offline issue index](issues/README.md)
