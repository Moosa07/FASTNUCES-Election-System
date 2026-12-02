#include "app.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void sha256_impl(const unsigned char *data,size_t length,char output[65]);
void sha256_string(const char *text,char output[65]){sha256_impl((const unsigned char*)text,strlen(text),output);}
void sha256_file(const char *path,char output[65]){FILE *f=fopen(path,"rb");if(!f){strcpy(output,"0000000000000000000000000000000000000000000000000000000000000000");return;}unsigned char *data=NULL;size_t length=0,capacity=0;unsigned char chunk[4096];size_t n;while((n=fread(chunk,1,sizeof(chunk),f))>0){if(n>SIZE_MAX-length){free(data);fclose(f);strcpy(output,"0000000000000000000000000000000000000000000000000000000000000000");return;}size_t required=length+n;if(required>capacity){size_t next=capacity?capacity:4096;while(next<required){if(next>SIZE_MAX/2){next=required;break;}next*=2;}unsigned char *grown=(unsigned char*)realloc(data,next);if(!grown){free(data);fclose(f);strcpy(output,"0000000000000000000000000000000000000000000000000000000000000000");return;}data=grown;capacity=next;}memcpy(data+length,chunk,n);length=required;}int failed=ferror(f);fclose(f);if(failed){free(data);strcpy(output,"0000000000000000000000000000000000000000000000000000000000000000");return;}sha256_impl(data ? data : (const unsigned char *)"",length,output);free(data);}

/* Compact SHA-256 implementation for password hashing and audit chaining. */
static const uint32_t K[64]={0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
#define RR(x,n)(((x)>>(n))|((x)<<(32-(n))))
#define CH(x,y,z)(((x)&(y))^((~(x))&(z)))
#define MAJ(x,y,z)(((x)&(y))^((x)&(z))^((y)&(z)))
#define EP0(x)(RR(x,2)^RR(x,13)^RR(x,22))
#define EP1(x)(RR(x,6)^RR(x,11)^RR(x,25))
#define SIG0(x)(RR(x,7)^RR(x,18)^((x)>>3))
#define SIG1(x)(RR(x,17)^RR(x,19)^((x)>>10))

static void sha256_impl(const unsigned char *data,size_t length,char output[65]){uint32_t h0=0x6a09e667,h1=0xbb67ae85,h2=0x3c6ef372,h3=0xa54ff53a,h4=0x510e527f,h5=0x9b05688c,h6=0x1f83d9ab,h7=0x5be0cd19;uint64_t bits=(uint64_t)length*8;size_t padded=((length+9+63)/64)*64;unsigned char *block=(unsigned char*)calloc(padded,1);if(!block){strcpy(output,"0000000000000000000000000000000000000000000000000000000000000000");return;}memcpy(block,data,length);block[length]=0x80;for(int i=0;i<8;i++)block[padded-1-i]=(unsigned char)(bits>>(i*8));for(size_t offset=0;offset<padded;offset+=64){uint32_t w[64];for(int i=0;i<16;i++){int j=(int)(offset+i*4);w[i]=((uint32_t)block[j]<<24)|((uint32_t)block[j+1]<<16)|((uint32_t)block[j+2]<<8)|block[j+3];}for(int i=16;i<64;i++)w[i]=SIG1(w[i-2])+w[i-7]+SIG0(w[i-15])+w[i-16];uint32_t a=h0,b=h1,c=h2,d=h3,e=h4,f=h5,g=h6,h=h7;for(int i=0;i<64;i++){uint32_t t1=h+EP1(e)+CH(e,f,g)+K[i]+w[i];uint32_t t2=EP0(a)+MAJ(a,b,c);h=g;g=f;f=e;e=d+t1;d=c;c=b;b=a;a=t1+t2;}h0+=a;h1+=b;h2+=c;h3+=d;h4+=e;h5+=f;h6+=g;h7+=h;}free(block);sprintf(output,"%08x%08x%08x%08x%08x%08x%08x%08x",h0,h1,h2,h3,h4,h5,h6,h7);}
