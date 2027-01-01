# Upgrading libmatrixmath_serializer

What a program has to change for each new major version of libmatrixmath_serializer,
with the newest first.

## From version 4 to version 5

It needs libmatrixmath 5 and libjson 6. Files of every earlier version still load, with the same
bits. Each line here has a twin for matrices, which starts with `matrix_`. The compiler finds these
calls:

| Version 4 | Version 5 |
|---|---|
| `vector_from_json(array)` | `vector_from_json(array, &error)`, or NULL in place of the error |
| `vector_serialize(vector)` | `json_encode(array, &error)` with the `array` of `vector_to_json(vector)`, and then `json_destroy(&array)` |
| `vector_unserialize(text)` | `vector_from_json(array, &error)` with the `array` of `json_decode(text, &error)`, and then `json_destroy(&array)` |

Two functions are new: `vector_read_json()` and `matrix_read_json()` fill a vector or a matrix that
your program has already. They stand for `matrix_from_json()`, a comparison of the sizes, a copy and
`matrix_destroy()`.

Here the compiler finds nothing, and the answer is another one:

- **A NaN or an infinity:** `vector_to_json()` gave NULL for a vector that has one. Now it gives the
  array, and `json_encode()` refuses it with `JSON_NOT_FINITE` and the name of the member. So look at
  the answer of `json_encode()`.
- **The node of a vector, and that of each row,** is a `JSON_NUMBERS` in place of a `JSON_ARRAY`. It
  has no child nodes, so a program that walks through them reads `json_node_to_numbers()` instead. A
  tree that `json_decode()` gives is as before.
- **The text of a number** is the shortest one that reads back the same: `0.1` and not
  `0.10000000000000001`. That comes with libjson 6, and the bits are the same.

## From version 3 to version 4

It needs libmatrixmath 4 and libjson 5. The functions for nodes have shorter names, and the six that
found or made a member of an object are gone, because libjson does both in one call. Each line has a
twin for matrices, which starts with `matrix_`:

| Version 3 | Version 4 |
|---|---|
| `vector_serialize_to_json(vector)` | `vector_to_json(vector)` |
| `vector_unserialize_from_json_object(array)` | `vector_from_json(array)` |
| `vector_serialize_to_json_object("weights", vector)`, and `json_object_add()` for the member that it gives | `json_object_add(object, "weights", numbers)` with the `numbers` of `vector_to_json(vector)` |
| `vector_get_and_unserialize_from_json_object("weights", object)` | `vector_from_json(numbers)` with the `numbers` of `json_find_node(object, "weights", '\0')` |
| `vector_set_from_json_object(vector, "weights", object)` | the same, and then `vector_copy()` into your vector |

The compiler finds each of these calls. Here it finds nothing, but the answer is another one:

- **Without values:** `vector_serialize()` and its twin give `NULL` for an object without values,
  which they wrote as `[]` or `[[],[]]` before. No reader took such a text.
- **A key with a dot,** such as `"layer.weights"`, was written and never found again. With `'\0'` as
  its last argument, `json_find_node()` looks for the whole key.
