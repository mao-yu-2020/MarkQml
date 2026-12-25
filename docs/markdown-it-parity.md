# Markdown rendering parity notes

This document records the external reference used while hardening `RenderMark`.
It is intentionally written against a specific upstream revision so future QML
changes can be compared without guessing.

## Reference implementation

- Project: [markdown-it](https://github.com/markdown-it/markdown-it)
- Version: `15.0.3`
- Revision: `a8c00d4` (`15.0.3 released`, 2026-10-16)
- License: MIT
- Why this project:
  - it is a mature, widely deployed CommonMark parser and renderer;
  - its block/inline rule split is close to the `cmark-gfm` AST used by
    `RenderMark`, so token/edge-case comparisons are meaningful;
  - its link validator and HTML escaping rules are explicit and testable;
  - it is independent of Qt, so it gives us a non-QML reference for layout
    semantics, escaping, and dangerous-link handling.

`markdown-it` is not shipped or linked into `RenderMark`; it is only a reference
oracle for tests and review.

## Behaviours compared

The following fixtures were rendered with `markdown-it` 15.0.3 using
`html: false`, `linkify: true`, `typographer: false`, plus
`markdown-it-task-lists` 2.1.1 for GFM task items.

| Area | markdown-it behaviour | RenderMark target |
| --- | --- | --- |
| Raw HTML | renders raw HTML unless `html: false` escapes `<em>` as text | default `htmlPolicySafeSubset` sanitizes and renders the safe rich-text subset; `htmlPolicyEscape` is opt-in |
| Links | rejects `javascript:`, `vbscript:`, `file:`, and most `data:` URLs | relative links and anchors can render, while automatic external opening is restricted to `http`, `https`, and `mailto` |
| Tables | emits per-column `text-align:left/center/right` | map `alignments` to the native cell alignment |
| Task lists | emits disabled checkbox plus label | render a native checkbox plus label; clicking emits `tasklistToggled` and leaves source write-back to the host |
| Fenced code | keeps fence language in `language-*` class | keep the language label and code as plain text |
| Softbreak | emits a source newline inside the paragraph (browsers render as a space) | default to a space; `preserveSoftBreaks` can show a visible break |
| Inline code | escapes content and wraps it in `<code>` | escape content and use a monospace inline run |
| Images | validates the source URL before rendering | reject unsafe schemes; resolve relative URLs against `baseUrl`; support local/data/remote sources and `allowRemoteImages` |

## Deliberate differences

- `RenderMark` renders the document with QML components rather than an embedded
  browser. `parser.toHtml()` remains available as a parser output API, but the
  on-screen renderer is native QML; `markdown-it` is used only as a parsing and
  security reference.
- Task-list toggling is host-controlled. Clicking emits
  `tasklistToggled(node, checked)`; the library does not rewrite the source
  Markdown by itself.
- Link rendering and external opening are separate policies. Relative links and
  anchors are renderable, whereas automatic desktop opening is limited to
  `http`, `https`, and `mailto`. `openLinksExternally: false` lets the host
  handle `linkActivated` itself.
- Math formulas and Mermaid flowcharts are RenderMark extensions outside this
  markdown-it parity baseline and are covered by their dedicated tests.

## Verification fixtures

The comparison fixtures cover:

1. paragraphs with long CJK text and inline emphasis;
2. nested emphasis/strong/strikethrough;
3. inline code and fenced code with a language;
4. GFM tables with left/center/right alignment;
5. task lists (`[x]` and `[ ]`) mixed with normal list items;
6. raw HTML blocks/inlines;
7. `javascript:`, `data:`, relative, and `mailto:` links;
8. images with local and remote sources;
9. hard/soft line breaks;
10. autolinks.

These are the cases that the QML components must keep aligned when the
renderer is extended.
