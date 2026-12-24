CC = clang
GPU_CC = clang
CFLAGS = -O2 -Wall -Wextra -Iinclude -D_CRT_SECURE_NO_WARNINGS
GPU_CFLAGS = -O2 -target amdgcn-amd-amdhsa -mcpu=gfx1030 -mcode-object-version=4
SRC_DIR = src
BUILD_DIR = build
KERNEL_DIR = $(SRC_DIR)/kernel
DRIVERS_DIR = $(SRC_DIR)/drivers
FS_DIR = $(SRC_DIR)/filesystem
NET_DIR = $(SRC_DIR)/networking
TESTS_DIR = tests
PHASE1_SRCS = \
	$(KERNEL_DIR)/phase1_amd_bootstrap.c \
	$(KERNEL_DIR)/pipeline_phase1.c \
	$(KERNEL_DIR)/backend.c \
	$(KERNEL_DIR)/gpu_governor.c \
	$(KERNEL_DIR)/compat_layer.c \
	$(KERNEL_DIR)/security_ticket.c \
	$(KERNEL_DIR)/core_broker.c \
	$(KERNEL_DIR)/pci_sim.c \
	$(KERNEL_DIR)/pci_real.c \
	$(KERNEL_DIR)/mmio_sim.c \
	$(KERNEL_DIR)/mmio_real.c \
	$(KERNEL_DIR)/ring_buffer.c \
	$(KERNEL_DIR)/framebuffer_ppm.c
