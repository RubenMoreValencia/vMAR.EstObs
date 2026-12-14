#include <vmar_estobs/estobs.h>
#include <vmar_numalg/numalg.h>

#include <math.h>
#include <stdint.h>
#include <string.h>

typedef struct { uintptr_t begin, end; } byte_span;
typedef struct { double *p; size_t n; } dblock;

static int checked_mul(size_t a, size_t b, size_t *out) {
    if (b != 0 && a > SIZE_MAX / b) return 0;
    *out = a * b;
    return 1;
}

static int checked_add(size_t a, size_t b, size_t *out) {
    if (a > SIZE_MAX - b) return 0;
    *out = a + b;
    return 1;
}

static int make_span(const void *p, size_t count, size_t width, byte_span *out) {
    size_t bytes;
    if (p == NULL || !checked_mul(count, width, &bytes) ||
        bytes > UINTPTR_MAX - (uintptr_t)p) return 0;
    out->begin = (uintptr_t)p;
    out->end = out->begin + bytes;
    return 1;
}

static int spans_overlap(byte_span a, byte_span b) {
    return a.begin < b.end && b.begin < a.end;
}

static int add_block_count(size_t *total, size_t count) {
    return checked_add(*total, count, total);
}

static vmar_estobs_status na_status(vmar_na_status s) {
    if (s == VMAR_NA_OK) return VMAR_ESTOBS_OK;
    if (s == VMAR_NA_ERR_ARGUMENT) return VMAR_ESTOBS_ERR_ARGUMENT;
    if (s == VMAR_NA_ERR_DIMENSION) return VMAR_ESTOBS_ERR_DIMENSION;
    if (s == VMAR_NA_ERR_CAPACITY) return VMAR_ESTOBS_ERR_CAPACITY;
    if (s == VMAR_NA_ERR_ALIAS) return VMAR_ESTOBS_ERR_ALIAS;
    if (s == VMAR_NA_ERR_WORKSPACE) return VMAR_ESTOBS_ERR_WORKSPACE;
    if (s == VMAR_NA_ERR_NONFINITE || s == VMAR_NA_ERR_RANGE) return VMAR_ESTOBS_ERR_NONFINITE;
    if (s == VMAR_NA_ERR_NOT_SYMMETRIC || s == VMAR_NA_ERR_NOT_POSDEF) return VMAR_ESTOBS_ERR_COVARIANCE;
    return VMAR_ESTOBS_ERR_NUMALG;
}

const char *vmar_estobs_status_string(vmar_estobs_status s) {
    switch (s) {
    case VMAR_ESTOBS_OK: return "success";
    case VMAR_ESTOBS_ERR_ARGUMENT: return "invalid argument";
    case VMAR_ESTOBS_ERR_DIMENSION: return "invalid dimension";
    case VMAR_ESTOBS_ERR_CAPACITY: return "capacity or size overflow";
    case VMAR_ESTOBS_ERR_ALIAS: return "overlapping buffers";
    case VMAR_ESTOBS_ERR_WORKSPACE: return "insufficient workspace";
    case VMAR_ESTOBS_ERR_NONFINITE: return "non-finite value or numerical range failure";
    case VMAR_ESTOBS_ERR_COVARIANCE: return "invalid covariance or non-positive-definite innovation covariance";
    case VMAR_ESTOBS_ERR_NUMALG: return "NumAlg operation failed";
    case VMAR_ESTOBS_ERR_NUMERICAL: return "numerical result is invalid";
    default: return "unknown status";
    }
}

vmar_estobs_status vmar_estobs_error_map(int s) {
    return na_status((vmar_na_status)s);
}

