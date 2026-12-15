#include "vmar_rodyn/families.h"
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

static int fits(size_t a,size_t b) { return b==0 || a<=SIZE_MAX/b; }
static int vec(const double *x,size_t n) {
    if(!x) return 0;
    for(size_t i=0;i<n;i++) if(!isfinite(x[i])) return 0;
    return 1;
}
static int overlap(const double *a,size_t n,const double *b,size_t m) {
    if(!a || !b || !n || !m) return 0;
    if(!fits(n,sizeof(double)) || !fits(m,sizeof(double))) return 1;
    uintptr_t p=(uintptr_t)a,q=(uintptr_t)b;
    size_t u=n*sizeof(double),v=m*sizeof(double);
    return p>UINTPTR_MAX-u || q>UINTPTR_MAX-v || (p<q+v && q<p+u);
}
static int buffers(size_t n,const double *x,double *w,size_t count,size_t need,double *out) {
    return x && w && out && count>=need && !overlap(x,n,w,need) &&
        !overlap(out,n,w,need) && (x==out || !overlap(x,n,out,n));
}
static int in_domain(const rodyn_smooth *m,const double *x) {
    if(!vec(x,m->n)) return 0;
    if(m->lower) for(size_t i=0;i<m->n;i++)
        if(x[i]<m->lower[i] || x[i]>m->upper[i]) return 0;
    return 1;
}
size_t rodyn_smooth_workspace(size_t n) {
    return n && n<=SIZE_MAX/sizeof(double)/14 ? 14*n : 0;
}
typedef struct smooth_ctx {
    const rodyn_smooth *m;
    const rodyn_smooth_options *o;
    double *gradient;
} smooth_ctx;
static int smooth_field(double t,const double *y,size_t dim,double *dy,void *ctx) {
    smooth_ctx *z=ctx;
    const rodyn_smooth *m=z->m;
    size_t n=m->n;
    (void)t; (void)dim;
    if(!in_domain(m,y) || m->gradient(n,y,z->gradient,m->context)!=0 ||
       !vec(z->gradient,n)) return 1;
    for(size_t i=0;i<n;i++) {
        dy[i]=z->o->inertial ? y[n+i] : -z->gradient[i];
        dy[n+i]=z->o->inertial ? -z->o->damping*y[n+i]-z->gradient[i] : 0;
    }
    return 0;
}
static int smooth_measure(const rodyn_smooth *m,const rodyn_smooth_options *o,
    const double *y,double *g,double *value,double *energy,double *norm) {
    size_t n=m->n;
    if(!in_domain(m,y) || !vec(y+n,n) || m->value(n,y,value,m->context)!=0 ||
       !isfinite(*value) || m->gradient(n,y,g,m->context)!=0 || !vec(g,n)) return 0;
    *energy=*value; *norm=0;
    for(size_t i=0;i<n;i++) {
        if(!o->inertial && y[n+i]!=0) return 0;
        if(o->inertial) *energy+=0.5*y[n+i]*y[n+i];
        *norm=hypot(*norm,g[i]);
    }
    return isfinite(*energy) && isfinite(*norm);
}
vmar_rodyn_status rodyn_smooth_step(const rodyn_smooth *m,const rodyn_smooth_options *o,
    double time,double step,const double *state,double *w,size_t nw,double *next,
    rodyn_smooth_receipt *receipt) {
    if(!m || !o || !receipt || !m->value || !m->gradient ||
       !rodyn_smooth_workspace(m->n) || (o->inertial!=0 && o->inertial!=1) ||
       !isfinite(o->damping) || o->damping<=0 || !isfinite(o->energy_tolerance) ||
       o->energy_tolerance<0 || (m->lower==NULL)!=(m->upper==NULL) ||
       (m->hvp==NULL)!=(m->probe==NULL)) return VMAR_RODYN_ERR_ARGUMENT;
    size_t n=m->n,need=rodyn_smooth_workspace(n);
    if(nw<need) return VMAR_RODYN_ERR_WORKSPACE;
    if(!buffers(2*n,state,w,nw,need,next) || overlap(w,need,m->lower,n) ||
       overlap(w,need,m->upper,n) || overlap(w,need,m->probe,n) ||
       overlap(next,2*n,m->lower,n) || overlap(next,2*n,m->upper,n) ||
       overlap(next,2*n,m->probe,n)) return VMAR_RODYN_ERR_ARGUMENT;
    if(m->lower) {
        if(!vec(m->lower,n) || !vec(m->upper,n)) return VMAR_RODYN_ERR_ARGUMENT;
        for(size_t i=0;i<n;i++) if(m->lower[i]>m->upper[i]) return VMAR_RODYN_ERR_ARGUMENT;
    }
    if(m->probe && !vec(m->probe,n)) return VMAR_RODYN_ERR_ARGUMENT;
    double *candidate=w+10*n,*g=w+12*n,*hv=w+13*n;
    double value,energy,norm,old_energy;
    if(!smooth_measure(m,o,state,g,&value,&old_energy,&norm)) return VMAR_RODYN_ERR_INFEASIBLE;
    smooth_ctx ctx={m,o,g};
    vmar_rodyn_step_receipt sr;
    vmar_rodyn_status st=vmar_rodyn_step(o->method,time,step,smooth_field,&ctx,state,
        2*n,w,10*n,candidate,&sr);
    if(st!=VMAR_RODYN_OK) return st;
    if(!smooth_measure(m,o,candidate,g,&value,&energy,&norm)) return VMAR_RODYN_ERR_INFEASIBLE;
    double change=energy-old_energy;
    if(!isfinite(change) || change>o->energy_tolerance) return VMAR_RODYN_ERR_NUMERIC;
    double curvature=0;
    if(m->hvp) {
        if(m->hvp(n,candidate,m->probe,hv,m->context)!=0 || !vec(hv,n))
            return VMAR_RODYN_ERR_FIELD;
        for(size_t i=0;i<n;i++) curvature+=m->probe[i]*hv[i];
        if(!isfinite(curvature)) return VMAR_RODYN_ERR_NUMERIC;
    }
    rodyn_smooth_receipt local={value,energy,norm,curvature,change,m->hvp!=NULL,sr.field_evaluations};
    memcpy(next,candidate,2*n*sizeof(double)); *receipt=local;
    return VMAR_RODYN_OK;
}

