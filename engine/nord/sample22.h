#include <math.h>
#include <stdlib.h>
#include <stdint.h>
// Только для последовательного режима --serve. Сброс генератора на каждом запросе.
typedef struct { double temp,top,min,rep; uint32_t seed; } NS22;
typedef struct { double w; int id; } NW22;
static double opt22(const char *key,double d,double a,double b){
 const char *s=getenv(key); if(!s||!*s)return d;
 char *end; double v=strtod(s,&end);
 return !*end && v>=a && v<=b ? v:d;
}
static NS22 init22(void){
 return (NS22){opt22("NORD_TEMP",0,0,2),opt22("NORD_TOP_P",1,0.001,1),opt22("NORD_MIN_P",0,0,1),opt22("NORD_REP",1,1,2),(uint32_t)opt22("NORD_SEED",5831,1,4294967295.)};
}
static int cmp22(const void *a,const void *b){
 const NW22 *x=a,*y=b;return x->w==y->w?x->id-y->id:(x->w>y->w?-1:1);
}
static int pick22(NS22 *s,float *x,int size,const int *out,int n){
 // Только сгенерированный ответ. Каждый повтор штрафуется один раз за окно.
 int ids[64],used=0;float saved[64];
 if(s->rep>1)for(int i=n>64?n-64:0;i<n;i++){
  int t=out[i],j=0;if(t<0||t>=size)continue;
  while(j<used&&ids[j]!=t)j++;
  if(j<used)continue;
  ids[used]=t;saved[used++]=x[t];x[t]=x[t]<0?x[t]*s->rep:x[t]/s->rep;
 }
 int best=argmax(x,size),result=best;
 if(s->temp>0 && isfinite(x[best])){
  static NW22 *buf;static int cap;
  if(cap<size){NW22 *p=realloc(buf,(size_t)size*sizeof(*p));if(p){buf=p;cap=size;}}
  if(cap>=size){
   double cut=s->min>0?s->temp*log(s->min):-INFINITY,total=0;int k=0;
   for(int i=0;i<size;i++){
    double d=(double)x[i]-x[best];if(!(d>=cut))continue;
    double w=exp(d/s->temp);if(w>0){buf[k++]=(NW22){w,i};total+=w;}
   }
   if(s->top<1){qsort(buf,k,sizeof(*buf),cmp22);double target=s->top*total;total=0;int j=0;
    while(j<k&&total<target)total+=buf[j++].w;
    k=j;
   }
   uint32_t z=s->seed;z^=z<<13;z^=z>>17;z^=z<<5;s->seed=z;
   double r=total*(z/4294967296.0);
   for(int i=0;i<k;i++)if((r-=buf[i].w)<0){result=buf[i].id;break;}
  }
 }
 for(int j=0;j<used;j++)x[ids[j]]=saved[j];
 return result;
}
