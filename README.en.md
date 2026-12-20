# vMAR.RODyn

Research Operational Dynamics · locally accepted 0.3.0

A standalone C23 library for scoped examples of eight operations research families. The vMAR core integrates fields and vMAR.Hybrid supports the H03 event model. Source snapshots and licenses are included and pinned to local Git commits and SHA-256 hashes. Original upstream commit identities remain unverified.

The library provides resource exchanges, smooth and inertial flows, closed inventory networks, binary mode policies, finite-horizon policy rollouts and weighted scenario diagnostics. Each model has explicit assumptions. Global solutions of general LP, MILP, dynamic or stochastic programs are outside the declared scope.

## Scientific notebooks

The `notebooks/colab/` directory contains interactive
Python notebooks for Google Colab.

The notebooks explore dynamic operations research cases
using the vMAR.RODyn API, with mathematical formulations,
interactive parameters, trajectories, performance indicators
and analytical reports where available.

See [the notebook index](notebooks/colab/README.md)
for execution instructions and case descriptions.

Experimental policies implemented in Python remain
separate from the mathematical capabilities of the C23 library.

## Local acceptance

Use a C23 compiler, CMake 3.21+, Git, Python 3, Rscript and shasum.

```sh
shasum -a 256 -c SHA256SUMS
sh scripts/validar_h11.sh
```

The script checks source locks, builds Release and sanitizer configurations, runs CTest, installs the package, builds an independent consumer and runs Python and R oracles. Logs are saved under build-acceptance/evidence/. If Rscript is unavailable, run scripts/validar_cmake.sh and use the RStudio instructions in README.md.

## Contracts and status

Public headers are in include/vmar_rodyn/. The installed CMake target is vmar::rodyn. Read docs/API_ABI.md, docs/H05_H09_CONTRATOS.md, docs/H10_BANCO_OCHO.md and docs/H11_ACEPTACION.md. The 0.x ABI is not guaranteed stable across versions. Local macOS acceptance is recorded in evidence/acceptance-macos/. Remote publication is the researcher's decision and responsibility.
