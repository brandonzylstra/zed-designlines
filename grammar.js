// DesignLines grammar.
//
// Indentation, line endings and section headings are recognized by the
// hand-written external scanner in src/scanner.c.

// Tag names follow TaskPaper: letters (accented ones too), digits, "_" and "-",
// and dots between those characters. A dot at the end of a name is not part of
// it, so a tag can end a sentence. src/scanner.c repeats this in is_tag_char.
const TAG_CHAR = 'A-Za-z0-9_\\-' +
  '\\u00B7\\u00C0-\\u00D6\\u00D8-\\u00F6\\u00F8-\\u037D\\u037F-\\u1FFF\\u200C-\\u200D\\u203F-\\u2040' +
  '\\u2070-\\u218F\\u2C00-\\u2FEF\\u3001-\\uD7FF\\uF900-\\uFDCF\\uFDF0-\\uFFFD';
const TAG_NAME = `[${TAG_CHAR}]+(\\.[${TAG_CHAR}]+)*`;
// "(value)": anything up to the closing parenthesis; a backslash escapes the next character.
const TAG_VALUE = '(\\((\\\\[^\\r\\n]|[^)\\\\\\r\\n])*\\))?';

module.exports = grammar({
  name: 'designlines',

  externals: $ => [
    $._indent,
    $._dedent,
    $._newline,
    $.section_heading,
    $._metadata_start,
    $._separator_marker,
    $._line_metadata_start,
    $._title_1,
    $._title_2,
    $.heading_underline,
    $._error_sentinel,
  ],

  extras: $ => [/[ \t]/],

  rules: {
    source_file: $ => seq(
      optional($._newline),
      repeat(choice($._item, $.separator, $.part, $.subpart))
    ),

    // A line of three or more hyphens at the left margin. It separates the
    // documents of a multi-document file; footnote numbers start over after it.
    separator: $ => seq($._separator_marker, $._newline),

    // A plain line at the left margin with a line of three or more "=" or "-"
    // directly under it is a document heading: "=" for level one, "-" for level two.
    // The scanner recognizes both lines.
    //
    // A document heading owns what follows it, with no indentation needed. A part is a
    // level one heading and everything up to the next level one heading. A
    // subpart is a level two heading and everything up to the next heading.
    // A separator ends both.
    part: $ => prec.right(seq(
      alias($._heading_1, $.heading),
      repeat(choice($._item, $.subpart))
    )),

    subpart: $ => prec.right(seq(
      alias($._heading_2, $.heading),
      repeat($._item)
    )),

    _heading_1: $ => seq(
      field('title', alias($._title_1, $.heading_text)),
      $._newline,
      $.heading_underline,
      $._newline
    ),

    _heading_2: $ => seq(
      field('title', alias($._title_2, $.heading_text)),
      $._newline,
      $.heading_underline,
      $._newline
    ),

    _item: $ => choice(
      $.comment,
      $.section,
      $.decision,
      $.footnote,
      $.note
    ),

    comment: $ => seq(
      token(prec(2, /#[^\r\n]*/)),
      $._newline
    ),

    // A section heading ("Payments:"), optionally followed by tags, then its indented children.
    section: $ => seq(
      field('title', $.section_heading),
      optional($.metadata),
      $._newline,
      optional($.block)
    ),

    decision: $ => seq(
      token(prec(1, '- ')),
      choice(
        seq(field('text', $.decision_text), optional($.metadata)),
        $.metadata
      ),
      $._newline,
      optional($.block)
    ),

    // The sentence of a decision, without the metadata that ends the line.
    decision_text: $ => repeat1($._inline),

    _inline: $ => choice(
      $.priority_tag,
      $.status_tag,
      $.tag,
      $.reference,
      $.code,
      $.text
    ),

    // The tags and footnote markers that end a line: everything from the first
    // one after which nothing else follows. The scanner finds where it starts.
    // A tag or marker with text after it is not metadata; it stays inline.
    metadata: $ => seq(
      $._metadata_start,
      repeat1($._metadata_item)
    ),

    _metadata_item: $ => choice($.priority_tag, $.status_tag, $.tag, $.reference),

    // A line that is nothing but metadata. It must start with a tag, because a
    // line that starts with a footnote marker is a footnote definition.
    _line_metadata: $ => seq(
      $._line_metadata_start,
      repeat1($._metadata_item)
    ),

    // "[1] Explanation" at the start of a line.
    footnote: $ => seq(
      field('marker', $.reference),
      repeat(choice($.priority_tag, $.status_tag, $.tag, $.code, $.text)),
      optional($.metadata),
      $._newline,
      optional($.block)
    ),

    // Any other line. It cannot start with a footnote marker; that is a footnote.
    note: $ => seq(
      choice(
        seq(choice($.priority_tag, $.status_tag, $.tag, $.code, $.text), repeat($._inline), optional($.metadata)),
        alias($._line_metadata, $.metadata)
      ),
      $._newline,
      optional($.block)
    ),

    block: $ => seq(
      $._indent,
      repeat1($._item),
      $._dedent
    ),

    // Tags that say whether a decision is in force. Listed before `tag` for the same reason as priority_tag.
    status_tag: $ => new RegExp(`@(planned|proposed|debatable)${TAG_VALUE}`),

    // Listed before `tag` so it wins when both match the same characters;
    // a longer name such as @criticality is still an ordinary tag.
    priority_tag: $ => new RegExp(`@(critical|security)${TAG_VALUE}`),

    tag: $ => new RegExp(`@${TAG_NAME}${TAG_VALUE}`),

    reference: $ => /\[\d+\]/,

    // Literal text between backticks, as in Markdown. Nothing inside it is a tag
    // or a footnote marker.
    code: $ => /`[^`\r\n]+`/,

    // A run of words. A word cannot start with "@" or "[" (those start tags and
    // footnote markers) but may contain "@", so user@example.com stays text.
    // A word cannot contain a backtick, which starts literal text.
    // A lone "@", "[" or backtick that starts none of those is text too.
    text: $ => token(choice(
      /[^\s@\[`][^\s\[`]*([ \t]+[^\s@\[`][^\s\[`]*)*/,
      '@',
      '[',
      '`'
    )),
  }
});
