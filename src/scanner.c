// External scanner for the DesignLines grammar.
//
// Produces the tokens the generated parser cannot work out by itself:
//   _indent / _dedent   zero-width markers around a more-indented block
//   _newline            end of a line (LF, CRLF or end of file) plus any
//                       blank lines that follow it
//   section_heading     "Some heading:" where the colon is the last thing on
//                       the line apart from whitespace and @tags
//   _metadata_start     zero-width marker in front of the tags and footnote
//                       markers that end a line
//   _line_metadata_start  the same, for a line that holds nothing else; such a
//                       line must start with a tag (listed last in the grammar)
//   _separator_marker   "---" (three or more hyphens) alone on an unindented line
//   _title_1, _title_2, a plain unindented line and the line of "=" (level one) or
//   heading_underline   "-" (level two) directly under it, which together make a heading
//
// This file is hand-written. It is NOT produced by `tree-sitter generate`.

#include <tree_sitter/parser.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

enum TokenType {
  INDENT,
  DEDENT,
  NEWLINE,
  SECTION_HEADING,
  METADATA_START,
  SEPARATOR,
  LINE_METADATA_START,
  TITLE_1,
  TITLE_2,
  HEADING_UNDERLINE,
  ERROR_SENTINEL,
};

#define MAX_DEPTH 64
#define TAB_WIDTH 2

typedef struct {
  uint16_t indents[MAX_DEPTH]; // indents[0] is always 0
  uint8_t depth;               // number of entries in use, at least 1
  bool eof_newline_done;       // the implicit newline at end of file was emitted
} Scanner;

static void reset(Scanner *s) {
  s->indents[0] = 0;
  s->depth = 1;
  s->eof_newline_done = false;
}

static inline bool is_blank(int32_t c) { return c == ' ' || c == '\t'; }

static inline bool is_eol(int32_t c) { return c == '\n' || c == '\r'; }

// The characters a tag name is made of, as in TaskPaper. Dots are handled
// separately. grammar.js repeats this list in TAG_CHAR.
static inline bool is_tag_char(int32_t c) {
  if (c < 0x80) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') || c == '_' || c == '-';
  }
  return c == 0xB7 || (c >= 0xC0 && c <= 0xD6) || (c >= 0xD8 && c <= 0xF6) ||
         (c >= 0xF8 && c <= 0x37D) || (c >= 0x37F && c <= 0x1FFF) ||
         (c >= 0x200C && c <= 0x200D) || (c >= 0x203F && c <= 0x2040) ||
         (c >= 0x2070 && c <= 0x218F) || (c >= 0x2C00 && c <= 0x2FEF) ||
         (c >= 0x3001 && c <= 0xD7FF) || (c >= 0xF900 && c <= 0xFDCF) ||
         (c >= 0xFDF0 && c <= 0xFFFD);
}

// Called with the lexer just after an "@". Reads "name" or "name(value)".
// Succeeds when that is a complete tag, leaving the lexer just after it.
static bool scan_tag(TSLexer *lexer) {
  unsigned name_length = 0;
  for (;;) {
    while (is_tag_char(lexer->lookahead)) {
      lexer->advance(lexer, false);
      name_length++;
    }
    if (name_length == 0 || lexer->lookahead != '.') break;
    // A dot belongs to the name only when another name character follows it.
    lexer->advance(lexer, false);
    if (!is_tag_char(lexer->lookahead)) return false;
  }
  if (name_length == 0) return false;
  if (lexer->lookahead == '(') {
    lexer->advance(lexer, false);
    while (!lexer->eof(lexer) && !is_eol(lexer->lookahead) && lexer->lookahead != ')') {
      bool escape = lexer->lookahead == '\\';
      lexer->advance(lexer, false);
      if (escape && !lexer->eof(lexer) && !is_eol(lexer->lookahead)) lexer->advance(lexer, false);
    }
    if (lexer->lookahead != ')') return false;
    lexer->advance(lexer, false);
  }
  return true;
}

// Consume one line ending: "\n", "\r\n" or a lone "\r".
static void consume_eol(TSLexer *lexer) {
  if (lexer->lookahead == '\r') lexer->advance(lexer, false);
  if (lexer->lookahead == '\n') lexer->advance(lexer, false);
}

