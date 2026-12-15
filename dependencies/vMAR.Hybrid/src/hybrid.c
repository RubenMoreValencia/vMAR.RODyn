#include "vmar_hybrid/hybrid.h"

#include <math.h>
#include <stdint.h>
#include <string.h>

typedef struct field_bridge {
    const vmar_hybrid_mode *mode;
} field_bridge;

static vmar_status field_adapter(double time, const double *state, size_t dimension,
                                 double *derivative, void *context) {
    field_bridge *bridge = (field_bridge *)context;
    return bridge->mode->field(time, state, dimension, derivative, bridge->mode->context);
}

size_t vmar_hybrid_workspace_required(size_t n) {
    if (n == 0 || n > SIZE_MAX / (8U * sizeof(double))) return 0;
    return 8U * n;
}

vmar_hybrid_status vmar_hybrid_error_map(vmar_status status) {
    switch (status) {
    case VMAR_OK: return VMAR_HYBRID_OK;
    case VMAR_ERR_ARGUMENT: return VMAR_HYBRID_ERR_ARGUMENT;
    case VMAR_ERR_DIMENSION: return VMAR_HYBRID_ERR_DIMENSION;
    case VMAR_ERR_WORKSPACE: return VMAR_HYBRID_ERR_WORKSPACE;
    case VMAR_ERR_NUMERIC: return VMAR_HYBRID_ERR_NUMERIC;
    case VMAR_ERR_FIELD: return VMAR_HYBRID_ERR_FIELD;
    default: return VMAR_HYBRID_ERR_INTEGRATOR;
    }
}

const char *vmar_hybrid_status_string(vmar_hybrid_status status) {
    switch (status) {
    case VMAR_HYBRID_OK: return "success";
    case VMAR_HYBRID_ERR_ARGUMENT: return "invalid argument";
    case VMAR_HYBRID_ERR_DIMENSION: return "invalid dimension or mode";
    case VMAR_HYBRID_ERR_WORKSPACE: return "insufficient workspace";
    case VMAR_HYBRID_ERR_NUMERIC: return "non-finite or invalid numeric value";
    case VMAR_HYBRID_ERR_FIELD: return "mode field callback failed";
    case VMAR_HYBRID_ERR_GUARD: return "guard callback failed";
    case VMAR_HYBRID_ERR_RESET: return "reset callback failed";
    case VMAR_HYBRID_ERR_LOCALIZATION: return "event localization did not converge";
    case VMAR_HYBRID_ERR_INTEGRATOR: return "vMAR integrator failed";
    default: return "unknown vMAR.Hybrid status";
    }
}

static vmar_hybrid_status integrate(vmar_integrator method, double t, double h,
    const vmar_hybrid_mode *mode, size_t n, const double *state,
    double *vwork, size_t vwork_n, double *out) {
    field_bridge bridge = { mode };
    return vmar_hybrid_error_map(vmar_step(method, t, h, field_adapter, &bridge,
        state, n, vwork, vwork_n, out));
}

static int crosses(vmar_hybrid_direction direction, double g0, double g1, double tol) {
    if (direction == VMAR_HYBRID_RISING) return g0 < -tol && g1 >= -tol;
    if (direction == VMAR_HYBRID_FALLING) return g0 > tol && g1 <= tol;
    if (g0 < -tol) return g1 >= -tol;
    if (g0 > tol) return g1 <= tol;
    return 0;
}

static int same_side(double g0, double gm) {
    return (g0 < 0.0 && gm < 0.0) || (g0 > 0.0 && gm > 0.0);
}

static vmar_hybrid_status guard_value(const vmar_hybrid_event *event, double t,
    const double *state, size_t n, double *value) {
    vmar_hybrid_status s = event->guard(t, state, n, value, event->guard_context);
    if (s != VMAR_HYBRID_OK) return VMAR_HYBRID_ERR_GUARD;
    if (!isfinite(*value)) return VMAR_HYBRID_ERR_NUMERIC;
    return VMAR_HYBRID_OK;
}

