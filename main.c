/* Blocolandia - versao PSP */
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspgum.h>
#include <pspctrl.h>
#include <pspaudio.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <math.h>
#include <malloc.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
PSP_MODULE_INFO("Blocolandia",0,1,0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER|THREAD_ATTR_VFPU);
PSP_MAIN_THREAD_STACK_SIZE_KB(512);
PSP_HEAP_SIZE_KB(-1024);
#define RGB(r,g,b) (0xff000000u|((unsigned)(b)<<16)|((unsigned)(g)<<8)|(unsigned)(r))
#define PAD_CROSS PSP_CTRL_CROSS
#define PAD_CIRCLE PSP_CTRL_CIRCLE
#define PAD_SQUARE PSP_CTRL_SQUARE
#define PAD_TRIANGLE PSP_CTRL_TRIANGLE
#define PAD_L1 PSP_CTRL_LTRIGGER
#define PAD_R1 PSP_CTRL_RTRIGGER
#define PAD_L2 PSP_CTRL_DOWN
#define PAD_R2 PSP_CTRL_UP
#define PAD_START PSP_CTRL_START
#define PAD_SELECT PSP_CTRL_SELECT
typedef struct { float x0,y0,z0,x1,y1,z1; int cor, lava; } Box;
typedef struct { float x,y,z,u,v; } V;
static const unsigned char pal[8][3] = {
 {225,70,70},{240,150,40},{240,215,60},{80,180,90},
 {50,170,200},{110,90,210},{220,110,180},{225,225,220}};

/* cenario: {x0,y0,z0,x1,y1,z1,cor,lava} */
static const Box base[] = {
 {-6,-1,-6, 6,0,6, 3,0},          /* praca inicial */
 {-30,-1,-12, -6,0,12, 7,0},      /* area de construcao */
 {-2,-1,8, 2,0,11, 4,0},
 {-1,-.5f,13.5f, 1,.5f,15.5f, 2,0},
 {2,0,17, 4,1,19, 1,0},
 {-2,.5f,21, 1,1.5f,24, 5,0},
 {-2,1.5f,22, 1,1.9f,22.6f, 0,1}, /* barra de lava */
 {-3,.5f,26, 3,1.5f,30, 7,0},     /* checkpoint */
 {-1,1,38, 1,2,40, 6,0},
 {-1,1.5f,43, 1,2.5f,45, 4,0},
 {-4,2,47, 4,3,54, 2,0},          /* chegada */
 {-1,0,33, 1,1,35, 0,0},
};
#define NB ((int)(sizeof(base)/sizeof(Box)))
static const V moedas0[] = {{0,1,9},{0,1.5f,14.5f},{3,2,18},{-1.5f,2.5f,23.5f},{0,2.5f,28},{0,2.5f,34},{0,3,39},{0,3.5f,44},{-3,4,52},{3,4,52}};
#define NM 10

static float cx,cy,cz,sa,ca,sp,cp,kx=.75f,ky=.425f;
static unsigned __attribute__((aligned(16))) lista_gu[512*1024], stud[64*64];
typedef struct { float u,v; unsigned cor; float x,y,z; } VG;
#define MAXP 12000
#define SOLIDA 1
#define LAVA 2
#define VISIVEL 4
#define USER 8
#define ESFERA 16
#define S 0.32f   /* 1 stud */
typedef struct { float p[3],h[3],R[9],e[3]; unsigned char r,g,b,f; } Part;
static Part mapa[MAXP]; static int np=0;
typedef struct { float x,y,z,vy,face,yaw,pitch,passo,rx,ry,rz; int chao,cor,alt,moedas; unsigned short ant; unsigned pegou; int vida,inv,arma,espera,mostra; } Jog;

