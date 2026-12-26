# Titanium security toolchain

The unified GitHub Actions workflow runs the security checks against the Titanium source tree and its actual CMake/LLVM build.

| Control | Pinned version | Scope and policy |
|---|---:|---|
| Semgrep | 1.190.0 | C++ security-audit and OWASP Top 10 rules; error-level findings fail the scan. |
| TruffleHog | 3.101.0 | Git history and changes; verified exposed credentials block the job. |
| OSV-Scanner | Action 2.8.1 / scanner 2.8.1 | Recursive vulnerability scan; scanner errors and actionable findings are visible in CI. |
| zizmor | Action 0.9.2 / CLI 1.33.1 | GitHub Actions workflow security audit; high-severity findings block the scan. |
| Super-Linter | 9.0.0 | Validates GitHub Actions and YAML files. |
| Syft | 1.58.0 | Generates the CycloneDX JSON source SBOM artifact. |
| Grype | Action 7.4.3 / scanner 0.122.1 | Scans the source SBOM; high and critical vulnerabilities fail the job. |
| CodeQL Action | 4.39.7 | C++ analysis with a manually configured CMake/Ninja build. |
| Dependency Review | 5.0.1 | Newly introduced high or critical dependency vulnerabilities block the review. |
| OpenSSF Scorecard Action | 2.6.0 / engine 5.7.0 | Repository supply-chain posture, with scoped OIDC and code-scanning permissions. |
| Dependabot | GitHub Actions ecosystem | Opens weekly update pull requests; it does not auto-merge changes. |
| CMake / Ninja | 4.5.2 / 1.13.2 | Official stable CMake archive verified by SHA-256; Ninja version checked on the runner. |
| GitHub checkout | 7.0.1 | Retrieves source with persisted credentials disabled. |
| GitHub cache | 6.1.0 | Caches LLVM and CMake/Ninja build outputs. |
| GitHub upload-artifact | 7.0.2 | Uploads SARIF and SBOM artifacts. |

Third-party GitHub Actions are pinned to full commit SHAs. Jobs use least-privilege
permissions, and checkout disables persisted credentials.

The CodeQL `build-mode: manual` setting is intentional: the workflow configures and
builds Titanium with its actual LLVM toolchain. CodeQL may report that an overlay
database is unavailable for this mode; it then creates a normal full database. This
is informational and does not mean the C++ analysis failed.

Prowler is intentionally not included: this repository currently has no supported
infrastructure-as-code deployment to audit. Codecov is also omitted until the
compiler has a configured coverage-reporting pipeline.

These scans complement, but do not replace, compiler correctness tests, cross-target
ABI validation, binary inspection, and runtime tests. A successful security scan is
not proof that generated executables are safe or correct.
