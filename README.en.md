# vMAR.EstObs

**State-estimation and observability library in the vMAR ecosystem**  
**Implementation milestone:** ESTOBS-H01 · MP-F8 / SPEC-11  
**Language:** [Español](README.md) · English  
**Status:** candidate 0.1.0; not published as a release and not tagged.

vMAR.EstObs separates inference about system state from the dynamics that generate it and from observed signals. Its first milestone provides two linear discrete operations with dimensions declared by the caller:

- a Kalman update with known input, innovation, innovation covariance, gain, and posterior covariance;
- a numerical rank diagnostic for the finite-horizon observability matrix, with singular values and explicit tolerances.

## Ecosystem role

```mermaid
flowchart TD
    MODEL["Discrete model A, B, H, Q, R"] --> EST["vMAR.EstObs · prediction and update"]
    NUM["vMAR.NumAlg · products, Cholesky, SVD, rank"] --> EST
    SAMPLES["Observations and known input"] --> EST
    SIGNAL["vMAR.Signal · optional preprocessing"] -. "when required by the task" .-> SAMPLES
    EST --> RESULT["Estimated state, covariance, innovation"]
    RESULT -. "estimate before identification" .-> ID["vMAR.IdentSys · future library"]
```

The **Master Plan**, D05 and D09, places EstObs in MP-F8 and identifies NumAlg as its minimum algebra provider. **DEH Directive 1.0**, section 11, assigns state estimation, observability, uncertainty, and covariance to EstObs; Signal is used only when needed. IdentSys owns parameter identification and out-of-fit validation. EstObs does not control motion or integrate the system.

## ESTOBS-H01

`vmar_estobs_kalman_discrete_step` implements one update for

\[
x_k=A x_{k-1}+B u_k+w_k, \qquad y_k=H x_k+v_k,
\]

with covariance matrices \(Q\) and \(R\). It computes prediction, innovation, innovation covariance, gain, and a Joseph-form posterior covariance. When `nu=0`, `B` and the input are omitted. `nx`, `nu`, and `ny` are independent.

`vmar_estobs_observability_rank` evaluates the rank of

\[
\mathcal O_{n_x}=\begin{bmatrix}H\\HA\\\vdots\\HA^{n_x-1}\end{bmatrix}
\]

using NumAlg's SVD. The caller supplies absolute and relative tolerances; the threshold is `max(atol, rtol * sigma_max)`, and singular values equal to the threshold do not count toward rank.

## Dependency and version status

The candidate pins **vMAR.NumAlg 1.3.0**, commit `3f358526315363b17569ae3a00ba37a810f92695`, and consumes its C23 matrix, Cholesky, Cholesky-solve, SVD, and rank operations. The lock prohibits replacing the pin with `HEAD` or updating it automatically. NumAlg 1.3.0 is identified as a candidate; this dependency record does not claim a stable release. Signal is an optional data adapter, not an H01 build dependency.

## Local build and checks

macOS acceptance follows [ACEPTACION_MACOS.md](docs/ACEPTACION_MACOS.md). Its validation script uses a new evidence directory, builds Release and ASan/UBSan, runs CTest, installs the library, and builds an external CMake consumer. The NumAlg checkout and install prefix must match `docs/dependencies.lock`.

The installed consumer is under `examples/installed_consumer`. Run the independent R reference in RStudio from the library root:

```r
setwd("/path/to/vMAR.EstObs")
source("reference/run_in_RStudio_ESTOBS_H01.R", encoding = "UTF-8")
```

The script uses base R and does not load the C library.

## H01 limits

H01 does not implement continuous filters, EKF/UKF, nonlinear or robust models, smoothing, multisensor fusion, parameter identification, control, or differential integration. Positive semidefiniteness of `Q` and the prior covariance is a caller precondition and is not spectrally certified on every step. EstObs checks exact symmetry for these matrices and uses Cholesky to check that `R` and the innovation covariance are positive definite. The observability diagnostic applies to discrete LTI models over horizon `nx`; it does not certify nonlinear observability, detectability, or stability.
