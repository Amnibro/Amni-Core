## Guardian Council — v1.0.38 Code Quality Linters

**Slate**: eslint_gw / pylint_gw / flake8_gw / rubocop_gw / golangci_lint_gw / clippy_gw / shellcheck_gw

### Architect
Linters differ by primary configuration unit: eslint (rule severity), pylint (convention score), flake8 (line length), rubocop (cops), golangci_lint (sub-linters), clippy (warning level), shellcheck (excludes). Map sentinel to each tool's signature constraint.

### Sentinel
Reject zero in all gates; reject above cap; reject outside bitmap; reject mismatched pin. Typed counters: rejected_severity / rejected_score / rejected_length / rejected_cop / rejected_linter / rejected_level / rejected_excludes.

### Scholar
ESLint rule severity is discrete enum (off/warn/error) → equality. Clippy warning level is discrete (allow/warn/deny/forbid) → equality. RuboCop cops and golangci linters are tagged sets → bitmaps. Pylint score, flake8 line length, shellcheck excludes are continuous → caps.

### Engineer
4-letter prefixes: eslg / pylg / fl8g / rbcg / gclg / clpg / shcg. Initial choice `glig` for golangci_lint_gw collided with existing gitlab_issues_gw (amni_glig_); pivoted to `gclg` (golangci-lint-gateway). All other prefixes confirmed free.

### Pathfinder
v1.0.39 nomination: **Code Formatters** — prettier_gw, black_gw, autopep8_gw, gofmt_gw, rustfmt_gw, dprint_gw, stylua_gw. Continues code-quality ladder from linters → formatters.

**Vote**: Architect / Sentinel / Scholar / Engineer / Pathfinder all approve. Unanimous, ship.
