#pragma once
#include "features.h"
namespace policy {
#include "weights.h"
template<int M,int N> void project(const float* src,const float* w,float* dst){
 for(int j=0;j<N;j++)dst[j]=0;
 for(int i=0;i<M;i++)for(int j=0;j<N;j++)dst[j]+=src[i]*w[i*N+j];
}
struct Policy {
 Board b;
 float x[MAXMOVES][72],q[MAXMOVES][4],k[MAXMOVES][4],v[MAXMOVES][8];
 char names[MAXMOVES][6],result[MAXMOVES];
 int n;
 bool begin(const char *fen){
  b=Board{};n=0;
  return b.load(fen);
 }
 bool add(const char* name,char r,const char* fen){
  if(n>=MAXMOVES||strlen(name)<4||strlen(name)>5||!features(b,name,fen,x[n]))return false;
  strcpy(names[n],name);
  result[n++]=r;
  return true;
 }
 int choose(unsigned seed,float jitter){
  for(int i=0;i<n;i++){
   project<64,4>(x[i],query,q[i]);
   project<64,4>(x[i],keyW,k[i]);
   project<64,8>(x[i],valueW,v[i]);
  }
  float best=-1e9;
  int pick=-1;
  for(int i=0;i<n;i++){
   if(result[i]=='M')return i;
   float a[MAXMOVES],mx=-1e9,sum=0;
   for(int j=0;j<n;j++){
    float s=0;
    for(int d=0;d<4;d++)s+=q[i][d]*k[j][d];
    a[j]=s*.5f;mx=std::max(mx,a[j]);
   }
   for(int j=0;j<n;j++){a[j]=expf(a[j]-mx);sum+=a[j];}
   for(int d=0;d<8;d++){
    float s=0;
    for(int j=0;j<n;j++)s+=a[j]*v[j][d];
    x[i][64+d]=s/sum;
   }
   float z[64],score=0;
   project<72,64>(x[i],ff,z);
   for(int d=0;d<64;d++)score+=std::max(0.f,z[d])*headW[d];
   if(result[i]=='D')score-=2;
   seed=1664525u*seed+1013904223u;
   score+=jitter*(seed>>8)/16777216.f;
   if(score>best){best=score;pick=i;}
  }
  return pick;
 }
};
}
