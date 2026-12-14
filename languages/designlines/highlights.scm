(comment) @comment
(section_heading) @title
(reference) @comment
(separator) @comment

; Headings. Each level has its own style name so a theme, or a user's theme
; overrides, can style it. Zed resolves a dotted name to the longest matching
; style the theme defines, so out of the box "emphasis.strong.h1" is the
; theme's bold style and "title.h2" is its title style.
(heading_underline) @comment
(part (heading (heading_text) @title @emphasis.strong.h1))
(subpart (heading (heading_text) @title.h2))

; Literal text between backticks.
(code) @string @text.literal

; Tags that end a line are metadata: dim them.
(metadata (tag) @comment)

; A tag with text after it is part of the sentence: make it stand out.
; Zed tries the rightmost capture first and falls back to the one on its left.
(decision_text (tag) @keyword @tag)
(note (tag) @keyword @tag)
(footnote (tag) @keyword @tag)

; Status and priority tags stand out wherever they are. Each group has its own style name
; ("designlines.planned", "designlines.unsettled", "designlines.priority") so a theme, or a user's theme
; overrides, can color it. Themes that do not define the name fall back to the captures on its left.
; Tree-sitter keeps at most three captures on one node and silently drops the rest.
((status_tag) @_tag @string @designlines.planned (#match? @_tag "^@planned"))
((status_tag) @_tag @hint @designlines.unsettled (#match? @_tag "^@(proposed|debatable)"))
(priority_tag) @constant @warning @designlines.priority