vmar_hybrid_status vmar_hybrid_advance(
    vmar_integrator method, double time, double step, const vmar_hybrid_model *model,
    size_t active_mode, const double *state, size_t state_capacity,
    double guard_tol, double time_tol, size_t max_iter, double *workspace, size_t workspace_n,
    double *next_state, size_t next_capacity, vmar_hybrid_result *result) {
    size_t n, required, i, best_index = VMAR_HYBRID_NO_EVENT;
    double best_h = step;
    double *vwork, *trial, *mid, *reset;
    vmar_hybrid_status hs;
    if (!model || !model->modes || !state || !workspace || !next_state || !result ||
        !isfinite(time) || !isfinite(step) || step <= 0.0 || !isfinite(time + step) ||
        !isfinite(guard_tol) || guard_tol < 0.0 || !isfinite(time_tol) || time_tol <= 0.0 ||
        max_iter == 0 || method < VMAR_EULER || method > VMAR_RK4) return VMAR_HYBRID_ERR_ARGUMENT;
    n = model->state_dimension;
    required = vmar_hybrid_workspace_required(n);
    if (!required || model->mode_count == 0 || active_mode >= model->mode_count ||
        state_capacity < n || next_capacity < n) return VMAR_HYBRID_ERR_DIMENSION;
    if (!model->modes[active_mode].field || (model->event_count && !model->events))
        return VMAR_HYBRID_ERR_ARGUMENT;
    if (workspace_n < required) return VMAR_HYBRID_ERR_WORKSPACE;
    for (i = 0; i < n; ++i) if (!isfinite(state[i])) return VMAR_HYBRID_ERR_NUMERIC;
    vwork = workspace;
    trial = vwork + 5U * n;
    mid = trial + n;
    reset = mid + n;
    hs = integrate(method, time, step, &model->modes[active_mode], n, state, vwork, 5U*n, trial);
    if (hs != VMAR_HYBRID_OK) return hs;

    for (i = 0; i < model->event_count; ++i) {
        const vmar_hybrid_event *ev = &model->events[i];
        double g0, g1, lo = 0.0, hi = step, root;
        size_t iter;
        if (ev->source_mode != active_mode) continue;
        if (ev->target_mode >= model->mode_count || ev->direction < VMAR_HYBRID_FALLING ||
            ev->direction > VMAR_HYBRID_RISING || !ev->guard || !ev->reset)
            return VMAR_HYBRID_ERR_ARGUMENT;
        hs = guard_value(ev, time, state, n, &g0); if (hs != VMAR_HYBRID_OK) return hs;
        hs = guard_value(ev, time + step, trial, n, &g1); if (hs != VMAR_HYBRID_OK) return hs;
        if (!crosses(ev->direction, g0, g1, guard_tol)) continue;
        for (iter = 0; iter < max_iter && hi - lo > time_tol; ++iter) {
            double m = lo + 0.5 * (hi - lo), gm;
            hs = integrate(method, time, m, &model->modes[active_mode], n, state, vwork, 5U*n, mid);
            if (hs != VMAR_HYBRID_OK) return hs;
            hs = guard_value(ev, time + m, mid, n, &gm); if (hs != VMAR_HYBRID_OK) return hs;
            if (fabs(gm) <= guard_tol) { lo = m; hi = m; break; }
            if (same_side(g0, gm)) lo = m; else hi = m;
        }
        if (hi - lo > time_tol && iter == max_iter) return VMAR_HYBRID_ERR_LOCALIZATION;
        root = lo + 0.5 * (hi - lo);
        if (best_index == VMAR_HYBRID_NO_EVENT || root < best_h - time_tol ||
            (fabs(root - best_h) <= time_tol && ev->priority < model->events[best_index].priority)) {
            best_index = i; best_h = root;
        }
    }

    if (best_index == VMAR_HYBRID_NO_EVENT) {
        memcpy(next_state, trial, n * sizeof(double));
        result->advanced_time = time + step; result->active_mode = active_mode;
        result->event_index = VMAR_HYBRID_NO_EVENT;
        return VMAR_HYBRID_OK;
    }
    hs = integrate(method, time, best_h, &model->modes[active_mode], n, state, vwork, 5U*n, mid);
    if (hs != VMAR_HYBRID_OK) return hs;
    {
        const vmar_hybrid_event *ev = &model->events[best_index];
        hs = ev->reset(time + best_h, mid, n, reset, ev->reset_context);
        if (hs != VMAR_HYBRID_OK) return VMAR_HYBRID_ERR_RESET;
        for (i = 0; i < n; ++i) if (!isfinite(reset[i])) return VMAR_HYBRID_ERR_NUMERIC;
        memcpy(next_state, reset, n * sizeof(double));
        result->advanced_time = time + best_h; result->active_mode = ev->target_mode;
        result->event_index = best_index;
    }
    return VMAR_HYBRID_OK;
}
