#include "../firmware/src/features.h"
extern "C" bool encode(const char* fen,const char* move,const char* after,float* out){
 static policy::Board b;
 if(fen){b=policy::Board{};if(!b.load(fen))return false;}
 return policy::features(b,move,after,out);
}
