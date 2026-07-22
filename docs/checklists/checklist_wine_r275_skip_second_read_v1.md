# Checklist r275 — skip wait_reply second read (FILL already has data)

- [x] Guardian council
- [x] Backup ntdll.so + patch_wine_ntdll.py
- [x] Patch ntdll wait_reply: force skip variable second read after 64-byte header
- [x] Kernel FILL remains (writes machines into reply_data / supported_machines)
- [x] Build image + vbox_test r275
- [x] Serial: child open_mapping LIVE (002c/0034)
- [x] Update architecture-map, changelog, wine_investigation_status
- [ ] User confirms
- [ ] USD wall remains (r276)