size_t rodyn_network_workspace(size_t n) {
    return n && n<=SIZE_MAX/sizeof(double)/6 ? 6*n : 0;
}
typedef struct network_ctx { const rodyn_network *m; } network_ctx;
static int network_field(double time,const double *z,size_t n,double *dz,void *ctx) {
    const rodyn_network *m=((network_ctx *)ctx)->m;
    (void)time;
    for(size_t i=0;i<n;i++) dz[i]=0;
    for(size_t e=0;e<m->arcs;e++) {
        const rodyn_arc *a=m->edges+e;
        double f=fmin(a->capacity,a->rate*fmax(0,z[a->from]));
        if(!isfinite(f)) return 1;
        dz[a->from]-=f; dz[a->to]+=f;
    }
    return 0;
}
vmar_rodyn_status rodyn_network_step(const rodyn_network *m,vmar_rodyn_method method,
    double time,double step,const double *z,double *w,size_t nw,double *next,
    rodyn_network_receipt *receipt) {
    if(!m || !receipt || !rodyn_network_workspace(m->nodes) ||
       (m->arcs && !m->edges) || !isfinite(step) || step<=0) return VMAR_RODYN_ERR_ARGUMENT;
    size_t n=m->nodes,need=rodyn_network_workspace(n);
    if(nw<need) return VMAR_RODYN_ERR_WORKSPACE;
    if(!buffers(n,z,w,nw,need,next) || !vec(z,n)) return VMAR_RODYN_ERR_ARGUMENT;
    double rate=0,before=0,after=0,flow=0;
    size_t blocked=0;
    for(size_t i=0;i<n;i++) { if(z[i]<0) return VMAR_RODYN_ERR_INFEASIBLE; before+=z[i]; }
    for(size_t e=0;e<m->arcs;e++) {
        const rodyn_arc *a=m->edges+e;
        if(a->from>=n || a->to>=n || a->from==a->to || !isfinite(a->capacity) ||
           a->capacity<0 || !isfinite(a->rate) || a->rate<0) return VMAR_RODYN_ERR_ARGUMENT;
        rate+=a->rate; flow+=fmin(a->capacity,a->rate*z[a->from]);
        if(a->capacity==0) blocked++;
    }
    if(!isfinite(rate) || !isfinite(before) || !isfinite(flow) ||
       (rate>0 && step>0.5/rate)) return VMAR_RODYN_ERR_ARGUMENT;
    network_ctx ctx={m}; vmar_rodyn_step_receipt sr;
    double *candidate=w+5*n;
    vmar_rodyn_status st=vmar_rodyn_step(method,time,step,network_field,&ctx,z,n,w,5*n,candidate,&sr);
    if(st!=VMAR_RODYN_OK) return st;
    for(size_t i=0;i<n;i++) {
        if(candidate[i]<0) return VMAR_RODYN_ERR_INFEASIBLE;
        after+=candidate[i];
    }
    double error=fabs(after-before);
    if(!isfinite(error) || error>128*DBL_EPSILON*(1+fabs(before))) return VMAR_RODYN_ERR_NUMERIC;
    rodyn_network_receipt local={before,after,error,flow,blocked};
    memcpy(next,candidate,n*sizeof(double)); *receipt=local;
    return VMAR_RODYN_OK;
}
vmar_rodyn_status rodyn_mode_decide(const rodyn_modes *m,size_t current,
    double last,double time,double lookahead,double dwell,double hysteresis,
    rodyn_mode_receipt *out) {
    if(!m || !out || !m->modes || !m->projects || current>=m->modes ||
       !fits(m->modes,m->projects) || !fits(m->modes,m->modes) ||
       m->modes*m->modes>SIZE_MAX/sizeof(double) || !m->binary ||
       !vec(m->reward,m->modes) || !vec(m->cost,m->modes*m->modes) ||
       !isfinite(last) || !isfinite(time) || last>time || !isfinite(lookahead) ||
       lookahead<=0 || !isfinite(dwell) || dwell<0 || !isfinite(hysteresis) || hysteresis<0)
        return VMAR_RODYN_ERR_ARGUMENT;
    for(size_t i=0;i<m->modes*m->projects;i++)
        if(m->binary[i]>1) return VMAR_RODYN_ERR_ARGUMENT;
    for(size_t i=0;i<m->modes*m->modes;i++)
        if(m->cost[i]<0) return VMAR_RODYN_ERR_ARGUMENT;
    rodyn_mode_receipt local={current,current,last,0,0,0};
    if(time-last>=dwell) for(size_t j=0;j<m->modes;j++) {
        if(j==current) continue;
        double cost=m->cost[current*m->modes+j];
        double margin=(m->reward[j]-m->reward[current])*lookahead-cost-hysteresis;
        if(!isfinite(margin)) return VMAR_RODYN_ERR_NUMERIC;
        if(margin>0) {
            local.active=j; local.last_switch=time; local.transition_cost=cost;
            local.guard_margin=margin; local.switched=1; break;
        }
    }
    *out=local; return VMAR_RODYN_OK;
}