vmar_estobs_status vmar_estobs_workspace_required(
    size_t nx, size_t nu, size_t ny, size_t *workspace_doubles,
    size_t *workspace_indices) {
    if (workspace_doubles == NULL || workspace_indices == NULL) return VMAR_ESTOBS_ERR_ARGUMENT;
    if (nx == 0 || ny == 0) return VMAR_ESTOBS_ERR_DIMENSION;
    byte_span out_a, out_b;
    if (!make_span(workspace_doubles, 1, sizeof(*workspace_doubles), &out_a) ||
        !make_span(workspace_indices, 1, sizeof(*workspace_indices), &out_b)) return VMAR_ESTOBS_ERR_ARGUMENT;
    if (spans_overlap(out_a, out_b)) return VMAR_ESTOBS_ERR_ALIAS;

    size_t nx2, ny2, cross, n10, cross5, ny2x2, x_count, y_count, vectors, total = 0;
    if (!checked_mul(nx, nx, &nx2) || !checked_mul(ny, ny, &ny2) ||
        !checked_mul(nx, ny, &cross) || !checked_mul(nx, 4, &x_count) ||
        !checked_mul(ny, 2, &y_count) || !checked_add(x_count, y_count, &vectors))
        return VMAR_ESTOBS_ERR_CAPACITY;

    /* 10 nx-by-nx, 5 nx-by-ny, 2 ny-by-ny, 4 nx and 2 ny vectors. */
    if (!checked_mul(nx2, 10, &n10) || !checked_mul(cross, 5, &cross5) ||
        !checked_mul(ny2, 2, &ny2x2)) return VMAR_ESTOBS_ERR_CAPACITY;
    total = n10;
    if (!add_block_count(&total, cross5) || !add_block_count(&total, ny2x2) ||
        !add_block_count(&total, vectors))
        return VMAR_ESTOBS_ERR_CAPACITY;

    size_t scratch = nx2;
    if (ny2 > scratch) scratch = ny2;
    if (cross > scratch) scratch = cross;
    if (nx > scratch) scratch = nx;
    if (ny > scratch) scratch = ny;
    if (!add_block_count(&total, scratch)) return VMAR_ESTOBS_ERR_CAPACITY;

    size_t na_work_d = 0, na_work_i = 0, solve_d = 0, solve_i = 0;
    if (vmar_nab_workspace_required(ny, ny, 1, &na_work_d, &na_work_i) != VMAR_NA_OK ||
        vmar_nab_workspace_required(ny, ny, nx, &solve_d, &solve_i) != VMAR_NA_OK)
        return VMAR_ESTOBS_ERR_CAPACITY;
    if (solve_d > na_work_d) na_work_d = solve_d;
    if (solve_i > na_work_i) na_work_i = solve_i;
    if (!add_block_count(&total, na_work_d)) return VMAR_ESTOBS_ERR_CAPACITY;
    *workspace_doubles = total;
    *workspace_indices = na_work_i;
    (void)nu; /* The control term uses NumAlg's nx-sized matrix workspace. */
    return VMAR_ESTOBS_OK;
}

vmar_estobs_status vmar_estobs_observability_workspace_required(
    size_t nx, size_t ny, size_t *workspace_doubles, size_t *workspace_indices) {
    if (workspace_doubles == NULL || workspace_indices == NULL) return VMAR_ESTOBS_ERR_ARGUMENT;
    if (nx == 0 || ny == 0) return VMAR_ESTOBS_ERR_DIMENSION;
    byte_span out_a, out_b;
    if (!make_span(workspace_doubles, 1, sizeof(*workspace_doubles), &out_a) ||
        !make_span(workspace_indices, 1, sizeof(*workspace_indices), &out_b)) return VMAR_ESTOBS_ERR_ARGUMENT;
    if (spans_overlap(out_a, out_b)) return VMAR_ESTOBS_ERR_ALIAS;
    size_t rows, block, obs_count, nx2, na_d = 0, na_i = 0, total = 0, scratch;
    if (!checked_mul(nx, ny, &rows) || !checked_mul(rows, nx, &obs_count) ||
        !checked_mul(nx, nx, &nx2) || !checked_mul(ny, nx, &block))
        return VMAR_ESTOBS_ERR_CAPACITY;
    if (vmar_nac_workspace_required(rows, nx, 1, &na_d, &na_i) != VMAR_NA_OK)
        return VMAR_ESTOBS_ERR_CAPACITY;
    /* O_n, economic U, sigma, Vt, one block-product scratch and NumAlg SVD work. */
    if (!checked_mul(obs_count, 2, &total) || !add_block_count(&total, nx) ||
        !add_block_count(&total, nx2)) return VMAR_ESTOBS_ERR_CAPACITY;
    scratch = block;
    if (!add_block_count(&total, scratch) || !add_block_count(&total, na_d))
        return VMAR_ESTOBS_ERR_CAPACITY;
    *workspace_doubles = total;
    *workspace_indices = na_i;
    return VMAR_ESTOBS_OK;
}

