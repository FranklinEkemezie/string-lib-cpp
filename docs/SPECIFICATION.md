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
| Move assignment | Releases the previous contents and takes the source buffer. |
| Destruction | Releases the owned buffer with `delete[]`. |

A moved-from object is valid, empty, and safely destructible. It may be reused
by assignment, `append`, or any other mutating operation.

The `String(char *str)` constructor is an ownership-taking constructor used
internally by `subString`. Callers must pass a buffer allocated with `new[]` and
must not free it afterwards.

---

## 3. Internal Invariants

For every valid `String` object:

1. `length_` is the number of meaningful characters, excluding the null
   terminator.
2. If `data_` is non-null, `data_[length_] == '\0'`.
3. `capacity_` describes the number of bytes owned by `data_`.
4. `length_ < capacity_` whenever `data_` is non-null.
5. An empty default-constructed object has `data_ == nullptr`,
   `length_ == 0`, and `capacity_ == 0`.

> **Current implementation note:** invariant 4 is not upheld for some
> power-of-two lengths because `findNextCapacity` does not reserve the extra
> byte for the terminator. This is tracked in
> [issue 01](issues/01-memory-safety-and-capacity-management.md) and is a
> known implementation gap, not part of the intended contract.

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
`index >= length()` and otherwise delegates to `insert`.

---

## 5. Error Policy

| Condition | Exception |
|-----------|-----------|
| Null `const char *` argument | `std::invalid_argument` |
| Character index `>= length()` | `std::out_of_range` |
| Inverted range (`first > second`) | `std::out_of_range` |
| Range start `>= length()` | `std::out_of_range` |
| Range end `> length()` | `std::out_of_range` |
| `first()` or `last()` on an empty string | `std::logic_error` |
| Allocation failure | `std::bad_alloc` |

`std::out_of_range` derives from `std::logic_error`, so code that catches
`std::logic_error` for empty-string access remains correct.

### Null C-string policy

Every public entry point that accepts a `const char *` validates the pointer and
throws `std::invalid_argument` when it is null. This includes construction,
assignment, `append`, and `search`. The library never dereferences a null
pointer.

---

## 6. Searching

- `search(char)` returns the first matching index or `std::nullopt`.
- Substring searches return the first index whose full match lies inside the
  requested half-open range, or `std::nullopt`.
- A substring search on an empty string is outside the accepted range and
  throws `std::out_of_range`.
- An empty needle matches at the range start for a non-empty string.
- A match may not extend past the range end, even if it starts before it.

---

## 7. Exception Safety

| Operation | Guarantee |
|-----------|-----------|
| Copy assignment | Strong (copy-and-swap). |
| Move assignment | `noexcept`; cannot throw. |
| `append` / `insert` / `replace` | Basic: the object remains valid, but a failed allocation may leave its contents unspecified. |
| `subString` | Strong for the source; returns a new object or throws. |
| `clear` | `noexcept` in practice; does not allocate when a buffer already exists. |
| Destructor | `noexcept`. |

Allocation is committed only after `new char[]` succeeds, so a failed
allocation does not leave dangling pointers or mismatched length/capacity state.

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
   append-at-end behaviour.
3. Index and range violations throw `std::out_of_range`; null C-string pointers
   throw `std::invalid_argument`.
4. Empty-string search and out-of-range search positions throw
   `std::out_of_range`; callers should check `isEmpty()` first when a defined
   "not found" result is desired.
5. Stream output (`operator<<`) is deferred until the project reaches the
   relevant I/O material. It remains a tracked specification gap.

---

## 10. Related Documents

- [Technical Requirements Specification](TRS.md)
- [Design and Engineering Notes](DESIGN.md)
- [Offline issue index](issues/README.md)