vmar_rodyn_status rodyn_rollout_run(const rodyn_rollout *m,const double *initial,
    double *w,size_t nw,double *history,size_t nh,size_t *actions,double *costs,
    size_t capacity,rodyn_rollout_receipt *out) {
    if(!m || !out || !m->n || !m->horizon || m->horizon==SIZE_MAX ||
       !fits(m->horizon+1,m->n) || (m->horizon+1)*m->n>SIZE_MAX/sizeof(double) ||
       !m->policy || !m->transition || !m->terminal || !initial || !w ||
       !history || !actions || !costs) return VMAR_RODYN_ERR_ARGUMENT;
    size_t n=m->n,h=m->horizon;
    if(nw<n || nh<(h+1)*n || capacity<h) return VMAR_RODYN_ERR_WORKSPACE;
    if(!vec(initial,n) || overlap(w,n,initial,n) || overlap(w,n,history,(h+1)*n) ||
       overlap(initial,n,history,(h+1)*n) || overlap(costs,h,w,n) ||
       overlap(costs,h,history,(h+1)*n) || overlap(costs,h,initial,n))
        return VMAR_RODYN_ERR_ARGUMENT;
    /* Other arrays and metadata must also be disjoint, per the public contract. */
    memcpy(history,initial,n*sizeof(double));
    rodyn_rollout_receipt local={0,0,0,0,0};
    for(size_t t=0;t<h;t++) {
        size_t action; double cost;
        const double *state=history+t*n;
        if(m->policy(t,n,state,&action,m->context)!=0 ||
           m->transition(t,n,state,action,w,&cost,m->context)!=0 ||
           !vec(w,n) || !isfinite(cost) || !isfinite(local.stage_cost+cost)) {
            local.total_cost=local.stage_cost; *out=local; return VMAR_RODYN_ERR_FIELD;
        }
        memcpy(history+(t+1)*n,w,n*sizeof(double));
        actions[t]=action; costs[t]=cost; local.stage_cost+=cost; local.completed++;
    }
    double terminal;
    if(m->terminal(n,history+h*n,&terminal,m->context)!=0 || !isfinite(terminal) ||
       !isfinite(local.stage_cost+terminal)) {
        local.total_cost=local.stage_cost; *out=local; return VMAR_RODYN_ERR_FIELD;
    }
    local.terminal_cost=terminal; local.total_cost=local.stage_cost+terminal;
    local.terminal_valid=1; *out=local;
    return VMAR_RODYN_OK;
}

