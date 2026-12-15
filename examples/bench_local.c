#include "vmar_rodyn/families.h"
#include <stdio.h>
#include <time.h>
static int value(size_t n,const double *x,double *v,void *ctx) {
    (void)n;(void)ctx; *v=0.5*x[0]*x[0]; return 0;
}
static int gradient(size_t n,const double *x,double *g,void *ctx) {
    (void)n;(void)ctx; g[0]=x[0]; return 0;
}
int main(void) {
    rodyn_smooth m={1,value,gradient,NULL,NULL,NULL,NULL,NULL};
    rodyn_smooth_options o={VMAR_RODYN_RK4,0,1,1e-12};
    double x[]={1,0},y[2],w[14];
    rodyn_smooth_receipt r;
    const size_t count=100000;
    clock_t start=clock();
    for(size_t i=0;i<count;i++)
        if(rodyn_smooth_step(&m,&o,0,0.01,x,w,14,y,&r)!=VMAR_RODYN_OK) return 1;
    clock_t end=clock();
    if(start==(clock_t)-1 || end==(clock_t)-1 || end<start) return 1;
    printf("smooth n=1 RK4 calls=%zu workspace_doubles=%zu cpu_seconds=%.6g cpu_us_per_call=%.6g\n",
        count,rodyn_smooth_workspace(1),(double)(end-start)/CLOCKS_PER_SEC,
        1e6*(double)(end-start)/CLOCKS_PER_SEC/(double)count);
    return 0;
}
