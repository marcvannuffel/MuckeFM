/* Frequency response of KANAL (plugins/kanal) at a few settings: cc -O2 -Ibuild/fune-src/sdk -Ibuild/fune-src/src -Iplugins/kanal tools/analysis/kanal_response.c -lm */
#include <stdio.h>
#include <math.h>
#include "kanal.c"
static double resp(int *set, double f){
  Kanal s; kanal_init(&s,0,44100); for(int i=0;i<5;i++) kanal_set(&s,i,set[i]*32767/100);
  kanal_reset(&s); int32_t b[32]; double e=0,ei=0;
  for(int blk=0;blk<44100/32;blk++){ for(int i=0;i<32;i++){int n=blk*32+i; b[i]=(int32_t)(8000*sin(2*M_PI*f*n/44100));}
    int32_t o[32]; kanal_process(&s,b,o,32); if(blk>400) for(int i=0;i<32;i++){e+=(double)o[i]*o[i]; ei+=(double)b[i]*b[i];}}
  return 10*log10(e/ei+1e-12);}
int main(){ double F[]={40,100,250,600,1000,2500,5000,10000,16000};
 int S[][5]={{50,50,50,51,0},{50,0,50,50,0},{50,50,0,50,0},{50,50,50,0,0},{50,100,100,100,0},{50,25,50,75,0},{23,50,50,50,0},{77,50,50,50,0},{23,50,50,50,100}};
 const char*N[]={"flat","LOW kill","MID kill","HIGH kill","all +6","L25 H75","FILT 23 LP","FILT 77 HP","LP res max"};
 printf("%-12s","Hz"); for(int j=0;j<9;j++)printf("%7.0f",F[j]); printf("\n");
 for(int k=0;k<9;k++){printf("%-12s",N[k]); for(int j=0;j<9;j++)printf("%7.1f",resp(S[k],F[j])); printf("\n");}}
