# Guardian Council — v1.0.22 WebSocket Stacks

## Tier Scope
Seven `_gw` shims for WebSocket stack implementations: websockets, autobahn, socketio, channels, swampyer, wsproto, simple_websocket.

## Council

### Architect
WebSocket stacks share a "handshake → frame → message" interface. Each module exposes one entrypoint scoped to a single gate axis.

### Sentinel
Per-module gate axis:
- websockets: frame_cap (cap, frame_size<=cap & non-zero) — `rejected_frame_size`
- autobahn: protocol_mask (allowlist bitmap, WAMP protocol versions) — `rejected_protocol`
- socketio: namespace_mask (allowlist bitmap, namespaces) — `rejected_namespace`
- channels: group_cap (cap, group_count<=cap & non-zero) — `rejected_group_count`
- swampyer: realm_pin (length equality, WAMP realm id) — `rejected_realm`
- wsproto: opcode_mask (allowlist bitmap, frame opcodes) — `rejected_opcode`
- simple_websocket: msg_min/msg_max (range, message length) — `rejected_message_length`

### Scholar
Pivot rationale: `wspg` already owned by whisper_gw (amni_wspg_) → wsproto uses `wsptg`. `skig` already owned by scikit_image_gw (amni_skig_) → socketio uses `skiog`. Other prefixes derived from base initials and clean.

### Engineer
14 files (7 .h + 7 .c). Single-line bodies, ternary updates, fixed-size arrays, no heap. Append 7 entries to CORE_SRCS, 7 includes + 7 static test fns + 7 invocations to test_kernel.c.

### Pathfinder
Next tier nominee: v1.0.23 MQTT/IoT Brokers — paho_mqtt_gw, mosquitto_gw, hivemq_gw, vernemq_gw, emqx_gw, nanomq_gw, rabbitmq_mqtt_gw.

## Decision
Majority approves: ship 7 modules with 2 prefix pivots (wsproto, socketio).
