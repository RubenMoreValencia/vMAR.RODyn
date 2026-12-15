#include "vmar_rodyn/resources.h"
#include <stdio.h>
int main(void) {
    const double A[]={1,1,2,1}, original[]={4,6}, reduced[]={3,4};
    const double c[]={3,2}, exchange[]={-1,2};
    vmar_rodyn_resources model={2,2,1,A,original,c,exchange};
    const vmar_rodyn_resource_options options={VMAR_RODYN_RK4,1,1,1,1e-9,1e-5,1,100000};
    double x[]={0,0},w[128];
    puts("time,x1,x2,b1,b2,objective,violation,ascent,saturated,jump_scale");
    for(int i=0;i<320;i++) {
        vmar_rodyn_resource_receipt step;
        vmar_rodyn_scheduled_receipt scheduled;
        double scale=1;
        vmar_rodyn_status status;
        if(i==160) {
            status=vmar_rodyn_resource_scheduled(&model,&options,i,1,i,reduced,x,w,128,x,&scheduled);
            if(status!=VMAR_RODYN_OK) return 1;
            model.b=reduced; step=scheduled.after; scale=scheduled.jump.scale;
        } else {
            status=vmar_rodyn_resource_step(&model,&options,i,1,x,w,128,x,&step);
            if(status!=VMAR_RODYN_OK) {
                fprintf(stderr,"%s\n",vmar_rodyn_status_string(status)); return 1;
            }
        }
        printf("%d,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%zu,%.17g\n",
            i+1,x[0],x[1],model.b[0],model.b[1],step.final.objective,
            step.final.max_violation,step.final.ascent_rate,step.final.saturated,scale);
    }
    return 0;
}
