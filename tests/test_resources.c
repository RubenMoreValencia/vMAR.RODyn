#include "vmar_rodyn/resources.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
static int checks,failures;
#define CHECK(e) do { ++checks; if(!(e)) { ++failures; fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); } } while(0)
static int near(double x,double y,double t) { return fabs(x-y)<=t; }
int main(void) {
    const double A[]={1,1, 2,1}, b[]={4,6}, c[]={3,2}, extra[]={-1,2};
    const double x0[]={0,0}, changed[]={3,4};
    vmar_rodyn_resources r={2,2,1,A,b,c,extra};
    vmar_rodyn_resource_options o={VMAR_RODYN_RK4,1,1,1,1e-9,1e-5,1,100000};
    double w[128], x[3]={0}, s[2], con[2], rel[2];
    vmar_rodyn_resource_observation ob;
    vmar_rodyn_resource_receipt rec;
    vmar_rodyn_scheduled_receipt sched;
    CHECK(vmar_rodyn_resource_workspace(2,2)==24);
    CHECK(vmar_rodyn_scheduled_workspace(2,2)==28);
    CHECK(vmar_rodyn_resource_workspace(0,2)==0);
    CHECK(vmar_rodyn_resource_observe(&r,&o,x0,w,128,s,con,rel,&ob)==VMAR_RODYN_OK);
    CHECK(near(s[0],4,1e-12) && near(s[1],6,1e-12) && ob.ascent_rate>0);
    CHECK(vmar_rodyn_resource_step(&r,&o,0,300,x0,w,128,x,&rec)==VMAR_RODYN_OK);
    printf("static x=(%.12g,%.12g) J=%.12g ascent=%.3g violation=%.3g steps=%zu\n",
        x[0],x[1],rec.final.objective,rec.final.ascent_rate,rec.final.max_violation,rec.accepted_substeps);
    CHECK(near(x[0],2,1e-5) && near(x[1],2,1e-5));
    CHECK(near(rec.final.objective,10,1e-5) && rec.final.max_violation<=o.feasibility_tol);
    CHECK(rec.peak_violation<=o.feasibility_tol && rec.saturations>=1 &&
          rec.first_saturation_time>0 && rec.first_saturation_time<=300);
    CHECK(rec.final.objective>=rec.initial.objective && rec.field_evaluations==4*rec.accepted_substeps);
    CHECK(vmar_rodyn_resource_scheduled(&r,&o,300,300,310,changed,x,w,128,x,&sched)==VMAR_RODYN_OK);
    printf("changed x=(%.12g,%.12g) J=%.12g scale=%.12g\n",x[0],x[1],sched.after.final.objective,sched.jump.scale);
    CHECK(sched.has_before && sched.has_after && sched.jump.scale<1);
    CHECK(sched.jump.releases>=1);
    CHECK(near(x[0],1,1e-5) && near(x[1],2,1e-5) && near(sched.after.final.objective,7,1e-5));
    vmar_rodyn_resources changed_model=r; changed_model.b=changed;
    CHECK(vmar_rodyn_resource_observe(&changed_model,&o,x,w,128,s,con,rel,&ob)==VMAR_RODYN_OK);
    CHECK(ob.max_violation<=o.feasibility_tol && con[0]>=0 && rel[1]>=0);
    double sentinel[]={-9,-8};
    o.max_attempts=1;
    CHECK(vmar_rodyn_resource_step(&r,&o,0,10,x0,w,128,sentinel,&rec)==VMAR_RODYN_ERR_LIMIT);
    CHECK(sentinel[0]==-9 && sentinel[1]==-8);
    o.max_attempts=100000;
    const double invalid[]={10,10};
    CHECK(vmar_rodyn_resource_step(&r,&o,0,1,invalid,w,128,sentinel,&rec)==VMAR_RODYN_ERR_INFEASIBLE);
    CHECK(sentinel[0]==-9 && sentinel[1]==-8);
    const double A3[]={1,0,1, 0,1,1}, b3[]={1,1}, c3[]={1,1,1.5}, trap[]={0,0,1};
    const double exchange[]={1,1,-1};
    vmar_rodyn_resources r3={3,2,0,A3,b3,c3,NULL};
    CHECK(vmar_rodyn_resource_step(&r3,&o,0,1,trap,w,128,x,&rec)==VMAR_RODYN_OK);
    CHECK(near(rec.final.objective,1.5,1e-12) && rec.final.ascent_rate==0);
    r3.p=1; r3.directions=exchange;
    CHECK(vmar_rodyn_resource_step(&r3,&o,0,300,trap,w,128,x,&rec)==VMAR_RODYN_OK);
    printf("exchange x=(%.12g,%.12g,%.12g) J=%.12g\n",x[0],x[1],x[2],rec.final.objective);
    CHECK(near(rec.final.objective,2,1e-5) && rec.final.max_violation<=o.feasibility_tol);
    const double shared_A[]={1,1}, shared_b[]={1}, shared_c[]={1,2}, shared_x[]={1,0};
    vmar_rodyn_resources shared={2,1,0,shared_A,shared_b,shared_c,NULL};
    CHECK(vmar_rodyn_resource_step(&shared,&o,0,200,shared_x,w,128,x,&rec)==VMAR_RODYN_OK);
    CHECK(x[1]>1-1e-5 && x[0]<1e-5 && rec.final.max_violation<=o.feasibility_tol);
    const double larger[]={2}, zero[]={0}, bad_bound[]={-1};
    vmar_rodyn_resource_jump jump;
    CHECK(vmar_rodyn_resource_change(&shared,&o,1,larger,shared_x,w,128,x,&jump)==VMAR_RODYN_OK);
    CHECK(jump.scale==1 && jump.releases==1);
    CHECK(vmar_rodyn_resource_change(&shared,&o,1,zero,shared_x,w,128,x,&jump)==VMAR_RODYN_OK);
    CHECK(jump.scale==0 && x[0]==0 && x[1]==0);
    sentinel[0]=-9; sentinel[1]=-8;
    CHECK(vmar_rodyn_resource_scheduled(&shared,&o,0,1,0,bad_bound,shared_x,w,128,sentinel,&sched)==VMAR_RODYN_ERR_ARGUMENT);
    CHECK(sentinel[0]==-9 && sentinel[1]==-8);
    CHECK(vmar_rodyn_resource_scheduled(&shared,&o,0,1,1,larger,shared_x,w,128,x,&sched)==VMAR_RODYN_OK);
    CHECK(sched.has_before && !sched.has_after && sched.jump.time==1);
    CHECK(vmar_rodyn_resource_scheduled(&shared,&o,0,1,0,larger,shared_x,w,128,x,&sched)==VMAR_RODYN_OK);
    CHECK(!sched.has_before && sched.has_after && sched.jump.time==0);
    const double single_A[]={1}, single_b[]={1}, single_c[]={1}, single_x[]={0};
    vmar_rodyn_resources single={1,1,0,single_A,single_b,single_c,NULL};
    double previous_error=1;
    for(int i=0;i<4;i++) {
        o.max_step=0.5/pow(2,i);
        CHECK(vmar_rodyn_resource_step(&single,&o,0,2,single_x,w,128,x,&rec)==VMAR_RODYN_OK);
        double error=fabs(x[0]-(1-exp(-1)));
        printf("RK4 h=%.5g error=%.9g\n",o.max_step,error);
        CHECK(error<previous_error/8);
        previous_error=error;
    }
    o.max_step=1;
    const double badA[]={-1,1,2,1};
    r.A=badA;
    CHECK(vmar_rodyn_resource_step(&r,&o,0,1,x0,w,128,sentinel,&rec)==VMAR_RODYN_ERR_ARGUMENT);
    printf("RODyn H04 contract: %d/%d PASS\n",checks-failures,checks);
    return failures?1:0;
}
