#ifndef VMAR_RODYN_FAMILIES_H
#define VMAR_RODYN_FAMILIES_H
#include "resources.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Smooth autonomous objective. Callbacks return zero on success.
 * State is [x,v], with v=0 required for first-order flow.
 * Optional finite box is a domain check. Crossing it rejects the step. */
typedef int (*rodyn_value_fn)(size_t n,const double *x,double *value,void *ctx);
typedef int (*rodyn_gradient_fn)(size_t n,const double *x,double *gradient,void *ctx);
typedef int (*rodyn_hvp_fn)(size_t n,const double *x,const double *direction,double *out,void *ctx);
typedef struct rodyn_smooth {
    size_t n;
    rodyn_value_fn value;
    rodyn_gradient_fn gradient;
    rodyn_hvp_fn hvp;
    void *context;
    const double *lower,*upper,*probe;
} rodyn_smooth;
typedef struct rodyn_smooth_options {
    vmar_rodyn_method method;
    int inertial;
    double damping, energy_tolerance;
} rodyn_smooth_options;
typedef struct rodyn_smooth_receipt {
    double value, energy, gradient_norm, probe_curvature, energy_change;
    int has_curvature;
    size_t evaluations;
} rodyn_smooth_receipt;
VMAR_RODYN_API size_t rodyn_smooth_workspace(size_t n);
VMAR_RODYN_API vmar_rodyn_status rodyn_smooth_step(const rodyn_smooth *,
    const rodyn_smooth_options *,double time,double step,const double *state,
    double *workspace,size_t count,double *next,rodyn_smooth_receipt *receipt);

/* Directed closed inventory network. Capacity and rate are constant per step.
 * Block an arc by setting capacity to zero at a step boundary. */
typedef struct rodyn_arc { size_t from,to; double capacity,rate; } rodyn_arc;
typedef struct rodyn_network { size_t nodes,arcs; const rodyn_arc *edges; } rodyn_network;
typedef struct rodyn_network_receipt {
    double total_before,total_after,balance_error,flow_rate;
    size_t blocked;
} rodyn_network_receipt;
VMAR_RODYN_API size_t rodyn_network_workspace(size_t nodes);
VMAR_RODYN_API vmar_rodyn_status rodyn_network_step(const rodyn_network *,
    vmar_rodyn_method,double time,double step,const double *inventory,
    double *workspace,size_t count,double *next,rodyn_network_receipt *);

/* Binary operating modes. Reward is a rate, cost is paid once per switch.
 * Candidate order is the caller's policy. At most one switch per observation. */
typedef struct rodyn_modes {
    size_t modes,projects;
    const unsigned char *binary; /* row-major modes x projects */
    const double *reward,*cost; /* cost is row-major modes x modes */
} rodyn_modes;
typedef struct rodyn_mode_receipt {
    size_t previous,active;
    double last_switch,transition_cost,guard_margin;
    int switched;
} rodyn_mode_receipt;
VMAR_RODYN_API vmar_rodyn_status rodyn_mode_decide(const rodyn_modes *,
    size_t current,double last_switch,double time,double lookahead,
    double min_dwell,double hysteresis,rodyn_mode_receipt *);

/* Finite-horizon policy rollout. Callbacks fill next state and stage cost.
 * History capacity is (horizon+1)*n; actions and costs hold horizon entries.
 * On callback error, completed stages remain available in the summary. */
typedef int (*rodyn_policy_fn)(size_t stage,size_t n,const double *state,size_t *action,void *ctx);
typedef int (*rodyn_transition_fn)(size_t stage,size_t n,const double *state,size_t action,
                                    double *next,double *cost,void *ctx);
typedef int (*rodyn_terminal_fn)(size_t n,const double *state,double *cost,void *ctx);
typedef struct rodyn_rollout {
    size_t n,horizon;
    rodyn_policy_fn policy;
    rodyn_transition_fn transition;
    rodyn_terminal_fn terminal;
    void *context;
} rodyn_rollout;
typedef struct rodyn_rollout_receipt {
    size_t completed;
    double stage_cost,terminal_cost,total_cost;
    int terminal_valid;
} rodyn_rollout_receipt;
VMAR_RODYN_API vmar_rodyn_status rodyn_rollout_run(const rodyn_rollout *,
    const double *initial,double *workspace,size_t workspace_count,
    double *history,size_t history_count,size_t *actions,double *costs,
    size_t stage_capacity,rodyn_rollout_receipt *);

/* Explicit finite scenarios. recovery_time=-1 means unrecovered. */
typedef struct rodyn_risk_receipt {
    double expected_loss,variance,worst_loss,shortfall_probability,
           recovery_probability,conditional_recovery_time;
} rodyn_risk_receipt;
VMAR_RODYN_API vmar_rodyn_status rodyn_scenario_measure(size_t count,
    const double *probability,const double *loss,const double *recovery_time,
    double threshold,double probability_tolerance,rodyn_risk_receipt *);
#ifdef __cplusplus
}
#endif
#endif
