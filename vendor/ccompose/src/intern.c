/* intern.c: permanent storage for runtime strings handed to Clay. */

#include "internal.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
  uint32_t hash;
  int32_t length;
  const char *chars;
} CC__InternEntry;

static CC__InternEntry *cc__intern_table = NULL;
static size_t cc__intern_cap = 0;
static size_t cc__intern_count = 0;

static uint32_t cc__intern_hash(const char *s, int32_t length) {
  uint32_t hash = 2166136261u;
  for (int32_t i = 0; i < length; ++i) {
    hash ^= (uint8_t)s[i];
    hash *= 16777619u;
  }
  return hash ? hash : 1u;
}

static void cc__intern_grow(void) {
  size_t new_cap = cc__intern_cap ? (cc__intern_cap * 2u) : 1024u;
  CC__InternEntry *new_table =
      (CC__InternEntry *)calloc(new_cap, sizeof(CC__InternEntry));
  if (new_table == NULL) {
    fprintf(stderr, "ccompose: out of memory growing string intern table\n");
    exit(EXIT_FAILURE);
  }

  for (size_t i = 0; i < cc__intern_cap; ++i) {
    if (cc__intern_table[i].chars == NULL)
      continue;

    size_t slot = (size_t)cc__intern_table[i].hash & (new_cap - 1u);
    while (new_table[slot].chars != NULL) {
      slot = (slot + 1u) & (new_cap - 1u);
    }
    new_table[slot] = cc__intern_table[i];
  }

  free(cc__intern_table);
  cc__intern_table = new_table;
  cc__intern_cap = new_cap;
}

static const char *cc__intern_get_or_add(const char *s, int32_t length) {
  if (cc__intern_cap == 0 ||
      (cc__intern_count + 1u) * 10u >= cc__intern_cap * 7u) {
    cc__intern_grow();
  }

  uint32_t hash = cc__intern_hash(s, length);
  size_t slot = (size_t)hash & (cc__intern_cap - 1u);

  while (cc__intern_table[slot].chars != NULL) {
    CC__InternEntry *entry = &cc__intern_table[slot];
    if (entry->hash == hash && entry->length == length &&
        memcmp(entry->chars, s, (size_t)length) == 0) {
      return entry->chars;
    }
    slot = (slot + 1u) & (cc__intern_cap - 1u);
  }

  char *copy = (char *)malloc((size_t)length + 1u);
  if (copy == NULL) {
    fprintf(stderr, "ccompose: out of memory interning string\n");
    exit(EXIT_FAILURE);
  }
  memcpy(copy, s, (size_t)length);
  copy[length] = '\0';

  cc__intern_table[slot] =
      (CC__InternEntry){.hash = hash, .length = length, .chars = copy};
  cc__intern_count++;
  return copy;
}

void cc__intern_shutdown(void) {
  if (cc__intern_table == NULL)
    return;

  for (size_t i = 0; i < cc__intern_cap; ++i) {
    if (cc__intern_table[i].chars != NULL) {
      free((void *)cc__intern_table[i].chars);
    }
  }

  free(cc__intern_table);
  cc__intern_table = NULL;
  cc__intern_cap = 0;
  cc__intern_count = 0;
}

CC_String CC_StrIntern(const char *s) {
  if (s == NULL || s[0] == '\0') {
    return (CC_String){.isStaticallyAllocated = true, .length = 0, .chars = ""};
  }

  int32_t length = (int32_t)strlen(s);
  const char *interned = cc__intern_get_or_add(s, length);
  return (CC_String){
      .isStaticallyAllocated = true, .length = length, .chars = interned};
}

const char *CC_IdF(const char *fmt, ...) {
  char stack[256];
  va_list args;
  va_start(args, fmt);
  int length = vsnprintf(stack, sizeof stack, fmt, args);
  va_end(args);
  if (length < 0)
    return "";
  if ((size_t)length < sizeof stack)
    return CC_StrIntern(stack).chars;

  char *heap = (char *)malloc((size_t)length + 1u);
  if (heap == NULL) {
    fprintf(stderr, "ccompose: out of memory formatting id\n");
    exit(EXIT_FAILURE);
  }
  va_start(args, fmt);
  vsnprintf(heap, (size_t)length + 1u, fmt, args);
  va_end(args);
  const char *interned = CC_StrIntern(heap).chars;
  free(heap);
  return interned;
}
