/**
 * @file vector_serializer.c
 * @brief A vector as JSON: an array of its numbers. First as a node, then as a text, then as a member with
 *   a key.
 */

#include <stddef.h>
#include <json.h>
#include "../include/matrixmath_serializer.h"
#include "json_numbers.h"

/** {@inheritdoc} */
struct json *vector_serialize_to_json(const struct vector *object) {
  if (object == NULL) {
    return NULL;
  }
  return matrix_internal_numbers_to_json(object->items, object->capacity);
}

/** {@inheritdoc} */
struct vector *vector_unserialize_from_json_object(struct json *jobject) {
  int count = 0;
  if (matrix_internal_count_array(jobject, &count) != 0) {
    return NULL;
  }
  struct vector *vector_object = vector_create(count);
  if (vector_object == NULL) {
    return NULL;
  }
  if (matrix_internal_numbers_from_json(jobject->value, vector_object->items) != 0) {
    vector_destroy(vector_object);
    return NULL;
  }
  return vector_object;
}

/** {@inheritdoc} */
char *vector_serialize(const struct vector *object) {
  struct json *numbers = vector_serialize_to_json(object);
  if (numbers == NULL) {
    return NULL;
  }
  char *text = json_encode(numbers);
  json_destroy(numbers);
  return text;
}

/** {@inheritdoc} */
struct vector *vector_unserialize(const char *data) {
  if (data == NULL) {
    return NULL;
  }
  struct json *numbers = json_decode(data);
  if (numbers == NULL) {
    return NULL;
  }
  struct vector *vector_object = vector_unserialize_from_json_object(numbers);
  json_destroy(numbers);
  return vector_object;
}

/** {@inheritdoc} */
struct json *vector_serialize_to_json_object(const char *key, const struct vector *object) {
  struct json *numbers = vector_serialize_to_json(object);
  if (numbers == NULL) {
    return NULL;
  }
  struct json *member = json_object(key, numbers);
  if (member == NULL) {
    json_destroy(numbers);
    return NULL;
  }
  return member;
}

/** {@inheritdoc} */
struct vector *vector_get_and_unserialize_from_json_object(const char *key, struct json *json_object) {
  struct json *numbers = json_get_array(json_object, key);
  if (numbers == NULL) {
    return NULL;
  }
  return vector_unserialize_from_json_object(numbers);
}

/** {@inheritdoc} */
int vector_set_from_json_object(struct vector *destination, const char *key, struct json *json_object) {
  struct vector *source = vector_get_and_unserialize_from_json_object(key, json_object);
  if (source == NULL) {
    return 1;
  }
  int status = vector_copy(source, destination);
  vector_destroy(source);
  return status;
}
