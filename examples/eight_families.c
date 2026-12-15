#include "vmar_rodyn/families.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
static int decay(double t,const double *x,size_t n,double *dx,void *ctx) {
    (void)t;(void)ctx; for(size_t i=0;i<n;i++) dx[i]=-x[i]; return 0;
}
static int quadratic(size_t n,const double *x,double *v,void *ctx) {
    (void)n;(void)ctx; *v=0.5*(x[0]-2)*(x[0]-2); return 0;
}
static int qgrad(size_t n,const double *x,double *g,void *ctx) {
    (void)n;(void)ctx; g[0]=x[0]-2; return 0;
}
static int qhvp(size_t n,const double *x,const double *d,double *v,void *ctx) {
    (void)n;(void)x;(void)ctx; v[0]=d[0]; return 0;
}
static int quartic(size_t n,const double *x,double *v,void *ctx) {
    (void)n;(void)ctx; double z=x[0]*x[0]-1; *v=z*z/4; return 0;
}
static int ng(size_t n,const double *x,double *g,void *ctx) {
    (void)n;(void)ctx; g[0]=x[0]*(x[0]*x[0]-1); return 0;
}
static int nh(size_t n,const double *x,const double *d,double *v,void *ctx) {
    (void)n;(void)ctx; v[0]=(3*x[0]*x[0]-1)*d[0]; return 0;
}
static int policy(size_t t,size_t n,const double *x,size_t *a,void *ctx) {
    (void)t;(void)n;(void)x;(void)ctx; *a=1; return 0;
}
static int transition(size_t t,size_t n,const double *x,size_t a,double *y,double *c,void *ctx) {
    (void)t;(void)n;(void)ctx; y[0]=x[0]+(double)a-2; *c=2*(double)a+y[0]; return 0;
}
static int terminal(size_t n,const double *x,double *c,void *ctx) {
    (void)n;(void)ctx; *c=x[0]; return 0;
}
#define OK(e) do { if((e)!=VMAR_RODYN_OK) { fprintf(stderr,"failure at %d: %s\n",__LINE__,#e); return 1; } } while(0)
int main(void) {
    double work[128],x[2]={1,0},next[2],probe[]={1},lo[]={-3},hi[]={3};
    vmar_rodyn_step_receipt sr;
    OK(vmar_rodyn_step(VMAR_RODYN_RK4,0,0.1,decay,NULL,x,1,work,128,next,&sr));
    puts("family,metric1,metric2,metric3");
    printf("F1,%.17g,%zu,0\n",next[0],sr.field_evaluations);
    const double A[]={1,1,2,1},b[]={4,6},c[]={3,2},d[]={-1,2},zero[]={0,0};
    vmar_rodyn_resources r={2,2,1,A,b,c,d};
    vmar_rodyn_resource_options ro={VMAR_RODYN_RK4,1,1,1,1e-9,1e-5,1,100000};
    vmar_rodyn_resource_receipt rr;
    OK(vmar_rodyn_resource_step(&r,&ro,0,300,zero,work,128,next,&rr));
    printf("F2,%.17g,%.17g,%.17g\n",next[0],next[1],rr.final.objective);
    rodyn_rollout roll={1,3,policy,transition,terminal,NULL};
    double initial[]={3},hist[4],cost[3]; size_t actions[3]; rodyn_rollout_receipt tr;
    OK(rodyn_rollout_run(&roll,initial,work,128,hist,4,actions,cost,3,&tr));
    printf("F3,%.17g,%.17g,%zu\n",hist[3],tr.total_cost,tr.completed);
    rodyn_arc edge={0,1,100,0.2}; rodyn_network net={2,1,&edge};
    double inv[2]={10,0}; rodyn_network_receipt nr;
    for(int i=0;i<10;i++) {
        OK(rodyn_network_step(&net,VMAR_RODYN_RK4,i*0.1,0.1,inv,work,128,next,&nr));
        memcpy(inv,next,sizeof inv);
    }
    printf("F4,%.17g,%.17g,%.17g\n",inv[0],inv[1],nr.balance_error);
    const unsigned char binary[]={0,1}; const double rewards[]={1,3},costs[]={0,1,1,0};
    rodyn_modes modes={2,1,binary,rewards,costs}; rodyn_mode_receipt mr;
    OK(rodyn_mode_decide(&modes,0,0,3,2,2,0.5,&mr));
    printf("F5,%zu,%.17g,%.17g\n",mr.active,mr.transition_cost,mr.guard_margin);
    rodyn_smooth sm={1,quadratic,qgrad,qhvp,NULL,lo,hi,probe};
    rodyn_smooth_options so={VMAR_RODYN_RK4,0,1,1e-12};
    rodyn_smooth_receipt smh;
    x[0]=0;x[1]=0;
    OK(rodyn_smooth_step(&sm,&so,0,0.1,x,work,128,next,&smh));
    printf("F6,%.17g,%.17g,%.17g\n",next[0],smh.value,smh.probe_curvature);
    sm.value=quartic; sm.gradient=ng; sm.hvp=nh;
    x[0]=0;x[1]=0;
    OK(rodyn_smooth_step(&sm,&so,0,0.1,x,work,128,next,&smh));
    printf("F7,%.17g,%.17g,%.17g\n",next[0],smh.value,smh.probe_curvature);
    const double prob[]={0.25,0.75},loss[]={2,6},recovery[]={2,-1};
    rodyn_risk_receipt risk;
    OK(rodyn_scenario_measure(2,prob,loss,recovery,4,1e-12,&risk));
    printf("F8,%.17g,%.17g,%.17g\n",risk.expected_loss,risk.variance,risk.shortfall_probability);
    return 0;
}