static dblock take(double **cursor, size_t count) {
    dblock b = { *cursor, count };
    *cursor += count;
    return b;
}

static vmar_na_mat mat(const double *p, size_t r, size_t c) {
    return (vmar_na_mat){ p, r, c, c, 1, r * c };
}

static vmar_na_mat_mut mat_mut(double *p, size_t r, size_t c) {
    return (vmar_na_mat_mut){ p, r, c, c, 1, r * c };
}

static vmar_na_vec vec(const double *p, size_t n) {
    return (vmar_na_vec){ p, n, 1, n };
}

static vmar_na_vec_mut vec_mut(double *p, size_t n) {
    return (vmar_na_vec_mut){ p, n, 1, n };
}

static int all_finite(const double *x, size_t n) {
    if (x == NULL) return 0;
    for (size_t i = 0; i < n; ++i) if (!isfinite(x[i])) return 0;
    return 1;
}

static int symmetric_exact(const double *a, size_t n) {
    for (size_t i = 0; i < n; ++i)
        for (size_t j = i + 1; j < n; ++j)
            if (a[i * n + j] != a[j * n + i]) return 0;
    return 1;
}

static void symmetrize(double *a, size_t n) {
    for (size_t i = 0; i < n; ++i) {
        for (size_t j = i + 1; j < n; ++j) {
            double v = 0.5 * a[i * n + j] + 0.5 * a[j * n + i];
            a[i * n + j] = v;
            a[j * n + i] = v;
        }
    }
}

