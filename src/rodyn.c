#include "vmar_rodyn/rodyn.h"
#include "vmar/vmar.h"
#include "vmar_hybrid/hybrid.h"

#include <float.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

static int valid_count(size_t n) { return n > 0 && n <= SIZE_MAX / sizeof(double); }

/* Reject overlapping byte ranges, including ranges whose end would wrap. */
static int overlap(const void *a, size_t na, const void *b, size_t nb) {
    if (!a || !b || na == 0 || nb == 0) return 0;
    if (na > SIZE_MAX / sizeof(double) || nb > SIZE_MAX / sizeof(double)) return 1;
    uintptr_t x = (uintptr_t)a, y = (uintptr_t)b;
    size_t ax = na * sizeof(double), by = nb * sizeof(double);
    if (x > UINTPTR_MAX - ax || y > UINTPTR_MAX - by) return 1;
    return x < y + by && y < x + ax;
}

static int finite_array(const double *x, size_t n) {
    if (!x) return 0;
    for (size_t i = 0; i < n; ++i) if (!isfinite(x[i])) return 0;
    return 1;
}

static int method_map(vmar_rodyn_method m, vmar_integrator *out) {
    if (m == VMAR_RODYN_EULER) { *out = VMAR_EULER; return 1; }
    if (m == VMAR_RODYN_RK4) { *out = VMAR_RK4; return 1; }
    return 0;
}

static vmar_rodyn_status map_status(vmar_status s) {
    switch (s) {
    case VMAR_OK: return VMAR_RODYN_OK;
    case VMAR_ERR_ARGUMENT: return VMAR_RODYN_ERR_ARGUMENT;
    case VMAR_ERR_DIMENSION: return VMAR_RODYN_ERR_DIMENSION;
    case VMAR_ERR_WORKSPACE: return VMAR_RODYN_ERR_WORKSPACE;
    case VMAR_ERR_NUMERIC: return VMAR_RODYN_ERR_NUMERIC;
    case VMAR_ERR_FIELD: return VMAR_RODYN_ERR_FIELD;
    default: return VMAR_RODYN_ERR_PROVIDER;
    }
}

typedef struct field_bridge {
    vmar_rodyn_field_fn field;
    void *context;
    size_t count;
} field_bridge;

static vmar_status evaluate_field(double t, const double *x, size_t n,
                                  double *dx, void *context) {
    field_bridge *b = (field_bridge *)context;
    ++b->count;
    return b->field(t, x, n, dx, b->context) == 0 ? VMAR_OK : VMAR_ERR_FIELD;
}

size_t vmar_rodyn_step_workspace_required(vmar_rodyn_method method, size_t n) {
    vmar_integrator m;
    size_t required = 0;
    if (!method_map(method, &m) || vmar_workspace_required(m, n, &required) != VMAR_OK)
        return 0;
    return required;
}

vmar_rodyn_status vmar_rodyn_step(vmar_rodyn_method method, double time,
    double step, vmar_rodyn_field_fn field, void *context, const double *state,
    size_t n, double *workspace, size_t workspace_doubles, double *next_state,
    vmar_rodyn_step_receipt *receipt) {
    vmar_integrator m;
    if (!field || !state || !workspace || !next_state || !receipt ||
        !method_map(method, &m) || !isfinite(time) || !isfinite(step) || step <= 0.0 ||
        !isfinite(time + step) || time + step <= time) return VMAR_RODYN_ERR_ARGUMENT;
    size_t required = vmar_rodyn_step_workspace_required(method, n);
    if (!valid_count(n) || required == 0) return VMAR_RODYN_ERR_DIMENSION;
    if (workspace_doubles < required) return VMAR_RODYN_ERR_WORKSPACE;
    if (overlap(workspace, required, state, n) || overlap(workspace, required, next_state, n) ||
        (state != next_state && overlap(state, n, next_state, n))) return VMAR_RODYN_ERR_ARGUMENT;
    field_bridge bridge = { field, context, 0 };
    vmar_status status = vmar_step(m, time, step, evaluate_field, &bridge, state, n,
                                  workspace, workspace_doubles, next_state);
    if (status != VMAR_OK) return map_status(status);
    vmar_rodyn_step_receipt local = {time, time + step, step, method, bridge.count};
    *receipt = local;
    return VMAR_RODYN_OK;
}