CORE_SRCS = \
	$(KERNEL_DIR)/gpu_mem.c \
	$(KERNEL_DIR)/process.c \
	$(KERNEL_DIR)/scheduler.c \
	$(KERNEL_DIR)/sync.c \
	$(KERNEL_DIR)/interrupts.c \
	$(KERNEL_DIR)/syscalls.c \
	$(KERNEL_DIR)/load_balancer.c \
	$(KERNEL_DIR)/hal.c \
	$(KERNEL_DIR)/vmem.c \
	$(KERNEL_DIR)/iommu.c \
	$(KERNEL_DIR)/compute.c \
	$(KERNEL_DIR)/ring_buffer.c \
	$(KERNEL_DIR)/ipc.c \
	$(KERNEL_DIR)/signal.c \
	$(KERNEL_DIR)/dynlink.c \
	$(KERNEL_DIR)/syscall_handlers.c \
	$(KERNEL_DIR)/compat_posix.c \
	$(KERNEL_DIR)/compat_darwin.c \
	$(KERNEL_DIR)/vulkan_icd.c \
	$(KERNEL_DIR)/dxvk.c \
	$(KERNEL_DIR)/render3d.c \
	$(DRIVERS_DIR)/driver_registry.c \
	$(DRIVERS_DIR)/driver_vendor.c \
	$(DRIVERS_DIR)/driver_update.c \
	$(DRIVERS_DIR)/driver_diag.c \
	$(DRIVERS_DIR)/gpu_amd.c \
	$(DRIVERS_DIR)/gpu_nvidia.c \
	$(DRIVERS_DIR)/gpu_intel.c \
	$(KERNEL_DIR)/gpu_auto.c \
	$(KERNEL_DIR)/pm4.c \
	$(KERNEL_DIR)/sdma.c \
	$(KERNEL_DIR)/gpu_draw.c \
	$(KERNEL_DIR)/scanout.c \
	$(NET_DIR)/udp.c \
	$(NET_DIR)/icmp.c \
	$(KERNEL_DIR)/clock.c \
	$(KERNEL_DIR)/rng.c \
	$(KERNEL_DIR)/power.c \
	$(KERNEL_DIR)/klog.c \
	$(KERNEL_DIR)/input.c \
	$(KERNEL_DIR)/shell.c \
	$(KERNEL_DIR)/pci_sim.c \
	$(DRIVERS_DIR)/peripheral_drivers.c \
	$(DRIVERS_DIR)/audio_driver.c \
	$(DRIVERS_DIR)/network_driver.c \
	$(DRIVERS_DIR)/storage_driver.c \
	$(DRIVERS_DIR)/usb_driver.c \
	$(DRIVERS_DIR)/nvme.c \
	$(FS_DIR)/gpufs.c \
	$(FS_DIR)/gpufs_journal.c \
	$(DRIVERS_DIR)/audio_mixer.c \
	$(DRIVERS_DIR)/hda.c \
	$(KERNEL_DIR)/desktop.c \
	$(KERNEL_DIR)/acpi.c \
	$(KERNEL_DIR)/sandbox.c \
	$(KERNEL_DIR)/secure_boot.c \
	$(KERNEL_DIR)/aslr.c \
	$(KERNEL_DIR)/package.c \
	$(KERNEL_DIR)/heap.c \
	$(KERNEL_DIR)/entropy.c \
	$(KERNEL_DIR)/smp.c \
	$(KERNEL_DIR)/block.c \
	$(KERNEL_DIR)/vfs.c \
	$(KERNEL_DIR)/shader.c \
	$(KERNEL_DIR)/kthread.c \
	$(DRIVERS_DIR)/uart.c \
	$(KERNEL_DIR)/pmm.c \
	$(KERNEL_DIR)/acpi_tables.c \
	$(DRIVERS_DIR)/rtc.c \
	$(KERNEL_DIR)/smbios.c \
	$(KERNEL_DIR)/msix.c \
	$(KERNEL_DIR)/notifier.c \
	$(FS_DIR)/fat32.c \
	$(KERNEL_DIR)/tracepoint.c \
	$(KERNEL_DIR)/init.c \
	$(KERNEL_DIR)/account.c \
	$(KERNEL_DIR)/wm.c \
	$(KERNEL_DIR)/font.c \
	$(KERNEL_DIR)/widget.c \
	$(KERNEL_DIR)/clipboard.c \
	$(KERNEL_DIR)/dhcp.c \
	$(KERNEL_DIR)/locale.c \
	$(KERNEL_DIR)/theme.c \
	$(KERNEL_DIR)/settings.c \
	$(KERNEL_DIR)/crash.c \
	$(KERNEL_DIR)/terminal.c \
	$(KERNEL_DIR)/notification.c \
	$(KERNEL_DIR)/power_profile.c \
	$(KERNEL_DIR)/timezone.c \
	$(KERNEL_DIR)/ipv6.c \
	$(KERNEL_DIR)/wifi.c \
	$(KERNEL_DIR)/bluetooth.c \
	$(KERNEL_DIR)/usb_hotplug.c \
	$(KERNEL_DIR)/display_mgr.c \
	$(KERNEL_DIR)/https_client.c \
	$(KERNEL_DIR)/swap.c \
	$(KERNEL_DIR)/oom.c \
	$(KERNEL_DIR)/service.c \
	$(KERNEL_DIR)/suspend.c \
	$(KERNEL_DIR)/parttab.c \
	$(KERNEL_DIR)/ntp.c \
	$(KERNEL_DIR)/firewall.c \
	$(KERNEL_DIR)/syslog.c \
	$(KERNEL_DIR)/inotify.c \
	$(KERNEL_DIR)/screenshot.c \
	$(KERNEL_DIR)/camera.c \
	$(KERNEL_DIR)/a2dp.c \
	$(KERNEL_DIR)/icmpv6.c \
	$(KERNEL_DIR)/ssh.c \
	$(KERNEL_DIR)/mdns.c \
	$(KERNEL_DIR)/dhcpv6.c \
	$(KERNEL_DIR)/wireguard.c \
	$(KERNEL_DIR)/printing.c \
	$(KERNEL_DIR)/avrcp.c \
	$(KERNEL_DIR)/updater.c \
	$(KERNEL_DIR)/cron.c \
	$(KERNEL_DIR)/lvm.c \
	$(KERNEL_DIR)/raid.c \
	$(KERNEL_DIR)/snapshot.c \
	$(KERNEL_DIR)/keyring.c \
	$(KERNEL_DIR)/quota.c \
	$(KERNEL_DIR)/automount.c \
	$(KERNEL_DIR)/namespaces.c \
	$(KERNEL_DIR)/cgroups.c \
	$(KERNEL_DIR)/seccomp.c \
	$(KERNEL_DIR)/capabilities.c \
	$(KERNEL_DIR)/container.c \
	$(KERNEL_DIR)/overlayfs.c \
	$(KERNEL_DIR)/mac.c \
	$(KERNEL_DIR)/login_mgr.c \
	$(KERNEL_DIR)/user_session.c \
	$(KERNEL_DIR)/screen_lock.c \
	$(KERNEL_DIR)/systray.c \
	$(KERNEL_DIR)/battery.c \
	$(KERNEL_DIR)/audio_session.c \
	$(KERNEL_DIR)/ime.c \
	$(KERNEL_DIR)/file_manager.c \
	$(KERNEL_DIR)/trash.c \
	$(KERNEL_DIR)/desktop_search.c \
	$(KERNEL_DIR)/timers.c \
	$(KERNEL_DIR)/modloader.c \
	$(KERNEL_DIR)/notifications_history.c \
	$(KERNEL_DIR)/calendar.c \
	$(KERNEL_DIR)/mime_db.c \
	$(KERNEL_DIR)/application_launcher.c \
	$(KERNEL_DIR)/autostart.c \
	$(KERNEL_DIR)/recent_files.c \
	$(KERNEL_DIR)/bookmarks.c \
	$(KERNEL_DIR)/thumbnailer.c \
	$(KERNEL_DIR)/icon_theme.c \
	$(KERNEL_DIR)/package_repo.c \
	$(KERNEL_DIR)/software_center.c \
	$(KERNEL_DIR)/color_mgmt.c \
	$(KERNEL_DIR)/geolocation.c \
	$(KERNEL_DIR)/accessibility.c \
	$(KERNEL_DIR)/mta.c \
	$(KERNEL_DIR)/mtp.c \
	$(KERNEL_DIR)/syslog_ring.c \
	$(KERNEL_DIR)/hosts_file.c \
	$(KERNEL_DIR)/proxy_cfg.c \
	$(KERNEL_DIR)/xkb_layout.c \
	$(KERNEL_DIR)/vpn.c \
	$(KERNEL_DIR)/polkit_authz.c \
	$(KERNEL_DIR)/xdg_portal.c \
	$(KERNEL_DIR)/env_vars.c \
	$(KERNEL_DIR)/fstab.c \
	$(KERNEL_DIR)/kbd_shortcuts.c \
	$(KERNEL_DIR)/wm_rules.c \
	$(KERNEL_DIR)/vt_tty.c \
	$(KERNEL_DIR)/touch_gestures.c \
	$(KERNEL_DIR)/dbus_bus.c \
	$(KERNEL_DIR)/plymouth.c \
	$(KERNEL_DIR)/luks.c \
	$(KERNEL_DIR)/sane_scan.c \
	$(KERNEL_DIR)/smb_share.c \
	$(KERNEL_DIR)/nfs_share.c \
	$(KERNEL_DIR)/rtkit_sched.c \
	$(KERNEL_DIR)/gvfs_mount.c \
	$(KERNEL_DIR)/hostnamed.c \
	$(KERNEL_DIR)/timesyncd.c \
	$(KERNEL_DIR)/resolved.c \
	$(KERNEL_DIR)/networkd.c \
	$(KERNEL_DIR)/machined.c \
	$(KERNEL_DIR)/journald.c \
	$(KERNEL_DIR)/logrotate.c \
	$(KERNEL_DIR)/flatpak.c \
	$(KERNEL_DIR)/snap_pkg.c \
	$(KERNEL_DIR)/appimage.c \
	$(KERNEL_DIR)/fwupd.c \
	$(KERNEL_DIR)/dkms.c \
	$(KERNEL_DIR)/usbguard.c \
	$(KERNEL_DIR)/smartd.c \
	$(KERNEL_DIR)/pipewire_pulse.c \
	$(KERNEL_DIR)/bluez_obex.c \
	$(KERNEL_DIR)/xrandr.c \
	$(KERNEL_DIR)/wayland_seat.c \
	$(KERNEL_DIR)/at_queue.c \
	$(KERNEL_DIR)/anacron.c \
	$(KERNEL_DIR)/gsettings.c \
	$(KERNEL_DIR)/accountsservice.c \
	$(KERNEL_DIR)/upower.c \
	$(KERNEL_DIR)/modem_manager.c \
	$(KERNEL_DIR)/iwd.c \
	$(KERNEL_DIR)/networkmanager.c \
	$(KERNEL_DIR)/bolt.c \
	$(KERNEL_DIR)/colord.c \
	$(KERNEL_DIR)/avahi.c \
	$(KERNEL_DIR)/cupsd.c \
	$(KERNEL_DIR)/rygel.c \
	$(KERNEL_DIR)/dropbear.c \
	$(KERNEL_DIR)/thermald.c \
	$(KERNEL_DIR)/sms.c \
	$(KERNEL_DIR)/ppd.c \
	$(KERNEL_DIR)/pam.c \
	$(KERNEL_DIR)/sudo.c \
	$(KERNEL_DIR)/logind.c \
	$(KERNEL_DIR)/kerneloops.c \
	$(KERNEL_DIR)/ufw.c \
	$(KERNEL_DIR)/timedatectl.c \
	$(KERNEL_DIR)/chrony.c \
	$(KERNEL_DIR)/gnome_keyring.c \
	$(KERNEL_DIR)/pulseaudio_server.c \
	$(KERNEL_DIR)/apparmor.c \
	$(KERNEL_DIR)/fail2ban.c \
	$(KERNEL_DIR)/tracker.c \
	$(KERNEL_DIR)/udisks2.c \
	$(KERNEL_DIR)/xorg.c \
	$(KERNEL_DIR)/gdm.c \
	$(KERNEL_DIR)/nscd.c \
	$(KERNEL_DIR)/polkitd.c \
	$(KERNEL_DIR)/geoclue.c \
	$(KERNEL_DIR)/usbredir.c \
	$(KERNEL_DIR)/fprintd.c \
	$(KERNEL_DIR)/piper.c \
	$(KERNEL_DIR)/smbd.c \
	$(KERNEL_DIR)/nfsd.c \
	$(KERNEL_DIR)/vsftpd.c \
	$(KERNEL_DIR)/sshd_server.c \
	$(KERNEL_DIR)/tftpd.c \
	$(KERNEL_DIR)/nbd_server.c \
	$(KERNEL_DIR)/rsync_guardian.c \
	$(KERNEL_DIR)/postfix.c \
	$(KERNEL_DIR)/dovecot.c \
	$(KERNEL_DIR)/bind9.c \
	$(KERNEL_DIR)/squid.c \
	$(KERNEL_DIR)/nginx.c \
	$(KERNEL_DIR)/redis.c \
	$(KERNEL_DIR)/postgres.c \
	$(KERNEL_DIR)/mariadb.c \
	$(KERNEL_DIR)/mongodb.c \
	$(KERNEL_DIR)/elasticsearch.c \
	$(KERNEL_DIR)/rabbitmq.c \
	$(KERNEL_DIR)/kafka.c \
	$(KERNEL_DIR)/zookeeper.c \
	$(KERNEL_DIR)/etcd.c \
	$(KERNEL_DIR)/docker.c \
	$(KERNEL_DIR)/containerd.c \
	$(KERNEL_DIR)/kubelet.c \
	$(KERNEL_DIR)/prometheus.c \
	$(KERNEL_DIR)/grafana.c \
	$(KERNEL_DIR)/jaeger.c \
	$(KERNEL_DIR)/vault.c \
	$(KERNEL_DIR)/jvm.c \
	$(KERNEL_DIR)/python_rt.c \
	$(KERNEL_DIR)/nodejs_rt.c \
	$(KERNEL_DIR)/ruby_rt.c \
	$(KERNEL_DIR)/php_fpm.c \
	$(KERNEL_DIR)/dotnet_rt.c \
	$(KERNEL_DIR)/go_rt.c \
	$(KERNEL_DIR)/cmake.c \
	$(KERNEL_DIR)/ninja.c \
	$(KERNEL_DIR)/gcc_tc.c \
	$(KERNEL_DIR)/llvm_tc.c \
	$(KERNEL_DIR)/autotools.c \
	$(KERNEL_DIR)/meson.c \
	$(KERNEL_DIR)/bazel.c \
	$(KERNEL_DIR)/jenkins.c \
	$(KERNEL_DIR)/gitlab_ci.c \
	$(KERNEL_DIR)/buildbot.c \
	$(KERNEL_DIR)/drone.c \
	$(KERNEL_DIR)/tekton.c \
	$(KERNEL_DIR)/argo.c \
	$(KERNEL_DIR)/circle_ci.c \
	$(KERNEL_DIR)/airflow.c \
	$(KERNEL_DIR)/spark.c \
	$(KERNEL_DIR)/flink.c \
	$(KERNEL_DIR)/hadoop.c \
	$(KERNEL_DIR)/hive.c \
	$(KERNEL_DIR)/presto.c \
	$(KERNEL_DIR)/nifi.c \
	$(KERNEL_DIR)/mlflow.c \
	$(KERNEL_DIR)/kubeflow.c \
	$(KERNEL_DIR)/ray.c \
	$(KERNEL_DIR)/dvc.c \
	$(KERNEL_DIR)/wandb.c \
	$(KERNEL_DIR)/jupyter.c \
	$(KERNEL_DIR)/tensorboard.c \
	$(KERNEL_DIR)/mosquitto.c \
	$(KERNEL_DIR)/hivemq.c \
	$(KERNEL_DIR)/coap.c \
	$(KERNEL_DIR)/lorawan.c \
	$(KERNEL_DIR)/zigbee.c \
	$(KERNEL_DIR)/modbus.c \
	$(KERNEL_DIR)/opcua.c \
	$(KERNEL_DIR)/tor.c \
	$(KERNEL_DIR)/i2p.c \
	$(KERNEL_DIR)/freenet.c \
	$(KERNEL_DIR)/wireguard_hub.c \
	$(KERNEL_DIR)/matrix.c \
	$(KERNEL_DIR)/mls.c \
	$(KERNEL_DIR)/age_crypto.c \
	$(KERNEL_DIR)/bitcoin.c \
	$(KERNEL_DIR)/ethereum.c \
	$(KERNEL_DIR)/solana.c \
	$(KERNEL_DIR)/cosmos.c \
	$(KERNEL_DIR)/polkadot.c \
	$(KERNEL_DIR)/monero.c \
	$(KERNEL_DIR)/ipfs_cluster.c \
	$(KERNEL_DIR)/vllm.c \
	$(KERNEL_DIR)/ollama.c \
	$(KERNEL_DIR)/llama_cpp.c \
	$(KERNEL_DIR)/triton_serve.c \
	$(KERNEL_DIR)/tgi.c \
	$(KERNEL_DIR)/comfyui.c \
	$(KERNEL_DIR)/sglang.c \
	$(KERNEL_DIR)/qdrant.c \
	$(KERNEL_DIR)/milvus.c \
	$(KERNEL_DIR)/weaviate.c \
	$(KERNEL_DIR)/chroma.c \
	$(KERNEL_DIR)/pgvector.c \
	$(KERNEL_DIR)/faiss_index.c \
	$(KERNEL_DIR)/lancedb.c \
	$(KERNEL_DIR)/sentence_transformers.c \
	$(KERNEL_DIR)/openai_embed.c \
	$(KERNEL_DIR)/cohere_embed.c \
	$(KERNEL_DIR)/sbert_pool.c \
	$(KERNEL_DIR)/bge_rerank.c \
	$(KERNEL_DIR)/tiktoken.c \
	$(KERNEL_DIR)/sentencepiece.c \
	$(KERNEL_DIR)/langchain.c \
	$(KERNEL_DIR)/llamaindex.c \
	$(KERNEL_DIR)/autogen.c \
	$(KERNEL_DIR)/crewai.c \
	$(KERNEL_DIR)/dspy.c \
	$(KERNEL_DIR)/haystack.c \
	$(KERNEL_DIR)/langgraph.c \
	$(KERNEL_DIR)/otel_collector.c \
	$(KERNEL_DIR)/jaeger_query.c \
	$(KERNEL_DIR)/tempo.c \
	$(KERNEL_DIR)/loki.c \
	$(KERNEL_DIR)/mimir.c \
	$(KERNEL_DIR)/fluentbit.c \
	$(KERNEL_DIR)/zipkin.c \
	$(KERNEL_DIR)/kafka_streams.c \
	$(KERNEL_DIR)/flink_jobmgr.c \
	$(KERNEL_DIR)/materialize.c \
	$(KERNEL_DIR)/debezium.c \
	$(KERNEL_DIR)/redpanda.c \
	$(KERNEL_DIR)/pulsar.c \
	$(KERNEL_DIR)/nats_jetstream.c \
	$(KERNEL_DIR)/rabbitmq_exchange.c \
	$(KERNEL_DIR)/thrift.c \
	$(KERNEL_DIR)/nsq.c \
	$(KERNEL_DIR)/zeromq.c \
	$(KERNEL_DIR)/activemq.c \
	$(KERNEL_DIR)/beanstalkd.c \
	$(KERNEL_DIR)/airflow_scheduler.c \
	$(KERNEL_DIR)/argo_workflows.c \
	$(KERNEL_DIR)/temporal.c \
	$(KERNEL_DIR)/cadence.c \
	$(KERNEL_DIR)/prefect.c \
	$(KERNEL_DIR)/dagster.c \
	$(KERNEL_DIR)/nomad.c \
	$(KERNEL_DIR)/redis_ttl.c \
	$(KERNEL_DIR)/memcached.c \
	$(KERNEL_DIR)/keydb.c \
	$(KERNEL_DIR)/dragonfly.c \
	$(KERNEL_DIR)/aerospike.c \
	$(KERNEL_DIR)/hazelcast.c \
	$(KERNEL_DIR)/ignite.c \
	$(KERNEL_DIR)/postgres_xid.c \
	$(KERNEL_DIR)/mysql.c \
	$(KERNEL_DIR)/sqlite.c \
	$(KERNEL_DIR)/cockroach.c \
	$(KERNEL_DIR)/yb.c \
	$(KERNEL_DIR)/scylla.c \
	$(KERNEL_DIR)/clickhouse.c \
	$(KERNEL_DIR)/elasticsearch_mapping.c \
	$(KERNEL_DIR)/opensearch.c \
	$(KERNEL_DIR)/solr.c \
	$(KERNEL_DIR)/meilisearch.c \
	$(KERNEL_DIR)/typesense.c \
	$(KERNEL_DIR)/tantivy.c \
	$(KERNEL_DIR)/sonic.c \
	$(KERNEL_DIR)/minio.c \
	$(KERNEL_DIR)/rados.c \
	$(KERNEL_DIR)/garage.c \
	$(KERNEL_DIR)/seaweedfs.c \
	$(KERNEL_DIR)/juicefs.c \
	$(KERNEL_DIR)/influxdb.c \
	$(KERNEL_DIR)/timescale.c \
	$(KERNEL_DIR)/prometheus_tsdb.c \
	$(KERNEL_DIR)/victoria_metrics.c \
	$(KERNEL_DIR)/questdb.c \
	$(KERNEL_DIR)/kdb.c \
	$(KERNEL_DIR)/m3.c \
	$(KERNEL_DIR)/neo4j.c \
	$(KERNEL_DIR)/dgraph.c \
	$(KERNEL_DIR)/janusgraph.c \
	$(KERNEL_DIR)/arangodb.c \
	$(KERNEL_DIR)/tigergraph.c \
	$(KERNEL_DIR)/nebula.c \
	$(KERNEL_DIR)/terminusdb.c \
	$(KERNEL_DIR)/pinecone.c \
	$(KERNEL_DIR)/vespa.c \
	$(KERNEL_DIR)/marqo.c \
	$(KERNEL_DIR)/vearch.c \
	$(KERNEL_DIR)/nmslib.c \
	$(KERNEL_DIR)/annoy.c \
	$(KERNEL_DIR)/scann.c \
	$(KERNEL_DIR)/triton.c \
	$(KERNEL_DIR)/bentoml.c \
	$(KERNEL_DIR)/kserve.c \
	$(KERNEL_DIR)/seldon.c \
	$(KERNEL_DIR)/tfserving.c \
	$(KERNEL_DIR)/torchserve.c \
	$(KERNEL_DIR)/ray_serve.c \
	$(KERNEL_DIR)/mage.c \
	$(KERNEL_DIR)/airbyte.c \
	$(KERNEL_DIR)/meltano.c \
	$(KERNEL_DIR)/fivetran.c \
	$(KERNEL_DIR)/stitch.c \
	$(KERNEL_DIR)/hightouch.c \
	$(KERNEL_DIR)/singer.c \
	$(KERNEL_DIR)/feast.c \
	$(KERNEL_DIR)/hopsworks.c \
	$(KERNEL_DIR)/tecton.c \
	$(KERNEL_DIR)/featureform.c \
	$(KERNEL_DIR)/rasgo.c \
	$(KERNEL_DIR)/continual.c \
	$(KERNEL_DIR)/bytewax.c \
	$(KERNEL_DIR)/lightllm.c \
	$(KERNEL_DIR)/tensorrt_llm.c \
	$(KERNEL_DIR)/lmdeploy.c \
	$(KERNEL_DIR)/exllama.c \
	$(KERNEL_DIR)/deepspeed.c \
	$(KERNEL_DIR)/ctranslate2.c \
	$(KERNEL_DIR)/nvidia_nim.c \
	$(KERNEL_DIR)/guidance.c \
	$(KERNEL_DIR)/instructor.c \
	$(KERNEL_DIR)/letta.c \
	$(KERNEL_DIR)/semantic_kernel.c \
	$(KERNEL_DIR)/griptape.c \
	$(KERNEL_DIR)/promptflow.c \
	$(KERNEL_DIR)/marvin.c \
	$(KERNEL_DIR)/ragas.c \
	$(KERNEL_DIR)/trulens.c \
	$(KERNEL_DIR)/deepeval.c \
	$(KERNEL_DIR)/promptfoo.c \
	$(KERNEL_DIR)/langsmith_eval.c \
	$(KERNEL_DIR)/giskard.c \
	$(KERNEL_DIR)/inspect_ai.c \
	$(KERNEL_DIR)/nemo_guardrails.c \
	$(KERNEL_DIR)/guardrails_ai.c \
	$(KERNEL_DIR)/presidio.c \
	$(KERNEL_DIR)/lmguard.c \
	$(KERNEL_DIR)/rebuff.c \
	$(KERNEL_DIR)/langfuse.c \
	$(KERNEL_DIR)/helicone.c \
	$(KERNEL_DIR)/phoenix.c \
	$(KERNEL_DIR)/lunary.c \
	$(KERNEL_DIR)/literal_ai.c \
	$(KERNEL_DIR)/openllmetry.c \
	$(KERNEL_DIR)/datadog_llm.c \
	$(KERNEL_DIR)/unstructured.c \
	$(KERNEL_DIR)/llmwhisperer.c \
	$(KERNEL_DIR)/marker.c \
	$(KERNEL_DIR)/layoutparser.c \
	$(KERNEL_DIR)/colbert_retrieval.c \
	$(KERNEL_DIR)/splade_index.c \
	$(KERNEL_DIR)/pyserini.c \
	$(KERNEL_DIR)/voyage_embed.c \
	$(KERNEL_DIR)/nomic_embed.c \
	$(KERNEL_DIR)/jina_embed.c \
	$(KERNEL_DIR)/mistral_embed.c \
	$(KERNEL_DIR)/bge_embed.c \
	$(KERNEL_DIR)/e5_embed.c \
	$(KERNEL_DIR)/gte_embed.c \
	$(KERNEL_DIR)/cohere_rerank.c \
	$(KERNEL_DIR)/voyage_rerank.c \
	$(KERNEL_DIR)/jina_rerank.c \
	$(KERNEL_DIR)/mxbai_rerank.c \
	$(KERNEL_DIR)/ms_marco_rerank.c \
	$(KERNEL_DIR)/flashrank.c \
	$(KERNEL_DIR)/argo_cd.c \
	$(KERNEL_DIR)/flux_cd.c \
	$(KERNEL_DIR)/spinnaker.c \
	$(KERNEL_DIR)/harness.c \
	$(KERNEL_DIR)/octopus.c \
	$(KERNEL_DIR)/codefresh.c \
	$(KERNEL_DIR)/jenkins_x.c \
	$(KERNEL_DIR)/sealed_secrets.c \
	$(KERNEL_DIR)/external_secrets.c
