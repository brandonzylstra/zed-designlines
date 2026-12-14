DesignLines for Zed
===================

A Zed extension for DesignLines (.design), a plain-text outlining format for the high-level decisions a piece of software must always follow: the guard rails that its tests, specs, and LLM-written code have to stay within.
DesignLines dims trailing metadata tags and footnote markers into subtle comment gray so human maintainers can scan hundreds of decisions almost effortlessly, and coding agents have an unambiguous, hierarchical source of truth.

![A .design file in Zed: tags dimmed, priority and status tags in color](docs/design-syntax.png)

Example
-------

~~~designlines
Accounts
--------

The app protects user accounts:
  - Accounts lock after 5 failed logins in 10 minutes @id(AUTH-01) @critical [1]
    - A successful login resets the failure counter @id(AUTH-02)
    - Admin accounts are unlocked by hand, never automatically @id(AUTH-03) @security
  - Passwords are at least 12 characters @id(AUTH-04)
  - Inactive sessions expire after 30 minutes @id(AUTH-05) @debatable
  - Login by emailed link replaces passwords @id(AUTH-06) @proposed
  [1] The lock lasts 15 minutes, and a locked request gets `429 Too Many Requests`.
~~~

There are two example files in spec/examples/: `project.design` is a realistic file, and `syntax-tour.design` shows every part of the format with a line explaining each.

<!-- Screenshot 2 goes here: Zed's outline panel for spec/examples/project.design. Save it as docs/outline.png and replace this comment with: ![The outline panel](docs/outline.png) -->

Why DesignLines?
----------------

When LLMs write most of the code and tests in a project, detailed BDD specs (like Gherkin) quickly become too verbose for humans to scan as a whole. DesignLines separates *what the software must always do* from *how it is tested*:

- Single-line decisions: Every decision fits on one line, organized into a clean, 2-space indented outline.
- Unobtrusive metadata: Tags at the end of a line, such as @id(...), and footnote markers ([1]) fade into comment gray so your eye reads only the decision text.
- Priority callouts: High-risk guardrails (@critical and @security) stand out automatically.
- Guard rails, not specs: Decisions are never exhaustive, and tests are not derived from them. Decisions keep tests, specs, and LLM-generated code within bounds.

How DesignLines differs from TaskPaper
--------------------------------------

The syntax is based on TaskPaper, a plain-text format for to-do lists, and .taskpaper files open with the same highlighting. DesignLines keeps TaskPaper's outline: lines ending in a colon, lines starting with a hyphen, plain notes, @tags, and nesting by indentation. It renames projects to sections and tasks to decisions, and adds:

- Comments: Any line starting with # is a comment.
- Document headings: A plain line at the left margin with a line of three or more = directly under it is a level one document heading, and with a line of three or more - under it a level two document heading, as in Markdown. A document heading contains everything that follows it, with no indentation needed: a level one heading runs to the next level one heading, and a level two heading runs to the next heading. A --- separator ends both. In the outline, sections are listed under their heading.
- Literal text: Anything between backticks, such as `@planned`, is literal text and is never read as a tag or a footnote marker.
- Footnotes: A [1] marker on a decision, and a matching line starting with [1] that holds the detail. A footnote indented inside a section belongs to that section, and numbering may start over in each section. A footnote that is not indented, at the end of the document, belongs to the whole document.
- Multiple documents: A line of three or more hyphens (---) separates documents in one file, so files can be combined without renumbering. Document-level footnote numbers start over after it.
- Trailing metadata: Tags at the end of a line are the decision's metadata and are dimmed. A tag used inside a sentence is displayed prominently instead.
- Tags on their own line: A line holding only tags, indented directly under a section or decision, tags that section or decision, the same as tags at the end of its line. This keeps a long line short.
- Priority tags: @critical and @security are highlighted so high-risk decisions stand out.
- Status tags: @planned, @proposed, and @debatable say whether a decision is in force. All three are highlighted wherever they appear.
- Tags at the end of a sentence: Tag names follow TaskPaper's rules, with one exception. A dot at the end of a tag name is not part of it, so a sentence can end with a tag.
- Indentation: Two spaces by default. Tabs also work.

Features
--------

