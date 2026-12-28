# AI-assisted development

The owner directed the research. Claude (Anthropic, Claude Opus 5.6) in Claude Code produced much of the original implementation and research record. OpenAI Codex later assisted with coordination, independent checks, packaging and documentation.

| Part | Who |
|---|---|
| Research question, scope, resource limits, approval of the frozen study, decision to publish | project owner |
| Source code, tests, experiment design in detail, proofs, analysis and documents | primarily Claude Code under the owner’s direction |
| Running the experiments | the owner and automated research workers |

What this means for a reader:

- **The mathematical arguments were written by an AI and have not been reviewed by a human mathematician.** One lemma was wrong at first and was corrected after a computer search contradicted it (`RESEARCH_LOG.md`).
- Separate implementations can still share a misunderstanding of the rules, especially when developed with the same assistant.
- Readers can replay move lists with [the standalone Python checker](../certify/wincheck.py) and inspect the [loss verification methods](../certify/README.md).
- Commit trailers record AI assistance where supplied. They describe development provenance. The project citation is in [CITATION.cff](../CITATION.cff).