// Called with the lexer on the first non-blank character of a line.
// Succeeds when the line is a section heading, leaving the token end just
// after the heading's colon. Either way the lexer is left at the end of the
// line, and *has_text says whether the line could be the title of an
// document heading: it starts like text, and the token end is just after its
// last non-blank character. That is not so for a section heading with tags
// after its colon, which therefore cannot be underlined.
static bool scan_section_heading(TSLexer *lexer, bool *has_text) {
  *has_text = false;
  int32_t first = lexer->lookahead;
  if (first == '-' || first == '[' || first == '#' || first == '@') return false;
  bool tag_after_end = false; // a tag was read after the token end was last moved

  bool candidate = false; // a colon was seen and only blanks/@tags follow it
  int32_t prev = 0;

  while (!lexer->eof(lexer) && !is_eol(lexer->lookahead)) {
    int32_t c = lexer->lookahead;

    if (c == ':') {
      lexer->advance(lexer, false);
      lexer->mark_end(lexer);
      candidate = true;
      tag_after_end = false;
    } else if (is_blank(c)) {
      lexer->advance(lexer, false);
    } else if (candidate && c == '@' && is_blank(prev)) {
      // A trailing @tag or @tag(value) keeps the line a heading.
      lexer->advance(lexer, false);
      if (!scan_tag(lexer)) candidate = false;
      if (!lexer->eof(lexer) && !is_eol(lexer->lookahead) && !is_blank(lexer->lookahead)) {
        candidate = false;
      }
      if (!candidate) lexer->mark_end(lexer);
      tag_after_end = candidate;
      prev = 'a';
      continue;
    } else {
      lexer->advance(lexer, false);
      lexer->mark_end(lexer);
      candidate = false;
      tag_after_end = false;
    }
    prev = c;
  }

  *has_text = !tag_after_end;
  return candidate;
}

// Called with the lexer at the end of a line. When the next line is nothing
// but three or more "=", or three or more "-", at the left margin, returns
// that character; otherwise returns 0. Only looks ahead.
static int32_t next_line_underline(TSLexer *lexer) {
  if (lexer->eof(lexer)) return 0;
  consume_eol(lexer);
  int32_t mark = lexer->lookahead;
  if (mark != '=' && mark != '-') return 0;
  unsigned length = 0;
  while (lexer->lookahead == mark) {
    lexer->advance(lexer, false);
    length++;
  }
  while (is_blank(lexer->lookahead)) lexer->advance(lexer, false);
  return length >= 3 && (lexer->eof(lexer) || is_eol(lexer->lookahead)) ? mark : 0;
}

// Called with the lexer on an "@" or "[". Succeeds when the rest of the line
// holds nothing but @tags, footnote markers and whitespace. Only looks ahead;
// the caller has already fixed the token end.
static bool rest_of_line_is_metadata(TSLexer *lexer) {

  while (!lexer->eof(lexer) && !is_eol(lexer->lookahead)) {
    int32_t c = lexer->lookahead;

    if (is_blank(c)) {
      lexer->advance(lexer, false);
    } else if (c == '@') {
      lexer->advance(lexer, false);
      if (!scan_tag(lexer)) return false;
    } else if (c == '[') {
      lexer->advance(lexer, false);
      unsigned digits = 0;
      while (lexer->lookahead >= '0' && lexer->lookahead <= '9') {
        lexer->advance(lexer, false);
        digits++;
      }
      if (digits == 0 || lexer->lookahead != ']') return false;
      lexer->advance(lexer, false);
    } else {
      return false;
    }
  }

  return true;
}

void *tree_sitter_designlines_external_scanner_create(void) {
  Scanner *s = (Scanner *)malloc(sizeof(Scanner));
  reset(s);
  return s;
}

void tree_sitter_designlines_external_scanner_destroy(void *payload) { free(payload); }

unsigned tree_sitter_designlines_external_scanner_serialize(void *payload, char *buffer) {
  Scanner *s = (Scanner *)payload;
  unsigned size = 0;
  buffer[size++] = (char)s->eof_newline_done;
  buffer[size++] = (char)s->depth;
  memcpy(&buffer[size], s->indents, s->depth * sizeof(uint16_t));
  size += s->depth * sizeof(uint16_t);
  return size;
}

void tree_sitter_designlines_external_scanner_deserialize(void *payload, const char *buffer,
                                                       unsigned length) {
  Scanner *s = (Scanner *)payload;
  reset(s);
  if (length < 2) return;
  s->eof_newline_done = buffer[0] != 0;
  uint8_t depth = (uint8_t)buffer[1];
  if (depth < 1 || depth > MAX_DEPTH) return;
  if (length < 2 + depth * sizeof(uint16_t)) return;
  s->depth = depth;
  memcpy(s->indents, &buffer[2], depth * sizeof(uint16_t));
}

