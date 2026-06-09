# Guardian Council v1.0.4 — Model Serving
## Architect
Worker-cap / version-range / batch-range / tag-pin / graph-depth / protocol-mask / stage-pin — serving platforms enforce differently at each layer.
## Sentinel
All 7 bases (torchserve/tfserving/triton/bentoml/seldon/kserve) reserved → pivot all to `_gw` suffix; mosec base free but `_gw` keeps tier uniform. All 7 prefixes clean.
## Scholar
TorchServe worker handlers cap. TF Serving versions range. Triton batch size range. BentoML bento tag pinned. Seldon inference graph depth cap. KServe protocol (v1/v2/OpenInference) bitmap allowlist. MoSec pipeline stage length pin.
## Engineer
7 .h/.c pairs, typed rejected_* counters, ternary rejection, zero heap.
## Pathfinder
Next: v1.0.5 → Inference Engines (onnxruntime_gw, tensorrt_gw, openvino_gw, coreml_gw, tflite_gw, mnn_gw, ncnn_gw).
## Decision
All five concur. Ship.
