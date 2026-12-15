#ifndef VMAR_RODYN_RESOURCES_H
#define VMAR_RODYN_RESOURCES_H
#include "rodyn.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Maximize c^T x, A x <= b, x >= 0. A is row-major m by n.
 * A >= 0; each column must contain a positive coefficient.
 * Optional directions are row-major p by n, oriented by positive gain. */
typedef struct vmar_rodyn_resources {
    size_t n, m, p;
    const double *A, *b, *c, *directions;
} vmar_rodyn_resources;
typedef struct vmar_rodyn_resource_options {
    vmar_rodyn_method method;
    double speed, gain_scale, extent_cap, feasibility_tol, saturation_tol, max_step;
    size_t max_attempts;
} vmar_rodyn_resource_options;
typedef struct vmar_rodyn_resource_observation {
    double objective, max_violation, ascent_rate;
    size_t saturated, enabled_directions;
} vmar_rodyn_resource_observation;
typedef struct vmar_rodyn_resource_receipt {
    double start_time, end_time;
    vmar_rodyn_resource_observation initial, final;
    size_t accepted_substeps, rejected_substeps, field_evaluations, saturations, releases;
    double first_saturation_time, first_release_time; /* endpoint estimates, valid if count > 0 */
    double peak_violation; /* maximum over accepted endpoints, including initial state */
} vmar_rodyn_resource_receipt;
typedef struct vmar_rodyn_resource_jump {
    double time, scale, objective_before, objective_after, displacement;
    size_t saturations, releases;
} vmar_rodyn_resource_jump;
typedef struct vmar_rodyn_scheduled_receipt {
    int has_before, has_after;
    vmar_rodyn_resource_receipt before, after;
    vmar_rodyn_resource_jump jump;
} vmar_rodyn_scheduled_receipt;
/* Sizes in doubles. All arrays are caller-owned. State and next may coincide.
 * Other arrays must be disjoint, including model arrays and workspace.
 * Errors leave outputs unchanged. Workspace may change on error. */
VMAR_RODYN_API size_t vmar_rodyn_resource_workspace(size_t n, size_t m);
VMAR_RODYN_API size_t vmar_rodyn_scheduled_workspace(size_t n, size_t m);
VMAR_RODYN_API vmar_rodyn_status vmar_rodyn_resource_observe(
    const vmar_rodyn_resources *, const vmar_rodyn_resource_options *,
    const double *state, double *workspace, size_t workspace_count,
    double *slacks, double *consumption, double *release,
    vmar_rodyn_resource_observation *);
VMAR_RODYN_API vmar_rodyn_status vmar_rodyn_resource_step(
    const vmar_rodyn_resources *, const vmar_rodyn_resource_options *,
    double time, double duration, const double *state, double *workspace,
    size_t workspace_count, double *next, vmar_rodyn_resource_receipt *);
/* Instantaneous proportional contraction if the new capacity requires it. */
VMAR_RODYN_API vmar_rodyn_status vmar_rodyn_resource_change(
    const vmar_rodyn_resources *, const vmar_rodyn_resource_options *,
    double time, const double *new_b, const double *state, double *workspace,
    size_t workspace_count, double *next, vmar_rodyn_resource_jump *);
/* One change in [time,time+duration]; caller adopts new_b after success. */
VMAR_RODYN_API vmar_rodyn_status vmar_rodyn_resource_scheduled(
    const vmar_rodyn_resources *, const vmar_rodyn_resource_options *,
    double time, double duration, double change_time, const double *new_b,
    const double *state, double *workspace, size_t workspace_count,
    double *next, vmar_rodyn_scheduled_receipt *);
#ifdef __cplusplus
}
#endif
#endif