static void nova(float x,float y,float z,float hx,float hy,float hz,const float *R,int r,int g,int b,int f){
  static const float I[9]={1,0,0,0,1,0,0,0,1}; int i;
  if(np>=MAXP) return;
  Part *q=&mapa[np++];
  q->p[0]=x; q->p[1]=y; q->p[2]=z; q->h[0]=hx; q->h[1]=hy; q->h[2]=hz;
  memcpy(q->R,R?R:I,sizeof q->R);
  for(i=0;i<3;i++) q->e[i]=fabsf(q->R[i*3])*hx+fabsf(q->R[i*3+1])*hy+fabsf(q->R[i*3+2])*hz;
  q->r=r; q->g=g; q->b=b; q->f=f;
}
static float dist_plano(V v,int p){
  switch(p){ case 0: return v.z-0.4f; case 1: return v.z*kx-v.x; case 2: return v.z*kx+v.x;
             case 3: return v.z*ky-v.y; default: return v.z*ky+v.y; }
}
static V vista(float x,float y,float z){
  float dx=x-cx,dy=y-cy,dz=z-cz;
  V o={-dx*ca+dz*sa, dx*sa*sp+dy*cp+dz*ca*sp, dx*sa*cp-dy*sp+dz*ca*cp,0,0};
  return o;
}
static void poligono(const V *in,int n,int r,int g,int bl,int tex){
  V a[12],b[12]; int i,p,m,fora=0,todos=31;
  for(i=0;i<n;i++){ a[i]=in[i]; int c=0; for(p=0;p<5;p++) if(dist_plano(a[i],p)<0) c|=1<<p; fora|=c; todos&=c; }
  if(todos) return;
  for(p=0;p<5;p++){ if(!(fora&(1<<p))) continue;
    for(m=0,i=0;i<n;i++){
      V u=a[i],w=a[(i+1)%n]; float du=dist_plano(u,p),dw=dist_plano(w,p);
      if(du>=0) b[m++]=u;
      if((du>=0)!=(dw>=0)){ float t=du/(du-dw);
        b[m].x=u.x+(w.x-u.x)*t; b[m].y=u.y+(w.y-u.y)*t; b[m].z=u.z+(w.z-u.z)*t;
        b[m].u=u.u+(w.u-u.u)*t; b[m].v=u.v+(w.v-u.v)*t; m++; }
    }
    n=m; if(n<3) return; memcpy(a,b,n*sizeof(V));
  }
  VG *o=sceGuGetMemory(n*sizeof(VG));
  for(i=0;i<n;i++){ o[i].u=a[i].u; o[i].v=a[i].v; o[i].cor=RGB(r,g,bl); o[i].x=a[i].x; o[i].y=a[i].y; o[i].z=-a[i].z; }
  if(tex) sceGuEnable(GU_TEXTURE_2D); else sceGuDisable(GU_TEXTURE_2D);
  sceGumDrawArray(GU_TRIANGLE_FAN,GU_TEXTURE_32BITF|GU_COLOR_8888|GU_VERTEX_32BITF|GU_TRANSFORM_3D,n,0,o);
}
static void esfera(const Part *a,float zc){
  int nl=zc<18?10:6, na=nl/2+1, i,j; float R=a->h[0], c[11], sn[11];
  for(j=0;j<=nl;j++){ c[j]=cosf(j*6.2832f/nl); sn[j]=sinf(j*6.2832f/nl); }
  for(i=0;i<na;i++){
    float t0=-1.5708f+i*3.1416f/na, t1=t0+3.1416f/na;
    float y0=sinf(t0),r0=cosf(t0),y1=sinf(t1),r1=cosf(t1), ym=(y0+y1)/2, l=.72f+.28f*ym;
    for(j=0;j<nl;j++){
      float mx=(c[j]+c[j+1])/2*(r0+r1)/2, mz=(sn[j]+sn[j+1])/2*(r0+r1)/2;
      if(mx*(cx-a->p[0]-mx*R)+ym*(cy-a->p[1]-ym*R)+mz*(cz-a->p[2]-mz*R)<=0) continue;
      V q[4]={vista(a->p[0]+c[j]*r0*R,a->p[1]+y0*R,a->p[2]+sn[j]*r0*R), vista(a->p[0]+c[j+1]*r0*R,a->p[1]+y0*R,a->p[2]+sn[j+1]*r0*R),
              vista(a->p[0]+c[j+1]*r1*R,a->p[1]+y1*R,a->p[2]+sn[j+1]*r1*R), vista(a->p[0]+c[j]*r1*R,a->p[1]+y1*R,a->p[2]+sn[j]*r1*R)};
      poligono(q,4,a->r*l,a->g*l,a->b*l,0);
    }
  }
}
static void desenha(const Part *a){
  static const int face[6][4]={{2,3,7,6},{0,1,5,4},{1,3,7,5},{0,2,6,4},{4,5,7,6},{0,1,3,2}};
  static const int eixo[6]={1,1,0,0,2,2}, sinal[6]={1,-1,1,-1,1,-1};
  static const float luz[6]={1,.45f,.82f,.68f,.75f,.6f};
  V c=vista(a->p[0],a->p[1],a->p[2]), v[8], q[4]; int i,k;
  float raio=a->e[0]+a->e[1]+a->e[2];
  for(i=0;i<5;i++) if(dist_plano(c,i)<-raio*1.5f) return;   /* fora da tela */
  if(raio<c.z*.008f) return;                               /* pequeno demais */
  if(a->f&ESFERA){ esfera(a,c.z); return; }
  const float *R=a->R;
  for(i=0;i<8;i++){
    float x=(i&1)?a->h[0]:-a->h[0], y=(i&2)?a->h[1]:-a->h[1], z=(i&4)?a->h[2]:-a->h[2];
    v[i]=vista(a->p[0]+R[0]*x+R[1]*y+R[2]*z, a->p[1]+R[3]*x+R[4]*y+R[5]*z, a->p[2]+R[6]*x+R[7]*y+R[8]*z);
    v[i].u=x/S; v[i].v=z/S;
  }
  for(k=0;k<6;k++){
    int e=eixo[k];
    float nx=R[e]*sinal[k], ny=R[3+e]*sinal[k], nz=R[6+e]*sinal[k], h=a->h[e];
    if(nx*(cx-a->p[0]-nx*h)+ny*(cy-a->p[1]-ny*h)+nz*(cz-a->p[2]-nz*h)<=0) continue;
    for(i=0;i<4;i++) q[i]=v[face[k][i]];
    poligono(q,4,a->r*luz[k],a->g*luz[k],a->b*luz[k], k==0&&c.z-raio<18);
  }
}
static void caixa(float x,float y,float z,float hx,float hy,float hz,float yaw,int r,int g,int b){
  float s=sinf(yaw),co=cosf(yaw), R[9]={co,0,s,0,1,0,-s,0,co};
  Part q={{x,y,z},{hx,hy,hz},{0},{hx,hy,hz},r,g,b,0};
  memcpy(q.R,R,sizeof R);
  V c=vista(x,y,z); if(c.z<-1||c.z>45) return;
  desenha(&q);
}
/* ---------- som sintetizado: envelope, ruido filtrado, varredura ---------- */
enum { PULO, MOEDA, DOR, VOLTA, POE, TIRA, TROCA, CORTE, METAL, TIRO, BOOM, PASSO };
static struct { unsigned fase; int f,df,t,dur,vol,tipo,filtro,lp; } voz[8];
static void onda(int tipo,int hz,int hzf,int ms,int vol,int filtro){   /* 0 quadrada 1 ruido 2 triangular */
  static int i; i=(i+1)&7; int d=ms*22;
  voz[i].fase=0; voz[i].f=hz*194783; voz[i].df=(hzf-hz)*194783/d; voz[i].t=voz[i].dur=d;
  voz[i].vol=vol; voz[i].tipo=tipo; voz[i].filtro=filtro; voz[i].lp=0;
}
static void som(int id){
  switch(id){
    case PULO:  onda(0,250,600,110,70,0); break;
    case MOEDA: onda(0,988,988,70,70,0); onda(2,1319,1319,260,160,0); break;
    case DOR:   onda(0,300,110,200,100,0); onda(1,0,0,90,150,2); break;
    case VOLTA: onda(2,200,900,450,170,0); break;
    case POE:   onda(2,520,380,70,200,0); break;
    case TIRA:  onda(1,0,0,90,200,2); break;
    case TROCA: onda(1,0,0,30,170,0); onda(2,900,700,80,120,0); break;
    case CORTE: onda(1,0,0,190,220,1); break;
    case METAL: onda(2,1870,1840,260,170,0); onda(2,2710,2690,180,110,0); onda(1,0,0,35,200,0); break;
    case TIRO:  onda(2,190,40,230,256,0); onda(1,0,0,130,256,3); break;
    case BOOM:  onda(1,0,0,600,300,4); onda(2,100,28,400,256,0); break;
    case PASSO: onda(1,0,0,40,90,3); break;
  }
}
/* ---------- efeitos visuais ---------- */
static struct { float x,y,z; int t; } fx[8];
static void efeito(float x,float y,float z){ static int i; i=(i+1)&7; fx[i].x=x; fx[i].y=y; fx[i].z=z; fx[i].t=16; }
static void barra(int pct);
/* ---------- leitor de .rbxl antigo (XML) ---------- */
static float tag(const char *s,const char *t,float def){
  const char *p=s?strstr(s,t):NULL; return p?(float)atof(p+strlen(t)):def;
}
static void brickcolor(int n,int *r,int *g,int *b){
  static const int t[][4]={{1,242,243,243},{5,215,197,154},{9,232,186,200},{18,204,142,105},{21,196,40,28},{23,13,105,172},
   {24,245,205,48},{26,27,42,53},{28,40,127,71},{29,161,196,140},{37,75,151,75},{38,160,95,53},{45,180,210,228},
   {101,218,134,122},{102,110,153,202},{104,107,50,124},{105,226,155,64},{106,218,133,65},{107,0,143,156},{119,164,189,71},
   {135,116,134,157},{141,39,70,45},{151,120,144,130},{153,149,121,119},{192,105,64,40},{194,163,162,165},{199,99,95,98},
   {208,229,228,223},{217,124,92,70},{226,253,234,141}};
  unsigned i; *r=163; *g=162; *b=165;
  for(i=0;i<sizeof t/sizeof t[0];i++) if(t[i][0]==n){ *r=t[i][1]; *g=t[i][2]; *b=t[i][3]; }
}
static Jog npc[16]; static int nn=0;
static void novo_npc(float x,float y,float z){
  if(nn<16){ Jog *q=&npc[nn++]; q->x=q->rx=x; q->y=q->ry=y; q->z=q->rz=z; q->vida=3; }
}
#include "bin.h"
static int ler_rbxl(const char *nome,float *spawn){
  int fd=open(nome,O_RDONLY); if(fd<0) return 0;
  long n=lseek(fd,0,SEEK_END),lido=0; lseek(fd,0,SEEK_SET);
  char *buf=(n>0&&n<16*1024*1024)?memalign(64,n+1):NULL;
  if(!buf){ close(fd); return 0; }
  while(lido<n){                       /* blocos de 64 KB, com progresso */
    int r=read(fd,buf+lido,(n-lido>65536)?65536:n-lido);
    if(r<=0) break; lido+=r; barra(lido*80/n);
  }
  close(fd);
  if(lido<n){ free(buf); return 0; }
  buf[n]=0; int itens=0;
  if(n>32&&!memcmp(buf,"<roblox!",8)){ int ok=ler_binario((unsigned char*)buf,n,spawn); free(buf); return ok; }
  char *it=buf; int achou=0;
  while((it=strstr(it,"<Item class=\""))){
    char *cls=it+13, *fimc=strchr(cls,'"'), *fim=strstr(cls,"</Properties>");
    if(!fimc||!fim) break;
    *fimc=0;
    if(!(++itens&127)) barra(80+(it-buf)*20/n);
    int spw=!strcmp(cls,"SpawnLocation");
    int ok=spw||strstr(cls,"Part")||strstr(cls,"Seat")||strstr(cls,"Platform");
    *fim=0; char *pr=fimc+1;
    char *cf=strstr(pr,"name=\"CFrame\""), *sz=strstr(pr,"name=\"size\"");
    char *no=strstr(pr,"name=\"Name\">");
    if(ok&&no){ no+=12;
      if(!strncmp(no,"Torso<",6)&&cf){ novo_npc(tag(cf,"<X>",0)*S,tag(cf,"<Y>",0)*S,tag(cf,"<Z>",0)*S); ok=0; }
      else if(!strncmp(no,"Head<",5)||!strncmp(no,"Left ",5)||!strncmp(no,"Right ",6)) ok=0;
    }
    if(ok&&cf&&sz){
      float R[9]; int i,r,g,b;
      static const char *rn[9]={"<R00>","<R01>","<R02>","<R10>","<R11>","<R12>","<R20>","<R21>","<R22>"};
      for(i=0;i<9;i++) R[i]=tag(cf,rn[i],(i%4)==0);
      float x=tag(cf,"<X>",0)*S, y=tag(cf,"<Y>",0)*S, z=tag(cf,"<Z>",0)*S;
      brickcolor((int)tag(pr,"name=\"BrickColor\">",194),&r,&g,&b);
      int fl=SOLIDA|VISIVEL;
      if(strstr(pr,"name=\"CanCollide\">false")) fl&=~SOLIDA;
      if(tag(pr,"name=\"Transparency\">",0)>.9f) fl&=~VISIVEL;
      char *nm=strstr(pr,"name=\"Name\">");
      if(nm){ char *q=strchr(nm,'<'); if(q){ *q=0; if(strstr(nm,"Lava")||strstr(nm,"lava")||strstr(nm,"Kill")) fl|=LAVA; *q='<'; } }
      if((int)tag(pr,"name=\"shape\">",1)==0) fl|=ESFERA;
      nova(x,y,z,tag(sz,"<X>",4)*S/2,tag(sz,"<Y>",1.2f)*S/2,tag(sz,"<Z>",2)*S/2,R,r,g,b,fl);
      if(spw||!achou){ spawn[0]=x; spawn[1]=y+mapa[np-1].e[1]+.1f; spawn[2]=z; if(spw) achou=1; }
    }
    *fim='<'; it=fim;
  }
  free(buf); return np>0;
}

