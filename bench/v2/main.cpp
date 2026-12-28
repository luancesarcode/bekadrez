#include <Arduino.h>
#include "policy.h"
static policy::Policy net;
static unsigned long request,ply;
void setup(){Serial.begin(115200);Serial.setTimeout(500);}
void loop(){
 if(!Serial.available()){delay(1);return;}
 char line[128],fen[80],uci[6],result;
 size_t n=Serial.readBytesUntil('\n',line,sizeof(line)-1);
 line[n]=0;
 unsigned long id;
 if(!strcmp(line,"HELLO")){
  Serial.printf("CASA32 2 %u %u\n",ESP.getFreeHeap(),ESP.getMaxAllocHeap());
 }else if(sscanf(line,"GO %lu %lu %79s",&id,&ply,fen)==3){
  request=net.begin(fen)?id:0;
 }else if(!strcmp(line,"END")&&request){
  unsigned long start=micros();
  int pick=net.choose(esp_random(),ply<16?0.35f:0.f);
  Serial.printf("BEST %lu %s %lu\n",request,pick<0?"error":net.names[pick],micros()-start);
  request=0;
 }else if(request&&sscanf(line,"%5s %c %79s",uci,&result,fen)==3){
  if(!net.add(uci,result,fen))request=0;
 }
}
