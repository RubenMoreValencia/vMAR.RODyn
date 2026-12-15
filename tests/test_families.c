#include "vmar_rodyn/families.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
static int checks,failed;
#define CHECK(e) do { ++checks; if(!(e)) {++failed;fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e);} } while(0)
static int val(size_t n,const double *x,double *v,void *c) {
    (void)n;(void)c; *v=x[0]*x[0]/2; return 0;
}
static int grad(size_t n,const double *x,double *g,void *c) {
    (void)n;(void)c; g[0]=x[0]; return 0;
}
static int fail(size_t n,const double *x,double *g,void *c) {
    (void)n;(void)x;(void)g;(void)c; return 1;
}
static int quartic(size_t n,const double *x,double *v,void *c) {
    (void)n;(void)c; double d=x[0]*x[0]-1; *v=d*d/4; return 0;
}
static int quartic_grad(size_t n,const double *x,double *g,void *c) {
    (void)n;(void)c; g[0]=x[0]*(x[0]*x[0]-1); return 0;
}
static int quartic_hvp(size_t n,const double *x,const double *d,double *g,void *c) {
    (void)n;(void)c; g[0]=(3*x[0]*x[0]-1)*d[0]; return 0;
}
static int pol(size_t t,size_t n,const double *x,size_t *a,void *c) {
    (void)n;(void)x;(void)c; *a=1; return t==2 ? 1 : 0;
}
static int trans(size_t t,size_t n,const double *x,size_t a,double *y,double *cost,void *c) {
    (void)t;(void)n;(void)c; y[0]=x[0]+(double)a; *cost=1; return 0;
}
static int term(size_t n,const double *x,double *cost,void *c) {
    (void)n;(void)c; *cost=x[0]; return 0;
}
int main(void) {
    double w[64],x[]={1,0},y[]={-8,-9},lo[]={-2},hi[]={2};
    rodyn_smooth m={1,val,grad,NULL,NULL,lo,hi,NULL};
    rodyn_smooth_options o={VMAR_RODYN_RK4,1,0.5,1e-10};
    rodyn_smooth_receipt r;
    CHECK(rodyn_smooth_step(&m,&o,0,0.1,x,w,64,y,&r)==VMAR_RODYN_OK);
    CHECK(r.energy_change<0 && r.gradient_norm<1);
    m.gradient=fail; y[0]=-8;y[1]=-9;
    CHECK(rodyn_smooth_step(&m,&o,0,0.1,x,w,64,y,&r)!=VMAR_RODYN_OK);
    CHECK(y[0]==-8 && y[1]==-9);
    m.gradient=grad; x[0]=3;
    CHECK(rodyn_smooth_step(&m,&o,0,0.1,x,w,64,y,&r)==VMAR_RODYN_ERR_INFEASIBLE);
    x[0]=1; o.inertial=0; x[1]=1;
    CHECK(rodyn_smooth_step(&m,&o,0,0.1,x,w,64,y,&r)==VMAR_RODYN_ERR_INFEASIBLE);
    x[1]=0;
    const double probe[]={1};
    m.value=quartic; m.gradient=quartic_grad; m.hvp=quartic_hvp; m.probe=probe;
    x[0]=0;
    CHECK(rodyn_smooth_step(&m,&o,0,0.1,x,w,64,y,&r)==VMAR_RODYN_OK);
    CHECK(r.gradient_norm==0 && r.has_curvature && r.probe_curvature<0);
    for(int sign=-1;sign<=1;sign+=2) {
        x[0]=sign*0.5; x[1]=0; double energy=1;
        for(int t=0;t<160;t++) {
            CHECK(rodyn_smooth_step(&m,&o,t*0.1,0.1,x,w,64,y,&r)==VMAR_RODYN_OK);
            CHECK(r.energy<=energy+1e-10);
            energy=r.energy; x[0]=y[0]; x[1]=y[1];
        }
        CHECK(fabs(x[0]-sign)<0.01);
    }
    o.inertial=1; x[0]=0.5; x[1]=0;
    double last_energy=1;
    for(int t=0;t<60;t++) {
        CHECK(rodyn_smooth_step(&m,&o,t*0.1,0.1,x,w,64,y,&r)==VMAR_RODYN_OK);
        CHECK(r.energy<=last_energy+1e-10);
        last_energy=r.energy; x[0]=y[0]; x[1]=y[1];
    }
    x[0]=1; x[1]=0;
    rodyn_arc edge={0,1,2,1}; rodyn_network net={2,1,&edge}; rodyn_network_receipt nr;
    CHECK(rodyn_network_step(&net,VMAR_RODYN_RK4,0,1,x,w,64,y,&nr)==VMAR_RODYN_ERR_ARGUMENT);
    edge.capacity=0;
    CHECK(rodyn_network_step(&net,VMAR_RODYN_RK4,0,0.1,x,w,64,y,&nr)==VMAR_RODYN_OK);
    CHECK(y[0]==1 && y[1]==0 && nr.blocked==1 && nr.balance_error==0);
    edge.to=2;
    CHECK(rodyn_network_step(&net,VMAR_RODYN_RK4,0,0.1,x,w,64,y,&nr)==VMAR_RODYN_ERR_ARGUMENT);
    const unsigned char binary[]={0,1}; const double reward[]={1,3},cost[]={0,1,1,0};
    rodyn_modes modes={2,1,binary,reward,cost}; rodyn_mode_receipt mr;
    CHECK(rodyn_mode_decide(&modes,0,0,1,2,2,0.5,&mr)==VMAR_RODYN_OK && !mr.switched);
    CHECK(rodyn_mode_decide(&modes,0,0,3,2,2,0.5,&mr)==VMAR_RODYN_OK && mr.active==1);
    CHECK(rodyn_mode_decide(&modes,1,3,4,2,2,0.5,&mr)==VMAR_RODYN_OK && !mr.switched);
    const unsigned char invalid[]={0,2}; modes.binary=invalid;
    CHECK(rodyn_mode_decide(&modes,0,0,3,2,2,0.5,&mr)==VMAR_RODYN_ERR_ARGUMENT);
    rodyn_rollout roll={1,3,pol,trans,term,NULL}; rodyn_rollout_receipt rr;
    double hist[4],costs[3]; size_t actions[3];
    CHECK(rodyn_rollout_run(&roll,x,w,64,hist,4,actions,costs,3,&rr)==VMAR_RODYN_ERR_FIELD);
    CHECK(rr.completed==2 && !rr.terminal_valid && hist[2]==3 && rr.stage_cost==2);
    const double p[]={0.5,0.4},loss[]={1,2},rec[]={-1,-1}; rodyn_risk_receipt risk;
    CHECK(rodyn_scenario_measure(2,p,loss,rec,1,1e-12,&risk)==VMAR_RODYN_ERR_ARGUMENT);
    const double valid[]={1,0};
    CHECK(rodyn_scenario_measure(2,valid,loss,rec,1,1e-12,&risk)==VMAR_RODYN_OK);
    CHECK(risk.expected_loss==1 && risk.conditional_recovery_time==-1 && risk.worst_loss==1);
    printf("RODyn H05-H09 contracts: %d/%d PASS\n",checks-failed,checks);
    return failed?1:0;
}
