# Titanium security toolchain

The unified GitHub Actions workflow adapts the checks used by the System Monitor repository to
the Titanium compiler's actual source tree and build system.

| Control | Scope | Policy |
|---|---|---|
| Semgrep | C++ source | Security-audit and OWASP Top 10 rules; error-level findings fail the scan. |
| TruffleHog | Git history and changes | Verified exposed credentials block the job. |
| OSV-Scanner | Dependency manifests and lockfiles | Recursive vulnerability scan; scanner errors and actionable findings are visible in CI. |
| zizmor | GitHub Actions workflows | High-severity workflow findings block the scan. |
| Super-Linter | GitHub Actions and YAML files | Validates workflow and YAML syntax. |
| Syft | Source dependency inventory | Publishes a CycloneDX JSON SBOM artifact. |
| Grype | Source SBOM | High and critical vulnerabilities fail the scan; SARIF is uploaded when available. |
| CodeQL | C++ compiler | Manual build-mode analysis using the project's LLVM/CMake build. |
| Dependency Review | Pull-request dependency changes | Newly introduced high or critical vulnerabilities block the review. |
| OpenSSF Scorecard | Repository supply-chain posture | Runs as an isolated job in the unified workflow, with only the OIDC and code-scanning permissions it needs. |
| Dependabot | GitHub Actions dependencies | Opens weekly update pull requests; it does not auto-merge changes. |

Third-party GitHub Actions are pinned to full commit SHAs. Jobs use least-privilege
permissions, and checkout disables persisted credentials.

Prowler is intentionally not included: this repository currently has no supported
infrastructure-as-code deployment to audit. Codecov is also omitted until the
compiler has a configured coverage-reporting pipeline.

These scans complement, but do not replace, compiler correctness tests, cross-target
ABI validation, binary inspection, and runtime tests. A successful security scan is
not proof that generated executables are safe or correct.
