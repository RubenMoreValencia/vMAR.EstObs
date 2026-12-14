#ifndef VMAR_ESTOBS_H
#define VMAR_ESTOBS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define VMAR_ESTOBS_API_VERSION_MAJOR 0
#define VMAR_ESTOBS_API_VERSION_MINOR 1
#define VMAR_ESTOBS_API_VERSION_PATCH 0

typedef enum vmar_estobs_status {
    VMAR_ESTOBS_OK = 0,
    VMAR_ESTOBS_ERR_ARGUMENT = 1,
    VMAR_ESTOBS_ERR_DIMENSION = 2,
    VMAR_ESTOBS_ERR_CAPACITY = 3,
    VMAR_ESTOBS_ERR_ALIAS = 4,
    VMAR_ESTOBS_ERR_WORKSPACE = 5,
    VMAR_ESTOBS_ERR_NONFINITE = 6,
    VMAR_ESTOBS_ERR_COVARIANCE = 7,
    VMAR_ESTOBS_ERR_NUMALG = 8,
    VMAR_ESTOBS_ERR_NUMERICAL = 9
} vmar_estobs_status;

typedef struct vmar_estobs_discrete_model {
    size_t state_dimension;       /* nx > 0 */
    size_t input_dimension;       /* nu >= 0; zero means no known input */
    size_t observation_dimension; /* ny > 0 */
    const double *transition;     /* A: nx by nx, row-major */
    const double *input_matrix;   /* B: nx by nu; NULL iff nu == 0 */
    const double *observation;    /* H: ny by nx, row-major */
    const double *process_covariance; /* Q: nx by nx, symmetric PSD */
    const double *measurement_covariance; /* R: ny by ny, symmetric PD */
} vmar_estobs_discrete_model;

typedef struct vmar_estobs_prior {
    const double *state;      /* x(k-1), nx elements */
    const double *covariance; /* P(k-1), nx by nx, symmetric PSD */
    const double *input;      /* u(k), nu elements; NULL iff nu == 0 */
    const double *observation;/* y(k), ny elements */
} vmar_estobs_prior;

typedef struct vmar_estobs_result {
    double *state;                  /* posterior x(k), nx elements */
    double *covariance;             /* posterior P(k), nx by nx */
    double *innovation;             /* y(k) - H x(k|k-1), ny elements */
    double *innovation_covariance;  /* S(k), ny by ny */
    double *gain;                   /* K(k), nx by ny */
} vmar_estobs_result;

const char *vmar_estobs_status_string(vmar_estobs_status status);
vmar_estobs_status vmar_estobs_error_map(int numalg_status);

/* Returns caller-owned workspace requirements in doubles and size_t indices.
 * Returns an error for zero required dimensions or any size overflow. */
vmar_estobs_status vmar_estobs_workspace_required(
    size_t nx, size_t nu, size_t ny,
    size_t *workspace_doubles, size_t *workspace_indices);

/* Query workspace for the finite-horizon observability rank calculation. */
vmar_estobs_status vmar_estobs_observability_workspace_required(
    size_t nx, size_t ny,
    size_t *workspace_doubles, size_t *workspace_indices);

/* Numerical rank of O_n = [H; H A; ...; H A^(nx-1)] for a discrete LTI
 * model. Singular values are returned in descending order. The rank is the
 * count strictly greater than max(absolute_tolerance,
 * relative_tolerance * sigma_max), following NumAlg's SVD rank contract.
 * rotation_rtol and max_sweeps configure NumAlg's one-sided Jacobi SVD.
 * The rank, threshold and nx singular values are committed together only on
 * success. This is a finite-horizon linear observability diagnostic; it does
 * not establish observability of nonlinear or time-varying systems. */
vmar_estobs_status vmar_estobs_observability_rank(
    size_t nx, size_t ny, const double *transition, const double *observation,
    double absolute_tolerance, double relative_tolerance,
    double rotation_rtol, size_t max_sweeps,
    size_t *rank, double *threshold,
    double *singular_values, size_t singular_values_capacity,
    double *workspace, size_t workspace_doubles,
    size_t *index_workspace, size_t workspace_indices);

/* One linear discrete-time Kalman predict/update step:
 *   x(k|k-1) = A x(k-1|k-1) + B u(k)
 *   P(k|k-1) = A P(k-1|k-1) A' + Q
 *   y(k)     = H x(k) + v(k)
 * R must be positive definite. Q and the prior covariance must be symmetric
 * positive semidefinite. Covariance inputs must be exactly symmetric in the
 * supplied binary64 representation. The output covariance uses the Joseph
 * form. All outputs are committed together only after a successful step.
 * Buffers are contiguous row-major arrays. Inputs, outputs, workspaces and the
 * index workspace must not overlap. The function allocates no memory and keeps
 * no state. */
vmar_estobs_status vmar_estobs_kalman_discrete_step(
    const vmar_estobs_discrete_model *model,
    const vmar_estobs_prior *prior,
    const vmar_estobs_result *result,
    double *workspace, size_t workspace_doubles,
    size_t *index_workspace, size_t workspace_indices);

#ifdef __cplusplus
}
#endif
#endif
