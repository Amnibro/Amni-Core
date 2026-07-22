# checklist wine r286 RPL-FILL always v1

- [x] Root: RPL-FILL gated by av++<40 — fixed replies burned budget; get_mapping_info rs=0xa0 never FILLed
- [x] Backup linuxabi.c.v286.bak
- [x] Ungate FILL for all 64-byte headers with rs>0 (any fd>=3); log cap separate
- [ ] Build + vbox_test r286
- [ ] Serial: RPL-FILL after get_mapping_info; get_handle_fd on section; set_event?
- [ ] Docs