bool tree_sitter_designlines_external_scanner_scan(void *payload, TSLexer *lexer,
                                                const bool *valid_symbols) {
  Scanner *s = (Scanner *)payload;

  // During error recovery every token is "valid"; let the parser recover.
  if (valid_symbols[ERROR_SENTINEL]) return false;

  // Indent and dedent tokens are zero-width: fix the token end here, then look ahead.
  lexer->mark_end(lexer);

  // Width of the whitespace in front of the next token. It is only compared
  // with the indent stack where the grammar allows a block to open or close,
  // which is always at the start of a line.
  uint32_t indent = 0;
  while (is_blank(lexer->lookahead)) {
    indent += lexer->lookahead == '\t' ? TAB_WIDTH : 1;
    lexer->advance(lexer, true);
  }

  if (lexer->eof(lexer)) {
    // A last line without a line ending still gets its newline token.
    if (valid_symbols[NEWLINE] && !s->eof_newline_done) {
      s->eof_newline_done = true;
      lexer->mark_end(lexer);
      lexer->result_symbol = NEWLINE;
      return true;
    }
    // Close every block that is still open.
    if (valid_symbols[DEDENT] && s->depth > 1) {
      s->depth--;
      lexer->result_symbol = DEDENT;
      return true;
    }
    return false;
  }

  if (is_eol(lexer->lookahead)) {
    if (!valid_symbols[NEWLINE]) return false;
    consume_eol(lexer);
    lexer->mark_end(lexer);
    // Swallow the blank lines that follow, so the next token starts on content.
    for (;;) {
      while (is_blank(lexer->lookahead)) lexer->advance(lexer, false);
      if (lexer->eof(lexer)) {
        lexer->mark_end(lexer);
        break;
      }
      if (!is_eol(lexer->lookahead)) break;
      consume_eol(lexer);
      lexer->mark_end(lexer);
    }
    lexer->result_symbol = NEWLINE;
    return true;
  }

  // There is content on this line.
  uint16_t current = s->indents[s->depth - 1];
  if (valid_symbols[INDENT] && indent > current && s->depth < MAX_DEPTH) {
    s->indents[s->depth++] = (uint16_t)(indent > UINT16_MAX ? UINT16_MAX : indent);
    lexer->result_symbol = INDENT;
    return true;
  }
  if (valid_symbols[DEDENT] && indent < current && s->depth > 1) {
    s->depth--;
    lexer->result_symbol = DEDENT;
    return true;
  }

  if (valid_symbols[HEADING_UNDERLINE]) {
    // The title was just read, so this line is already known to be an underline.
    int32_t mark = lexer->lookahead;
    if (mark != '=' && mark != '-') return false;
    while (lexer->lookahead == mark) lexer->advance(lexer, false);
    lexer->mark_end(lexer);
    lexer->result_symbol = HEADING_UNDERLINE;
    return true;
  }

  if (valid_symbols[SEPARATOR] && indent == 0 && lexer->lookahead == '-') {
    unsigned hyphens = 0;
    while (lexer->lookahead == '-') {
      lexer->advance(lexer, false);
      hyphens++;
    }
    lexer->mark_end(lexer);
    while (is_blank(lexer->lookahead)) lexer->advance(lexer, false);
    if (hyphens >= 3 && (lexer->eof(lexer) || is_eol(lexer->lookahead))) {
      lexer->result_symbol = SEPARATOR;
      return true;
    }
    return false;
  }

  bool inline_metadata = valid_symbols[METADATA_START] &&
                         (lexer->lookahead == '@' || lexer->lookahead == '[');
  bool whole_line_metadata = valid_symbols[LINE_METADATA_START] && lexer->lookahead == '@';
  if (inline_metadata || whole_line_metadata) {
    // Zero-width: the token end was fixed before the look-ahead began.
    if (rest_of_line_is_metadata(lexer)) {
      lexer->result_symbol = inline_metadata ? METADATA_START : LINE_METADATA_START;
      return true;
    }
    return false;
  }

  if (valid_symbols[SECTION_HEADING]) {
    bool has_text = false;
    bool is_section = scan_section_heading(lexer, &has_text);
    // An underline makes a heading of any plain line, even one that ends in a colon.
    if ((valid_symbols[TITLE_1] || valid_symbols[TITLE_2]) && indent == 0 && has_text) {
      int32_t mark = next_line_underline(lexer);
      if (mark == '=' && valid_symbols[TITLE_1]) {
        lexer->result_symbol = TITLE_1;
        return true;
      }
      if (mark == '-' && valid_symbols[TITLE_2]) {
        lexer->result_symbol = TITLE_2;
        return true;
      }
    }
    if (is_section) {
      lexer->result_symbol = SECTION_HEADING;
      return true;
    }
  }

  return false;
}