/* ---------- colisao ---------- */
static int sobrepoe(float x,float y,float z,const Part *a){
  return fabsf(x-a->p[0])<a->e[0]+.35f && fabsf(y+.8f-a->p[1])<a->e[1]+.8f && fabsf(z-a->p[2])<a->e[2]+.35f;
}
#define G 64
#define CEL 8.0f
static int ini[G*G+1], refs[MAXP*6], grandes[MAXP], ng;
static void monta(void){
  static int pos[G*G]; int passo,i,x,z;
  memset(ini,0,sizeof ini);
  for(passo=0;passo<2;passo++){
    ng=0;
    for(i=0;i<np;i++){ Part *a=&mapa[i]; if(!(a->f&SOLIDA)) continue;
      int x0=floorf((a->p[0]-a->e[0])/CEL), x1=floorf((a->p[0]+a->e[0])/CEL);
      int z0=floorf((a->p[2]-a->e[2])/CEL), z1=floorf((a->p[2]+a->e[2])/CEL);
      if(x1-x0>5||z1-z0>5||(x1-x0+1)*(z1-z0+1)>6){ grandes[ng++]=i; continue; }
      for(x=x0;x<=x1;x++) for(z=z0;z<=z1;z++){ int c=(x&63)+(z&63)*G;
        if(passo) refs[pos[c]++]=i; else ini[c+1]++; }
    }
    if(!passo) for(i=0;i<G*G;i++){ ini[i+1]+=ini[i]; pos[i]=ini[i]; }
  }
}
static Part *solido(float x,float y,float z){
  int i,a,b;
  for(i=0;i<ng;i++) if(sobrepoe(x,y,z,&mapa[grandes[i]])) return &mapa[grandes[i]];
  for(a=floorf((x-.35f)/CEL);a<=(int)floorf((x+.35f)/CEL);a++)
  for(b=floorf((z-.35f)/CEL);b<=(int)floorf((z+.35f)/CEL);b++){ int c=(a&63)+(b&63)*G;
    for(i=ini[c];i<ini[c+1];i++) if(sobrepoe(x,y,z,&mapa[refs[i]])) return &mapa[refs[i]];
  }
  return NULL;
}
static void anda(Jog *j,float d,int eixo){   /* eixo 0=x, 2=z */
  float *c=eixo?&j->z:&j->x, velho=*c; *c+=d;
  Part *o=solido(j->x,j->y,j->z); if(!o) return;
  if(o->f&LAVA){ j->y=-9999; return; }
  float topo=o->p[1]+o->e[1];
  if(j->chao&&topo-j->y<.5f&&!solido(j->x,topo+.001f,j->z)){ j->y=topo+.001f; return; }  /* sobe degrau */
  *c=velho;
}
static void cai(Jog *j){
  j->y+=j->vy; j->chao=0;
  Part *o=solido(j->x,j->y,j->z);
  if(o){
    if(o->f&LAVA) j->y=-9999;
    else if(j->vy<0){ j->y=o->p[1]+o->e[1]; j->chao=1; } else j->y=o->p[1]-o->e[1]-1.601f;
    j->vy=0;
  }
}
static void dano(Jog *j){
  if(j->vida<=0||j->inv>0) return;
  j->vida--; j->inv=30; som(DOR);
}
static void peca(float x,float y,float z,float hx,float hy,float hz,float yaw,float incl,int r,int g,int b){
  float s=sinf(yaw),c=cosf(yaw),si=sinf(incl),ci=cosf(incl);
  Part q={{x,y,z},{hx,hy,hz},{c,s*si,s*ci,0,ci,-si,-s,c*si,c*ci},{hx,hy,hz},r,g,b,0};
  desenha(&q);
}
static void arma(const Jog *q){
  float f=q->face, s=sinf(f), co=cosf(f);
  float x=q->x-co*.43f+s*.12f, y=q->y+.55f, z=q->z+s*.43f+co*.12f;   /* mao direita */
  float incl=0, recuo=0;
  if(!q->arma){ float t=(24-q->espera)/10.0f; if(t>1) t=1; incl=q->espera?-1.7f+t*2.5f:-1.0f; }
  else if(q->espera>16) recuo=(q->espera-16)*-.015f;
  float dx=s*cosf(incl), dy=-sinf(incl), dz=co*cosf(incl);
#define P(d,hx,hy,hz,r,g,b) peca(x+dx*(d),y+dy*(d),z+dz*(d),hx,hy,hz,f,incl,r,g,b)
  if(!q->arma){
    P(-.14f,.05f,.05f,.035f,215,175,60);  P(0,.035f,.035f,.11f,95,55,30);
    P(.13f,.17f,.035f,.03f,215,175,60);   P(.6f,.055f,.014f,.45f,200,212,228);
    P(.6f,.012f,.02f,.43f,130,142,160);   P(1.09f,.03f,.012f,.05f,235,242,250);
  } else {
    P(.2f+recuo,.09f,.09f,.3f,70,80,70);  P(.52f+recuo,.12f,.12f,.05f,35,35,40);
    P(-.12f+recuo,.11f,.11f,.04f,35,35,40);
    peca(x+dx*.08f,y-.13f,z+dz*.08f,.035f,.09f,.05f,f,0,95,55,30);
    peca(x+dx*.25f,y+.12f,z+dz*.25f,.02f,.03f,.1f,f,0,35,35,40);
    if(q->espera>19) P(.7f,.13f,.13f,.1f,255,210,60);
  }
#undef P
}
static void boneco(const Jog *q,int r,int g,int b,int armado){
  float px=q->x,py=q->y,pz=q->z,face=q->face, s=sinf(face),co=cosf(face), w=sinf(q->passo)*.18f; int a;
  for(a=-1;a<=1;a+=2){
    caixa(px+co*.18f*a+s*w*a,py+.25f,pz-s*.18f*a+co*w*a,.13f,.25f,.13f,face,60,60,75);
    caixa(px+co*.43f*a-s*w*a,py+.75f,pz-s*.43f*a-co*w*a,.09f,.27f,.09f,face,210,215,220);
  }
  caixa(px,py+.8f,pz,.32f,.32f,.22f,face,r,g,b);
  caixa(px,py+1.37f,pz,.3f,.24f,.27f,face,245,140,40);
  caixa(px+s*.28f,py+1.4f,pz+co*.28f,.2f,.07f,.02f,face,20,30,50);
  for(a=-1;a<=1;a+=2) caixa(px+s*.31f+co*.09f*a,py+1.4f,pz+co*.31f-s*.09f*a,.035f,.035f,.01f,face,80,250,255);
  caixa(px+s*.23f,py+.86f,pz+co*.23f,.1f,.1f,.01f,face,250,250,250);
  if(armado) arma(q);
}
static struct { float x,y,z,vx,vz; int t,dono; } tiro[8];
static void ret(int x0,int y0,int x1,int y1,unsigned cor){
  typedef struct { unsigned cor; short x,y,z; } V2; V2 *v=sceGuGetMemory(2*sizeof(V2));
  v[0].cor=v[1].cor=cor; v[0].x=x0; v[0].y=y0; v[1].x=x1; v[1].y=y1; v[0].z=v[1].z=0;
  sceGuDisable(GU_TEXTURE_2D); sceGuDisable(GU_DEPTH_TEST);
  sceGumDrawArray(GU_SPRITES,GU_COLOR_8888|GU_VERTEX_16BIT|GU_TRANSFORM_2D,2,0,v);
  sceGuEnable(GU_DEPTH_TEST);
}
static void texto(const char *t,int x,int y,int e,u64 cor){   /* fonte 3x5 */
  static const unsigned short L[26]={025755,065656,034443,065556,074647,074644,034553,055755,072227,011152,055655,044447,057755,
    065555,025552,065644,025573,065655,034216,072222,055557,055552,055775,055255,055222,071247};
  static const unsigned short D[10]={075557,026227,071747,071717,055711,074717,074757,071111,075757,075717};
  for(;*t;t++,x+=4*e){ int c=*t,b,g=0;
    if(c>='a'&&c<='z') c-=32;
    if(c>='A'&&c<='Z') g=L[c-'A']; else if(c>='0'&&c<='9') g=D[c-'0'];
    else if(c=='-') g=000700; else if(c=='_') g=000007; else if(c=='.') g=000002; else if(c=='/'||c==':') g=002020;
    for(b=0;b<15;b++) if(g&(040000>>b)) ret(x+(b%3)*e,y+(b/3)*e,x+(b%3+1)*e,y+(b/3+1)*e,cor);
  }
}
static void abre(unsigned fundo){ sceGuStart(GU_DIRECT,lista_gu); sceGuClearColor(fundo); sceGuClearDepth(0); sceGuClear(GU_COLOR_BUFFER_BIT|GU_DEPTH_BUFFER_BIT); }
static void mostra_quadro(void){ sceGuFinish(); sceGuSync(0,0); sceDisplayWaitVblankStart(); sceGuSwapBuffers(); }
static void barra(int pct){ abre(RGB(20,25,40)); ret(40,126,440,146,RGB(70,70,90)); ret(42,128,42+pct*396/100,144,RGB(30,165,160)); mostra_quadro(); }
static int som_thread(SceSize tam,void *arg){
  static short bufs[2][1024]; int ch=sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL,1024,PSP_AUDIO_FORMAT_MONO), vez=0;
  for(;;){ short *buf=bufs[vez^=1]; int i,k,q=1024;
  for(i=0;i<q/2;i++){ int m=0;
    for(k=0;k<8;k++) if(voz[k].t>0){
      int a; voz[k].fase+=voz[k].f; voz[k].f+=voz[k].df;
      if(voz[k].tipo==1){ voz[k].lp+=((rand()&0xffff)-32768-voz[k].lp)>>voz[k].filtro; a=voz[k].lp; }
      else if(voz[k].tipo==2){ int u=voz[k].fase>>16; a=(u<32768?u:65535-u)*2-32768; }
      else a=(voz[k].fase>>31)?20000:-20000;
      m+=(a*(voz[k].vol*voz[k].t/voz[k].dur))>>10; voz[k].t--;
    }
    buf[i]=m>32000?32000:m<-32000?-32000:m;
  }
    for(i=511;i>=0;i--) buf[i*2]=buf[i*2+1]=buf[i];
    sceAudioOutputBlocking(ch,PSP_AUDIO_VOLUME_MAX,buf);
  }
  return 0;
}
static int sair_cb(int a,int b,void *c){ sceKernelExitGame(); return 0; }
static int cb_thread(SceSize a,void *b){ sceKernelRegisterExitCallback(sceKernelCreateCallback("sair",sair_cb,NULL)); sceKernelSleepThreadCB(); return 0; }
static void inicia(void){
  int x,y;
  sceKernelStartThread(sceKernelCreateThread("cb",cb_thread,0x11,0x1000,0,0),0,0);
  sceKernelStartThread(sceKernelCreateThread("som",som_thread,0x12,0x4000,PSP_THREAD_ATTR_USER,0),0,0);
  sceCtrlSetSamplingCycle(0); sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
  for(y=0;y<64;y++) for(x=0;x<64;x++){
    float dx=x-31.5f,dy=y-31.5f,d=sqrtf(dx*dx+dy*dy); int t=228;
    if(d<20) t=245; if(d>=17&&d<21) t=(dx+dy<0)?255:170; if(!x||!y) t=190;
    stud[y*64+x]=RGB(t,t,t);
  }
  sceKernelDcacheWritebackAll();
  sceGuInit(); sceGuStart(GU_DIRECT,lista_gu);
  sceGuDrawBuffer(GU_PSM_8888,(void*)0,512); sceGuDispBuffer(480,272,(void*)0x88000,512); sceGuDepthBuffer((void*)0x110000,512);
  sceGuOffset(2048-240,2048-136); sceGuViewport(2048,2048,480,272); sceGuDepthRange(65535,0);
  sceGuScissor(0,0,480,272); sceGuEnable(GU_SCISSOR_TEST); sceGuDepthFunc(GU_GEQUAL); sceGuEnable(GU_DEPTH_TEST);
  sceGuShadeModel(GU_SMOOTH); sceGuEnable(GU_CLIP_PLANES);
  sceGuTexMode(GU_PSM_8888,0,0,0); sceGuTexImage(0,64,64,64,stud); sceGuTexFunc(GU_TFX_MODULATE,GU_TCC_RGB);
  sceGuTexFilter(GU_LINEAR,GU_LINEAR); sceGuTexWrap(GU_REPEAT,GU_REPEAT); sceGuTexScale(1,1); sceGuTexOffset(0,0);
  sceGumMatrixMode(GU_PROJECTION); sceGumLoadIdentity(); sceGumPerspective(2*atanf(ky)*57.2958f,kx/ky,.38f,300);
  sceGumMatrixMode(GU_VIEW); sceGumLoadIdentity(); sceGumMatrixMode(GU_MODEL); sceGumLoadIdentity(); sceGumUpdateMatrix();
  sceGuFinish(); sceGuSync(0,0); sceDisplayWaitVblankStart(); sceGuDisplay(GU_TRUE);
}
static char arq[24][96]; static int na;
static void procura(void){
  DIR *d=opendir("maps"); struct dirent *e; na=0; if(!d) return;
  while(na<24&&(e=readdir(d))){ int l=strlen(e->d_name);
    if(l>5&&l<80&&!strcasecmp(e->d_name+l-5,".rbxl")) sprintf(arq[na++],"maps/%s",e->d_name); }
  closedir(d);
}
static int menu(void){
  SceCtrlData c; int sel=0,i; unsigned ant=0xffffffffu; procura();
  for(;;){
    sceCtrlReadBufferPositive(&c,1); unsigned novo=c.Buttons&~ant; ant=c.Buttons;
    if(novo&PSP_CTRL_DOWN) sel=(sel+1)%(na+1);
    if(novo&PSP_CTRL_UP) sel=(sel+na)%(na+1);
    if(novo&PSP_CTRL_CROSS) return sel;
    abre(RGB(20,25,40));
    texto("BLOCOLANDIA PSP EDITION",40,12,4,RGB(245,140,40));
    int ini_=sel>10?sel-10:0;
    for(i=ini_;i<na+1&&i<ini_+11;i++){ unsigned cor=i==sel?RGB(60,230,210):RGB(190,190,200);
      texto(i?arq[i-1]+5:"PERCURSO DE OBSTACULOS",30,50+(i-ini_)*18,2,cor); if(i==sel) texto("-",16,50+(i-ini_)*18,2,cor); }
    texto("X JOGAR",30,256,2,RGB(150,150,170));
    mostra_quadro();
  }
}
static char BL[64]="";
static void salvar(void){
  int i; mkdir("saves",0777);
  FILE *f=fopen(BL,"wb"); if(!f) return;
  for(i=0;i<np;i++) if(mapa[i].f&USER) fwrite(&mapa[i],sizeof(Part),1,f);
  fclose(f);
}
static void carregar(void){
  FILE *f=fopen(BL,"rb"); if(!f) return;
  while(np<MAXP&&fread(&mapa[np],sizeof(Part),1,f)==1) np++;
  fclose(f);
}
static int maior(const void *a,const void *b){
  const Part *x=a,*y=b; float d=y->e[0]*y->e[1]*y->e[2]-x->e[0]*x->e[1]*x->e[2]; return (d>0)-(d<0);
}
int main(void){
  int i,p,rbx,sel; float spawn[3]; inicia();
volta:
  np=nn=0; rbx=0; spawn[0]=spawn[1]=spawn[2]=0;
  memset(npc,0,sizeof npc); memset(tiro,0,sizeof tiro); memset(fx,0,sizeof fx);
  sel=menu();
  if(sel){ rbx=ler_rbxl(arq[sel-1],spawn); if(!rbx){ for(i=0;i<120;i++){ abre(RGB(20,25,40)); texto("NAO FOI POSSIVEL ABRIR O MAPA",20,130,3,RGB(230,60,60)); mostra_quadro(); } goto volta; } }
  { unsigned h=sel; const char *c=sel?arq[sel-1]:""; while(*c) h=h*31+*c++; sprintf(BL,"saves/b%08x.bin",h); }
  if(!rbx){ novo_npc(3,0,3); novo_npc(-12,0,0); novo_npc(-22,0,6);
    for(i=0;i<NB;i++){ const Box *b=&base[i];
      nova((b->x0+b->x1)/2,(b->y0+b->y1)/2,(b->z0+b->z1)/2,(b->x1-b->x0)/2,(b->y1-b->y0)/2,(b->z1-b->z0)/2,NULL,
           pal[b->cor][0],pal[b->cor][1],pal[b->cor][2],SOLIDA|VISIVEL|(b->lava?LAVA:0)); } }
  float queda=0; for(i=0;i<np;i++) if(mapa[i].p[1]<queda) queda=mapa[i].p[1];
  queda-=10;
  qsort(mapa,np,sizeof(Part),maior); carregar(); monta();
  Jog jog[2]; memset(jog,0,sizeof jog);
  for(p=0;p<2;p++){ Jog *j=&jog[p]; j->x=j->rx=spawn[0]; j->y=j->ry=spawn[1]; j->z=j->rz=spawn[2]; j->pitch=.35f; j->vida=5; }
  int quadro=0,venceu=0,pronto=0,dois=0;
  unsigned inicio; { SceCtrlData c; sceCtrlReadBufferPositive(&c,1); inicio=c.Buttons; } jog[0].ant=inicio;
  while(1){
    quadro++;
    for(p=0;p<1;p++){
      Jog *j=&jog[p]; SceCtrlData c; sceCtrlReadBufferPositive(&c,1);
      unsigned short bt=c.Buttons; float lx=(c.Lx-128)/128.0f, ly=(c.Ly-128)/128.0f, ax=0, ay=0;
      if(fabsf(lx)<.3f) lx=0; if(fabsf(ly)<.3f) ly=0;
      if(bt&PSP_CTRL_LEFT) ax=-1; if(bt&PSP_CTRL_RIGHT) ax=1;
      unsigned short novo=bt&~j->ant; j->ant=bt;
      j->yaw-=ax*.04f; j->pitch+=ay*.02f;
      if(j->pitch<.05f) j->pitch=.05f; if(j->pitch>1.1f) j->pitch=1.1f;
      float mx=sinf(j->yaw)*-ly-cosf(j->yaw)*lx, mz=cosf(j->yaw)*-ly+sinf(j->yaw)*lx;
      float len=sqrtf(mx*mx+mz*mz); if(len>1){ mx/=len; mz/=len; }
      if(len>.1f){ j->face=atan2f(mx,mz); j->passo+=.25f; if(j->chao&&(int)(j->passo/3.14f)!=(int)((j->passo-.25f)/3.14f)) som(PASSO); } else j->passo=0;
      if((novo&PAD_CROSS)&&j->chao) { j->vy=.2f; som(PULO); }
      j->vy-=.009f; if(j->vy<-.4f) j->vy=-.4f;
      anda(j,mx*.1f,0); anda(j,mz*.1f,2);
      cai(j); if(j->inv) j->inv--; if(j->espera) j->espera--;
      if(j->y<queda||j->vida<=0){ j->x=j->rx; j->y=j->ry; j->z=j->rz; j->vy=0; j->vida=5; j->inv=90; som(VOLTA); }
      if(!rbx){
        if(j->chao&&j->z>26&&j->z<30&&j->y>1.4f&&j->rz<26){ j->rx=0; j->ry=1.5f; j->rz=28; }
        if(j->chao&&j->z>47&&j->y>2.9f&&!venceu) venceu=p+1;
        for(i=0;i<NM;i++) if(!(j->pegou&(1u<<i))){
          float dx=j->x-moedas0[i].x,dy=j->y+.8f-moedas0[i].y,dz=j->z-moedas0[i].z;
          if(dx*dx+dy*dy+dz*dz<1.1f){ j->pegou|=1u<<i; j->moedas++; som(MOEDA); }
        }
      }
      if(j->mostra) j->mostra--;
      if(novo&(PAD_TRIANGLE|PAD_SQUARE|PAD_CIRCLE|PAD_L2|PAD_R2)) j->mostra=120;
      if(novo&PAD_TRIANGLE) j->cor=(j->cor+1)%8;
      if((novo&PAD_R2)&&j->alt<5) j->alt++;
      if((novo&PAD_L2)&&j->alt>-1) j->alt--;
      float bx=floorf(j->x+sinf(j->face)*1.3f)+.5f, by=floorf(j->y+.1f)+j->alt+.5f, bz=floorf(j->z+cosf(j->face)*1.3f)+.5f;
      if(novo&PAD_SQUARE){
        nova(bx,by,bz,.5f,.5f,.5f,NULL,pal[j->cor][0],pal[j->cor][1],pal[j->cor][2],SOLIDA|VISIVEL|USER);
        if(sobrepoe(j->x,j->y,j->z,&mapa[np-1])) np--; else som(POE);
        monta();
      }
      if(novo&PAD_CIRCLE) for(i=np-1;i>=0;i--)
        if((mapa[i].f&USER)&&mapa[i].p[0]==bx&&mapa[i].p[1]==by&&mapa[i].p[2]==bz){ mapa[i]=mapa[--np]; monta(); som(TIRA); break; }
      if(novo&PAD_L1){ j->arma^=1; som(TROCA); }
      if((novo&PAD_R1)&&!j->espera){
        float fx=sinf(j->face), fz=cosf(j->face); j->espera=24;
        if(!j->arma){ som(CORTE);
          for(i=0;i<nn+2;i++){ Jog *t=i<nn?&npc[i]:&jog[i-nn]; if(t==j||(i>=nn&&!dois)) continue;
            float dx=t->x-j->x,dz=t->z-j->z;
            if(dx*dx+dz*dz<3.2f&&dx*fx+dz*fz>0&&fabsf(t->y-j->y)<1.5f&&t->vida>0){ dano(t); som(METAL); efeito(t->x,t->y+1,t->z); } }
        } else for(i=0;i<8;i++) if(!tiro[i].t){
          tiro[i].x=j->x+fx*.6f; tiro[i].y=j->y+1; tiro[i].z=j->z+fz*.6f;
          tiro[i].vx=fx*.3f; tiro[i].vz=fz*.3f; tiro[i].t=90; tiro[i].dono=p; som(TIRO); break; }
      }
      if((bt&PAD_START)&&(bt&PAD_SELECT)) goto volta;
      if(novo&PAD_START){ salvar(); pronto=90; }
      if(novo&PAD_SELECT){ j->x=j->rx=spawn[0]; j->y=j->ry=spawn[1]; j->z=j->rz=spawn[2]; j->vy=0; j->moedas=0; j->pegou=0; venceu=0; }
    }

    for(i=0;i<nn;i++){ Jog *q=&npc[i];
      if(q->vida<=0){ if(++q->espera>600){ q->x=q->rx; q->y=q->ry; q->z=q->rz; q->vida=3; q->espera=0; } continue; }
      if(q->inv) q->inv--;
      Jog *alvo=NULL; float perto=150, dx=0, dz=0;
      for(p=0;p<(dois?2:1);p++){ float ex=jog[p].x-q->x, ez=jog[p].z-q->z, d=ex*ex+ez*ez;
        if(d<perto){ perto=d; alvo=&jog[p]; dx=ex; dz=ez; } }
      if(!alvo) continue;              /* longe: parado, sem gastar CPU */
      float d=sqrtf(perto)+.001f; q->face=atan2f(dx,dz); q->passo+=.2f;
      if(d>.8f){ anda(q,dx/d*.045f,0); anda(q,dz/d*.045f,2); }
      else if(fabsf(alvo->y-q->y)<1.4f) dano(alvo);
      q->vy-=.009f; if(q->vy<-.4f) q->vy=-.4f; cai(q);
      if(q->y<queda) q->vida=0;
    }
    for(i=0;i<8;i++) if(tiro[i].t){
      tiro[i].t--; tiro[i].x+=tiro[i].vx; tiro[i].z+=tiro[i].vz;
      if(solido(tiro[i].x,tiro[i].y-.8f,tiro[i].z)){ tiro[i].t=0; som(BOOM); efeito(tiro[i].x,tiro[i].y,tiro[i].z); }
      for(p=0;p<nn+2&&tiro[i].t;p++){ Jog *t=p<nn?&npc[p]:&jog[p-nn];
        if(p>=nn&&(!dois||p-nn==tiro[i].dono)) continue;
        float dx=t->x-tiro[i].x,dz=t->z-tiro[i].z;
        if(t->vida>0&&dx*dx+dz*dz<.5f&&fabsf(t->y+.8f-tiro[i].y)<1){ dano(t); tiro[i].t=0; som(BOOM); efeito(t->x,t->y+1,t->z); } }
    }
    for(i=0;i<8;i++) if(fx[i].t) fx[i].t--;
    abre(RGB(135,195,235));
    { Jog *j=&jog[0];
      sa=sinf(j->yaw); ca=cosf(j->yaw); sp=sinf(j->pitch); cp=cosf(j->pitch);
      cx=j->x-sa*cp*7; cy=j->y+1.2f+sp*7; cz=j->z-ca*cp*7; p=0;
      int telas=1;
      int n=0, lim=1100;
      for(i=0;i<np&&n<lim;i++){
        Part *a=&mapa[i]; if(!(a->f&VISIVEL)) continue;
        float dx=fabsf(a->p[0]-j->x)-a->e[0], dz=fabsf(a->p[2]-j->z)-a->e[2];
        if(dx>45||dz>45) continue;
        desenha(a); n++;
      }
      if(!rbx) for(i=0;i<NM;i++) if(!(j->pegou&(1u<<i))) caixa(moedas0[i].x,moedas0[i].y,moedas0[i].z,.3f,.3f,.07f,quadro*.08f,255,200,20);
      if(j->mostra) caixa(floorf(j->x+sinf(j->face)*1.3f)+.5f,floorf(j->y+.1f)+j->alt+.5f,floorf(j->z+cosf(j->face)*1.3f)+.5f,.15f,.15f,.15f,0,pal[j->cor][0],pal[j->cor][1],pal[j->cor][2]);
      for(i=0;i<telas;i++) boneco(&jog[i],i?150:30,i?80:165,i?200:160,1);
      for(i=0;i<nn;i++) if(npc[i].vida>0) boneco(&npc[i],170,40,50,0);
      for(i=0;i<8;i++) if(tiro[i].t){ Part e={{tiro[i].x,tiro[i].y,tiro[i].z},{.18f,.18f,.18f},{0},{.18f,.18f,.18f},60,62,70,ESFERA}; desenha(&e); caixa(e.p[0]-tiro[i].vx*.9f,e.p[1],e.p[2]-tiro[i].vz*.9f,.09f,.09f,.09f,quadro*.4f,255,150,30); }
      for(i=0;i<8;i++) if(fx[i].t){ float d=(16-fx[i].t)*.06f, h=fx[i].t*.008f; int k; for(k=0;k<6;k++) caixa(fx[i].x+cosf(k*1.05f)*d,fx[i].y+(k&1?d:-d)*.5f,fx[i].z+sinf(k*1.05f)*d,h,h,h,d*4,255,k&1?210:120,40); }
      for(i=0;i<j->vida;i++) ret(8+i*12,8,18+i*12,18,RGB(230,50,60));
      texto(j->arma?"LANCADOR":"ESPADA",8,24,2,RGB(230,235,255));
      if(j->mostra) ret(8,40,24,56,RGB(pal[j->cor][0],pal[j->cor][1],pal[j->cor][2]));
      if(!rbx){ char t[8]; sprintf(t,"%d",j->moedas); texto(t,440,8,3,RGB(255,200,20)); }
      if(venceu) texto("VOCE CHEGOU",196,20,2,RGB(255,255,255));
      if(pronto){ pronto--; texto("SALVO",420,28,2,RGB(40,220,90)); }
    }
    mostra_quadro();
  }
  return 0;
}
