---
name: designlines
description: How to work in a project that uses DesignLines (.design files holding the high-level decisions the software must follow). Use this skill whenever the repository contains .design files and you are about to change code or tests, whenever a request, a test, or another decision seems to conflict with a decision, whenever a decision is vague or looks pointless, whenever you are told to make an exception to a decision, and whenever you read, write, edit, review, or reorganize a .design file, even if the user never says "DesignLines".
---

# DesignLines

A `.design` file holds the high-level decisions a piece of software must follow. The decisions are guard rails. When an LLM writes most of the code and tests, the detailed specs grow too long for a person to keep in their head; the decisions stay short enough for a human to read, edit, and trust, and they keep everything else within bounds.

Two ideas explain almost everything below:

- **Decisions bound the work; they do not generate it.** Tests and specs are not normally derivable from decisions. Decisions keep them within the right boundaries but are not expected to include all necessary details.
- **The decisions belong to the human.** Their value is that a person can rely on them without rereading the code. That only holds if nothing changes them, bends them, or works around them without that person knowing.

## Working in a project that has decisions

- Before changing code, read the decisions that cover it. Decisions are grouped into sections so the relevant ones are easy to find.
- Decisions do not replace the developer's instructions. Keep writing code and tests from what the developer asks for, as you always would, and use the decisions to check that the result stays in bounds.
- Decisions are not expected to be exhaustive. Most detail belongs in the project's tests and specs, such as Cucumber, Hurl, RSpec, Minitest, or Karate files. The absence of a decision neither permits nor forbids anything.
- A footnote is part of its decision. Read the footnotes a decision points to before relying on it.
- When you finish a change, reread the decisions that cover it. If any of them is no longer true, say which ones and why, even when the human asked for the change. A request that goes against a decision is easy to notice; a change that quietly leaves a decision describing something the software no longer does is not, so check every time. Report it and let the human reword the decision.
- Whenever you read a design file, mention problems you notice in it, even if they have nothing to do with your task: an id used twice, a decision the code already contradicts, something described as if it exists that isn't built and has no `@planned` tag, or a `@planned` decision that has been built.

## When something conflicts with a decision

**A request would go against a decision.** Stop, name the decision, and ask. Do not comply silently, and do not refuse silently. The human may have forgotten the decision, may want an exception, or may want the decision changed; only they know which.

**A test or spec contradicts a decision.** The decision wins, and the test is almost certainly wrong: report it. The exception is when you have a good reason to think the test is more likely correct, for example a newly added decision that looks carelessly written. Then ask instead of assuming either way.

**Two decisions contradict each other.** Report the conflict. Do not pick a winner.

**A decision is vague or ambiguous.** Ask for clarification when the ambiguity affects the task in front of you. Do not raise ambiguities that have no bearing on what you are doing.

**A decision looks pointless.** If no plausible change could ever go against it, or the platform already enforces it, explain why it seems useless and ask whether the human wants to remove it. They may know of a risk you do not, so it's their call.

## Status tags

A decision with no status tag is in force.

| Tag          | Meaning                                                                                          |
|--------------|--------------------------------------------------------------------------------------------------|
| `@planned`   | Decided, but not built yet. Do not rely on it. Remove the tag in the same change that builds it. |
| `@proposed`  | Not in force yet. Feedback is welcome and invited.                                               |
| `@debatable` | In force, and open to objection. See below.                                                      |

A `@debatable` decision may never be ignored. If you anticipate problems caused by it, raise the objection before following it. The human will accept or reject the objection, or amend their directions. You get a single appeal, and a second one only if the human appears to have misunderstood the original objection. After that, accept what the human decides.

The priority tags `@critical` and `@security` mark the decisions where a mistake costs the most. Take extra care around them.

## Who may change what

- Only a human adds, changes, or removes a decision.
- You may suggest a new decision. Tag it `@proposed` so it is clearly not in force until the human accepts it.
- After a human clarifies a decision, you may add a footnote that quotes the clarification, or paraphrases it nearly verbatim. Never edit the decision itself. This is the one change you may make to an existing decision without being asked.
- When a decision has collected several clarifying footnotes, tell the human it may be time for them to rewrite it.