TEST_SRCS = $(TESTS_DIR)/test_kernel.c $(CORE_SRCS)

EFI_CC = "C:\Program Files\LLVM\bin\clang.exe"
EFI_LD = "C:\Program Files\LLVM\bin\lld-link.exe"
EFI_CFLAGS = -target x86_64-unknown-windows -ffreestanding -fshort-wchar -mno-red-zone -Iinclude -O2 -Wall -Wextra
EFI_LDFLAGS = -subsystem:efi_application -entry:efi_main -nodefaultlib

all: prep bootloader kernel phase1_host efi
prep:
	mkdir -p $(BUILD_DIR)
bootloader: $(KERNEL_DIR)/bootloader_cpu.c
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/bootloader_cpu $^
kernel: $(KERNEL_DIR)/kernel_amdgpu.c
	$(GPU_CC) $(GPU_CFLAGS) -c $< -o $(BUILD_DIR)/kernel_amdgpu.o
efi: prep $(KERNEL_DIR)/efi_main.c $(KERNEL_DIR)/gfx.c
	$(EFI_CC) $(EFI_CFLAGS) -c $(KERNEL_DIR)/string_efi.c -o $(BUILD_DIR)/string_efi.o
	$(EFI_CC) $(EFI_CFLAGS) -c $(KERNEL_DIR)/gfx.c -o $(BUILD_DIR)/gfx.o
	$(EFI_CC) $(EFI_CFLAGS) -c $(KERNEL_DIR)/anim.c -o $(BUILD_DIR)/anim.o
	$(EFI_CC) $(EFI_CFLAGS) -c $(KERNEL_DIR)/effects.c -o $(BUILD_DIR)/effects.o
	$(EFI_CC) $(EFI_CFLAGS) -c $(KERNEL_DIR)/particles.c -o $(BUILD_DIR)/particles.o
	$(EFI_CC) $(EFI_CFLAGS) -c $(KERNEL_DIR)/wallpaper.c -o $(BUILD_DIR)/wallpaper.o
	$(EFI_CC) $(EFI_CFLAGS) -c $(KERNEL_DIR)/compositor.c -o $(BUILD_DIR)/compositor.o
	$(EFI_CC) $(EFI_CFLAGS) -c $(KERNEL_DIR)/keccak.c -o $(BUILD_DIR)/keccak.o
	$(EFI_CC) $(EFI_CFLAGS) -c $(KERNEL_DIR)/reffelt.c -o $(BUILD_DIR)/reffelt.o
	$(EFI_CC) $(EFI_CFLAGS) -c $(KERNEL_DIR)/qcrypto.c -o $(BUILD_DIR)/qcrypto.o
	$(EFI_CC) $(EFI_CFLAGS) -c $(KERNEL_DIR)/crypto.c -o $(BUILD_DIR)/crypto.o
	$(EFI_CC) $(EFI_CFLAGS) -c $(KERNEL_DIR)/efi_file.c -o $(BUILD_DIR)/efi_file.o
	$(EFI_CC) $(EFI_CFLAGS) -c $(KERNEL_DIR)/loader.c -o $(BUILD_DIR)/loader.o
	$(EFI_CC) $(EFI_CFLAGS) -c $(KERNEL_DIR)/loader_elf.c -o $(BUILD_DIR)/loader_elf.o
	$(EFI_CC) $(EFI_CFLAGS) -c $(KERNEL_DIR)/loader_pe.c -o $(BUILD_DIR)/loader_pe.o
	$(EFI_CC) $(EFI_CFLAGS) -c $(KERNEL_DIR)/loader_macho.c -o $(BUILD_DIR)/loader_macho.o
	$(EFI_CC) $(EFI_CFLAGS) -c $(KERNEL_DIR)/compat_win32.c -o $(BUILD_DIR)/compat_win32.o
	$(EFI_CC) $(EFI_CFLAGS) -c $(KERNEL_DIR)/win32_thunks.c -o $(BUILD_DIR)/win32_thunks.o
	$(EFI_CC) $(EFI_CFLAGS) -c $(KERNEL_DIR)/exec.c -o $(BUILD_DIR)/exec.o
	$(EFI_CC) $(EFI_CFLAGS) -c $(KERNEL_DIR)/efi_syscalls.c -o $(BUILD_DIR)/efi_syscalls.o
	$(EFI_CC) $(EFI_CFLAGS) -c $(KERNEL_DIR)/amni_ud_near.c -o $(BUILD_DIR)/amni_ud_near.o
	$(EFI_CC) $(EFI_CFLAGS) -c $(NET_DIR)/tcp.c -o $(BUILD_DIR)/tcp.o
	$(EFI_CC) $(EFI_CFLAGS) -c $(NET_DIR)/ip.c -o $(BUILD_DIR)/ip.o
	$(EFI_CC) $(EFI_CFLAGS) -c $(NET_DIR)/arp.c -o $(BUILD_DIR)/arp.o
	$(EFI_CC) $(EFI_CFLAGS) -c $(NET_DIR)/http.c -o $(BUILD_DIR)/http.o
	$(EFI_CC) $(EFI_CFLAGS) -c $(NET_DIR)/dns.c -o $(BUILD_DIR)/dns.o
	$(EFI_CC) $(EFI_CFLAGS) -c $(NET_DIR)/netstack.c -o $(BUILD_DIR)/netstack.o
	$(EFI_CC) $(EFI_CFLAGS) -c $(KERNEL_DIR)/efi_main.c -o $(BUILD_DIR)/efi_main.o
	$(EFI_LD) $(EFI_LDFLAGS) $(BUILD_DIR)/efi_main.o $(BUILD_DIR)/string_efi.o $(BUILD_DIR)/gfx.o $(BUILD_DIR)/anim.o $(BUILD_DIR)/effects.o $(BUILD_DIR)/particles.o $(BUILD_DIR)/wallpaper.o $(BUILD_DIR)/compositor.o $(BUILD_DIR)/keccak.o $(BUILD_DIR)/reffelt.o $(BUILD_DIR)/qcrypto.o $(BUILD_DIR)/crypto.o $(BUILD_DIR)/efi_file.o $(BUILD_DIR)/loader.o $(BUILD_DIR)/loader_elf.o $(BUILD_DIR)/loader_pe.o $(BUILD_DIR)/loader_macho.o $(BUILD_DIR)/compat_win32.o $(BUILD_DIR)/win32_thunks.o $(BUILD_DIR)/exec.o $(BUILD_DIR)/efi_syscalls.o $(BUILD_DIR)/amni_ud_near.o $(BUILD_DIR)/tcp.o $(BUILD_DIR)/ip.o $(BUILD_DIR)/arp.o $(BUILD_DIR)/http.o $(BUILD_DIR)/dns.o $(BUILD_DIR)/netstack.o -out:$(BUILD_DIR)/BOOTX64.EFI
