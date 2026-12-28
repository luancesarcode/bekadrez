#include "../firmware/src/model.h"
static bool evaluate(const char* fen, float& score) {
  const char *pieces="PNBRQKpnbrqk";
  float h[16]={};
  int row=7, col=0;
  score=0;
  for(; *fen; ++fen){
    if(*fen=='/'){
      if(col!=8 || --row<0) return false;
      col=0;
    } else if(*fen>='1' && *fen<='8') col+=*fen-'0';
    else {
      const char *p=strchr(pieces,*fen);
      if(!p || col>=8) return false;
      int index=(p-pieces)*64+row*8+col++;
      score+=material[index];
      for(int j=0;j<16;j++) h[j]+=hidden[index*16+j];
    }
  }
  for(int j=0;j<16;j++) if(h[j]>0) score+=h[j]*outputWeights[j];
  return row==0 && col==8;
}