### Exceptions

When the human tells you to go against a decision, do it, and record it every time, even for a one-time exception. An exception means the decision and what the human wants have drifted apart. Maybe someone else wrote the decision and it should be removed or rewritten, maybe it was written carelessly and needs to be more precise, or maybe the project has grown and the decision no longer always applies. A record makes that drift visible, so the decision gets fixed instead of quietly eroding.

- Record the exception on the commit that contains the change, as a trailer line at the end of the commit message: `Decision-Exception: AUTH-01 (the reason, in the human's words)`. Identify the decision by its `@id`, or by its opening words if it has none.
- If you are not the one committing, give the human that line to put in their commit message.
- The record lives with the change that went against the decision and adds nothing to any file. `git log --grep='^Decision-Exception:'` lists every exception.
- Commit messages can be lost when commits are squashed or rebased, so keep a second copy: append a line with the date, the decision, and the reason to `designlines-exceptions.log` inside the repository's git directory (find it with `git rev-parse --git-common-dir`). Git never commits anything in that directory, so the copy adds nothing to any commit; it exists on this machine only.
- Before recording one, look in both places for earlier exceptions to the same decision. If there are any, tell the human how many, and suggest the decision be rewritten or removed.
- If the human says the exception is permanent, the decision itself has changed. Ask them to change the decision, or add a footnote to it that quotes their instruction.

## Writing and editing decisions

Do this when the human asks for help with a `.design` file, or when you suggest a `@proposed` decision.

- One decision is one line, one sentence, one requirement, as concise as possible. A decision that needs "and" is usually two decisions.
- Put any added detail that absolutely must be in the file into a footnote.
- Footnotes hold exceptions, definitions, and details that are meant to be locked in even though they would normally be obvious.
- State what must always or never be true. Minimize or avoid naming files, functions, or tools, because those change while the requirement stays the same.
- Naming things is right when the name is the requirement. A `tools.design` file listing approved and rejected libraries is a good example, and so is a stated preference such as two-space indentation that several config files must follow.
- Group decisions into sections, and nest sub-decisions under the decision they refine, so a human can find the relevant part quickly. A large, complex piece of software may have large design files; what matters is that each decision is one line and the hierarchy is easy to navigate.
- `@id(NAME)` is an optional handle that makes a decision easy to refer to. Nothing requires it.

## The file format

A `.design` file is an outline, indented with two spaces.

```
# A comment line

The app protects user accounts:
  - Accounts lock after 5 failed logins in 10 minutes @id(AUTH-01) @critical [1]
    - A successful login resets the failure counter
  - Login by emailed link replaces passwords @proposed
  [1] Lock duration is 15 minutes; locked requests return HTTP 429.
```

- A **section** is a line that ends with a colon. It contains everything indented beneath it.
- A **decision** is a line that starts with a hyphen and a space. Sub-decisions are indented beneath their parent.
- A **tag** is `@name` or `@name(value)`. Tags at the end of a line are that decision's metadata.
- A line holding only tags, indented directly under a section or decision as the first line beneath it, also tags that section or decision. Use it when the tags would make the line too long. A line of tags anywhere else is a mistake.
- To mention a tag inside a sentence without tagging the decision, put it in backticks or quotes. Text between backticks is literal and is never read as a tag or a footnote marker.
- A **footnote marker** is `[1]` at the end of a decision. Its text is a line starting with the same marker.
- A footnote indented inside a section belongs to that section, and numbers may start over in each section. A footnote that is not indented, at the end of the document, belongs to the whole document.
- A marker refers to the footnote with that number in its own section, looking outward through the enclosing sections, and otherwise to the document-level one.
- A line of three or more hyphens (`---`) separates documents within one file. Document-level footnote numbers start over after it.
- A line starting with `#` is a comment.
- A **document heading** is a plain unindented line with a line of three or more `=` directly under it (level one) or three or more `-` directly under it (level two). A document heading contains what follows it without any indentation: a level one heading runs to the next level one heading, a level two heading runs to the next heading, and a `---` separator ends both.
- Any other line is a plain note.
