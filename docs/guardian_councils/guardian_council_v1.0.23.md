# Guardian Council — v1.0.23 MQTT/IoT Brokers

## Tier Scope
Seven `_gw` shims for MQTT/IoT broker implementations: paho_mqtt, mosquitto, hivemq, vernemq, emqx, nanomq, rabbitmq_mqtt.

## Council

### Architect
MQTT brokers share a "connect → subscribe → publish" interface with QoS + topic routing. Each module exposes one entrypoint scoped to a single gate axis.

### Sentinel
Per-module gate axis:
- paho_mqtt: qos_mask (allowlist bitmap, QoS levels 0/1/2) — `rejected_qos`
- mosquitto: topic_cap (cap, topic depth<=cap & non-zero) — `rejected_topic_depth`
- hivemq: client_cap (cap, concurrent clients<=cap & non-zero) — `rejected_client_count`
- vernemq: session_pin (length equality, session version) — `rejected_session_version`
- emqx: rule_mask (allowlist bitmap, rule engine rules) — `rejected_rule`
- nanomq: payload_min/payload_max (range, payload size) — `rejected_payload_size`
- rabbitmq_mqtt: exchange_mask (allowlist bitmap, exchanges) — `rejected_exchange`

### Scholar
Rationale: mosquitto.h, hivemq.h, rabbitmq.h exist as base-name headers but not as `_gw.h` variants → all 7 `_gw`-suffixed filenames clean. All 7 prefixes clean on axis.

### Engineer
14 files (7 .h + 7 .c). Single-line bodies, ternary updates, fixed-size arrays, no heap. Append 7 entries to CORE_SRCS, 7 includes + 7 static test fns + 7 invocations to test_kernel.c.

### Pathfinder
Next tier nominee: v1.0.24 gRPC/RPC Stacks — grpc_gw, grpcio_gw, grpc_web_gw, twirp_gw, thrift_gw, capnproto_gw, jsonrpc_gw.

## Decision
Majority approves: ship 7 modules, 0 pivots required.
