/* leitor do .rbxl binario (blocos LZ4) */
typedef struct { char cls[40]; int n; const unsigned char *nome,*cf,*tam,*bc,*rgb,*forma,*transp,*colide; } Classe;
static unsigned le32(const unsigned char *p){ return p[0]|p[1]<<8|p[2]<<16|(unsigned)p[3]<<24; }
static void lz4(const unsigned char *s,int sn,unsigned char *d,int dn){
  const unsigned char *fs=s+sn; unsigned char *o=d,*fd=d+dn; int b;
  while(s<fs){
    int t=*s++, l=t>>4;
    if(l==15) do{ b=*s++; l+=b; }while(b==255&&s<fs);
    if(l>fs-s||l>fd-o) return;
    memcpy(o,s,l); o+=l; s+=l; if(s>=fs) break;
    int off=s[0]|s[1]<<8; s+=2; l=(t&15)+4;
    if(l==19) do{ b=*s++; l+=b; }while(b==255&&s<fs);
    if(!off||off>o-d||l>fd-o) return;
    while(l--){ *o=o[-off]; o++; }
  }
}
static unsigned inter(const unsigned char *p,int n,int i){ return (unsigned)p[i]<<24|p[n+i]<<16|p[2*n+i]<<8|p[3*n+i]; }
static float rfloat(const unsigned char *p,int n,int i){
  unsigned u=inter(p,n,i); u=(u>>1)|(u<<31); float f; memcpy(&f,&u,4); return f;
}
static void emite(Classe *c,float *spawn,int *achou){
  int spw=!strcmp(c->cls,"SpawnLocation"), i,k;
  if(!(spw||strstr(c->cls,"Part")||strstr(c->cls,"Seat")||strstr(c->cls,"Platform"))||!c->cf||!c->tam) return;
  const unsigned char *rot=c->cf, *nome=c->nome, *pos=c->cf;
  for(i=0;i<c->n;i++) pos+=(*pos)?1:37;      /* posicoes vem depois das rotacoes */
  for(i=0;i<c->n;i++){
    float R[9]={1,0,0,0,1,0,0,0,1}; int id=*rot++;
    if(!id){ memcpy(R,rot,36); rot+=36; }
    else { int x=(id-1)/6, y=(id-1)%6; float a[3]={0},b[3]={0};
      a[x%3]=x<3?1:-1; b[y%3]=y<3?1:-1;
      for(k=0;k<3;k++){ R[k*3]=a[k]; R[k*3+1]=b[k]; R[k*3+2]=a[(k+1)%3]*b[(k+2)%3]-a[(k+2)%3]*b[(k+1)%3]; } }
    float x=rfloat(pos,c->n,i)*S, y=rfloat(pos+4*c->n,c->n,i)*S, z=rfloat(pos+8*c->n,c->n,i)*S;
    char nm[24]="";
    if(nome){ int l=le32(nome); memcpy(nm,nome+4,l<23?l:23); nome+=4+l; }
    if(!strcmp(nm,"Torso")){ novo_npc(x,y,z); continue; }
    if(!strcmp(nm,"Head")||!strncmp(nm,"Left ",5)||!strncmp(nm,"Right ",6)) continue;
    int r=163,g=162,b=165,fl=SOLIDA|VISIVEL;
    if(c->rgb){ r=c->rgb[i]; g=c->rgb[c->n+i]; b=c->rgb[2*c->n+i]; }
    else if(c->bc) brickcolor(inter(c->bc,c->n,i),&r,&g,&b);
    if(c->colide&&!c->colide[i]) fl&=~SOLIDA;
    if(c->transp&&rfloat(c->transp,c->n,i)>.9f) fl&=~VISIVEL;
    if(c->forma&&inter(c->forma,c->n,i)==0) fl|=ESFERA;
    if(strstr(nm,"Lava")||strstr(nm,"lava")||strstr(nm,"Kill")) fl|=LAVA;
    if(!(fl&(SOLIDA|VISIVEL))) continue;
    nova(x,y,z,rfloat(c->tam,c->n,i)*S/2,rfloat(c->tam+4*c->n,c->n,i)*S/2,rfloat(c->tam+8*c->n,c->n,i)*S/2,R,r,g,b,fl);
    if(spw||!*achou){ spawn[0]=x; spawn[1]=y+mapa[np-1].e[1]+.1f; spawn[2]=z; if(spw) *achou=1; }
  }
}
static int ler_binario(const unsigned char *d,long n,float *spawn){
  static Classe cl[128]; static unsigned char *bufs[1024]; int nb=0, i, achou=0; long p=32;
  memset(cl,0,sizeof cl);
  while(p+16<=n){
    const unsigned char *h=d+p; unsigned comp=le32(h+4), tam=le32(h+8), usado=comp?comp:tam;
    p+=16; if(!memcmp(h,"END",3)||usado>(unsigned long)(n-p)||tam>16*1024*1024) break;
    int inst=!memcmp(h,"INST",4), prop=!memcmp(h,"PROP",4);
    if(inst||prop){
      if(comp&&le32(d+p)==0xFD2FB528u) return 0;      /* zstd: nao suportado */
      unsigned char *u=malloc(tam+1); if(!u) break;
      if(comp) lz4(d+p,comp,u,tam); else memcpy(u,d+p,tam);
      unsigned id=le32(u), l=le32(u+4); const unsigned char *s=u+8, *v=u+8+l; int guarda=0;
      if(id<128&&8+l<tam){
        Classe *c=&cl[id];
        if(inst){ memcpy(c->cls,s,l<39?l:39); c->n=le32(v+1); }
        else {
          int t=*v++;
          #define E(nom,tipo,campo) if(l==sizeof(nom)-1&&!memcmp(s,nom,l)&&t==tipo){ c->campo=v; guarda=1; }
          E("Name",1,nome) E("CFrame",16,cf) E("size",14,tam) E("BrickColor",11,bc) E("Color3uint8",26,rgb)
          E("shape",18,forma) E("Transparency",4,transp) E("CanCollide",2,colide)
          #undef E
        }
      }
      if(guarda&&nb<1024) bufs[nb++]=u; else free(u);
    }
    p+=usado;
  }
  for(i=0;i<128;i++) emite(&cl[i],spawn,&achou);
  while(nb) free(bufs[--nb]);
  return np>0;
}
