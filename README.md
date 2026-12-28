# libmatrixmath_serializer

| **Language** | **Coverage** |
|---|---|
| ![C11](.github/language.svg) | [![coverage](.github/coverage.svg)](https://github.com/adrian-tech-enthusiast/libmatrixmath_serializer/actions/workflows/unit-tests.yml) |

A C library that writes libmatrixmath's vectors and matrices as JSON
([RFC 8259](https://www.rfc-editor.org/rfc/rfc8259)), and reads them back without losing a digit.

## Features

- **Exact numbers:** each value is written with every digit it needs, so it reads back with the same
  bits. Files written by version 1, which held strings with 13 decimals, still load.
- **Wrong input is refused:** a value that isn't a finite number, or a row of another length, makes
  the whole call return NULL.
- **What is written can be read:** the functions that write refuse what no reader would take, such
  as a NaN or an infinity, which JSON doesn't have.
- **Part of a larger file:** the functions whose names hold `json` work with libjson's nodes, so a
  vector or a matrix can be one member of your own JSON object.
- **No surprises for your program:** the library prints nothing, and its memory comes from
  liballocator, so your program decides about both.

## Standards and papers

| Source | What the library takes from it | Where |
|---|---|---|
| [RFC 8259, The JavaScript Object Notation (JSON) Data Interchange Format](https://www.rfc-editor.org/rfc/rfc8259) (IETF, 2017, STD 90), section 5 | a vector is an array of numbers, and a matrix is an array of its rows | every function |
| the same, section 6 | a number has no form for NaN and infinity, so a vector or a matrix that holds one is refused | every function that writes |

The RFC says how the text is written, and not what it means: that an array of arrays is a matrix,
row by row, is this library's own form. The keys of the members are yours. libjson reads and writes
the text itself.

## Requirements

You need a C compiler, such as `gcc` or `clang`. These libraries come first:

| Library | Version | What it does here |
|---|---|---|
| [liballocator](https://github.com/adrian-tech-enthusiast/liballocator#installation) | [3.2.1](https://github.com/adrian-tech-enthusiast/liballocator/releases/tag/v3.2.1) or later | gives the memory, and lets your program replace where it comes from |
| [libmatrixmath](https://github.com/adrian-tech-enthusiast/libmatrixmath#installation) | [4.1.1](https://github.com/adrian-tech-enthusiast/libmatrixmath/releases/tag/v4.1.1) or later | vectors and matrices |
| [libstr](https://github.com/adrian-tech-enthusiast/libstr#installation) | [5.6.1](https://github.com/adrian-tech-enthusiast/libstr/releases/tag/v5.6.1) or later | reads and builds texts |
| [libfile](https://github.com/adrian-tech-enthusiast/libfile#installation) | [3.4.1](https://github.com/adrian-tech-enthusiast/libfile/releases/tag/v3.4.1) or later | reads and writes files for libjson, which needs it |
| [libjson](https://github.com/adrian-tech-enthusiast/libjson#installation) | [5.0.3](https://github.com/adrian-tech-enthusiast/libjson/releases/tag/v5.0.3) or later | reads and writes JSON |

The build also needs this one, which is only a header. `.github/build.sh` fetches it. A program that
uses libmatrixmath_serializer doesn't need it:

| Library | Version | What it does here |
|---|---|---|
| [libnum](https://github.com/adrian-tech-enthusiast/libnum#installation) | [1.5.0](https://github.com/adrian-tech-enthusiast/libnum/releases/tag/v1.5.0) or later | answers small questions about numbers |

## Installation

The newest version is on the
[releases page](https://github.com/adrian-tech-enthusiast/libmatrixmath_serializer/releases). These
commands install version 4.0.3:

1. Download the library and its header:

   ```bash
   VERSION=v4.0.3
   sudo curl -fL https://github.com/adrian-tech-enthusiast/libmatrixmath_serializer/releases/download/$VERSION/libmatrixmath_serializer.so -o /usr/local/lib/libmatrixmath_serializer.so
   sudo curl -fL https://raw.githubusercontent.com/adrian-tech-enthusiast/libmatrixmath_serializer/$VERSION/include/matrixmath_serializer.h -o /usr/local/include/matrixmath_serializer.h
   ```

2. Tell the system where it is. The second command prints the path when it is found:

   ```bash
   sudo ldconfig
   ldconfig -p | grep libmatrixmath_serializer.so
   ```

To put the library into your program instead, link `libmatrixmath_serializer.a` from the same
release, and after it `libmatrixmath.a`, `libjson.a`, `libfile.a`, `libstr.a` and `liballocator.a`,
in this order, with `-lm` at the end. To build the library yourself, clone the repository, run
`.github/build.sh`, and then `sudo .github/build.sh install`, which writes to `/usr/local`, or to
the folder in `PREFIX`.

## Usage

### Example: a text and back

It writes a vector as a text, and reads it back:

```c
#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <matrixmath_serializer.h>

int main(void) {
  struct vector *values = vector_create(2);
  if (values == NULL) {
    return EXIT_FAILURE;
  }
  double *numbers = vector_get(values, 0);
  numbers[0] = 0.1;
  numbers[1] = 320.2519111111193;

  char *text = vector_serialize(values);
  struct vector *copy = vector_unserialize(text);
  if (text == NULL || copy == NULL) {
    printf("There is no memory for the text or the copy.\n");
  } else {
    const double *copied_numbers = vector_get(copy, 0);
    int is_same = copied_numbers[0] == numbers[0] && copied_numbers[1] == numbers[1];
    printf("%s\n", text);
    printf("%s\n", (is_same != 0) ? "The values are the same." : "The values differ.");
  }
  int status = (copy == NULL) ? EXIT_FAILURE : EXIT_SUCCESS;

  // The text comes from liballocator, so it goes back there, and never to free().
  allocator_free(text);
  vector_destroy(copy);
  vector_destroy(values);
  return status;
}
```

It prints:

```text
[0.10000000000000001,320.25191111111928]
The values are the same.
```

### Example: a member of your own object

A program keeps the weights of a model beside its name. It writes both into one JSON object, and
reads the weights back into a vector that it has already:

```c
#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <matrixmath_serializer.h>

/** Give the text of a model, or NULL. The caller frees it with allocator_free(). */
static char* write_model(const struct vector *weights) {
  struct json *model = json_object();
  struct json *name = json_string("first model");
  struct json *numbers = vector_to_json(weights);

  // The object takes the node, or frees one that it refuses. A node that is missing gives a 1 too.
  int name_status = json_object_add(model, "name", name);
  int weights_status = json_object_add(model, "weights", numbers);
  char *text = (name_status == 0 && weights_status == 0) ? json_encode(model) : NULL;
  json_destroy(model);
  return text;
}

/** Read the weights of a model. 0 on success; after a 1, the vector is as it was. */
static int read_weights(const char *text, struct vector *weights) {
  struct json *model = json_decode(text);
  const struct json *numbers = json_find_node(model, "weights", '\0');
  struct vector *new_weights = vector_from_json(numbers);

  // It refuses a vector that is missing, and one with another number of values.
  int status = vector_copy(new_weights, weights);
  vector_destroy(new_weights);
  json_destroy(model);
  return status;
}

int main(void) {
  struct vector *weights = vector_create_with_value(3, 0.5);
  struct vector *copy = vector_create(3);
  char *text = write_model(weights);
  int status = read_weights(text, copy);
  if (status == 0) {
    printf("%s\n", text);
  }
  allocator_free(text);
  vector_destroy(copy);
  vector_destroy(weights);
  return (status == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
```

It prints:

```text
{"name":"first model","weights":[0.5,0.5,0.5]}
```

### Compiling

Save an example as `my_program.c`, and link it with the library:

```bash
gcc -o my_program my_program.c -lmatrixmath_serializer -lmatrixmath -ljson -lallocator
```

## API

Each function is described in [`include/matrixmath_serializer.h`](include/matrixmath_serializer.h):

| Function | What it does |
|---|---|
| `vector_serialize()`, `matrix_serialize()` | write a text |
| `vector_unserialize()`, `matrix_unserialize()` | read a text into a new vector or matrix |
| `vector_to_json()`, `matrix_to_json()` | give a node of libjson, for a tree of your own |
| `vector_from_json()`, `matrix_from_json()` | read such a node into a new vector or matrix |

To read into a vector that you have already, copy the new one with `vector_copy()` of libmatrixmath,
as in the example above.

## How it is built

The library stands between libmatrixmath, which has the numbers, and libjson, which has the text. A
vector is a list of numbers, and a matrix is a list of rows:

| File | Its part |
|---|---|
| `src/json_numbers.c` | one list of numbers: writes it as a JSON array, reads it, and counts it. Which number is refused stands here only |
| `src/vector_serializer.c` | a vector, which is one such list |
| `src/matrix_serializer.c` | a matrix, which is an array with one such list for each row |

A matrix goes this way into a text and back:

1. `matrix_serialize()` calls `matrix_to_json()`, which adds the array of each row to an array.
2. libjson writes the tree of nodes as a text, and the tree is destroyed.
3. `matrix_unserialize()` lets libjson read the text, and calls `matrix_from_json()`.
4. `matrix_from_json()` compares the lengths of all rows, creates the matrix, and reads each row
   into its place.

So the text and the node can't differ in what they take.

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

## Contributing

Bug reports and pull requests are welcome.

1. Fork the repository, and create a branch for your change.
2. Make the change with a test for it, and run `.github/build.sh`, which builds the library and runs
   the tests.
3. Open a pull request that says what you changed and why.

## License

This library is licensed under the GNU General Public License v3.0. See [LICENSE](LICENSE).

## Contact

Mr. Adrián Morelos, <adrian.tech.enthusiast@gmail.com>
