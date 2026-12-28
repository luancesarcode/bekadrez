#pragma once
#include "features.h"
namespace policy {
namespace first {
#include "weights.h"
}
namespace second {
#include "weightsB.h"
}
template<int M,int N> void project(const float* src,const float* w,float* dst){
 for(int j=0;j<N;j++)dst[j]=0;
 for(int i=0;i<M;i++)for(int j=0;j<N;j++)dst[j]+=src[i]*w[i*N+j];
}
struct Policy {
 Board b;
 // Reserva única no início, evitando blocos maiores que o heap contíguo.
 struct Rows {
  float firstHalf[MAXMOVES/2][104];
  float (*secondHalf)[104]=new float[MAXMOVES/2][104];
  float* operator[](int i){return i<MAXMOVES/2?firstHalf[i]:secondHalf[i-MAXMOVES/2];}
 } x;
 float q[MAXMOVES][4],k[MAXMOVES][4],v[MAXMOVES][8];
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
 float scores[MAXMOVES];
 void forward(const float* query,const float* keyW,const float* valueW,const float* ff,const float* headW,float factor){
  for(int i=0;i<n;i++){
   project<96,4>(x[i],query,q[i]);
   project<96,4>(x[i],keyW,k[i]);
   project<96,8>(x[i],valueW,v[i]);
  }

  for(int i=0;i<n;i++){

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
    x[i][96+d]=s/sum;
   }
   float z[64],score=0;
   project<104,64>(x[i],ff,z);
   for(int d=0;d<64;d++)score+=std::max(0.f,z[d])*headW[d];
   scores[i]+=factor*score;
  }
 }
 int choose(unsigned seed,float jitter,int version=6){
  std::fill(scores,scores+n,0.f);
  if(version!=5)forward(first::query,first::keyW,first::valueW,first::ff,first::headW,version==4?1.f:.5f);
  if(version!=4)forward(second::query,second::keyW,second::valueW,second::ff,second::headW,version==5?1.f:.5f);
  float best=-1e9;
  int pick=-1;
  for(int i=0;i<n;i++){
   if(result[i]=='M')return i;
   float score=scores[i];
   if(version>=7){
    const float *f=x[i];
    float material=12*f[32], phase=64*f[33];
    // Perdas estáticas têm peso menor em xeques e ataques duplos.
    float loss=std::max(0.f,-5*f[68]);
    score-=std::min(loss,5.f)*(f[4]?.17f:(f[75]?.27f:.77f));
    if(version>=8){
     score+=.34f*std::min(3.f,std::max(0.f,5*f[68]));
     if(phase<16){
      score+=.65f*f[89]+.6f*f[95]*f[13];
      if(material>2)score-=.5f*f[78]+.4f*f[90];
     }
    }
    if(version==9||version==11){
     score+=.65f*std::min(4.f,std::max(0.f,5*f[68]));
     score-=.65f*std::min(loss,4.f)*(1-f[4]);
    }
    if(version==10||version==11){
     score+=.60f*f[4]-.24f*f[78]+.42f*f[75]+.15f*f[58]-.24f*f[59];
     if(phase<12&&material>2){
      score+=1.2f*f[89]-1.1f*f[78]-1.5f*f[90]+.5f*f[95];
     }
    }
    if(result[i]=='D')score+=(material<-2?5.f:-5.f);
   }else if(result[i]=='D')score-=2;
   seed=1664525u*seed+1013904223u;
   score+=jitter*(seed>>8)/16777216.f;
   if(score>best){best=score;pick=i;}
  }
  return pick;
 }
};
}
