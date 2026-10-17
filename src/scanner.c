// scanner.c
// IFJ_IAL_compiler, 9.10. 2026
// Authors: Michal Knop (xknopmi00), Dominik Pazdera (xpazded00)
// Standard: C99
// Lexical Analyzer for IFJ26 language.

#include "scanner.h"

#include <ctype.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define MIN_LINE_LEN 128
#define MIN_LINE_COUNT 32

/**
 * @typedef txt_buffer
 * @brief Container for source code.
 *
 */
typedef struct txt_buffer {
  char *buffer;    // Array containing lines of code separated by '\0' (doesn't
                   // contain '\n')
  size_t len;      // Number of chars read
  size_t max_len;  // Max length of buffer
  size_t *line_offsets;   // Array of offsets into buffer that point to start of
                          // every line
  size_t line_count;      // Number of lines read
  size_t max_line_count;  // Max number of lines
} txt_buffer;

/**
 * @brief Appends a character to the buffer. Reallocates buffer if needed.
 *
 * @param buff Pointer to the buffer
 * @param c Character to be appended
 * @return false on reallocation error, true otherwise
 */
bool buff_append_char(txt_buffer *buff, char c) {
  if (buff->len + 1 >= buff->max_len) {
    size_t new_len = (buff->max_len == 0) ? MIN_LINE_LEN : buff->max_len * 2;
    char *tmp_buff = realloc(buff->buffer, new_len);
    if (!tmp_buff) return false;
    buff->buffer = tmp_buff;
    buff->max_len = new_len;
  }
  buff->buffer[buff->len++] = c;
  return true;
}

/**
 * @brief Adds another offset to line_offsets. Reallocates if needed.
 *
 * @param buff Pointer to the buffer
 * @param offset Offset to be appended
 * @return False if reallocation error, else true
 */
bool buff_append_line(txt_buffer *buff, size_t offset) {
  if (buff->line_count + 1 >= buff->max_line_count) {
    size_t new_len =
        (buff->max_line_count == 0) ? MIN_LINE_COUNT : buff->max_line_count * 2;
    size_t *tmp_line = realloc(buff->line_offsets, new_len * sizeof(size_t));
    if (!tmp_line) return false;
    buff->line_offsets = tmp_line;
    buff->max_line_count = new_len;
  }
  buff->line_offsets[buff->line_count++] = offset;
  return true;
}

/**
 * @brief Commits or discards the last written line based on its content
 *
 * @param buff Pointer to the buffer
 * @param line_start Pointer to the start of last written line
 * @param has_code false if the line only contains whitespace characters or
 * comments, true otherwise
 */
void buff_reached_line_end(txt_buffer *buff, size_t *line_start,
                           bool *has_code) {
  if (*has_code) {
    buff_append_line(buff, *line_start);
    buff_append_char(buff, '\0');

    *line_start = buff->len;
    *has_code = false;
  } else {
    buff->len = *line_start;
  }
}

/**
 * @brief Prints contents of buffer to stdout
 *
 * @param buff Pointer to the buffer
 */
void buff_print(const txt_buffer *buff) {
  if (!buff || !buff->buffer || !buff->line_offsets) return;

  for (size_t i = 0; i < buff->line_count; i++) {
    const char *line = buff->buffer + buff->line_offsets[i];
    printf("%s\n", line);
  }
}

/**
 * @brief Buffer destructor
 *
 * @param buff Pointer to the buffer
 */
void buff_free(txt_buffer *buff) {
  if (!buff) return;

  free(buff->buffer);
  free(buff->line_offsets);
  buff->buffer = NULL;
  buff->line_offsets = NULL;
  buff->line_count = 0;
  buff->max_line_count = 0;
  buff->len = 0;
  buff->max_len = 0;
}

/**
 * @brief Loads source code from stdin, deletes all comments and empty lines
 *
 * @return Buffer containing the stripped code
 *
 * @note FSM in this function was adopted from Michal Knop's solution of IJC DU1
 */
txt_buffer strip_input() {
  FILE *fptr = stdin;
  uint32_t state = 0;
  int32_t char_read;
  bool has_code = false;

  size_t line_start = 0;

  txt_buffer buffer;
  buffer.buffer = NULL;
  buffer.len = 0;
  buffer.max_len = 0;
  buffer.line_offsets = NULL;
  buffer.line_count = 0;
  buffer.max_line_count = 0;

  while ((char_read = getc(fptr)) != EOF) {
    switch (state) {
      case 0:
        if (char_read == '/')
          state = 1;
        else if (char_read == '"') {
          buff_append_char(&buffer, char_read);
          has_code = true;
          state = 6;
        } else if (char_read == '\'') {
          buff_append_char(&buffer, char_read);
          has_code = true;
          state = 8;
        } else if (char_read == '\n') {
          buff_reached_line_end(&buffer, &line_start, &has_code);
          break;
        } else {
          buff_append_char(&buffer, char_read);
          if (!isspace(char_read)) {
            has_code = true;
          }
        }
        break;

      case 1:
        if (char_read == '*')
          state = 2;
        else if (char_read == '/')
          state = 4;
        else {
          buff_append_char(&buffer, '/');
          has_code = true;
          state = 0;
          ungetc(char_read, fptr);
        }
        break;

      case 2:
        if (char_read == '*')
          state = 3;
        else if (char_read == '\n')
          buff_reached_line_end(&buffer, &line_start, &has_code);
        break;

      case 3:
        if (char_read == '/') {
          if (has_code) {
            buff_append_char(&buffer, ' ');
          }
          state = 0;
        } else if (char_read == '\n')
          buff_reached_line_end(&buffer, &line_start, &has_code);
        else if (char_read != '*')
          state = 2;
        break;

      case 4:
        if (char_read == '\\')
          state = 5;
        else if (char_read == '\n') {
          buff_reached_line_end(&buffer, &line_start, &has_code);
          state = 0;
        }
        break;

      case 5:
        if (char_read != '\\') state = 4;
        break;

      case 6:
        if (char_read == '\\') {
          state = 7;
        } else if (char_read == '"') {
          state = 0;
        }
        buff_append_char(&buffer, char_read);
        has_code = true;
        break;

      case 7:
        buff_append_char(&buffer, char_read);
        has_code = true;
        state = 6;
        break;

      case 8:
        if (char_read == '\\') {
          state = 9;
        } else if (char_read == '\'') {
          state = 0;
        }
        buff_append_char(&buffer, char_read);
        has_code = true;
        break;

      case 9:
        buff_append_char(&buffer, char_read);
        state = 8;
        break;
    }
  }

  buff_reached_line_end(&buffer, &line_start, &has_code);
  return buffer;
}

void buff_test() {
  txt_buffer buffer = strip_input();

  buff_print(&buffer);

  buff_free(&buffer);
}
