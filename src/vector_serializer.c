#include <stddef.h>
#include <math.h>
#include <json.h>
#include "../include/matrixmath_serializer.h"
#include "json_member.h"

/** {@inheritdoc} */
char *vector_serialize(const struct vector *object) {
  // Generates a JSON representation of the given Vector object.
  struct json *jobject = vector_serialize_to_json(object);
  if (jobject == NULL) {
    return NULL;
  }
  // Encode the JSON object.
  char *jstring = json_encode(jobject);
  // Clean up JSON array object after encoding.
  json_destroy(jobject);
  // Returning the JSON string.
  return jstring;
}

/** {@inheritdoc} */
struct json *vector_serialize_to_json(const struct vector *object) {
  // Check if NULL vector object passed for serialization.
  if (object == NULL) {
    return NULL;
  }
  // Create JSON array object.
  struct json *jobject = json_array();
  if (jobject == NULL) {
    return NULL;
  }
  struct json *jvalue;
  for (int i = 0; i < object->capacity; i++) {
    // Each position is inside the vector, so there is always a value.
    const double *dvalue = vector_get(object, i);
    // JSON has no NaN or infinity (RFC 8259, section 6): a non-finite
    // element cannot be written, and the call fails.
    if (isfinite(*dvalue) == 0) {
      json_destroy(jobject);
      return NULL;
    }
    // Write the element as a JSON number, with every digit it needs.
    jvalue = json_number(*dvalue);
    if (jvalue == NULL) {
      json_destroy(jobject);
      return NULL;
    }
    // An array takes every value without a key, so the call can't fail.
    (void)json_push(jobject, jvalue);
  }
  // Returning the JSON object.
  return jobject;
}

/** {@inheritdoc} */
struct json *vector_serialize_to_json_object(const char *key, const struct vector *object) {
  // Serialize the vector to JSON.
  struct json *jvector = vector_serialize_to_json(object);
  if (jvector == NULL) {
    return NULL;
  }
  // Create a JSON object with the given key and serialized vector.
  struct json *jobject = json_object(key, jvector);
  if (jobject == NULL) {
    json_destroy(jvector);
    return NULL;
  }
  // Return the JSON object.
  return jobject;
}

/** {@inheritdoc} */
struct vector *vector_unserialize_from_json_object(struct json *jobject) {
  // Validates the input.
  if (jobject == NULL) {
    return NULL;
  }
  // Check if the data passed is a JSON array.
  if (jobject->type != JSON_ARRAY) {
    return NULL;
  }
  // The members of the array; an empty array holds none, and a vector
  // needs at least one element.
  struct json *current = jobject->value;
  if (current == NULL) {
    return NULL;
  }
  // Calculate the capacity of the vector: one element per member.
  int capacity = 0;
  if (matrix_json_members_count(current, &capacity) != 0) {
    return NULL;
  }
  // Create the vector.
  struct vector *vector_object = vector_create(capacity);
  if (vector_object == NULL) {
    return NULL;
  }
  // Turn each member into a double and add it to the vector. A member
  // that is not a number fails the whole call: free the partly filled
  // vector.
  int index = 0;
  for (struct json *iterator = current; iterator != NULL; iterator = iterator->next) {
    double numeric_value = 0.0;
    if (matrix_json_member_to_double(iterator, &numeric_value) != 0) {
      vector_destroy(vector_object);
      return NULL;
    }
    // Add the double value to the vector object. It has a position for each
    // member, so the call can't fail.
    (void)vector_set(vector_object, index, numeric_value);
    // Increment the index.
    index++;
  }
  // Return the vector object.
  return vector_object;
}

/** {@inheritdoc} */
struct vector *vector_unserialize(const char *data) {
  // Check if NULL JSON data passed for unserialization.
  if (data == NULL) {
    return NULL;
  }
  // Decodes the given JSON array string.
  struct json *jobject = json_decode(data);
  if (jobject == NULL) {
    return NULL;
  }
  // The decoded object is only needed here, so it is freed whatever the result.
  struct vector *vector_object = vector_unserialize_from_json_object(jobject);
  json_destroy(jobject);
  return vector_object;
}

/** {@inheritdoc} */
struct vector *vector_get_and_unserialize_from_json_object(const char *key, struct json *json_object) {
  // Get the JSON array associated with the key.
  struct json *members = json_get_array(json_object, key);
  if (members == NULL) {
    return NULL;
  }
  // Return the unserialized vector object.
  return vector_unserialize_from_json_object(members);
}

/** {@inheritdoc} */
int vector_set_from_json_object(struct vector *destination, const char *key, struct json *json_object) {
  // Retrieve and unserialize the vector from the JSON object.
  struct vector *source = vector_get_and_unserialize_from_json_object(key, json_object);
  if (source == NULL) {
    return 1;
  }
  // Try to copy the source vector into the destination vector.
  if (vector_copy(source, destination) == 1) {
    vector_destroy(source);
    return 1;
  }
  // Free memory.
  vector_destroy(source);
  // Operation successfully completed.
  return 0;
}