vmar_rodyn_status rodyn_scenario_measure(size_t n,const double *p,const double *loss,
    const double *recovery,double threshold,double tolerance,rodyn_risk_receipt *out) {
    if(!n || n>SIZE_MAX/sizeof(double) || !out || !vec(p,n) || !vec(loss,n) ||
       !vec(recovery,n) || !isfinite(threshold) || !isfinite(tolerance) ||
       tolerance<0 || tolerance>=1) return VMAR_RODYN_ERR_ARGUMENT;
    double mass=0;
    for(size_t i=0;i<n;i++) {
        if(p[i]<0 || (recovery[i]<0 && recovery[i]!=-1)) return VMAR_RODYN_ERR_ARGUMENT;
        mass+=p[i];
    }
    if(!isfinite(mass) || mass<=0 || fabs(mass-1)>tolerance) return VMAR_RODYN_ERR_ARGUMENT;
    /* Normalize only within the explicitly accepted probability tolerance. */
    rodyn_risk_receipt r={0,0,-INFINITY,0,0,0};
    for(size_t i=0;i<n;i++) if(p[i]>0) {
        double weight=p[i]/mass;
        r.expected_loss+=weight*loss[i];
        if(loss[i]>r.worst_loss) r.worst_loss=loss[i];
        if(loss[i]>threshold) r.shortfall_probability+=weight;
        if(recovery[i]>=0) {
            r.recovery_probability+=weight;
            r.conditional_recovery_time+=weight*recovery[i];
        }
    }
    for(size_t i=0;i<n;i++) if(p[i]>0) {
        double d=loss[i]-r.expected_loss;
        r.variance+=(p[i]/mass)*d*d;
    }
    if(r.recovery_probability>0) r.conditional_recovery_time/=r.recovery_probability;
    else r.conditional_recovery_time=-1;
    if(!isfinite(r.expected_loss) || !isfinite(r.variance) ||
       !isfinite(r.conditional_recovery_time)) return VMAR_RODYN_ERR_NUMERIC;
    *out=r; return VMAR_RODYN_OK;
}
