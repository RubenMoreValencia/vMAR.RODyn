#include "vmar_rodyn/rodyn.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static int checks, failures;
#define CHECK(expr) do { ++checks; if (!(expr)) { ++failures; \
    fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #expr); } } while (0)

static int decay(double t, const double *x, size_t n, double *dx, void *context) {
    (void)t; (void)context;
    for (size_t i = 0; i < n; ++i) dx[i] = -x[i];
    return 0;
}
static int fail_field(double t, const double *x, size_t n, double *dx, void *context) {
    (void)t; (void)x; (void)n; (void)dx; (void)context;
    return 1;
}
static int near(double a, double b, double tol) { return fabs(a-b) <= tol; }

int main(void) {
    double x[2] = {1.0, 2.0}, out[2] = {-7.0, -8.0}, work[20];
    vmar_rodyn_step_receipt sr;
    CHECK(vmar_rodyn_step_workspace_required(VMAR_RODYN_EULER, 2) == 2);
    CHECK(vmar_rodyn_step_workspace_required(VMAR_RODYN_RK4, 2) == 10);
    CHECK(vmar_rodyn_step_workspace_required((vmar_rodyn_method)99, 2) == 0);
    CHECK(vmar_rodyn_step(VMAR_RODYN_RK4, 0, .1, decay, NULL, x, 2, work, 10, out, &sr) == VMAR_RODYN_OK);
    CHECK(near(out[0], exp(-.1), 1e-7) && near(out[1], 2*exp(-.1), 2e-7));
    CHECK(sr.field_evaluations == 4 && near(sr.end_time, .1, 1e-15));
    out[0] = -7; out[1] = -8;
    CHECK(vmar_rodyn_step(VMAR_RODYN_RK4, 0, .1, fail_field, NULL, x, 2, work, 10, out, &sr) == VMAR_RODYN_ERR_FIELD);
    CHECK(out[0] == -7 && out[1] == -8);
    CHECK(vmar_rodyn_step(VMAR_RODYN_RK4, 0, .1, decay, NULL, x, 2, work, 9, out, &sr) == VMAR_RODYN_ERR_WORKSPACE);
    CHECK(vmar_rodyn_step(VMAR_RODYN_EULER, 0, .1, decay, NULL, x, 2, x, 2, out, &sr) == VMAR_RODYN_ERR_ARGUMENT);
    CHECK(vmar_rodyn_step(VMAR_RODYN_EULER, 0, .1, decay, NULL, x, 2, work, 2, x, &sr) == VMAR_RODYN_OK);
    CHECK(near(x[0], .9, 1e-15) && sr.field_evaluations == 1);

    const double target[2] = {4,4}, normal[2] = {1,1};
    const double initial[2] = {0,2}, invalid[2] = {3,3};
    const vmar_rodyn_halfspace model = {2, target, normal, 4};
    vmar_rodyn_options options = {VMAR_RODYN_RK4, .5, 1e-12, 1e-12, 80};
    vmar_rodyn_halfspace_receipt hr;
    CHECK(vmar_rodyn_halfspace_workspace_required(2) == 20);
    CHECK(vmar_rodyn_halfspace_step(&model, &options, 0, initial, work, 20, out, &hr) == VMAR_RODYN_OK);
    CHECK(hr.has_event && hr.mode == VMAR_RODYN_BOUNDARY);
    CHECK(near(hr.event_time, log(1.5), 2e-4));
    CHECK(near(out[0] + out[1], 4, 1e-12) && near(hr.reaction, 2, 1e-12));
    CHECK(near(hr.objective, .5*((out[0]-4)*(out[0]-4)+(out[1]-4)*(out[1]-4)), 1e-12));
    CHECK(hr.field_evaluations > 4 && hr.stationarity_norm > 0);
    out[0] = -7; out[1] = -8;
    CHECK(vmar_rodyn_halfspace_step(&model, &options, 0, invalid, work, 20, out, &hr) == VMAR_RODYN_ERR_INFEASIBLE);
    CHECK(out[0] == -7 && out[1] == -8);
    options.step = 1.01;
    CHECK(vmar_rodyn_halfspace_step(&model, &options, 0, initial, work, 20, out, &hr) == VMAR_RODYN_ERR_ARGUMENT);
    options.step = .05;
    double history[482]; vmar_rodyn_halfspace_receipt receipts[240]; vmar_rodyn_run_summary summary;
    CHECK(vmar_rodyn_halfspace_run(&model, &options, 0, initial, 240, 1e-4, work, 20,
        history, 482, receipts, 240, &summary) == VMAR_RODYN_OK);
    CHECK(summary.stop == VMAR_RODYN_STOP_STATIONARY && summary.committed_steps < 240);
    CHECK(near(history[2*summary.committed_steps], 2, 1e-4));
    CHECK(near(history[2*summary.committed_steps+1], 2, 1e-4));
    CHECK(vmar_rodyn_halfspace_run(&model, &options, 0, initial, 240, 0, work, 20,
        history, 481, receipts, 240, &summary) == VMAR_RODYN_ERR_WORKSPACE);
    const double inner_target[2] = {1,1};
    const vmar_rodyn_halfspace inner = {2, inner_target, normal, 4};
    CHECK(vmar_rodyn_halfspace_step(&inner, &options, 0, initial, work, 20, out, &hr) == VMAR_RODYN_OK);
    CHECK(!hr.has_event && hr.mode == VMAR_RODYN_FREE && hr.reaction == 0);
    const double boundary[2] = {1, 3}, zero_normal[2] = {0, 0};
    CHECK(vmar_rodyn_halfspace_step(&model, &options, 0, boundary, work, 20, out, &hr) == VMAR_RODYN_OK);
    CHECK(!hr.has_event && hr.mode == VMAR_RODYN_BOUNDARY && near(out[0]+out[1], 4, 1e-12));
    const vmar_rodyn_halfspace degenerate = {2, target, zero_normal, 4};
    out[0] = -7; out[1] = -8;
    CHECK(vmar_rodyn_halfspace_step(&degenerate, &options, 0, initial, work, 20, out, &hr) == VMAR_RODYN_ERR_NUMERIC);
    CHECK(out[0] == -7 && out[1] == -8);
    options.step = .5;
    options.event_iterations = 1;
    CHECK(vmar_rodyn_halfspace_step(&model, &options, 0, initial, work, 20, out, &hr) == VMAR_RODYN_ERR_PROVIDER);
    CHECK(out[0] == -7 && out[1] == -8);
    options.event_iterations = 80;
    options.step = .05;
    CHECK(vmar_rodyn_halfspace_run(&model, &options, 0, initial, 1, 0, work, 20,
        history, 482, receipts, 240, &summary) == VMAR_RODYN_OK);
    CHECK(summary.stop == VMAR_RODYN_STOP_STEP_LIMIT && summary.committed_steps == 1);
    CHECK(strcmp(vmar_rodyn_version(), "0.3.0") == 0);
    printf("RODyn contract: %d/%d PASS\n", checks-failures, checks);
    return failures ? 1 : 0;
}