static int dot(const double *a, const double *b, size_t n, double *out) {
    double s = 0.0;
    for (size_t i = 0; i < n; ++i) s += a[i] * b[i];
    if (!isfinite(s)) return 0;
    *out = s;
    return 1;
}

typedef struct halfspace_context {
    const vmar_rodyn_halfspace *model;
    double normal_squared;
    double reaction;
    double correction;
    size_t evaluations;
} halfspace_context;

static int constraint(const halfspace_context *c, const double *x, double *g) {
    double d;
    if (!dot(c->model->normal, x, c->model->dimension, &d)) return 0;
    *g = d - c->model->bound;
    return isfinite(*g);
}

static int project(halfspace_context *c, double *x) {
    double g;
    if (!constraint(c, x, &g)) return 0;
    double scale = g / c->normal_squared;
    double correction = fabs(scale) * sqrt(c->normal_squared);
    if (!isfinite(scale) || !isfinite(correction) || !isfinite(c->correction + correction)) return 0;
    for (size_t i = 0; i < c->model->dimension; ++i) {
        x[i] -= scale * c->model->normal[i];
        if (!isfinite(x[i])) return 0;
    }
    c->correction += correction;
    return 1;
}

static vmar_status evaluate_halfspace(const double *x, size_t n, double *dx,
                                      halfspace_context *c, int active) {
    ++c->evaluations;
    for (size_t i = 0; i < n; ++i) {
        dx[i] = c->model->target[i] - x[i];
        if (active) dx[i] -= c->reaction * c->model->normal[i];
        if (!isfinite(dx[i])) return VMAR_ERR_NUMERIC;
    }
    return VMAR_OK;
}

/* Separate contexts keep the mode evaluations pure during RK stages. */
static vmar_status free_field(double t, const double *x, size_t n, double *dx, void *context) {
    halfspace_context *c = (halfspace_context *)context;
    (void)t;
    return evaluate_halfspace(x, n, dx, c, 0);
}
static vmar_status boundary_field(double t, const double *x, size_t n, double *dx, void *context) {
    halfspace_context *c = (halfspace_context *)context;
    (void)t;
    return evaluate_halfspace(x, n, dx, c, 1);
}
static vmar_hybrid_status guard(double t, const double *x, size_t n, double *g, void *context) {
    (void)t; (void)n;
    return constraint((halfspace_context *)context, x, g) ? VMAR_HYBRID_OK : VMAR_HYBRID_ERR_NUMERIC;
}
static vmar_hybrid_status reset(double t, const double *before, size_t n, double *after, void *context) {
    (void)t;
    memcpy(after, before, n * sizeof(double));
    return project((halfspace_context *)context, after) ? VMAR_HYBRID_OK : VMAR_HYBRID_ERR_NUMERIC;
}

size_t vmar_rodyn_halfspace_workspace_required(size_t n) {
    if (!valid_count(n) || n > SIZE_MAX / (10U * sizeof(double))) return 0;
    return 10U * n;
}

static vmar_rodyn_status hybrid_status(vmar_hybrid_status s) {
    if (s == VMAR_HYBRID_OK) return VMAR_RODYN_OK;
    if (s == VMAR_HYBRID_ERR_NUMERIC) return VMAR_RODYN_ERR_NUMERIC;
    if (s == VMAR_HYBRID_ERR_WORKSPACE) return VMAR_RODYN_ERR_WORKSPACE;
    if (s == VMAR_HYBRID_ERR_FIELD) return VMAR_RODYN_ERR_FIELD;
    return VMAR_RODYN_ERR_PROVIDER;
}

static double roundoff_bound(double bound, double g) {
    return 64.0 * DBL_EPSILON * (1.0 + fabs(bound) + fabs(g));
}

