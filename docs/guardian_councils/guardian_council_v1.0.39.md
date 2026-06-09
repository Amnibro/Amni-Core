## Guardian Council — v1.0.39 Code Formatters

**Slate**: prettier_gw / black_gw / autopep8_gw / gofmt_gw / rustfmt_gw / dprint_gw / stylua_gw

### Architect
Formatters differ by primary configuration unit: prettier (print width), black (line length), autopep8 (aggressive level), gofmt (tab width), rustfmt (edition), dprint (plugins), stylua (indent type). Map sentinel to each tool's signature constraint.

### Sentinel
Reject zero in all gates; reject above cap; reject outside bitmap; reject mismatched pin. Typed counters: rejected_width / rejected_length / rejected_aggressive / rejected_tabs / rejected_edition / rejected_plugins / rejected_indent.

### Scholar
Print width / line length / plugin count are continuous → caps. autopep8 aggressive levels are discrete (0-2) → equality. gofmt tab width is pinned (8 traditionally) → equality. rustfmt editions (2015/2018/2021/2024) and stylua indent types (tabs/spaces) are tagged sets → bitmaps.

### Engineer
4-letter prefixes: prtg / blkg / ap8g / gfmg / rfmg / dprg / slug. Initial choice `stlg` for stylua_gw collided with existing starlette_gw (amni_stlg_); pivoted to `slug` (sty-LU-a-g). All other prefixes confirmed free.

### Pathfinder
v1.0.40 nomination: **Static Analyzers** — semgrep_gw, sonarqube_gw, codeql_gw, infer_gw, coverity_gw, fortify_gw, snyk_code_gw. Continues code-quality ladder from formatters → deep static analysis.

**Vote**: Architect / Sentinel / Scholar / Engineer / Pathfinder all approve. Unanimous, ship.
