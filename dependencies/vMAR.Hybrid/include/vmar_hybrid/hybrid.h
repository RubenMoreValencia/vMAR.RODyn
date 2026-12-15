#ifndef VMAR_HYBRID_H
#define VMAR_HYBRID_H

#include <stddef.h>
#include <stdint.h>
#include <vmar/vmar.h>

#ifdef __cplusplus
extern "C" {
#endif

#define VMAR_HYBRID_API_VERSION_MAJOR 0
#define VMAR_HYBRID_API_VERSION_MINOR 1
#define VMAR_HYBRID_API_VERSION_PATCH 0
#define VMAR_HYBRID_NO_EVENT SIZE_MAX

typedef enum vmar_hybrid_status {
    VMAR_HYBRID_OK = 0,
    VMAR_HYBRID_ERR_ARGUMENT = 1,
    VMAR_HYBRID_ERR_DIMENSION = 2,
    VMAR_HYBRID_ERR_WORKSPACE = 3,
    VMAR_HYBRID_ERR_NUMERIC = 4,
    VMAR_HYBRID_ERR_FIELD = 5,
    VMAR_HYBRID_ERR_GUARD = 6,
    VMAR_HYBRID_ERR_RESET = 7,
    VMAR_HYBRID_ERR_LOCALIZATION = 8,
    VMAR_HYBRID_ERR_INTEGRATOR = 9
} vmar_hybrid_status;

typedef enum vmar_hybrid_direction {
    VMAR_HYBRID_RISING = 1,
    VMAR_HYBRID_FALLING = -1,
    VMAR_HYBRID_EITHER = 0
} vmar_hybrid_direction;

typedef vmar_status (*vmar_hybrid_field_fn)(
    double time, const double *state, size_t dimension, double *derivative, void *context);
typedef vmar_hybrid_status (*vmar_hybrid_guard_fn)(
    double time, const double *state, size_t dimension, double *guard_value, void *context);
typedef vmar_hybrid_status (*vmar_hybrid_reset_fn)(
    double event_time, const double *pre_state, size_t dimension,
    double *post_state, void *context);

typedef struct vmar_hybrid_mode {
    vmar_hybrid_field_fn field;
    void *context;
} vmar_hybrid_mode;

typedef struct vmar_hybrid_event {
    size_t source_mode;
    size_t target_mode;
    int priority; /* Lower value wins a tie in localized event time. */
    vmar_hybrid_direction direction;
    vmar_hybrid_guard_fn guard;
    void *guard_context;
    vmar_hybrid_reset_fn reset;
    void *reset_context;
} vmar_hybrid_event;

typedef struct vmar_hybrid_model {
    size_t state_dimension;
    size_t mode_count;
    const vmar_hybrid_mode *modes;
    size_t event_count;
    const vmar_hybrid_event *events;
} vmar_hybrid_model;

typedef struct vmar_hybrid_result {
    double advanced_time;
    size_t active_mode;
    size_t event_index; /* VMAR_HYBRID_NO_EVENT when no transition occurred. */
} vmar_hybrid_result;

/* Caller workspace: 8 * state_dimension doubles; all buffers must be disjoint
 * from input and output arrays. Returns 0 on invalid/overflowing dimensions. */
size_t vmar_hybrid_workspace_required(size_t state_dimension);
const char *vmar_hybrid_status_string(vmar_hybrid_status status);
vmar_hybrid_status vmar_hybrid_error_map(vmar_status status);

/* Propose one explicit segment using vMAR. On a detected event, bisect the
 * crossing bracket, apply exactly one reset and return at that event time.
 * Otherwise return the proposed endpoint. Outputs are written only on success.
 * Callback functions must be deterministic and must not mutate their inputs.
 * guard_tolerance is in guard-function units; time_tolerance is in time units.
 * max_iterations must be positive. A single crossing per guard per proposed
 * step is assumed; multiple crossings inside a step may be missed. */
vmar_hybrid_status vmar_hybrid_advance(
    vmar_integrator integrator, double time, double step,
    const vmar_hybrid_model *model, size_t active_mode,
    const double *state, size_t state_capacity,
    double guard_tolerance, double time_tolerance, size_t max_iterations,
    double *workspace, size_t workspace_doubles,
    double *next_state, size_t next_state_capacity,
    vmar_hybrid_result *result);

#ifdef __cplusplus
}
#endif
#endif
