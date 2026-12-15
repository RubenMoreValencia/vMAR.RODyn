#include <vmar_rodyn/families.h>
#include <stdio.h>
#include <string.h>
int main(void) {
    if (strcmp(vmar_rodyn_version(), "0.3.0") != 0) return 1;
    double target[] = {2.0}, normal[] = {1.0}, initial[] = {0.0};
    double out[1], workspace[10];
    vmar_rodyn_halfspace model = {1, target, normal, 1.0};
    vmar_rodyn_options options = {VMAR_RODYN_RK4, 0.1, 1e-12, 1e-12, 80};
    vmar_rodyn_halfspace_receipt receipt;
    if (vmar_rodyn_halfspace_step(&model, &options, 0.0, initial, workspace, 10, out, &receipt) != VMAR_RODYN_OK) return 2;
    if (out[0] <= 0.0 || out[0] >= 1.0) return 3;
    const double A[]={1,1,2,1}, b[]={4,6}, c[]={3,2}, d[]={-1,2}, x[]={0,0};
    vmar_rodyn_resources resources={2,2,1,A,b,c,d};
    vmar_rodyn_resource_options ro={VMAR_RODYN_RK4,1,1,1,1e-9,1e-5,1,100000};
    double work[24], result[2];
    vmar_rodyn_resource_receipt rr;
    if(vmar_rodyn_resource_step(&resources,&ro,0,300,x,work,24,result,&rr)!=VMAR_RODYN_OK ||
       rr.final.objective<9.99999 || rr.peak_violation>1e-9) return 4;
    const double p[]={0.25,0.75}, loss[]={2,6}, recovery[]={2,-1};
    rodyn_risk_receipt risk;
    if(rodyn_scenario_measure(2,p,loss,recovery,4,1e-12,&risk)!=VMAR_RODYN_OK ||
       risk.expected_loss!=5 || risk.variance!=3) return 5;
    printf("installed RODyn consumer PASS: x=%.12g\n", out[0]);
    return 0;
}
