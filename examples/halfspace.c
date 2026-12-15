#include "vmar_rodyn/rodyn.h"
#include <stdio.h>
#include <stdlib.h>

#define MAX_STEPS 10000U
static double history[(MAX_STEPS + 1U) * 2U];
static vmar_rodyn_halfspace_receipt receipts[MAX_STEPS];

int main(int argc, char **argv) {
    double step = argc > 1 ? strtod(argv[1], NULL) : 0.05;
    size_t steps = argc > 2 ? (size_t)strtoul(argv[2], NULL, 10) : 240U;
    if (steps == 0 || steps > MAX_STEPS) return 2;
    const double target[] = {4.0, 4.0}, normal[] = {1.0, 1.0};
    const double initial[] = {0.0, 2.0};
    const vmar_rodyn_halfspace model = {2, target, normal, 4.0};
    const vmar_rodyn_options options = {VMAR_RODYN_RK4, step, 1e-12, 1e-12, 80};
    double workspace[20];
    vmar_rodyn_run_summary summary;
    vmar_rodyn_status status = vmar_rodyn_halfspace_run(&model, &options, 0.0,
        initial, steps, 1e-10, workspace, 20, history, (MAX_STEPS + 1U) * 2U,
        receipts, MAX_STEPS, &summary);
    if (status != VMAR_RODYN_OK) {
        fprintf(stderr, "RODyn: %s\n", vmar_rodyn_status_string(status));
        return 1;
    }
    puts("time,x1,x2,objective,guard,reaction,residual,event,event_time,field_evaluations");
    for (size_t i = 0; i < summary.committed_steps; ++i) {
        const vmar_rodyn_halfspace_receipt *r = &receipts[i];
        printf("%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%d,%.17g,%zu\n",
            r->end_time, history[2U*(i+1U)], history[2U*(i+1U)+1U], r->objective,
            r->constraint_value, r->reaction, r->stationarity_norm, r->has_event,
            r->event_time, r->field_evaluations);
    }
    fprintf(stderr, "RODyn %s, steps=%zu, stop=%s, time=%.17g\n", vmar_rodyn_version(),
        summary.committed_steps, summary.stop == VMAR_RODYN_STOP_STATIONARY ? "stationary" : "step_limit",
        summary.final_time);
    return 0;
}
