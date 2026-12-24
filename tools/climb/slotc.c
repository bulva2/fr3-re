#include <string.h>
#include <math.h>
#include <time.h>
#define N 700
static unsigned rs; static unsigned rnd(void){rs^=rs<<13;rs^=rs>>17;rs^=rs<<5;return rs;}
static double ru(void){return rnd()/4294967296.0;}
static void ssort(int n,int *k,int *v){int gap=n,adj=1,i,sw,t;if(n<2)return;while(gap!=1||adj){adj=1-adj;gap=gap/2+adj;sw=1;while(sw){sw=0;for(i=0;i<n-gap;i++)if(k[i+gap]<k[i]){t=k[i];k[i]=k[i+gap];k[i+gap]=t;t=v[i];v[i]=v[i+gap];v[i+gap]=t;sw=1;}}if(gap==1)break;}}
/* items 0..n-1. key[p*n+i], gone[p*n+i]; add lists: addn[p], add[] concatenated; tail list; size[i] (0: not in the size sort); grp[i] (-1 none)
   groups: cls[g] class number, wi[g] wanted index in the class (-1 no matter, -2 never right), wv[g] value for the increasing sequence */
typedef struct{int n,np;const int*key,*gone,*addn,*add;int tn;const int*tail,*size,*grp;int ng;const int*cls,*wi,*wv;int nf;const int*fix;int ns;const int*at;int nl;const int*loc;const int*dyn,*r0,*sord,*par;}M;
static int eval(const M*m,const int*ord,const int*sc){int L[N],K[N],T[N],c=0,f,k,i,j,p;const int*ad=m->add;
 for(f=0;f<=m->nf;f++){for(k=m->ns-1;k>=0;k--)if(m->at[k]==f)for(i=m->nl-1;i>=0;i--)if(sc[ord[i]]==k)L[c++]=m->loc[ord[i]];if(f<m->nf)L[c++]=m->fix[f];}
 for(p=0;p<m->np;p++){int dk[64],cum[8192];j=0;for(i=0;i<m->ns;i++)cum[m->r0[p*m->ns+i]]=0;for(f=0;f<m->ns;f++){k=m->sord[f];for(i=0;i<m->nl;i++)if(sc[ord[i]]==k){int r=m->r0[p*m->ns+k];dk[ord[i]]=256*r-1-cum[r];cum[r]++;}}
  for(i=0;i<m->addn[p];i++)T[j++]=*ad++;for(i=0;i<c;i++)if(!m->gone[p*m->n+L[i]])T[j++]=L[i];c=j;for(i=0;i<c;i++){int x=T[i],l=m->par[x];K[i]=l>=0&&m->dyn[p*m->n+x]?dk[l]:m->key[p*m->n+x];}ssort(c,K,T);memcpy(L,T,c*4);}
 j=0;for(i=0;i<m->tn;i++)T[j++]=m->tail[i];for(i=0;i<c;i++)if(m->size[L[i]])T[j++]=L[i];c=j;for(i=0;i<c;i++)K[i]=m->size[T[i]];ssort(c,K,T);
 {char seen[N]={0};int cn[64]={0},bad=0,t[N],nt=0,nq=0;for(i=0;i<c;i++){int g=m->grp[T[i]],x;if(g<0||seen[g])continue;seen[g]=1;x=cn[m->cls[g]]++;if(m->wi[g]==-1)continue;bad+=m->wi[g]!=x;
   {int lo=0,hi=nt,v=m->wv[g];while(lo<hi){int q=(lo+hi)/2;if(t[q]<v)lo=q+1;else hi=q;}t[lo]=v;if(lo==nt)nt++;nq++;}}return(nq-nt)*3+bad;}}
__declspec(dllexport) int one(const M*m,const int*ord,const int*sc){return eval(m,ord,sc);}
/* can: bit mask of scopes for every local. result in bo, bs; returns the best score; *cnt evaluations */
__declspec(dllexport) int anneal(const M*m,const int*ord0,const int*sc0,const long long*can,double secs,int seed,int*bo,int*bs,long long*cnt){
 int o[64],s[64],o2[64],s2[64],nl=m->nl,best,v,i,k,first=1;clock_t end=clock()+(clock_t)(secs*CLOCKS_PER_SEC);long long n=0;rs=seed*2654435761u+12345;for(i=0;i<20;i++)rnd();
 memcpy(bo,ord0,nl*4);memcpy(bs,sc0,nl*4);best=eval(m,bo,bs);if(!best||!nl){*cnt=1;return best;}
 while(clock()<end){int steps=6000,q;memcpy(o,first||ru()<.4?bo:ord0,nl*4);memcpy(s,first||ru()<.4?bs:sc0,nl*4);if(!first&&ru()<.5){for(i=nl-1;i>0;i--){k=rnd()%(i+1);q=o[i];o[i]=o[k];o[k]=q;}}first=0;v=eval(m,o,s);
  for(q=0;q<steps;q++){double T=4.0*pow(0.05,(double)q/steps);int c=1+(rnd()%3==0),z;memcpy(o2,o,nl*4);memcpy(s2,s,nl*4);
   while(c--){double r=ru();if(r<.25){int tr=20;i=rnd()%nl;do k=rnd()%m->ns;while(tr--&&!(can[i]>>k&1));if(can[i]>>k&1)s2[i]=k;}else if(nl>1){int a=rnd()%nl,b=rnd()%nl,x;if(r<.7){x=o2[a];o2[a]=o2[b];o2[b]=x;}else{x=o2[a];if(a<b)memmove(o2+a,o2+a+1,(b-a)*4);else memmove(o2+b+1,o2+b,(a-b)*4);o2[b]=x;}}}
   z=eval(m,o2,s2);n++;if(z<=v||ru()<exp((v-z)/T)){memcpy(o,o2,nl*4);memcpy(s,s2,nl*4);v=z;if(v<best){best=v;memcpy(bo,o,nl*4);memcpy(bs,s,nl*4);if(!best){*cnt=n;return 0;}}}
   if(!(q&255)&&clock()>=end)break;}}
 *cnt=n;return best;}