vmar_rodyn_status vmar_rodyn_halfspace_step(const vmar_rodyn_halfspace *model,
    const vmar_rodyn_options *options, double time, const double *state,
    double *workspace, size_t workspace_doubles, double *next_state,
    vmar_rodyn_halfspace_receipt *receipt) {
    vmar_integrator method;
    if (!model || !options || !state || !workspace || !next_state || !receipt ||
        !model->target || !model->normal || !method_map(options->method, &method) ||
        !isfinite(model->bound) || !isfinite(time) || !isfinite(options->step) ||
        options->step <= 0.0 || options->step > 1.0 || !isfinite(time + options->step) ||
        time + options->step <= time || !isfinite(options->guard_tolerance) ||
        options->guard_tolerance < 0.0 || !isfinite(options->time_tolerance) ||
        options->time_tolerance <= 0.0 || options->time_tolerance > options->step ||
        options->event_iterations == 0) return VMAR_RODYN_ERR_ARGUMENT;
    size_t n = model->dimension, required = vmar_rodyn_halfspace_workspace_required(n);
    if (required == 0) return VMAR_RODYN_ERR_DIMENSION;
    if (workspace_doubles < required) return VMAR_RODYN_ERR_WORKSPACE;
    if (overlap(workspace, required, state, n) || overlap(workspace, required, next_state, n) ||
        overlap(workspace, required, model->target, n) || overlap(workspace, required, model->normal, n) ||
        overlap(next_state, n, model->target, n) || overlap(next_state, n, model->normal, n) ||
        (state != next_state && overlap(state, n, next_state, n))) return VMAR_RODYN_ERR_ARGUMENT;
    if (!finite_array(state, n) || !finite_array(model->target, n) || !finite_array(model->normal, n))
        return VMAR_RODYN_ERR_NUMERIC;
    double a2, atarget;
    if (!dot(model->normal, model->normal, n, &a2) || a2 <= 0.0 ||
        !dot(model->normal, model->target, n, &atarget)) return VMAR_RODYN_ERR_NUMERIC;
    double excess = atarget - model->bound;
    if (!isfinite(excess)) return VMAR_RODYN_ERR_NUMERIC;
    halfspace_context c = {model, a2, excess > 0.0 ? excess / a2 : 0.0, 0.0, 0};
    if (!isfinite(c.reaction)) return VMAR_RODYN_ERR_NUMERIC;
    double *a = workspace + 8U * n, *b = a + n;
    memcpy(a, state, n * sizeof(double));
    double g0;
    if (!constraint(&c, a, &g0)) return VMAR_RODYN_ERR_NUMERIC;
    double initial_tol = options->guard_tolerance + roundoff_bound(model->bound, g0);
    if (g0 > initial_tol) return VMAR_RODYN_ERR_INFEASIBLE;
    size_t mode = 0;
    if (g0 > 0.0 || (excess > 0.0 && g0 >= -options->guard_tolerance)) {
        if (!project(&c, a)) return VMAR_RODYN_ERR_NUMERIC;
        if (excess > 0.0) mode = 1;
    }
    vmar_hybrid_mode modes[2] = {{free_field, &c}, {boundary_field, &c}};
    vmar_hybrid_event event = {0, 1, 0, VMAR_HYBRID_RISING, guard, &c, reset, &c};
    vmar_hybrid_model hybrid = {n, 2, modes, excess > 0.0 ? 1U : 0U, &event};
    vmar_hybrid_result hr;
    vmar_hybrid_status hs = vmar_hybrid_advance(method, time, options->step, &hybrid, mode,
        a, n, options->guard_tolerance, options->time_tolerance, options->event_iterations,
        workspace, 8U*n, b, n, &hr);
    if (hs != VMAR_HYBRID_OK) return hybrid_status(hs);
    int has_event = hr.event_index != VMAR_HYBRID_NO_EVENT;
    double event_time = has_event ? hr.advanced_time : 0.0;
    double *final = b;
    mode = hr.active_mode;
    double remaining = (time + options->step) - hr.advanced_time;
    if (has_event && remaining > 0.0) {
        hs = vmar_hybrid_advance(method, hr.advanced_time, remaining, &hybrid, mode,
            b, n, options->guard_tolerance, options->time_tolerance, options->event_iterations,
            workspace, 8U*n, a, n, &hr);
        if (hs != VMAR_HYBRID_OK) return hybrid_status(hs);
        final = a;
        mode = hr.active_mode;
    }
    double g;
    if (!constraint(&c, final, &g)) return VMAR_RODYN_ERR_NUMERIC;
    if (mode == 1 || g > 0.0) {
        if (mode == 0 && g > options->guard_tolerance + roundoff_bound(model->bound, g))
            return VMAR_RODYN_ERR_NUMERIC;
        if (!project(&c, final) || !constraint(&c, final, &g)) return VMAR_RODYN_ERR_NUMERIC;
    }
    double objective = 0.0, residual = 0.0, reaction = mode == 1 ? c.reaction : 0.0;
    for (size_t i = 0; i < n; ++i) {
        double d = final[i] - model->target[i];
        objective += 0.5 * d * d;
        residual = hypot(residual, d + reaction * model->normal[i]);
    }
    if (!isfinite(objective) || !isfinite(residual)) return VMAR_RODYN_ERR_NUMERIC;
    vmar_rodyn_halfspace_receipt local = {time, time + options->step, objective, g,
        reaction, residual, c.correction, event_time, c.evaluations, has_event,
        mode == 1 ? VMAR_RODYN_BOUNDARY : VMAR_RODYN_FREE};
    memcpy(next_state, final, n * sizeof(double));
    *receipt = local;
    return VMAR_RODYN_OK;
}

