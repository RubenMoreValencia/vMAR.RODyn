#include "vmar_rodyn/resources.h"
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

static int mul_ok(size_t a,size_t b) { return b==0 || a<=SIZE_MAX/b; }
size_t vmar_rodyn_resource_workspace(size_t n,size_t m) {
    size_t max=SIZE_MAX/sizeof(double);
    if(!n || !m || n>max/8 || m>max/4 || 8*n>max-4*m) return 0;
    return 8*n+4*m;
}
size_t vmar_rodyn_scheduled_workspace(size_t n,size_t m) {
    size_t w=vmar_rodyn_resource_workspace(n,m);
    if(!w || n>(SIZE_MAX/sizeof(double)-w)/2) return 0;
    return w+2*n;
}
static int finite_vec(const double *v,size_t n) {
    if(!v) return 0;
    for(size_t i=0;i<n;i++) if(!isfinite(v[i])) return 0;
    return 1;
}
static int intersect(const double *a,size_t n,const double *b,size_t m) {
    if(!a || !b || !n || !m) return 0;
    if(!mul_ok(n,sizeof(double)) || !mul_ok(m,sizeof(double))) return 1;
    uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
    size_t an=n*sizeof(double),bn=m*sizeof(double);
    if(x>UINTPTR_MAX-an || y>UINTPTR_MAX-bn) return 1;
    return x<y+bn && y<x+an;
}
static int touches(const vmar_rodyn_resources *r,const double *v,size_t n) {
    return intersect(v,n,r->A,r->m*r->n) || intersect(v,n,r->b,r->m) ||
        intersect(v,n,r->c,r->n) || intersect(v,n,r->directions,r->p*r->n);
}
static int dot(const double *a,const double *b,size_t n,double *out) {
    double s=0;
    for(size_t i=0;i<n;i++) s+=a[i]*b[i];
    *out=s;
    return isfinite(s);
}
static int valid(const vmar_rodyn_resources *r,const vmar_rodyn_resource_options *o,
                 size_t *k) {
    if(!r || !o || !vmar_rodyn_resource_workspace(r->n,r->m) ||
       !mul_ok(r->n,r->m) || !mul_ok(r->n,r->p) ||
       r->m*r->n>SIZE_MAX/sizeof(double) || r->p*r->n>SIZE_MAX/sizeof(double) ||
       !finite_vec(r->A,r->m*r->n) || !finite_vec(r->b,r->m) ||
       !finite_vec(r->c,r->n) || (r->p && !finite_vec(r->directions,r->p*r->n)) ||
       (o->method!=VMAR_RODYN_EULER && o->method!=VMAR_RODYN_RK4) ||
       !isfinite(o->speed) || o->speed<=0 || !isfinite(o->gain_scale) || o->gain_scale<=0 ||
       !isfinite(o->extent_cap) || o->extent_cap<=0 || !isfinite(o->feasibility_tol) ||
       o->feasibility_tol<0 || !isfinite(o->saturation_tol) ||
       o->saturation_tol<o->feasibility_tol || !isfinite(o->max_step) ||
       o->max_step<=0 || !o->max_attempts) return 0;
    for(size_t j=0;j<r->m;j++) {
        if(r->b[j]<0) return 0;
        for(size_t i=0;i<r->n;i++) if(r->A[j*r->n+i]<0) return 0;
    }
    for(size_t i=0;i<r->n;i++) {
        int bounded=0;
        for(size_t j=0;j<r->m;j++) if(r->A[j*r->n+i]>0) bounded=1;
        if(!bounded) return 0;
    }
    size_t count=r->n;
    for(size_t i=0;i<r->n;i++) {
        if(count>SIZE_MAX-(r->n-i-1)) return 0;
        count+=r->n-i-1;
    }
    if(count>SIZE_MAX-r->p) return 0;
    *k=count+r->p;
    return 1;
}
static int quantities(const vmar_rodyn_resources *r,const double *x,double *s,
                      double *obj,double *viol) {
    if(!finite_vec(x,r->n) || !dot(r->c,x,r->n,obj)) return 0;
    *viol=0;
    for(size_t i=0;i<r->n;i++) if(-x[i]>*viol) *viol=-x[i];
    for(size_t j=0;j<r->m;j++) {
        double use;
        if(!dot(r->A+j*r->n,x,r->n,&use)) return 0;
        s[j]=r->b[j]-use;
        if(!isfinite(s[j])) return 0;
        if(-s[j]>*viol) *viol=-s[j];
    }
    return 1;
}
typedef struct resource_context {
    const vmar_rodyn_resources *r;
    const vmar_rodyn_resource_options *o;
    size_t k,evaluations;
    double *d,*s,*ad,*consume,*release;
} resource_context;
static resource_context context(const vmar_rodyn_resources *r,
    const vmar_rodyn_resource_options *o,size_t k,double *w) {
    resource_context z={r,o,k,0,w+7*r->n,w+8*r->n,w+8*r->n+r->m,
        w+8*r->n+2*r->m,w+8*r->n+3*r->m};
    return z;
}
static void direction(resource_context *z,size_t index) {
    size_t n=z->r->n;
    for(size_t i=0;i<n;i++) z->d[i]=0;
    if(index<n) { z->d[index]=1; return; }
    index-=n;
    for(size_t i=0;i<n;i++) {
        size_t width=n-i-1;
        if(index<width) { z->d[i]=1; z->d[i+1+index]=-1; return; }
        index-=width;
    }
    memcpy(z->d,z->r->directions+index*n,n*sizeof(double));
}
static int rates(resource_context *z,const double *x,double *dx,
                 vmar_rodyn_resource_observation *obs) {
    const vmar_rodyn_resources *r=z->r;
    double obj,viol;
    if(!quantities(r,x,z->s,&obj,&viol)) return 0;
    if(dx) for(size_t i=0;i<r->n;i++) dx[i]=0;
    if(obs) {
        *obs=(vmar_rodyn_resource_observation){obj,viol,0,0,0};
        for(size_t j=0;j<r->m;j++) {
            z->consume[j]=z->release[j]=0;
            if(z->s[j]<=z->o->saturation_tol) obs->saturated++;
        }
    }
    for(size_t k=0;k<z->k;k++) {
        direction(z,k);
        double gain;
        if(!dot(r->c,z->d,r->n,&gain)) return 0;
        if(gain==0) continue;
        if(gain<0) {
            gain=-gain;
            for(size_t i=0;i<r->n;i++) z->d[i]=-z->d[i];
        }
        double extent=z->o->extent_cap;
        for(size_t i=0;i<r->n;i++) if(z->d[i]<0) {
            double lim=fmax(0,x[i])/(-z->d[i]);
            if(lim<extent) extent=lim;
        }
        for(size_t j=0;j<r->m;j++) {
            if(!dot(r->A+j*r->n,z->d,r->n,z->ad+j)) return 0;
            if(z->ad[j]>0) {
                double lim=fmax(0,z->s[j])/z->ad[j];
                if(lim<extent) extent=lim;
            }
        }
        double rate=z->o->speed*(1.0/(1.0+z->o->gain_scale/gain))*extent;
        if(!isfinite(rate)) return 0;
        if(rate<=0) continue;
        if(dx) for(size_t i=0;i<r->n;i++) {
            dx[i]+=rate*z->d[i];
            if(!isfinite(dx[i])) return 0;
        }
        if(obs) {
            obs->enabled_directions++;
            obs->ascent_rate+=gain*rate;
            if(!isfinite(obs->ascent_rate)) return 0;
            for(size_t j=0;j<r->m;j++) {
                z->consume[j]+=rate*fmax(0,z->ad[j]);
                z->release[j]+=rate*fmax(0,-z->ad[j]);
                if(!isfinite(z->consume[j]) || !isfinite(z->release[j])) return 0;
            }
        }
    }
    return 1;
}
static int field(double t,const double *x,size_t n,double *dx,void *ctx) {
    resource_context *z=ctx;
    (void)t; (void)n;
    z->evaluations++;
    return rates(z,x,dx,NULL) ? 0 : 1;
}
static int buffers(const vmar_rodyn_resources *r,const double *x,double *w,size_t nw,
                   double *out,size_t need) {
    return x && w && out && nw>=need && !intersect(w,need,x,r->n) &&
        !intersect(w,need,out,r->n) && (x==out || !intersect(x,r->n,out,r->n)) &&
        !touches(r,w,need) && !touches(r,out,r->n);
}
vmar_rodyn_status vmar_rodyn_resource_observe(const vmar_rodyn_resources *r,
    const vmar_rodyn_resource_options *o,const double *x,double *w,size_t nw,
    double *s,double *c,double *rel,vmar_rodyn_resource_observation *obs) {
    size_t k;
    if(!valid(r,o,&k) || !x || !w || !s || !c || !rel || !obs) return VMAR_RODYN_ERR_ARGUMENT;
    size_t need=vmar_rodyn_resource_workspace(r->n,r->m);
    if(nw<need) return VMAR_RODYN_ERR_WORKSPACE;
    if(intersect(w,need,x,r->n) || touches(r,w,need) ||
       intersect(s,r->m,c,r->m) || intersect(s,r->m,rel,r->m) ||
       intersect(c,r->m,rel,r->m) || intersect(s,r->m,w,need) ||
       intersect(c,r->m,w,need) || intersect(rel,r->m,w,need) ||
       intersect(s,r->m,x,r->n) || intersect(c,r->m,x,r->n) || intersect(rel,r->m,x,r->n) ||
       touches(r,s,r->m) || touches(r,c,r->m) || touches(r,rel,r->m)) return VMAR_RODYN_ERR_ARGUMENT;
    resource_context z=context(r,o,k,w);
    vmar_rodyn_resource_observation local;
    if(!rates(&z,x,NULL,&local)) return VMAR_RODYN_ERR_NUMERIC;
    if(local.max_violation>o->feasibility_tol) return VMAR_RODYN_ERR_INFEASIBLE;
    memcpy(s,z.s,r->m*sizeof(double)); memcpy(c,z.consume,r->m*sizeof(double));
    memcpy(rel,z.release,r->m*sizeof(double)); *obs=local;
    return VMAR_RODYN_OK;
}
static size_t crossings(const vmar_rodyn_resources *r,const vmar_rodyn_resource_options *o,
                        const double *a,const double *b,int release) {
    size_t count=0;
    for(size_t j=0;j<r->m;j++) {
        double u,v;
        if(!dot(r->A+j*r->n,a,r->n,&u) || !dot(r->A+j*r->n,b,r->n,&v)) continue;
        int before=r->b[j]-u<=o->saturation_tol, after=r->b[j]-v<=o->saturation_tol;
        if(release ? (before && !after) : (!before && after)) count++;
    }
    return count;
}
vmar_rodyn_status vmar_rodyn_resource_step(const vmar_rodyn_resources *r,
    const vmar_rodyn_resource_options *o,double time,double duration,const double *x,
    double *w,size_t nw,double *next,vmar_rodyn_resource_receipt *receipt) {
    size_t k;
    if(!valid(r,o,&k) || !receipt || !isfinite(time) || !isfinite(duration) ||
       duration<=0 || !isfinite(time+duration) || time+duration<=time) return VMAR_RODYN_ERR_ARGUMENT;
    size_t need=vmar_rodyn_resource_workspace(r->n,r->m);
    if(nw<need) return VMAR_RODYN_ERR_WORKSPACE;
    if(!buffers(r,x,w,nw,next,need)) return VMAR_RODYN_ERR_ARGUMENT;
    resource_context z=context(r,o,k,w);
    double *cur=w,*candidate=w+r->n,*vwork=w+2*r->n;
    vmar_rodyn_resource_receipt local={0};
    local.start_time=time; local.end_time=time+duration;
    if(!rates(&z,x,NULL,&local.initial)) return VMAR_RODYN_ERR_NUMERIC;
    if(local.initial.max_violation>o->feasibility_tol) return VMAR_RODYN_ERR_INFEASIBLE;
    memcpy(cur,x,r->n*sizeof(double)); local.final=local.initial;
    local.peak_violation=local.initial.max_violation;
    double elapsed=0,cap=fmin(o->max_step,(0.5/o->speed)/(double)k);
    if(!isfinite(cap) || cap<=0) return VMAR_RODYN_ERR_NUMERIC;
    double h=fmin(duration,cap);
    size_t attempts=0;
    while(elapsed<duration) {
        if(attempts++>=o->max_attempts) return VMAR_RODYN_ERR_LIMIT;
        h=fmin(h,duration-elapsed);
        if(h<=0 || elapsed+h<=elapsed || time+elapsed+h<=time+elapsed) return VMAR_RODYN_ERR_NUMERIC;
        vmar_rodyn_step_receipt sr;
        vmar_rodyn_status st=vmar_rodyn_step(o->method,time+elapsed,h,field,&z,
            cur,r->n,vwork,5*r->n,candidate,&sr);
        if(st!=VMAR_RODYN_OK) return st;
        vmar_rodyn_resource_observation trial;
        if(!rates(&z,candidate,NULL,&trial)) return VMAR_RODYN_ERR_NUMERIC;
        double roundoff=64*DBL_EPSILON*(1+fabs(local.final.objective));
        if(trial.max_violation>o->feasibility_tol || trial.objective+roundoff<local.final.objective) {
            local.rejected_substeps++; h*=0.5; continue;
        }
        size_t sat=crossings(r,o,cur,candidate,0), rel=crossings(r,o,cur,candidate,1);
        if(sat && !local.saturations) local.first_saturation_time=time+elapsed+h;
        if(rel && !local.releases) local.first_release_time=time+elapsed+h;
        local.saturations+=sat;
        local.releases+=rel;
        local.accepted_substeps++; local.final=trial;
        local.peak_violation=fmax(local.peak_violation,trial.max_violation);
        memcpy(cur,candidate,r->n*sizeof(double));
        elapsed+=h; h=fmin(cap,h*2);
    }
    local.field_evaluations=z.evaluations;
    memcpy(next,cur,r->n*sizeof(double)); *receipt=local;
    return VMAR_RODYN_OK;
}
vmar_rodyn_status vmar_rodyn_resource_change(const vmar_rodyn_resources *r,
    const vmar_rodyn_resource_options *o,double time,const double *new_b,const double *x,
    double *w,size_t nw,double *next,vmar_rodyn_resource_jump *jump) {
    size_t k;
    if(!valid(r,o,&k) || !isfinite(time) || !new_b || !jump) return VMAR_RODYN_ERR_ARGUMENT;
    size_t need=vmar_rodyn_resource_workspace(r->n,r->m);
    if(nw<need) return VMAR_RODYN_ERR_WORKSPACE;
    if(!buffers(r,x,w,nw,next,need) || intersect(w,need,new_b,r->m) ||
       intersect(next,r->n,new_b,r->m) || !finite_vec(new_b,r->m)) return VMAR_RODYN_ERR_ARGUMENT;
    resource_context z=context(r,o,k,w);
    double before,viol;
    if(!quantities(r,x,z.s,&before,&viol)) return VMAR_RODYN_ERR_NUMERIC;
    if(viol>o->feasibility_tol) return VMAR_RODYN_ERR_INFEASIBLE;
    double scale=1;
    for(size_t j=0;j<r->m;j++) {
        if(new_b[j]<0) return VMAR_RODYN_ERR_ARGUMENT;
        double use;
        if(!dot(r->A+j*r->n,x,r->n,&use)) return VMAR_RODYN_ERR_NUMERIC;
        if(use>new_b[j] && use>0) scale=fmin(scale,new_b[j]/use);
    }
    double distance=0;
    for(size_t i=0;i<r->n;i++) {
        w[i]=scale*x[i];
        distance=hypot(distance,w[i]-x[i]);
    }
    vmar_rodyn_resources changed=*r; changed.b=new_b;
    double after;
    if(!isfinite(distance) || !quantities(&changed,w,z.s,&after,&viol) ||
       viol>o->feasibility_tol) return VMAR_RODYN_ERR_NUMERIC;
    size_t sat=0,rel=0;
    for(size_t j=0;j<r->m;j++) {
        double old_use,new_use;
        if(!dot(r->A+j*r->n,x,r->n,&old_use) ||
           !dot(r->A+j*r->n,w,r->n,&new_use)) return VMAR_RODYN_ERR_NUMERIC;
        int was=r->b[j]-old_use<=o->saturation_tol;
        int now=new_b[j]-new_use<=o->saturation_tol;
        if(!was && now) sat++;
        if(was && !now) rel++;
    }
    vmar_rodyn_resource_jump local={time,scale,before,after,distance,sat,rel};
    memcpy(next,w,r->n*sizeof(double)); *jump=local;
    return VMAR_RODYN_OK;
}
vmar_rodyn_status vmar_rodyn_resource_scheduled(const vmar_rodyn_resources *r,
    const vmar_rodyn_resource_options *o,double time,double duration,double change_time,
    const double *new_b,const double *x,double *w,size_t nw,double *next,
    vmar_rodyn_scheduled_receipt *receipt) {
    size_t k;
    if(!valid(r,o,&k) || !receipt || !new_b || !isfinite(time) || !isfinite(duration) ||
       duration<=0 || !isfinite(time+duration) || time+duration<=time ||
       !isfinite(change_time) || change_time<time || change_time>time+duration)
        return VMAR_RODYN_ERR_ARGUMENT;
    size_t need=vmar_rodyn_scheduled_workspace(r->n,r->m);
    if(!need || nw<need) return VMAR_RODYN_ERR_WORKSPACE;
    if(!buffers(r,x,w,nw,next,need) || intersect(w,need,new_b,r->m) ||
       intersect(next,r->n,new_b,r->m)) return VMAR_RODYN_ERR_ARGUMENT;
    size_t base=vmar_rodyn_resource_workspace(r->n,r->m);
    double *a=w+base,*b=a+r->n;
    const double *current=x;
    vmar_rodyn_scheduled_receipt local={0};
    vmar_rodyn_status st;
    if(change_time>time) {
        st=vmar_rodyn_resource_step(r,o,time,change_time-time,current,w,base,a,&local.before);
        if(st!=VMAR_RODYN_OK) return st;
        current=a; local.has_before=1;
    }
    st=vmar_rodyn_resource_change(r,o,change_time,new_b,current,w,base,b,&local.jump);
    if(st!=VMAR_RODYN_OK) return st;
    current=b;
    double end=time+duration;
    if(change_time<end) {
        vmar_rodyn_resources changed=*r; changed.b=new_b;
        st=vmar_rodyn_resource_step(&changed,o,change_time,end-change_time,current,w,base,a,&local.after);
        if(st!=VMAR_RODYN_OK) return st;
        current=a; local.has_after=1;
    }
    memcpy(next,current,r->n*sizeof(double)); *receipt=local;
    return VMAR_RODYN_OK;
}
