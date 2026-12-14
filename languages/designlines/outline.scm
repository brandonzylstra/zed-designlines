; A section or decision shows its text plus any priority or status tags, whether they are at the end
; of its line or on a line of tags directly under it. Plain trailing tags, which are displayed in
; comment gray, and footnote markers are left out.
(section
  title: (section_heading) @name
  (metadata ([(tag) (reference)]* . [(priority_tag) (status_tag)] @name)+)?
  (block . (note . (metadata ([(tag) (reference)]* . [(priority_tag) (status_tag)] @name)+) .))?) @item

(decision
  text: (decision_text) @name
  (metadata ([(tag) (reference)]* . [(priority_tag) (status_tag)] @name)+)?
  (block . (note . (metadata ([(tag) (reference)]* . [(priority_tag) (status_tag)] @name)+) .))?) @item

; A heading contains everything up to the next heading of its level, so the sections after it
; are listed under it.
(part (heading title: (heading_text) @name)) @item
(subpart (heading title: (heading_text) @name)) @item