phase1_host: $(PHASE1_SRCS)
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/phase1_amd_bootstrap $(PHASE1_SRCS)
phase1_display: phase1_host
	./$(BUILD_DIR)/phase1_amd_bootstrap
HC ?= $(shell [ -x /home/anmire/ai/amni-lang/helium/build/hc ] && echo /home/anmire/ai/amni-lang/helium/build/hc || ([ -x /mnt/data/ai/amni-lang/helium/build/hc ] && echo /mnt/data/ai/amni-lang/helium/build/hc || ([ -x /home/anmire/ai/amni-lang/he-web-mips/build/hc ] && echo /home/anmire/ai/amni-lang/he-web-mips/build/hc || command -v hc)))
HE_MODS = gf17 loader sha512 amniscript chacha20poly1305 x25519 aesgcm rsa keccak ec_p256 ec_p384 crypto reffelt qcrypto certverify x509 arp ip dns netstack tcp http tls tls_selftest anim effects particles wallpaper compositor compat_win32 loader_macho loader_elf loader_pe
HE_HOST_OBJS = $(patsubst %,$(BUILD_DIR)/he_%_host.o,$(HE_MODS))
HE_TLS_DEPS = $(BUILD_DIR)/he_tls_host.o $(BUILD_DIR)/he_crypto_host.o $(BUILD_DIR)/he_x25519_host.o $(BUILD_DIR)/he_aesgcm_host.o $(BUILD_DIR)/he_chacha20poly1305_host.o
$(BUILD_DIR)/he_%_host.o: helium/%.he include/helium_efi/hrt.h | prep
	$(HC) build $< -o $(BUILD_DIR)/he_$*.c
	$(CC) -O2 -Iinclude/helium_efi -w -c $(BUILD_DIR)/he_$*.c -o $@
