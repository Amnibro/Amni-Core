# checklist r322 NLS COW-break v1

- [x] Root: shared zero-page corruption via WP-off NLSGLOB write
- [x] lx_pe_priv_page before BSS/NLS writes
- [x] Survive NLS-KEEP into HB wait (VBox r322)
- [x] wineboot@0x140 still LIVE (R319-FNR)
- [ ] Past post-HB c000007b / UD-SKIP / SPAWN-KILL
- [ ] set_event
- [ ] User confirms done
