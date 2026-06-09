## Guardian Council — v1.0.36 Container Orchestrators

**Slate**: kubernetes_gw / nomad_gw / swarm_gw / mesos_gw / openshift_gw / rancher_gw / eks_gw

### Architect
Orchestrators differ by primary scheduling unit: kubernetes (pods), nomad (jobs), swarm (replicas), mesos (frameworks), openshift (build strategies), rancher (clusters), eks (nodegroups). Map sentinel to each platform's signature constraint.

### Sentinel
Reject zero in all gates; reject above cap; reject outside bitmap; reject mismatched pin. Typed counters: rejected_pods / rejected_priority / rejected_replicas / rejected_framework / rejected_strategy / rejected_clusters / rejected_nodegroup.

### Scholar
Pod / replica / cluster counts are continuous → caps. Nomad job priorities are discrete enums (system/service/batch) → equality. OpenShift build strategies are discrete (Source/Docker/Custom/Pipeline) → equality. Mesos frameworks and EKS nodegroups are tagged sets → bitmaps.

### Engineer
4-letter prefixes: kubg / nmdg / swmg / msog / oshg / rchg / eksg. All confirmed free against 1000+ existing prefixes. Filename `nomad_gw.h` distinct from existing `nomad.h` (uses `amni_nomad_` prefix vs my `amni_nmdg_`). No other base collisions.

### Pathfinder
v1.0.37 nomination: **CI/CD Runners** — github_actions_gw, gitlab_ci_gw, jenkins_gw, circleci_gw, travis_gw, drone_gw, buildkite_gw. Continues platform ladder from runtimes → orchestration → CI pipelines.

**Vote**: Architect / Sentinel / Scholar / Engineer / Pathfinder all approve. Unanimous, ship.