he-host: prep $(HE_HOST_OBJS)
test: prep $(HE_HOST_OBJS) $(TEST_SRCS)
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/test_kernel $(TEST_SRCS) $(HE_HOST_OBJS)
	./$(BUILD_DIR)/test_kernel
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/test_gf17 $(TESTS_DIR)/test_gf17.c $(BUILD_DIR)/he_gf17_host.o $(BUILD_DIR)/he_amniscript_host.o
	./$(BUILD_DIR)/test_gf17
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/test_sha384 $(TESTS_DIR)/test_sha384.c $(BUILD_DIR)/he_sha512_host.o
	./$(BUILD_DIR)/test_sha384
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/test_amniscript $(TESTS_DIR)/test_amniscript.c $(BUILD_DIR)/he_amniscript_host.o $(BUILD_DIR)/he_gf17_host.o
	./$(BUILD_DIR)/test_amniscript
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/test_chacha $(TESTS_DIR)/test_chacha20poly1305.c $(BUILD_DIR)/he_chacha20poly1305_host.o
	./$(BUILD_DIR)/test_chacha
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/test_x25519 $(TESTS_DIR)/test_x25519.c $(BUILD_DIR)/he_x25519_host.o
	./$(BUILD_DIR)/test_x25519
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/test_aesgcm $(TESTS_DIR)/test_aesgcm.c $(BUILD_DIR)/he_aesgcm_host.o
	./$(BUILD_DIR)/test_aesgcm
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/test_rsa $(TESTS_DIR)/test_rsa.c $(BUILD_DIR)/he_rsa_host.o
	./$(BUILD_DIR)/test_rsa
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/test_ecdsa $(TESTS_DIR)/test_ecdsa.c $(BUILD_DIR)/he_ec_p256_host.o
	./$(BUILD_DIR)/test_ecdsa
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/test_ecdsa384 $(TESTS_DIR)/test_ecdsa384.c $(BUILD_DIR)/he_ec_p384_host.o
	./$(BUILD_DIR)/test_ecdsa384
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/test_x509 $(TESTS_DIR)/test_x509.c $(BUILD_DIR)/he_x509_host.o
	./$(BUILD_DIR)/test_x509
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/test_certlink $(TESTS_DIR)/test_certlink.c $(BUILD_DIR)/he_x509_host.o $(BUILD_DIR)/he_rsa_host.o $(BUILD_DIR)/he_crypto_host.o
	./$(BUILD_DIR)/test_certlink
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/test_eccertlink $(TESTS_DIR)/test_eccertlink.c $(BUILD_DIR)/he_x509_host.o $(BUILD_DIR)/he_ec_p256_host.o $(BUILD_DIR)/he_crypto_host.o
	./$(BUILD_DIR)/test_eccertlink
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/test_chain $(TESTS_DIR)/test_chain.c $(BUILD_DIR)/he_x509_host.o $(BUILD_DIR)/he_certverify_host.o $(BUILD_DIR)/he_rsa_host.o $(BUILD_DIR)/he_ec_p256_host.o $(BUILD_DIR)/he_ec_p384_host.o $(BUILD_DIR)/he_crypto_host.o $(BUILD_DIR)/he_sha512_host.o
	./$(BUILD_DIR)/test_chain
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/test_tls_aead $(TESTS_DIR)/test_tls_aead.c $(HE_TLS_DEPS)
	./$(BUILD_DIR)/test_tls_aead
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/test_tls_keysched $(TESTS_DIR)/test_tls_keysched.c $(HE_TLS_DEPS)
	./$(BUILD_DIR)/test_tls_keysched
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/test_tls_transcript $(TESTS_DIR)/test_tls_transcript.c $(HE_TLS_DEPS)
	./$(BUILD_DIR)/test_tls_transcript
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/test_tls_appsecrets $(TESTS_DIR)/test_tls_appsecrets.c $(HE_TLS_DEPS)
	./$(BUILD_DIR)/test_tls_appsecrets
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/test_tls_record $(TESTS_DIR)/test_tls_record.c $(HE_TLS_DEPS)
	./$(BUILD_DIR)/test_tls_record
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/test_tls_handshake $(TESTS_DIR)/test_tls_handshake.c $(HE_TLS_DEPS)
	./$(BUILD_DIR)/test_tls_handshake
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/test_tls_selftest $(TESTS_DIR)/test_tls_selftest.c $(BUILD_DIR)/he_tls_selftest_host.o $(HE_TLS_DEPS)
	./$(BUILD_DIR)/test_tls_selftest
	$(MAKE) $(BUILD_DIR)/he_he_img_dec_host.o $(BUILD_DIR)/he_he_web_dom_host.o $(BUILD_DIR)/he_he_web_sites_host.o $(BUILD_DIR)/he_he_lang_host.o
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/test_web_dom $(TESTS_DIR)/test_web_dom.c $(BUILD_DIR)/he_he_img_dec_host.o $(BUILD_DIR)/he_he_web_dom_host.o $(BUILD_DIR)/he_he_web_sites_host.o $(BUILD_DIR)/he_he_lang_host.o $(BUILD_DIR)/he_gf17_host.o
	./$(BUILD_DIR)/test_web_dom
	$(MAKE) $(BUILD_DIR)/he_hal_pci_drv_host.o
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/test_hal_pci $(TESTS_DIR)/test_hal_pci.c $(BUILD_DIR)/he_hal_pci_drv_host.o
	./$(BUILD_DIR)/test_hal_pci
	$(MAKE) $(BUILD_DIR)/he_he_pqe_host.o $(BUILD_DIR)/he_he_gpu_host.o $(BUILD_DIR)/he_he_vfs_host.o $(BUILD_DIR)/he_he_agent_host.o $(BUILD_DIR)/he_he_lang_host.o $(BUILD_DIR)/he_gf17_host.o
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/test_pqe $(TESTS_DIR)/test_pqe.c $(BUILD_DIR)/he_he_pqe_host.o $(BUILD_DIR)/he_keccak_host.o $(BUILD_DIR)/he_reffelt_host.o $(BUILD_DIR)/he_x25519_host.o
	./$(BUILD_DIR)/test_pqe
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/test_he_agent $(TESTS_DIR)/test_he_agent.c $(BUILD_DIR)/he_he_agent_host.o $(BUILD_DIR)/he_he_vfs_host.o $(BUILD_DIR)/he_he_gpu_host.o $(BUILD_DIR)/he_he_lang_host.o $(BUILD_DIR)/he_gf17_host.o $(BUILD_DIR)/he_he_pqe_host.o $(BUILD_DIR)/he_keccak_host.o $(BUILD_DIR)/he_reffelt_host.o $(BUILD_DIR)/he_x25519_host.o
	./$(BUILD_DIR)/test_he_agent
	$(HC) build $(TESTS_DIR)/test_gcpu_core.he -o $(BUILD_DIR)/test_gcpu_core.c
	$(CC) -O2 -Iinclude/helium_efi -include stdio.h -include stdlib.h -DAMNI_HOST_TEST_GLOBALS -w -o $(BUILD_DIR)/test_gcpu_core $(BUILD_DIR)/test_gcpu_core.c $(BUILD_DIR)/he_he_gpu_host.o $(BUILD_DIR)/he_he_vfs_host.o $(BUILD_DIR)/he_he_agent_host.o $(BUILD_DIR)/he_he_lang_host.o $(BUILD_DIR)/he_gf17_host.o $(BUILD_DIR)/he_he_pqe_host.o $(BUILD_DIR)/he_keccak_host.o $(BUILD_DIR)/he_reffelt_host.o $(BUILD_DIR)/he_x25519_host.o
	./$(BUILD_DIR)/test_gcpu_core
	$(MAKE) $(BUILD_DIR)/he_inflate_host.o $(BUILD_DIR)/he_httpc_host.o $(BUILD_DIR)/he_aichat_host.o
	$(HC) build $(TESTS_DIR)/test_inflate.he -o $(BUILD_DIR)/test_inflate.c
	$(CC) -O2 -Iinclude/helium_efi -include stdio.h -include stdlib.h -DAMNI_HOST_TEST_GLOBALS -w -o $(BUILD_DIR)/test_inflate $(BUILD_DIR)/test_inflate.c $(BUILD_DIR)/he_inflate_host.o
	./$(BUILD_DIR)/test_inflate
	$(HC) build $(TESTS_DIR)/test_aichat.he -o $(BUILD_DIR)/test_aichat.c
	$(CC) -O2 -Iinclude/helium_efi -include stdio.h -include stdlib.h -DAMNI_HOST_TEST_GLOBALS -w -o $(BUILD_DIR)/test_aichat $(BUILD_DIR)/test_aichat.c $(BUILD_DIR)/he_httpc_host.o $(BUILD_DIR)/he_aichat_host.o
	./$(BUILD_DIR)/test_aichat > $(BUILD_DIR)/test_aichat.log || (cat $(BUILD_DIR)/test_aichat.log; exit 1)
	$(MAKE) $(BUILD_DIR)/he_he_vk_spirv_host.o $(BUILD_DIR)/he_he_steam_vk_host.o $(BUILD_DIR)/he_hal_conn_host.o $(BUILD_DIR)/he_he_control_host.o
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/test_steam_vk $(TESTS_DIR)/test_steam_vk.c $(BUILD_DIR)/he_he_vk_spirv_host.o $(BUILD_DIR)/he_he_steam_vk_host.o $(BUILD_DIR)/he_he_pqe_host.o $(BUILD_DIR)/he_keccak_host.o $(BUILD_DIR)/he_reffelt_host.o $(BUILD_DIR)/he_x25519_host.o
	./$(BUILD_DIR)/test_steam_vk
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/test_hw_bridge $(TESTS_DIR)/test_hw_bridge.c $(BUILD_DIR)/he_hal_conn_host.o $(BUILD_DIR)/he_he_pqe_host.o $(BUILD_DIR)/he_keccak_host.o $(BUILD_DIR)/he_reffelt_host.o $(BUILD_DIR)/he_x25519_host.o $(BUILD_DIR)/he_crypto_host.o $(BUILD_DIR)/he_gf17_host.o
	./$(BUILD_DIR)/test_hw_bridge
	$(CC) $(CFLAGS) -o $(BUILD_DIR)/test_control_parity $(TESTS_DIR)/test_control_parity.c $(BUILD_DIR)/he_he_control_host.o $(BUILD_DIR)/he_hal_conn_host.o $(BUILD_DIR)/he_he_pqe_host.o $(BUILD_DIR)/he_keccak_host.o $(BUILD_DIR)/he_reffelt_host.o $(BUILD_DIR)/he_x25519_host.o $(BUILD_DIR)/he_crypto_host.o $(BUILD_DIR)/he_gf17_host.o
	./$(BUILD_DIR)/test_control_parity
