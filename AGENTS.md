
Agent Guidelines
================

1. Design Decisions (DesignLines)
---------------------------------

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
- This repository's decisions are in spec/*.design. The files in spec/examples/ are examples, not decisions for this repository.
- For everything else (conflicts with tests or other decisions, exceptions, footnotes, and writing decisions), read skills/designlines/SKILL.md.

2. Repository & Build Constraints (zed-designlines)
---------------------------------------------------

- Pure Grammar Extension: Do not commit Cargo.toml, Cargo.lock, or bindings/ to the repository root. Zed detects a root Cargo.toml as a Rust extension crate and will fail to compile the grammar.
- Generated C Sources Must Be Committed: Zed's extension builder compiles C directly with clang and does not run tree-sitter generate. Whenever grammar.js is edited:
	1. Run bin/build to regenerate src/parser.c.
	2. Run bin/test and make sure every corpus test in spec/corpus/ passes.
	3. Commit grammar.js, src/parser.c, src/grammar.json, src/node-types.json, src/scanner.c, and src/tree_sitter/, together with any query files that changed with them.
	4. Run bin/zed-rebuild to rebuild the dev extension in Zed. It refuses while grammar or query changes are uncommitted, or while the repository and revision named in extension.toml are not at the current commit (push first when that is a GitHub URL).
- src/scanner.c is hand-written (indentation, line endings, section headings). Never delete or regenerate it.
- Zed builds the grammar from the repository and revision named in extension.toml, not from the working tree. Zed reads the query files from the working tree, so rebuilding in Zed while a query names a node the committed parser lacks breaks the language. Commit grammar and query changes together before rebuilding.
- Ignored Build Artifacts: Never commit grammars/ or target/.
- Tree-sitter Queries: The queries Zed reads (highlights.scm, outline.scm, indents.scm) live in languages/designlines/. A query that names a node or token the grammar does not define stops Zed from loading the language at all.
