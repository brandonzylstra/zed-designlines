How zed-designlines works
=========================

This extension gives Zed two things: a parser that turns the text of a `.design` file into a tree, and query files that tell Zed what to do with each part of that tree. Both use Tree-sitter, the parsing library that's built into Zed.

The pipeline
------------

~~~
grammar.js ──(bin/build: tree-sitter generate)──> src/parser.c
                                                  src/grammar.json
                                                  src/node-types.json
                                                  src/tree_sitter/*.h
src/parser.c + src/scanner.c ──(Zed: clang)──> grammars/designlines.wasm
designlines.wasm + text of a file ──> syntax tree
syntax tree + languages/designlines/*.scm ──> colors, outline, indentation
~~~

We write `grammar.js`, `src/scanner.c`, and the `.scm` files by hand. Everything else in `src/` is generated.

The syntax tree
---------------

Given this file:

~~~
Payments:
  - Refunds need approval @id(PAY-01) @critical
~~~

the parser produces this tree (`tree-sitter parse FILE` prints it):

~~~
(source_file
  (section
    title: (section_heading)
    (block
      (decision
        text: (decision_text (text))
        (metadata (tag) (priority_tag))))))
~~~

Each pair of parentheses is a node. The first word is the node's type. `title:` and `text:` are field names, which label a child by its role. Every node remembers where it starts and ends in the file, so "color this node" means "color those characters".

grammar.js
----------

`grammar.js` describes the language as a set of named rules. Each rule says what a node is made of, using a few building blocks:

| Function                  | Meaning                                             |
|---------------------------|-----------------------------------------------------|
| `seq(a, b)`               | a, then b                                           |
| `choice(a, b)`            | a or b                                              |
| `optional(a)`             | a or nothing                                        |
| `repeat(a)`, `repeat1(a)` | zero or more, one or more                           |
| `/regex/` or `'text'`     | a token: actual characters                          |
| `field('name', a)`        | label this child with a field name                  |
| `alias(a, $.b)`           | show node a under the name b                        |
| `token(prec(n, a))`       | when two tokens could match, the higher number wins |
| `prec.right(a)`           | when a rule could stop or keep going, keep going    |
| `$.name`                  | a reference to another rule                         |

For example:

~~~js
decision: $ => seq(
  token(prec(1, '- ')),                                         // the hyphen and space
  choice(
    seq(field('text', $.decision_text), optional($.metadata)),  // a sentence, then maybe trailing tags
    $.metadata                                                  // or only tags
  ),
  $._newline,                                                   // end of line
  optional($.block)                                             // indented children
),
~~~

Three more things in the file matter:

- A name that starts with an underscore, such as `_item` or `_newline`, is hidden: it's used for parsing but doesn't show up in the tree.
- `extras` lists what can appear between any two tokens. Here that's spaces and tabs, so the rules don't have to mention them.
- `externals` lists the tokens that `grammar.js` can't describe. The scanner produces those.

`prec.right` is used for document headings: a document heading keeps taking the lines after it until the next one of its level, instead of stopping as soon as it could.

[grammar.svg](grammar.svg) draws every rule as a railroad diagram:

![Railroad diagram of the grammar](grammar.svg)

Two tie-breaking rules explain details of the file. When two tokens match at the same place, the longer match wins, which is why `@criticality` is an ordinary tag instead of a priority tag. When they match the same characters, the one listed first wins, which is why `status_tag` and `priority_tag` come before `tag`.

Scanner and parser
------------------

Two jobs happen one after the other:

- Cutting the text into tokens: "this is an indent", "this is a tag", "this is the end of the line". The code that does this is called a scanner, a lexer, or a tokenizer; the three words mean the same thing.
- Arranging those tokens into a tree: "a section heading, then a newline, then an indented block of decisions: that's a section". The code that does this is the parser.

The grammar is the set of rules for what shapes the tree is allowed to take. The scanner finds the items that go into the tree.

Tree-sitter generates the parser, and most of the scanning, from `grammar.js`. It can do that because every rule only says "this is made of that, then that", so a program can work out every allowed sequence in advance and write the tables. Simple tokens such as `@name`, `[1]`, or a hyphen and a space are patterns in `grammar.js`, and they're generated into `src/parser.c` with everything else.

Generated code has two limits, and the hand-written scanner in `src/scanner.c` exists for exactly those:

- It has no memory. Whether a line is indented further than the one before depends on how far the earlier lines were indented.
- It can't look far ahead. Whether a plain line is a document heading depends on the next line. Whether a line is a section heading depends on a colon at its far end. Whether a `@tag` is trailing metadata depends on nothing but tags coming after it.

The rule of thumb: anything that can be said as "X is made of Y and Z" goes in `grammar.js` and is generated. Anything that needs remembering or peeking ahead has to be written as real code, and that's `src/scanner.c`. Tree-sitter calls it the external scanner.

The folder name `src/` is one Tree-sitter requires. It means "the C code that gets compiled", not "the code we write": everything in it is generated from `grammar.js` except `scanner.c`.

src/scanner.c
-------------

The scanner is a small hand-written C file. The parser calls it before reading each token and tells it which external tokens are allowed at that point; the scanner looks at the upcoming characters and either returns one of them or declines.

- `_indent`, `_dedent`: It keeps a stack of indentation widths. A line indented further than the top of the stack opens a block; a line indented less closes one.
- `_newline`: The end of a line (LF, CRLF, or end of file) plus any blank lines after it.
- `section_heading`: The line ends in a colon, apart from spaces and tags. This needs a look ahead to the end of the line.
- `_title_1`, `_title_2`, `heading_underline`: A document heading, which is a plain unindented line whose next line is three or more `=` (level one) or `-` (level two). This needs a look ahead to the next line. The grammar wraps a level one heading and everything up to the next one in a `part` node, and a level two heading in a `subpart`, which is why sections show up under their heading in the outline.
- `_separator_marker`: Three or more hyphens alone on an unindented line.
- `_metadata_start`, `_line_metadata_start`: A zero-width marker placed where the rest of the line is nothing but tags and footnote markers. That's how a trailing `@tag` becomes metadata while a `@tag` inside a sentence doesn't.

[scanner.svg](scanner.svg) shows the order in which the scanner makes its decisions:

![Flow diagram of the scanner](scanner.svg)

The scanner remembers two things: the indentation stack, and whether it has already produced the final newline at the end of the file. The `serialize` and `deserialize` functions save and restore them, because Tree-sitter re-parses only the edited part of a file and has to resume the scanner in the middle.

src/parser.c, grammar.json, node-types.json
-------------------------------------------

`tree-sitter generate` reads `grammar.js` and writes these three files, plus the C header files in `src/tree_sitter/` that `parser.c` and `scanner.c` include. We don't edit any of them.

- `src/parser.c` is the parser. It is almost entirely tables: for each parser state and each possible next token, a table entry says whether to read the token and move to another state (shift) or to wrap up what was read into a node (reduce). The function `ts_lex` is the tokenizer built from the regexes in `grammar.js`. The function `tree_sitter_designlines` at the end hands the tables and the scanner's functions to Tree-sitter.
- `src/grammar.json` is `grammar.js` after it has been run, as plain data.
- `src/node-types.json` lists every node type that can appear in the tree, with its fields and the children it may have. It's a reference for people and tools that write queries or walk the tree. Zed doesn't read it.

Zed doesn't run `tree-sitter generate`. It fetches `src/parser.c` and `src/scanner.c` from the repository named in `extension.toml` and compiles them to WebAssembly, which is why the generated files are committed.

The .scm files
--------------

These files are Tree-sitter queries. They use Scheme-style parentheses, but they aren't programs. Each file is a list of patterns to look for in the tree. A pattern looks like the printed tree, with captures added.

| Syntax                     | Meaning                                                      |
|----------------------------|--------------------------------------------------------------|
| `(tag)`                    | any node of type `tag`                                       |
| `(metadata (tag))`         | a `tag` that is a child of a `metadata`                      |
| `title: (section_heading)` | a child in the field `title`                                 |
| `@name`                    | a capture: give the matched node this name                   |
| `[(a) (b)]`                | a or b                                                       |
| `*`, `+`, `?`              | zero or more, one or more, optional                          |
| `.`                        | an anchor: the nodes on each side must be next to each other |
| `(#match? @x "regex")`     | only match if the text of `@x` matches the regex             |
| `; text`                   | a comment                                                    |

Tree-sitter finds the matches. Zed decides what a capture name means, and that depends on the file name.

`highlights.scm` colors text. Each capture name is a style in the editor theme:

~~~scheme
(metadata (tag) @comment)              ; a tag at the end of a line: comment gray
(decision_text (tag) @keyword @tag)    ; a tag inside a sentence: stands out
~~~

When a node has several captures, Zed uses the rightmost one the theme defines and falls back to the left. A dotted name such as `title.h2` falls back to `title`. A capture that starts with an underscore, such as `@_tag`, is only there for a `#match?` test and doesn't get a style. Tree-sitter keeps at most three captures on one node.

`outline.scm` builds the outline panel and the breadcrumbs. `@item` marks a node that gets an entry, and `@name` marks the text shown for it:

~~~scheme
(section title: (section_heading) @name) @item
~~~

`indents.scm` controls automatic indentation. `(section) @indent` means that pressing Enter after a section heading indents the next line.

`folds.scm` marks what can be folded: indented blocks, and document headings with their contents. Zed ignores it and folds by indentation; it is kept for other editors.

The rule that causes most breakage
----------------------------------

A query can only name node types that exist in the parser Zed has compiled. If a query names a node the parser doesn't have, Zed refuses to load the language and all highlighting disappears. Zed compiles the parser from the repository and revision named in `extension.toml`, but reads the `.scm` files from the working folder, so grammar and query changes must be committed together before rebuilding (and pushed, when `extension.toml` names a GitHub repository). `bin/zed-rebuild` enforces that.

The scripts
-----------

| Script            | What it does                                                                                                              |
|-------------------|---------------------------------------------------------------------------------------------------------------------------|
| `bin/build`       | Runs `tree-sitter generate` to regenerate the files in `src/` from `grammar.js`, then `bin/diagram`.                      |
| `bin/test`        | Checks the version numbers, the diagrams, and the design files, then compares each parsed example with its expected tree. |
| `bin/diagram`     | Redraws `docs/grammar.svg` and `docs/scanner.svg`. With `--check`, only reports whether they're current.                  |
| `bin/lint`        | Checks `.design` files for repeated ids, footnote markers without a footnote, and overlong lines.                         |
| `bin/commit`      | Checks that the grammar and query files are committed, and offers to commit them.                                         |
| `bin/zed-rebuild` | Asks the running Zed to rebuild the extension, unless Zed would build from a different commit.                            |