hybrid: prep
	gcc -O2 -Wall -Wextra -o $(BUILD_DIR)/amni_hw_bridge tools/amni_hw_bridge.c
	gcc -O2 -Wall -Wextra -o $(BUILD_DIR)/amni_steam_bridge tools/amni_steam_bridge.c
	gcc -O2 -Wall -Wextra -o $(BUILD_DIR)/amni_agent_bridge tools/amni_agent_bridge.c
	$(MAKE) $(BUILD_DIR)/he_gfx_fonts_host.o $(BUILD_DIR)/he_gfx_host.o $(BUILD_DIR)/he_wallpaper_host.o $(BUILD_DIR)/he_particles_host.o $(BUILD_DIR)/he_effects_host.o $(BUILD_DIR)/he_anim_host.o $(BUILD_DIR)/he_compositor_host.o $(BUILD_DIR)/he_he_gfx_host.o $(BUILD_DIR)/he_he_ui_host.o $(BUILD_DIR)/he_he_lang_host.o $(BUILD_DIR)/he_he_gpu_host.o $(BUILD_DIR)/he_he_vfs_host.o $(BUILD_DIR)/he_he_hub_host.o $(BUILD_DIR)/he_hal_dtb_host.o $(BUILD_DIR)/he_hal_conn_host.o $(BUILD_DIR)/he_hal_touch_host.o $(BUILD_DIR)/he_hal_pci_drv_host.o $(BUILD_DIR)/he_amni_comms_host.o $(BUILD_DIR)/he_amni_suite_ui_host.o $(BUILD_DIR)/he_he_diag_host.o $(BUILD_DIR)/he_he_img_dec_host.o $(BUILD_DIR)/he_he_web_dom_host.o $(BUILD_DIR)/he_he_web_sites_host.o $(BUILD_DIR)/he_he_browser_host.o $(BUILD_DIR)/he_he_agent_host.o $(BUILD_DIR)/he_he_vk_spirv_host.o $(BUILD_DIR)/he_he_steam_vk_host.o $(BUILD_DIR)/he_he_control_host.o $(BUILD_DIR)/he_he_pqe_host.o $(BUILD_DIR)/he_keccak_host.o $(BUILD_DIR)/he_reffelt_host.o $(BUILD_DIR)/he_efi_hid_host.o $(BUILD_DIR)/he_efi_skin_host.o $(BUILD_DIR)/he_efi_term_host.o $(BUILD_DIR)/he_efi_apps_host.o $(BUILD_DIR)/he_gf17_host.o $(BUILD_DIR)/he_crypto_host.o $(BUILD_DIR)/he_x25519_host.o $(BUILD_DIR)/he_chacha20poly1305_host.o
	$(CC) -O2 -Iinclude -Iinclude/helium_efi -o $(BUILD_DIR)/amni-core-desktop tools/amni_core_desktop.c $(BUILD_DIR)/he_gfx_fonts_host.o $(BUILD_DIR)/he_gfx_host.o $(BUILD_DIR)/he_wallpaper_host.o $(BUILD_DIR)/he_particles_host.o $(BUILD_DIR)/he_effects_host.o $(BUILD_DIR)/he_anim_host.o $(BUILD_DIR)/he_compositor_host.o $(BUILD_DIR)/he_he_gfx_host.o $(BUILD_DIR)/he_he_ui_host.o $(BUILD_DIR)/he_he_lang_host.o $(BUILD_DIR)/he_he_gpu_host.o $(BUILD_DIR)/he_he_vfs_host.o $(BUILD_DIR)/he_he_hub_host.o $(BUILD_DIR)/he_hal_dtb_host.o $(BUILD_DIR)/he_hal_conn_host.o $(BUILD_DIR)/he_hal_touch_host.o $(BUILD_DIR)/he_hal_pci_drv_host.o $(BUILD_DIR)/he_amni_comms_host.o $(BUILD_DIR)/he_amni_suite_ui_host.o $(BUILD_DIR)/he_he_diag_host.o $(BUILD_DIR)/he_he_img_dec_host.o $(BUILD_DIR)/he_he_web_dom_host.o $(BUILD_DIR)/he_he_web_sites_host.o $(BUILD_DIR)/he_he_browser_host.o $(BUILD_DIR)/he_he_agent_host.o $(BUILD_DIR)/he_he_vk_spirv_host.o $(BUILD_DIR)/he_he_steam_vk_host.o $(BUILD_DIR)/he_he_control_host.o $(BUILD_DIR)/he_he_pqe_host.o $(BUILD_DIR)/he_keccak_host.o $(BUILD_DIR)/he_reffelt_host.o $(BUILD_DIR)/he_efi_hid_host.o $(BUILD_DIR)/he_efi_skin_host.o $(BUILD_DIR)/he_efi_term_host.o $(BUILD_DIR)/he_efi_apps_host.o $(BUILD_DIR)/he_gf17_host.o $(BUILD_DIR)/he_crypto_host.o $(BUILD_DIR)/he_x25519_host.o $(BUILD_DIR)/he_chacha20poly1305_host.o -lSDL2 -lm
install-boot: hybrid
	bash scripts/build_efi.sh
	sudo bash scripts/install_boot_option.sh
clean:
	rm -rf $(BUILD_DIR)/*
.PHONY: all clean prep phase1_host phase1_display test hybrid install-boot