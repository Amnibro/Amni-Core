# Checklist: Wine real GUIs + Steam + Grok Code loop
Version: v3.666.0+ (round 256+)
Goal: Amni-Core fully runs Wine (REAL programs and GUIs), Steam, and Grok Code.
Started: 2026-07-08

## North-star gates
- [ ] Wine64 loads a real Windows PE (WINE64-TARGET-MMAP / hellowin.exe)
- [ ] Real Wine GUI window renders (not native PE-loader-only, not fake demo)
- [ ] Interactive mouse + keyboard on Wine-hosted window
- [ ] Steam bootstrap launches (d3d9 + d3dref9 REF path)
- [ ] Grok Code CLI runs on Amni-Core (version + interactive path)
- [ ] architecture_map / changelog / wine_investigation_status updated each keep

## Round 256 â€” post-KUSD characterization
- [x] Commit or keep vbox_test.ps1 discardstate fix (aborted-saved empty captures)
- [x] Boot-test baseline after v3.666.0 (200s VBox)
- [x] Confirm PANIC=0, USD err gone, MMAP-KUSD fires, gen>=6
- [x] Identify first NEW failure after gen 6 (serial markers / wine err: / exit)
- [x] Document next blocker with source-backed hypothesis
- [x] Either diagnostic-only keep OR fix+verify; update status docs

## Subsequent (fill as we go)
- [ ] Round 257+

- [ ] Round 257: pipe_idx/evcount LOOP diags + fix receive_fd eating 4-byte send_client_fd-shaped msgs
