#include "../firmware/src/policy.h"
#include "legacy.h"
static policy::Policy net;
static float scores[218];
extern "C" void start(const char* fen){net.begin(fen);}
extern "C" void add(const char* move,char r,const char* fen,int side){
 float score;
 evaluate(fen,score);
 scores[net.n]=r=='M'?1000:r=='D'?0:score*side;
 net.add(move,r,fen);
}
extern "C" int pick(unsigned seed,float jitter){
 if(jitter<0)return std::max_element(scores,scores+net.n)-scores;
 return net.choose(seed,jitter);
}
