# Checklist r271 — send_fd tid=0 for child SCM

- [x] Root: wine receive_fd needs data.tid in process; child sent parent tid 0x24
- [x] Backup linuxabi.c.v271.bak
- [x] Zero send_fd.tid on SCM_RIGHTS 8-byte payloads
- [x] Build + vbox_test r271
- [x] Analyze: no bad thread id; init_first success; open_mapping
- [x] Update changelog/status