vmar_estobs_status vmar_estobs_observability_rank(
    size_t nx, size_t ny, const double *transition, const double *observation,
    double absolute_tolerance, double relative_tolerance,
    double rotation_rtol, size_t max_sweeps,
    size_t *rank, double *threshold, double *singular_values,
    size_t singular_values_capacity, double *workspace,
    size_t workspace_doubles, size_t *index_workspace,
    size_t workspace_indices) {
    if (nx == 0 || ny == 0) return VMAR_ESTOBS_ERR_DIMENSION;
    if (transition == NULL || observation == NULL || rank == NULL || threshold == NULL ||
        singular_values == NULL || workspace == NULL || index_workspace == NULL)
        return VMAR_ESTOBS_ERR_ARGUMENT;
    if (!isfinite(absolute_tolerance) || !isfinite(relative_tolerance) ||
        !isfinite(rotation_rtol) || absolute_tolerance < 0.0 ||
        relative_tolerance < 0.0 || rotation_rtol <= 0.0 || rotation_rtol >= 1.0)
        return VMAR_ESTOBS_ERR_ARGUMENT;
    size_t rows, nx2, hn, on, need_d = 0, need_i = 0;
    if (!checked_mul(nx, ny, &rows) || !checked_mul(nx, nx, &nx2) ||
        !checked_mul(ny, nx, &hn) || !checked_mul(rows, nx, &on))
        return VMAR_ESTOBS_ERR_CAPACITY;
    vmar_estobs_status st = vmar_estobs_observability_workspace_required(nx, ny, &need_d, &need_i);
    if (st != VMAR_ESTOBS_OK) return st;
    if (singular_values_capacity < nx) return VMAR_ESTOBS_ERR_CAPACITY;
    if (workspace_doubles < need_d || workspace_indices < need_i) return VMAR_ESTOBS_ERR_WORKSPACE;
    if (!all_finite(transition, nx2) || !all_finite(observation, hn)) return VMAR_ESTOBS_ERR_NONFINITE;

    byte_span in_a, in_h, out_rank, out_threshold, out_sigma, ws, is;
    if (!make_span(transition, nx2, sizeof(double), &in_a) ||
        !make_span(observation, hn, sizeof(double), &in_h) ||
        !make_span(rank, 1, sizeof(*rank), &out_rank) ||
        !make_span(threshold, 1, sizeof(*threshold), &out_threshold) ||
        !make_span(singular_values, nx, sizeof(double), &out_sigma) ||
        !make_span(workspace, workspace_doubles, sizeof(double), &ws) ||
        !make_span(index_workspace, workspace_indices, sizeof(size_t), &is))
        return VMAR_ESTOBS_ERR_CAPACITY;
    if (spans_overlap(out_rank, out_threshold) || spans_overlap(out_rank, out_sigma) ||
        spans_overlap(out_threshold, out_sigma) || spans_overlap(ws, is) ||
        spans_overlap(out_rank, ws) || spans_overlap(out_rank, is) ||
        spans_overlap(out_threshold, ws) || spans_overlap(out_threshold, is) ||
        spans_overlap(out_sigma, ws) || spans_overlap(out_sigma, is) ||
        spans_overlap(out_rank, in_a) || spans_overlap(out_rank, in_h) ||
        spans_overlap(out_threshold, in_a) || spans_overlap(out_threshold, in_h) ||
        spans_overlap(out_sigma, in_a) || spans_overlap(out_sigma, in_h) ||
        spans_overlap(ws, in_a) || spans_overlap(ws, in_h) ||
        spans_overlap(is, in_a) || spans_overlap(is, in_h)) return VMAR_ESTOBS_ERR_ALIAS;

    double *cursor = workspace;
    dblock obsv = take(&cursor, on), left = take(&cursor, on);
    dblock sigma = take(&cursor, nx), vt = take(&cursor, nx2);
    dblock gemm_scratch = take(&cursor, hn);
    size_t na_work_d = workspace_doubles - (size_t)(cursor - workspace);
    vmar_na_workspace gemm_w = { gemm_scratch.p, gemm_scratch.n };
    vmar_na_work spectral_w = { { cursor, na_work_d }, index_workspace, workspace_indices };

    memcpy(obsv.p, observation, hn * sizeof(double));
    for (size_t k = 1; k < nx; ++k) {
        const double *prev = obsv.p + (k - 1) * hn;
        double *next = obsv.p + k * hn;
        vmar_na_status ns = vmar_na_gemm(mat(prev, ny, nx), mat(transition, nx, nx),
                                          mat_mut(next, ny, nx), gemm_w);
        if (ns != VMAR_NA_OK) return na_status(ns);
    }
    vmar_na_spectral_quality quality = {0};
    vmar_na_status ns = vmar_nac_svd(mat(obsv.p, rows, nx),
        (vmar_na_spectral_config){rotation_rtol, max_sweeps},
        mat_mut(left.p, rows, nx), vec_mut(sigma.p, nx),
        mat_mut(vt.p, nx, nx), &quality, spectral_w);
    if (ns != VMAR_NA_OK) return na_status(ns);
    vmar_na_rank_info info = {0};
    ns = vmar_nac_rank(vec(sigma.p, nx),
        (vmar_na_rank_policy){absolute_tolerance, relative_tolerance}, &info);
    if (ns != VMAR_NA_OK) return na_status(ns);
    memcpy(singular_values, sigma.p, nx * sizeof(double));
    *rank = info.rank;
    *threshold = info.threshold;
    return VMAR_ESTOBS_OK;
}

