# Repository instructions for ChatGPT Codex

## Branch policy
- The only working and target branch for this repository is `main`.
- Do not create, rename, or switch to another branch.
- Make authorized repository changes directly on `main`.
- Do not open a pull request that requires a separate head branch. If the connected Codex workflow cannot write directly to `main`, stop and explain the limitation instead of creating another branch.
- Never force-push, rewrite published history, or weaken branch protection.

## Codex attribution
- For every commit authored with ChatGPT Codex assistance, include this exact trailer as the final line of the commit message:
  `Co-authored-by: ChatGPT Codex <codex@openai.com>`
- Keep the authenticated GitHub account as the actual committer. Do not impersonate a separate GitHub user or claim that Codex has repository permissions it does not have.
- Do not rewrite existing commits solely to add attribution.

## Change quality
- Inspect the existing implementation and project conventions before editing.
- Make complete, coherent changes; do not leave placeholder or half-implemented features.
- Run the relevant tests, builds, and static checks available in the repository.
- Report exactly what changed, which checks ran, and any failures or limitations. Never claim a test passed unless it was actually run.
