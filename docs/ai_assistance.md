# AI-assisted development

This project was developed with an AI assistant, Claude (Anthropic, Claude Opus 5.6) running in Claude Code.

| Part | Who |
|---|---|
| Research question, scope, resource limits, approval of the frozen study, decision to publish | project owner |
| Source code, tests, experiment design in detail, proofs, analysis and documents | written by the assistant under the owner's instructions |
| Running the experiments | the assistant, on the owner's computer |

What this means for a reader:

- **The mathematical arguments were written by an AI and have not been reviewed by a human mathematician.** One lemma was wrong at first and was corrected after a computer search contradicted it (`RESEARCH_LOG.md`).
- Programs that check each other share no code but share an author, so they could share a misunderstanding.
- The main results do not need trust in the assistant: each win is a list of moves, checkable by `certify/wincheck.py` (standard library only), and losses have certificates for a separate C program.
- Commits written with the assistant carry a `Co-Authored-By` line.