static vmar_estobs_status check_aliases(
    const vmar_estobs_discrete_model *m, const vmar_estobs_prior *p,
    const vmar_estobs_result *r, size_t nx2, size_t nu_nx, size_t ny_nx,
    size_t ny2, size_t nx, size_t nu, size_t ny,
    double *workspace, size_t wd, size_t *iw, size_t wi) {
    byte_span ins[9], outs[5], ws, is;
    size_t ni = 0;
#define INPUT_SPAN(ptr, count) do { if (!make_span((ptr), (count), sizeof(double), &ins[ni++])) return VMAR_ESTOBS_ERR_CAPACITY; } while (0)
    INPUT_SPAN(m->transition, nx2);
    if (nu != 0) INPUT_SPAN(m->input_matrix, nu_nx);
    INPUT_SPAN(m->observation, ny_nx);
    INPUT_SPAN(m->process_covariance, nx2);
    INPUT_SPAN(m->measurement_covariance, ny2);
    INPUT_SPAN(p->state, nx);
    INPUT_SPAN(p->covariance, nx2);
    if (nu != 0) INPUT_SPAN(p->input, nu);
    INPUT_SPAN(p->observation, ny);
#undef INPUT_SPAN
    const size_t oc[5] = { nx, nx2, ny, ny2, ny_nx };
    double *op[5] = { r->state, r->covariance, r->innovation,
                      r->innovation_covariance, r->gain };
    for (size_t j = 0; j < 5; ++j)
        if (!make_span(op[j], oc[j], sizeof(double), &outs[j])) return VMAR_ESTOBS_ERR_ARGUMENT;
    if (!make_span(workspace, wd, sizeof(double), &ws) ||
        !make_span(iw, wi, sizeof(size_t), &is)) return VMAR_ESTOBS_ERR_CAPACITY;
    if (spans_overlap(ws, is)) return VMAR_ESTOBS_ERR_ALIAS;
    for (size_t j = 0; j < 5; ++j) {
        if (spans_overlap(outs[j], ws) || spans_overlap(outs[j], is)) return VMAR_ESTOBS_ERR_ALIAS;
        for (size_t k = 0; k < ni; ++k) if (spans_overlap(outs[j], ins[k])) return VMAR_ESTOBS_ERR_ALIAS;
        for (size_t k = 0; k < j; ++k) if (spans_overlap(outs[j], outs[k])) return VMAR_ESTOBS_ERR_ALIAS;
    }
    for (size_t k = 0; k < ni; ++k)
        if (spans_overlap(ws, ins[k]) || spans_overlap(is, ins[k])) return VMAR_ESTOBS_ERR_ALIAS;
    return VMAR_ESTOBS_OK;
}

