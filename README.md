# libmatrixmath_serializer

| **Language** | **Coverage** |
|---|---|
| ![C11](.github/language.svg) | [![coverage](.github/coverage.svg)](https://github.com/adrian-tech-enthusiast/libmatrixmath_serializer/actions/workflows/unit-tests.yml) |

A C library that writes libmatrixmath's vectors and matrices as JSON
([RFC 8259](https://www.rfc-editor.org/rfc/rfc8259)), and reads them back without losing a digit.

## Features

- **Exact numbers:** each value is written as a JSON number with every digit it needs, so it reads
  back the same. Files written by version 1, which held strings with 13 decimals, still load.
- **Wrong input is refused:** a value that isn't a finite number, or a row of another length, makes
  the whole call return NULL. So does writing a NaN or an infinity, which JSON doesn't have.
- **Part of a larger file:** the functions whose names hold `json` work with libjson's nodes, so a
  vector or a matrix can be one member of your own JSON object.
- **No surprises for your program:** the library prints nothing, and its memory comes from
  liballocator, so your program decides about both.

## Standards and papers

| Source | What the library takes from it | Where |
|---|---|---|
| [RFC 8259, The JavaScript Object Notation (JSON) Data Interchange Format](https://www.rfc-editor.org/rfc/rfc8259) (IETF, 2017, STD 90), section 5 | a vector is an array of numbers, and a matrix is an array of its rows | every function |
| the same, section 6 | a number has no form for NaN and infinity, so a vector or a matrix that holds one is refused | every function that writes |

The RFC says how the text is written, and not what it means: that an array of arrays is a matrix, row by
row, is this library's own form. The keys of the members are yours. libjson reads and writes the text
itself.

## Requirements

You need a C compiler, such as `gcc` or `clang`. These libraries come first:

| Library | Version | What it does here |
|---|---|---|
| [liballocator](https://github.com/adrian-tech-enthusiast/liballocator#installation) | [1.0.0](https://github.com/adrian-tech-enthusiast/liballocator/releases/tag/v1.0.0) or later | gives the memory, and lets your program replace where it comes from |
| [libmatrixmath](https://github.com/adrian-tech-enthusiast/libmatrixmath#installation) | [3.0.0](https://github.com/adrian-tech-enthusiast/libmatrixmath/releases/tag/v3.0.0) or later | vectors and matrices |
| [libstr](https://github.com/adrian-tech-enthusiast/libstr#installation) | [4.0.0](https://github.com/adrian-tech-enthusiast/libstr/releases/tag/v4.0.0) or later | reads and builds texts |
| [libfile](https://github.com/adrian-tech-enthusiast/libfile#installation) | [2.0.0](https://github.com/adrian-tech-enthusiast/libfile/releases/tag/v2.0.0) or later | reads and writes files |
| [libjson](https://github.com/adrian-tech-enthusiast/libjson#installation) | [4.0.0](https://github.com/adrian-tech-enthusiast/libjson/releases/tag/v4.0.0) or later | reads and writes JSON |

## Installation

The newest version is on the
[releases page](https://github.com/adrian-tech-enthusiast/libmatrixmath_serializer/releases). These
commands install version 3.0.0:

1. Download the library and its header:

   ```bash
   VERSION=v3.0.0
   sudo curl -fL https://github.com/adrian-tech-enthusiast/libmatrixmath_serializer/releases/download/$VERSION/libmatrixmath_serializer.so -o /usr/local/lib/libmatrixmath_serializer.so
   sudo curl -fL https://raw.githubusercontent.com/adrian-tech-enthusiast/libmatrixmath_serializer/$VERSION/include/matrixmath_serializer.h -o /usr/local/include/matrixmath_serializer.h
   ```

2. Tell the system where it is. The second command prints the path when it is found:

   ```bash
   sudo ldconfig
   ldconfig -p | grep libmatrixmath_serializer.so
   ```

To put the library into your program instead, link `libmatrixmath_serializer.a` from the same
release, and after it `libmatrixmath.a`, `libjson.a`, `libfile.a`, `libstr.a` and `liballocator.a`, in
this order. To build both yourself, clone the repository, run `.github/build.sh`, and then
`sudo .github/build.sh install`, which writes to `/usr/local`, or to the folder in `PREFIX`.

## Usage

### Example

It writes a vector as text, and reads it back:

```c
#include <allocator.h>
#include <matrixmath_serializer.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
  struct vector *values = vector_create(2);
  if (values == NULL) {
    return EXIT_FAILURE;
  }
  vector_set(values, 0, 0.1);
  vector_set(values, 1, 320.2519111111193);

  // The text is the caller's to free, with allocator_free().
  char *text = vector_serialize(values);
  if (text == NULL) {
    vector_destroy(values);
    return EXIT_FAILURE;
  }
  printf("%s\n", text);

  // The vector read from the text has exactly the same values.
  struct vector *copy = vector_unserialize(text);
  int is_same = copy != NULL && *vector_get(copy, 0) == *vector_get(values, 0) && *vector_get(copy, 1) == *vector_get(values, 1);
  printf("%s\n", is_same ? "The values are the same." : "The values differ.");
  vector_destroy(copy);
  allocator_free(text);
  vector_destroy(values);
  return is_same ? EXIT_SUCCESS : EXIT_FAILURE;
}
```

It prints:

```text
[0.10000000000000001,320.25191111111928]
The values are the same.
```

### Compiling

Save an example as `my_program.c`, and link it with the library:

```bash
gcc -o my_program my_program.c -lmatrixmath_serializer -lmatrixmath -lallocator
```

## API

Each function is described in [`include/matrixmath_serializer.h`](include/matrixmath_serializer.h).
Each one also has a twin for matrices, which starts with `matrix_`:

| Function | What it does |
|---|---|
| `vector_serialize()`, `vector_unserialize()` | write a text, and read it |
| `vector_serialize_to_json()`, `vector_unserialize_from_json_object()` | the same with a JSON node |
| `vector_serialize_to_json_object()` | gives a member: a key with the values |
| `vector_get_and_unserialize_from_json_object()` | finds a member by its key, and reads it into a new vector |
| `vector_set_from_json_object()` | finds a member by its key, and reads it into your vector |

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
