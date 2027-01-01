# Upgrading libmatrixmath_serializer

What a program has to change for each new major version of libmatrixmath_serializer,
with the newest first.

## From version 4 to version 5

Four functions are gone, and the compiler finds each call. They were two calls in one, which a
program writes itself now. The names are as in version 4 here, and each line has a twin for
matrices, which starts with `matrix_`:

| Version 4 | Version 5 |
|---|---|
| `vector_serialize(vector)` | `json_encode(array)` with the `array` of `vector_to_json(vector)`, and then `json_destroy(array)` |
| `vector_unserialize(text)` | `vector_from_json(array)` with the `array` of `json_decode(text)`, and then `json_destroy(array)` |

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