vmar_estobs_status vmar_estobs_kalman_discrete_step(
    const vmar_estobs_discrete_model *m, const vmar_estobs_prior *p,
    const vmar_estobs_result *r, double *workspace, size_t workspace_doubles,
    size_t *index_workspace, size_t workspace_indices) {
    if (m == NULL || p == NULL || r == NULL) return VMAR_ESTOBS_ERR_ARGUMENT;
    const size_t nx = m->state_dimension, nu = m->input_dimension, ny = m->observation_dimension;
    if (nx == 0 || ny == 0) return VMAR_ESTOBS_ERR_DIMENSION;
    if (m->transition == NULL || m->observation == NULL ||
        m->process_covariance == NULL || m->measurement_covariance == NULL ||
        p->state == NULL || p->covariance == NULL || p->observation == NULL ||
        r->state == NULL || r->covariance == NULL || r->innovation == NULL ||
        r->innovation_covariance == NULL || r->gain == NULL ||
        (nu != 0 && (m->input_matrix == NULL || p->input == NULL)))
        return VMAR_ESTOBS_ERR_ARGUMENT;
    size_t nx2, ny2, cross, nu_nx;
    if (!checked_mul(nx, nx, &nx2) || !checked_mul(ny, ny, &ny2) ||
        !checked_mul(nx, ny, &cross) || !checked_mul(nx, nu, &nu_nx))
        return VMAR_ESTOBS_ERR_CAPACITY;
    size_t need_d = 0, need_i = 0;
    vmar_estobs_status st = vmar_estobs_workspace_required(nx, nu, ny, &need_d, &need_i);
    if (st != VMAR_ESTOBS_OK) return st;
    if (workspace == NULL || index_workspace == NULL) return VMAR_ESTOBS_ERR_ARGUMENT;
    if (workspace_doubles < need_d || workspace_indices < need_i) return VMAR_ESTOBS_ERR_WORKSPACE;
    st = check_aliases(m, p, r, nx2, nu_nx, cross, ny2, nx, nu, ny,
                       workspace, workspace_doubles, index_workspace, workspace_indices);
    if (st != VMAR_ESTOBS_OK) return st;

    if (!all_finite(m->transition, nx2) || (nu && !all_finite(m->input_matrix, nu_nx)) ||
        !all_finite(m->observation, ny * nx) || !all_finite(m->process_covariance, nx2) ||
        !all_finite(m->measurement_covariance, ny2) || !all_finite(p->state, nx) ||
        !all_finite(p->covariance, nx2) || (nu && !all_finite(p->input, nu)) ||
        !all_finite(p->observation, ny)) return VMAR_ESTOBS_ERR_NONFINITE;
    if (!symmetric_exact(m->process_covariance, nx) ||
        !symmetric_exact(m->measurement_covariance, ny) ||
        !symmetric_exact(p->covariance, nx)) return VMAR_ESTOBS_ERR_COVARIANCE;

    double *cursor = workspace;
    dblock ap = take(&cursor, nx2), at = take(&cursor, nx2), pp = take(&cursor, nx2);
    dblock hp = take(&cursor, cross), ht = take(&cursor, cross), kt = take(&cursor, cross);
    dblock gain = take(&cursor, cross), kr = take(&cursor, cross);
    dblock kh = take(&cursor, nx2), ident_minus_kh = take(&cursor, nx2);
    dblock mp = take(&cursor, nx2), mt = take(&cursor, nx2);
    dblock p1 = take(&cursor, nx2), p2 = take(&cursor, nx2), pstage = take(&cursor, nx2);
    dblock innovation_cov = take(&cursor, ny2), chol = take(&cursor, ny2);
    dblock xpred = take(&cursor, nx), xstage = take(&cursor, nx);
    dblock bu = take(&cursor, nx), correction = take(&cursor, nx);
    dblock innovation = take(&cursor, ny), hx = take(&cursor, ny);
    size_t scratch_n = nx2;
    if (ny2 > scratch_n) scratch_n = ny2;
    if (cross > scratch_n) scratch_n = cross;
    if (nx > scratch_n) scratch_n = nx;
    if (ny > scratch_n) scratch_n = ny;
    dblock scratch = take(&cursor, scratch_n);
    vmar_na_workspace naw = { scratch.p, scratch.n };
    size_t na_work_d = workspace_doubles - (size_t)(cursor - workspace);
    vmar_na_work naw2 = { { cursor, na_work_d }, index_workspace, workspace_indices };

#define NA(call) do { vmar_na_status ns_ = (call); if (ns_ != VMAR_NA_OK) return na_status(ns_); } while (0)
    NA(vmar_na_gemv(mat(m->transition, nx, nx), vec(p->state, nx), vec_mut(xpred.p, nx), naw));
    if (nu != 0) {
        NA(vmar_na_gemv(mat(m->input_matrix, nx, nu), vec(p->input, nu), vec_mut(bu.p, nx), naw));
        NA(vmar_na_add_vec(vec(xpred.p, nx), vec(bu.p, nx), vec_mut(xstage.p, nx), naw));
        memcpy(xpred.p, xstage.p, nx * sizeof(double));
    }
    NA(vmar_na_gemm(mat(m->transition, nx, nx), mat(p->covariance, nx, nx), mat_mut(ap.p, nx, nx), naw));
    NA(vmar_na_transpose(mat(m->transition, nx, nx), mat_mut(at.p, nx, nx), naw));
    NA(vmar_na_gemm(mat(ap.p, nx, nx), mat(at.p, nx, nx), mat_mut(pp.p, nx, nx), naw));
    NA(vmar_na_add_mat(mat(pp.p, nx, nx), mat(m->process_covariance, nx, nx), mat_mut(ap.p, nx, nx), naw));
    memcpy(pp.p, ap.p, nx2 * sizeof(double));
    symmetrize(pp.p, nx);

    NA(vmar_na_gemm(mat(m->observation, ny, nx), mat(pp.p, nx, nx), mat_mut(hp.p, ny, nx), naw));
    NA(vmar_na_transpose(mat(m->observation, ny, nx), mat_mut(ht.p, nx, ny), naw));
    NA(vmar_na_gemm(mat(hp.p, ny, nx), mat(ht.p, nx, ny), mat_mut(innovation_cov.p, ny, ny), naw));
    NA(vmar_na_add_mat(mat(innovation_cov.p, ny, ny), mat(m->measurement_covariance, ny, ny),
                       mat_mut(chol.p, ny, ny), naw));
    memcpy(innovation_cov.p, chol.p, ny2 * sizeof(double));
    symmetrize(innovation_cov.p, ny);

    /* Validate R independently, then factor the innovation covariance S. */
    NA(vmar_nab_cholesky(mat(m->measurement_covariance, ny, ny), mat_mut(chol.p, ny, ny), naw2));
    NA(vmar_nab_cholesky(mat(innovation_cov.p, ny, ny), mat_mut(chol.p, ny, ny), naw2));
    NA(vmar_nab_cholesky_solve(mat(chol.p, ny, ny), mat(hp.p, ny, nx), mat_mut(kt.p, ny, nx), naw2));
    NA(vmar_na_transpose(mat(kt.p, ny, nx), mat_mut(gain.p, nx, ny), naw));

    NA(vmar_na_gemv(mat(m->observation, ny, nx), vec(xpred.p, nx), vec_mut(hx.p, ny), naw));
    NA(vmar_na_sub_vec(vec(p->observation, ny), vec(hx.p, ny), vec_mut(innovation.p, ny), naw));
    NA(vmar_na_gemv(mat(gain.p, nx, ny), vec(innovation.p, ny), vec_mut(correction.p, nx), naw));
    NA(vmar_na_add_vec(vec(xpred.p, nx), vec(correction.p, nx), vec_mut(xstage.p, nx), naw));

    NA(vmar_na_gemm(mat(gain.p, nx, ny), mat(m->observation, ny, nx), mat_mut(kh.p, nx, nx), naw));
    for (size_t i = 0; i < nx; ++i)
        for (size_t j = 0; j < nx; ++j)
            ident_minus_kh.p[i * nx + j] = (i == j ? 1.0 : 0.0) - kh.p[i * nx + j];
    NA(vmar_na_gemm(mat(ident_minus_kh.p, nx, nx), mat(pp.p, nx, nx), mat_mut(mp.p, nx, nx), naw));
    NA(vmar_na_transpose(mat(ident_minus_kh.p, nx, nx), mat_mut(mt.p, nx, nx), naw));
    NA(vmar_na_gemm(mat(mp.p, nx, nx), mat(mt.p, nx, nx), mat_mut(p1.p, nx, nx), naw));
    NA(vmar_na_gemm(mat(gain.p, nx, ny), mat(m->measurement_covariance, ny, ny), mat_mut(kr.p, nx, ny), naw));
    NA(vmar_na_gemm(mat(kr.p, nx, ny), mat(kt.p, ny, nx), mat_mut(p2.p, nx, nx), naw));
    NA(vmar_na_add_mat(mat(p1.p, nx, nx), mat(p2.p, nx, nx), mat_mut(pstage.p, nx, nx), naw));
    symmetrize(pstage.p, nx);
#undef NA

    if (!all_finite(xstage.p, nx) || !all_finite(pstage.p, nx2) ||
        !all_finite(innovation.p, ny) || !all_finite(innovation_cov.p, ny2) ||
        !all_finite(gain.p, cross)) return VMAR_ESTOBS_ERR_NUMERICAL;

    memcpy(r->state, xstage.p, nx * sizeof(double));
    memcpy(r->covariance, pstage.p, nx2 * sizeof(double));
    memcpy(r->innovation, innovation.p, ny * sizeof(double));
    memcpy(r->innovation_covariance, innovation_cov.p, ny2 * sizeof(double));
    memcpy(r->gain, gain.p, cross * sizeof(double));
    return VMAR_ESTOBS_OK;
}