- Syntax Highlighting: Dims trailing @tag and @tag(value) metadata, [1] footnote markers, and # comments, while highlighting section headings, tags used inside a sentence, and @critical / @security priority tags.
- True Subtree Folding: Collapse and expand entire sections or parent decision branches (Cmd+Option+[ / Cmd+Option+]).
- Symbol Outline & Breadcrumbs: Jump to any section or decision instantly via Zed's outline switcher (Cmd+Shift+O).
- Smart Indentation & Brackets: Defaults to 2-space soft tabs; typing (, [ or " with text selected wraps the selection.

Customizing heading and tag styles
----------------------------------

Level one document headings use your theme's bold style, and level two document headings use its title style. Each level has its own style name, so you can set them individually in your Zed settings. A new style name starts with no color, so give each one a color as well as a weight:

~~~json
"experimental.theme_overrides": {
  "syntax": {
    "emphasis.strong.h1": { "color": "#bf956a", "font_weight": 900 },
    "title.h2": { "color": "#d07277", "font_weight": 700 }
  }
}
~~~

How many distinct weights you actually see depends on your editor font. Adding "background_color" to a style puts a background behind the heading's text.

Status and priority tags have style names too: "designlines.planned" for @planned, "designlines.unsettled" for @proposed and @debatable, and "designlines.priority" for @critical and @security. Until you set them, they use colors your theme already has. For example, to make them green, yellow, and red, add these inside the same "syntax" block:

~~~json
"designlines.planned": { "color": "#50a14f" },
"designlines.unsettled": { "color": "#c18401" },
"designlines.priority": { "color": "#e45649" }
~~~

Checking your files
-------------------

`bin/lint` finds mistakes the editor can't show:

- An @id value used more than once, across all the files it's given.
- A footnote marker such as [1] with no [1] footnote in its section or its document.
- A decision wrapped onto a second line.
- A line of tags that isn't the first line under the section or decision it tags.
- A line whose prose is over 180 characters. This one is only a warning.

~~~sh
bin/lint path/to/your/*.design
~~~

It exits with a nonzero status when it finds an error, so it can run in CI. It's a single Python script with no dependencies, so you can copy it into your own project.

Installation
------------

DesignLines isn't in Zed's extension registry yet, so install it as a dev extension:

1. Clone this repository. You need git installed; Zed downloads the compiler it needs to build the grammar.
2. Open Zed's Command Palette (Cmd+Shift+P / Ctrl+Shift+P) and run zed: install dev extension.
3. Select the cloned zed-designlines directory.

Using DesignLines with Coding Agents
------------------------------------

Two pieces work together:

1. A short snippet for your project's AGENTS.md or CLAUDE.md. It is always in the agent's context, so the guard rails apply to every task:

~~~markdown
## Design Decisions (DesignLines)

- The .design files hold the high-level decisions this software must follow. They are guard rails, not a spec.
- Before changing code, read the decisions that cover it.
- If a requested change would go against a decision, stop, name the decision, and ask. Never comply silently and never refuse silently.
- Decisions do not replace the developer's instructions. Keep writing code and tests from what the developer asks for, and use the decisions to check that the result stays in bounds.
- Tests and specs are not normally derivable from decisions; decisions keep them within the right boundaries but are not expected to include all necessary details.
- Only a human adds, changes, or removes a decision. You may suggest one, tagged @proposed.
- A decision with no status tag is in force. @planned means decided but not built yet. @proposed means not in force yet, with feedback welcome and invited.
- A decision tagged @debatable is in force and may never be ignored. If you anticipate problems caused by it, raise the objection before following it; the human will accept or reject the objection, or amend their directions. You get a single appeal, and a second one only if the human appears to have misunderstood the original objection. After that, accept what the human decides.
- If a decision is vague or ambiguous in a way that affects your task, ask for clarification.
- When you finish a change, reread the decisions that cover it. If any of them is no longer true, say which ones and why, even when the developer asked for the change.
- Whenever you read a decision and can see that the software does not match it, say so, even when it has nothing to do with your task. That includes a status tag that is wrong: a @planned decision that is already built, or a decision with no status tag that is not built.
- For everything else (conflicts with tests or other decisions, exceptions, footnotes, and writing decisions), use the `designlines` skill.
~~~

2. The `designlines` skill in skills/designlines/, which holds the full guide: how to handle conflicts and exceptions, who may change what, how to write decisions, and the file format. Copy that folder into your agent's skills directory (for Claude Code, .claude/skills/designlines/).

How it works
------------

[docs/how-it-works.md](docs/how-it-works.md) explains the grammar, the scanner, and the query files, with diagrams of both.

License
-------

[MIT](LICENSE)
