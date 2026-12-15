#ifndef VMAR_RODYN_H
#define VMAR_RODYN_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define VMAR_RODYN_VERSION_MAJOR 0
#define VMAR_RODYN_VERSION_MINOR 3
#define VMAR_RODYN_VERSION_PATCH 0
#define VMAR_RODYN_API_VERSION_MAJOR 0
#define VMAR_RODYN_API_VERSION_MINOR 3
#define VMAR_RODYN_ABI_MAJOR 0
#define VMAR_RODYN_ABI_REVISION 3

#if defined(_WIN32)
# if defined(VMAR_RODYN_BUILDING)
#  define VMAR_RODYN_API __declspec(dllexport)
# else
#  define VMAR_RODYN_API __declspec(dllimport)
# endif
#elif defined(__GNUC__) || defined(__clang__)
# define VMAR_RODYN_API __attribute__((visibility("default")))
#else
# define VMAR_RODYN_API
#endif

typedef enum vmar_rodyn_status {
    VMAR_RODYN_OK = 0,
    VMAR_RODYN_ERR_ARGUMENT,
    VMAR_RODYN_ERR_DIMENSION,
    VMAR_RODYN_ERR_WORKSPACE,
    VMAR_RODYN_ERR_NUMERIC,
    VMAR_RODYN_ERR_FIELD,
    VMAR_RODYN_ERR_PROVIDER,
    VMAR_RODYN_ERR_INFEASIBLE,
    VMAR_RODYN_ERR_LIMIT
} vmar_rodyn_status;

typedef enum vmar_rodyn_method {
    VMAR_RODYN_EULER = 1,
    VMAR_RODYN_RK4 = 2
} vmar_rodyn_method;

/* A zero return denotes success. Fill all derivatives. Callbacks must be
 * deterministic and must not modify input or caller-owned output buffers. */
typedef int (*vmar_rodyn_field_fn)(double time, const double *state,
    size_t dimension, double *derivative, void *context);

typedef struct vmar_rodyn_step_receipt {
    double start_time;
    double end_time;
    double step;
    vmar_rodyn_method method;
    size_t field_evaluations;
} vmar_rodyn_step_receipt;

/* Workspace is measured in doubles. Zero indicates an invalid request. */
VMAR_RODYN_API size_t vmar_rodyn_step_workspace_required(vmar_rodyn_method method, size_t dimension);

/* Propose one step using vMAR. next_state may equal state. Workspace must be
 * disjoint from both. Outputs are written only on success. */
VMAR_RODYN_API vmar_rodyn_status vmar_rodyn_step(vmar_rodyn_method method, double time,
    double step, vmar_rodyn_field_fn field, void *context, const double *state,
    size_t dimension, double *workspace, size_t workspace_doubles,
    double *next_state, vmar_rodyn_step_receipt *receipt);

/* Fixed model: J(x)=0.5*||x-target||^2, normal^T x <= bound.
 * The normal and target arrays each contain dimension doubles. */
typedef struct vmar_rodyn_halfspace {
    size_t dimension;
    const double *target;
    const double *normal;
    double bound;
} vmar_rodyn_halfspace;

typedef struct vmar_rodyn_options {
    vmar_rodyn_method method;
    double step;
    double guard_tolerance;  /* absolute tolerance in normal^T x units */
    double time_tolerance;   /* event localization time tolerance */
    size_t event_iterations;
} vmar_rodyn_options;

typedef enum vmar_rodyn_mode {
    VMAR_RODYN_FREE = 0,
    VMAR_RODYN_BOUNDARY = 1
} vmar_rodyn_mode;

typedef struct vmar_rodyn_halfspace_receipt {
    double start_time;
    double end_time;
    double objective;
    double constraint_value;  /* normal^T x - bound */
    double reaction;          /* coefficient of normal, not an economic price */
    double stationarity_norm;
    double projection_correction; /* sum of numerical projection distances */
    double event_time;        /* meaningful only when has_event is nonzero */
    size_t field_evaluations;
    int has_event;
    vmar_rodyn_mode mode;
} vmar_rodyn_halfspace_receipt;

/* The first implementation supports one fixed affine inequality, identity
 * Hessian and 0 < step <= 1. Event localization uses vMAR.Hybrid. The initial
 * state must be feasible within guard_tolerance. next_state may equal state.
 * Workspace must be disjoint from all arrays. next_state must not overlap
 * target or normal. Outputs are written only on success. */
VMAR_RODYN_API size_t vmar_rodyn_halfspace_workspace_required(size_t dimension);
VMAR_RODYN_API vmar_rodyn_status vmar_rodyn_halfspace_step(const vmar_rodyn_halfspace *model,
    const vmar_rodyn_options *options, double time, const double *state,
    double *workspace, size_t workspace_doubles, double *next_state,
    vmar_rodyn_halfspace_receipt *receipt);

typedef enum vmar_rodyn_stop {
    VMAR_RODYN_STOP_STATIONARY = 0,
    VMAR_RODYN_STOP_STEP_LIMIT = 1,
    VMAR_RODYN_STOP_ERROR = 2
} vmar_rodyn_stop;

typedef struct vmar_rodyn_run_summary {
    size_t committed_steps;
    double final_time;
    vmar_rodyn_stop stop;
} vmar_rodyn_run_summary;

/* History holds (max_steps+1)*dimension doubles and receipts holds max_steps
 * elements. All output arrays, workspace, inputs and model arrays must be
 * disjoint. On an error, summary describes the committed prefix. */
VMAR_RODYN_API vmar_rodyn_status vmar_rodyn_halfspace_run(const vmar_rodyn_halfspace *model,
    const vmar_rodyn_options *options, double start_time, const double *initial,
    size_t max_steps, double stationarity_tolerance, double *workspace,
    size_t workspace_doubles, double *history, size_t history_doubles,
    vmar_rodyn_halfspace_receipt *receipts, size_t receipt_capacity,
    vmar_rodyn_run_summary *summary);

VMAR_RODYN_API const char *vmar_rodyn_status_string(vmar_rodyn_status status);
VMAR_RODYN_API const char *vmar_rodyn_version(void);

#ifdef __cplusplus
}
#endif
#endif
