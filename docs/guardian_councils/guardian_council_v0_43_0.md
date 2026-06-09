# Guardian Council — v0.43.0 "Edge"

**Convened:** 2026-04-19
**Scope:** Add 7 IoT/edge-protocol daemon modules: mosquitto, hivemq, coap, lorawan, zigbee, modbus, opcua
**Decision:** 5-0 **BUILD**

---

## Pre-check
```
ls include/amni_core/ | grep -iE "mosquitto|hivemq|coap|lorawan|zigbee|modbus|opcua"
→ 0 collisions (329 headers total)
```

## Proposals

### Architect — BUILD
v0.42.0 Learn consumed pipelines of data; v0.43.0 Edge is *where that data originates* — sensor/IoT protocol layer. MQTT brokers (mosquitto, hivemq), CoAP for constrained devices, LoRaWAN for long-range low-power, Zigbee for home-automation mesh, Modbus for industrial I/O, OPC-UA for factory-floor. Natural inward ring: Edge → Flow → Learn.

### Sentinel — BUILD
mosquitto has topic + subscriber fanout with subscribers_empty reject; hivemq has client session with keep-alive countdown (rejected_session_expired); coap has confirmable-message ACK gate (rejected_not_confirmed); lorawan has duty-cycle budget per device (rejected_duty_exceeded); zigbee has bind table — cluster command requires endpoint binding (rejected_not_bound); modbus has function-code/register-scope gate (rejected_bad_scope); opcua has session-auth + subscription-active gate (rejected_no_session).

### Scholar — BUILD
1:1 Linux daemon parity — mosquitto (MQTT), hivemq (enterprise MQTT), coap (libcoap server), lorawan (chirpstack-style network server), zigbee (zigbee2mqtt coordinator), modbus (modbus-tk server), opcua (open62541 server). All ship on Linux and embedded distros.

### Engineer — BUILD
Same shape. ~13-16 T() per module × 7 = **~100 new assertions**. Projection: 4066 + 100 ≈ **4166 passes / 0 fails**.

### Pathfinder — BUILD
After Edge, v0.44.0 Privacy tier (tor, i2p, freenet, wireguard_hub, matrix, mls, age_crypto) — communication & anonymity layer. Council decides next tick.

## Module manifest
- **mosquitto.c/h** — 16 topics × 8 subs × publish fanout. rejected_no_subs when publishing to empty topic is tolerated; rejected_topic_full when adding subscriber.
- **hivemq.c/h** — 16 client sessions × keep-alive countdown. ping resets counter; session_tick decrements; expired sessions reject publish (rejected_session_expired).
- **coap.c/h** — 16 endpoints × 32 messages × confirmable flag. ack(mid) required for CON; non-CON ignored (rejected_not_confirmed for ack-less fetch).
- **lorawan.c/h** — 16 devices × airtime budget (uint32_t ms). transmit(dev, airtime_ms) decrements budget; rejected_duty_exceeded when budget < airtime_ms.
- **zigbee.c/h** — 16 endpoints × 32 bind entries × cluster commands. send_cluster(from, to, cluster) requires bind(from, to, cluster) (rejected_not_bound).
- **modbus.c/h** — 16 units × 256 coils × 256 holding regs. read_coil/write_coil scope-gated; function-code dispatch rejects bad_scope.
- **opcua.c/h** — 16 sessions × 32 subscriptions × 32 monitored items. create_sub requires active session; publish requires sub exists.

## Target
4066 → ~4166 passes / 0 fails.
