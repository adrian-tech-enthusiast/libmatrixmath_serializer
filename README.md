# libmatrixmath_serializer

| **Language** | **Coverage** |
|---|---|
| ![C11](.github/language.svg) | [![coverage](.github/coverage.svg)](https://github.com/adrian-tech-enthusiast/libmatrixmath_serializer/actions/workflows/unit-tests.yml) |

A C library that writes libmatrixmath's vectors and matrices as JSON
([RFC 8259](https://www.rfc-editor.org/rfc/rfc8259)), and reads them back without losing a digit.

## Features

- **Exact numbers:** each value comes back with the same bits. Files of version 1, whose numbers are
  strings with 13 decimals, still load.
- **Wrong input is refused, with the reason:** the error says what is wrong and where, such as
  "row 2: element 3 is no finite number".
- **Into a matrix that you have:** `matrix_read_json()` fills it when the size is the same.
  Otherwise, and for a mistake in the last row too, every value stays as it was.
- **What is written can be read:** JSON has no NaN and no infinity. When a vector or a matrix holds
  one, `json_encode()` of libjson refuses the tree, and names the member that has it.
- **Part of a larger file:** the functions work with libjson's nodes, so a vector or a matrix can be
  a text of its own, or one member of your own JSON object.
- **Little memory for a large matrix:** on its way to the file, a number takes 8 bytes, as in the
  matrix. A tree that libjson reads from a text takes 72 bytes for each.
- **No surprises for your program:** the library prints nothing, and its memory comes from
  liballocator, so your program decides about both.
- **Several threads** can use it at the same time, each with a tree and with objects of its own: the
  library keeps nothing between two calls.

## Standards and papers

| Source | What the library takes from it | Where |
|---|---|---|
| [RFC 8259, The JavaScript Object Notation (JSON) Data Interchange Format](https://www.rfc-editor.org/rfc/rfc8259) (IETF, 2017, STD 90), section 5 | a vector is an array of numbers, and a matrix is an array of its rows | every function |
| the same, section 6 | a number has no form for NaN and infinity, so an array that holds one is refused | every function that reads; `json_encode()` refuses it when it is written |

The RFC says how the text is written, and not what it means: that an array of arrays is a matrix,
row by row, is this library's own form. The keys of the members are yours. libjson reads and writes
the text itself.

## Requirements

You need a C compiler, such as `gcc` or `clang`. These libraries come first:

| Library | Version | What it does here |
|---|---|---|
| [liballocator](https://github.com/adrian-tech-enthusiast/liballocator#installation) | [4.3.0](https://github.com/adrian-tech-enthusiast/liballocator/releases/tag/v4.3.0) or later | gives the memory, and lets your program replace where it comes from |
| [libmatrixmath](https://github.com/adrian-tech-enthusiast/libmatrixmath#installation) | [5.1.3](https://github.com/adrian-tech-enthusiast/libmatrixmath/releases/tag/v5.1.3) or later | vectors and matrices |
| [libstr](https://github.com/adrian-tech-enthusiast/libstr#installation) | [6.7.1](https://github.com/adrian-tech-enthusiast/libstr/releases/tag/v6.7.1) or later | reads the numbers that are strings |
| [libfile](https://github.com/adrian-tech-enthusiast/libfile#installation) | [4.4.2](https://github.com/adrian-tech-enthusiast/libfile/releases/tag/v4.4.2) or later | reads and writes files for libjson, which needs it |
| [libjson](https://github.com/adrian-tech-enthusiast/libjson#installation) | [6.5.1](https://github.com/adrian-tech-enthusiast/libjson/releases/tag/v6.5.1) or later | reads and writes JSON |

The build also needs these two, which are only headers. `.github/build.sh` fetches them. A program
that uses libmatrixmath_serializer doesn't need them:

| Library | Version | What it does here |
|---|---|---|
| [libnum](https://github.com/adrian-tech-enthusiast/libnum#installation) | [2.2.1](https://github.com/adrian-tech-enthusiast/libnum/releases/tag/v2.2.1) or later | answers small questions about numbers |
| [libutf8](https://github.com/adrian-tech-enthusiast/libutf8#installation) | [1.1.1](https://github.com/adrian-tech-enthusiast/libutf8/releases/tag/v1.1.1) or later | looks at characters for libstr and libjson, which need it |

Only the tests need [libtest](https://github.com/adrian-tech-enthusiast/libtest), and
`.github/build.sh` fetches it.

## Installation

The newest version is on the
[releases page](https://github.com/adrian-tech-enthusiast/libmatrixmath_serializer/releases). These
commands install version 5.0.3:

1. Download the library and its header:

   ```bash
   VERSION=v5.0.3
   sudo curl -fL https://github.com/adrian-tech-enthusiast/libmatrixmath_serializer/releases/download/$VERSION/libmatrixmath_serializer.so.5 -o /usr/local/lib/libmatrixmath_serializer.so.5
   sudo ln -sf libmatrixmath_serializer.so.5 /usr/local/lib/libmatrixmath_serializer.so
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
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <json.h>
#include <matrixmath_serializer.h>

/**
 * Write two numbers as a text, and read them back.
 *
 * @return int
 *   EXIT_SUCCESS, or EXIT_FAILURE without memory.
 */
int main(void) {
  double numbers[] = {0.1, 320.2519111111193};
  const struct vector values = {.items = numbers, .count = 2};

  // The array becomes a text, and the text an array again.
  struct json_error error;
  struct json *array = vector_to_json(&values);
  char *text = json_encode(array, &error);
  struct json *read_array = json_decode(text, &error);
  struct vector *copy = vector_from_json(read_array, &error);
  if (copy == NULL) {
    fprintf(stderr, "Error: there is no memory for the text or the copy.\n");
  } else {
    bool is_same = copy->items[0] == numbers[0] && copy->items[1] == numbers[1];
    printf("%s\n", text);
    printf("%s\n", is_same ? "The values are the same." : "The values differ.");
  }
  int exit_status = (copy == NULL) ? EXIT_FAILURE : EXIT_SUCCESS;

  // The text comes from liballocator, so it goes back there, and never to free().
  allocator_free(text);
  json_destroy(&array);
  json_destroy(&read_array);
  vector_destroy(&copy);
  return exit_status;
}
```

It prints:

```text
[0.1,320.2519111111193]
The values are the same.
```

### Example: a member of your own object

A program keeps the weights of a model beside its name. It writes both into one JSON object, and
reads the weights back. The second text has a mistake, and the error says where:

```c
#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <json.h>
#include <matrixmath_serializer.h>

/**
 * Write a model as a text.
 *
 * @param const struct matrix *weights
 *   Its weights.
 * @param struct json_error *error
 *   Receives the reason of a refusal.
 *
 * @return char*
 *   The text, which the caller frees with allocator_free(), or NULL.
 */
static char* write_model(const struct matrix *weights, struct json_error *error) {
  struct json *model = json_object();
  json_add_text(model, "name", "first model");
  struct json *rows = matrix_to_json(weights);
  json_object_add(model, "weights", rows);

  // The object remembers what was missing, so one look at the end is enough.
  char *text = json_encode(model, error);
  json_destroy(&model);
  return text;
}

/**
 * Read the weights of a model.
 *
 * @param const char *text
 *   The model.
 * @param struct json_error *error
 *   Receives the reason of a refusal.
 *
 * @return struct matrix*
 *   The weights, which the caller destroys, or NULL.
 */
static struct matrix* read_weights(const char *text, struct json_error *error) {
  struct json *model = json_decode(text, error);
  if (model == NULL) {
    return NULL;
  }
  const struct json *rows = json_find(model, "weights");
  struct matrix *weights = matrix_from_json(rows, error);
  json_destroy(&model);
  return weights;
}

/**
 * Write a model, read it back, and read one with a mistake.
 *
 * @return int
 *   EXIT_SUCCESS, or EXIT_FAILURE without memory.
 */
int main(void) {
  double numbers[] = {0.5, 1.5, 2.5, 3.5};
  const struct matrix weights = {.items = numbers, .row_count = 2, .column_count = 2};
  struct json_error error;
  char *text = write_model(&weights, &error);
  struct matrix *copy = read_weights(text, &error);
  int exit_status = (copy == NULL) ? EXIT_FAILURE : EXIT_SUCCESS;
  if (copy != NULL) {
    printf("%s\n", text);
  } else {
    fprintf(stderr, "Error: the weights can't be written and read back: %s.\n", error.reason);
  }
  allocator_free(text);
  matrix_destroy(&copy);

  struct matrix *wrong_copy = read_weights("{\"weights\":[[0.5,1.5],[2.5]]}", &error);
  if (wrong_copy == NULL) {
    printf("The weights are refused: %s.\n", error.reason);
  }
  matrix_destroy(&wrong_copy);
  return exit_status;
}
```

It prints:

```text
{"name":"first model","weights":[[0.5,1.5],[2.5,3.5]]}
The weights are refused: row 2: the number of elements is 1, and 2 is needed.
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
| `vector_to_json()`, `matrix_to_json()` | give a node of libjson, which `json_encode()` writes as a text, alone or in a tree of your own |
| `vector_from_json()`, `matrix_from_json()` | read such a node into a new vector or matrix |
| `vector_read_json()`, `matrix_read_json()` | read such a node into a vector or matrix of your program, which has the same size |

A function that reads fills a `struct json_error` of libjson, when it gets one. Its `status` is the
kind of the refusal, and its `reason` a sentence with the place:

| Status | What was wrong |
|---|---|
| `JSON_BAD_ARGUMENT` | there is no array, such as for a member that the object doesn't have; or the vector or matrix to fill has no values |
| `JSON_WRONG_TYPE` | the node or a row is no array, or an element is no number, such as `null` |
| `JSON_TOO_SMALL`, `JSON_TOO_LARGE` | an array is empty, or a row is shorter or longer than the first one; or the array has another size than the vector or matrix to fill |
| `JSON_NOT_FINITE` | an element is NaN or infinite, in a tree that your program built |
| `JSON_NO_MEMORY` | there is not enough memory |

## How it is built

The library stands between libmatrixmath, which has the numbers, and libjson, which has the text. A
vector is a list of numbers, and a matrix is a list of rows. Each file calls only those above it:

| File | Its part |
|---|---|
| `src/refusal.c` | writes why an array is refused |
| `src/json_numbers.c` | one list of numbers: counts it and reads it. Which number is refused stands here only |
| `src/vector_serializer.c` | a vector, which is one such list |
| `src/matrix_serializer.c` | a matrix, which is an array with one such list for each row |

A matrix goes this way into a text and back:

1. `matrix_to_json()` adds a node for each row to an array. `json_numbers()` of libjson makes the
   node, which holds all numbers of the row in one block.
2. `json_encode()` writes the tree as a text.
3. `json_decode()` reads the text into a new tree, which has a node for each number.
4. `matrix_from_json()` compares the lengths of all rows, creates the matrix, and reads each row
   into its place.

`matrix_read_json()` does the same, and then copies the new matrix into yours. So nothing of yours
changes before every number is read.

## Upgrading

[UPGRADING.md](UPGRADING.md) says what a program has to change for each new major version.

## Contributing

Bug reports and pull requests are welcome.

1. Fork the repository, and create a branch for your change.
2. Make the change with a test for it, and run `.github/build.sh`, which builds the library and runs
   the tests.
3. Open a pull request that says what you changed and why.

What you send in comes under Apache-2.0 too, as section 5 of the license says.

## License

[Apache License 2.0](LICENSE), from version 4.1.0 on. You may use, change and pass on the library,
also in a program that is closed or sold. The license, the copyright lines and [NOTICE](NOTICE) have
to stay with it, and a file that you change has to say so. The versions before stay under the GNU
General Public License v3.0.

To credit the library, name it with its author and its address:

> libmatrixmath_serializer by Adrián Morelos,
> https://github.com/adrian-tech-enthusiast/libmatrixmath_serializer

[CITATION.cff](CITATION.cff) has the same for a program that writes a list of references.

## Contact

Mr. Adrián Morelos, <adrian.tech.enthusiast@gmail.com>
