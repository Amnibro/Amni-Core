# Guardian Council — v0.50.0 "Trace" — MILESTONE
Date: 2026-04-19
Tier: Observability / tracing layer threading the full Linux Mint daemon-parity stack.
Modules (7): otel_collector, jaeger_query, tempo, loki, mimir, fluentbit, zipkin

## Architect
BUILD. v0.50 is a milestone — half-version mark on the journey to v1.0. Tier choice is observability because every prior tier produces traces/logs/metrics that flow through these collectors. Each daemon = single .h/.c. jaeger.h is pre-existing (legacy), so we use `jaeger_query` for the query-frontend variant.

## Sentinel
BUILD. Seven distinct rejection-counter flavors:
- otel_collector: rejected_batch_full (span-batch flush gate)
- jaeger_query: rejected_trace_not_found (trace-id lookup)
- tempo: rejected_outside_window (retention time-window)
- loki: rejected_label_unknown (log-stream label registry)
- mimir: rejected_cardinality_exceeded (metric series cap)
- fluentbit: rejected_parser_mismatch (parser tag dispatch)
- zipkin: rejected_sampled_out (sampling-rate gate)

## Scholar
BUILD. Names align with industry canon — OpenTelemetry Collector, Jaeger query frontend, Grafana Tempo, Grafana Loki, Grafana Mimir, FluentBit, Zipkin. Each ships exactly the sentinel modeled.

## Engineer
BUILD. Memory caps: otel 32-batch span buffer, jaeger_query 32-trace store, tempo 32 traces × time_window, loki 16 labels × 32 entries, mimir 64 series × cardinality cap, fluentbit 8 parsers × 32 events, zipkin sample_rate (1-100) × 32 spans. ~5KB.

## Pathfinder
BUILD. Projection: 4540 → ~4615 passes / 0 fails. Per-module: otel 10, jq 10, tempo 10, loki 11, mimir 10, fb 10, zipkin 10 = ~71 new T() assertions.

## Verdict: 5-0 BUILD — milestone v0.50 ships.