vmar_rodyn_status vmar_rodyn_halfspace_run(const vmar_rodyn_halfspace *model,
    const vmar_rodyn_options *options, double start_time, const double *initial,
    size_t max_steps, double tolerance, double *workspace, size_t workspace_doubles,
    double *history, size_t history_doubles, vmar_rodyn_halfspace_receipt *receipts,
    size_t receipt_capacity, vmar_rodyn_run_summary *summary) {
    if (!model || !options || !initial || !workspace || !history || !receipts || !summary ||
        !model->target || !model->normal || !isfinite(start_time) || !isfinite(tolerance) ||
        tolerance < 0.0 || max_steps == 0) return VMAR_RODYN_ERR_ARGUMENT;
    size_t n = model->dimension, required = vmar_rodyn_halfspace_workspace_required(n);
    if (!required || max_steps == SIZE_MAX || max_steps + 1 > SIZE_MAX / n ||
        (max_steps + 1) * n > SIZE_MAX / sizeof(double)) return VMAR_RODYN_ERR_DIMENSION;
    size_t count = (max_steps + 1) * n;
    if (workspace_doubles < required || history_doubles < count || receipt_capacity < max_steps)
        return VMAR_RODYN_ERR_WORKSPACE;
    if (overlap(history, count, initial, n) || overlap(history, count, workspace, required) ||
        overlap(history, count, model->target, n) || overlap(history, count, model->normal, n) ||
        overlap(workspace, required, initial, n) || overlap(workspace, required, model->target, n) ||
        overlap(workspace, required, model->normal, n)) return VMAR_RODYN_ERR_ARGUMENT;
    memcpy(history, initial, n * sizeof(double));
    vmar_rodyn_run_summary local = {0, start_time, VMAR_RODYN_STOP_ERROR};
    for (size_t i = 0; i < max_steps; ++i) {
        vmar_rodyn_status s = vmar_rodyn_halfspace_step(model, options, local.final_time,
            history + i * n, workspace, workspace_doubles, history + (i + 1) * n, receipts + i);
        if (s != VMAR_RODYN_OK) { *summary = local; return s; }
        local.committed_steps = i + 1;
        local.final_time = receipts[i].end_time;
        if (receipts[i].stationarity_norm <= tolerance &&
            receipts[i].constraint_value <= options->guard_tolerance +
                roundoff_bound(model->bound, receipts[i].constraint_value)) {
            local.stop = VMAR_RODYN_STOP_STATIONARY;
            *summary = local;
            return VMAR_RODYN_OK;
        }
    }
    local.stop = VMAR_RODYN_STOP_STEP_LIMIT;
    *summary = local;
    return VMAR_RODYN_OK;
}

const char *vmar_rodyn_status_string(vmar_rodyn_status status) {
    switch (status) {
    case VMAR_RODYN_OK: return "ok";
    case VMAR_RODYN_ERR_ARGUMENT: return "invalid argument or overlapping buffers";
    case VMAR_RODYN_ERR_DIMENSION: return "invalid dimension or size overflow";
    case VMAR_RODYN_ERR_WORKSPACE: return "insufficient workspace or output capacity";
    case VMAR_RODYN_ERR_NUMERIC: return "invalid or non-finite numeric result";
    case VMAR_RODYN_ERR_FIELD: return "field callback failed";
    case VMAR_RODYN_ERR_PROVIDER: return "vMAR provider failed";
    case VMAR_RODYN_ERR_INFEASIBLE: return "initial state outside the feasible halfspace";
    case VMAR_RODYN_ERR_LIMIT: return "substep attempt limit reached";
    default: return "unknown status";
    }
}

const char *vmar_rodyn_version(void) { return "0.3.0"; }
