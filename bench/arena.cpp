#include <cstring>
#include <cstdlib>
#include "legacy.h"
#define policy v3
#include "v3/policy.h"
#undef policy
#include "../firmware/src/policy.h"
static policy::Policy v4;
static v3::Policy base;
static int version;
static float legacy[218];
static int count;
extern "C" void start(int ver,const char* fen){
 version=ver;count=0;
 if(ver==3)base.begin(fen);
 if(ver>=4)v4.begin(fen);
}
extern "C" void add(const char* move,char r,const char* fen,int side){
 if(version==1){
  float score;
  evaluate(fen,score);
  legacy[count++]=r=='M'?1000:r=='D'?0:score*side;
 }else if(version==3)base.add(move,r,nullptr);
 else v4.add(move,r,nullptr);
}
extern "C" int pick(unsigned seed,int ply){
 if(version==1)return std::max_element(legacy,legacy+count)-legacy;
 float jitter=ply<16?.35f:0.f;
 if(version==3)return base.choose(seed,jitter);
 return v4.choose(seed,jitter,version);
}
