#pragma once
#include <math.h>
#include "saverAssets.h"
#include <string.h>
#include "johnnyVideo.h"
void encerrarJohnnyVideo(){JohnnyVideo::stop();}
// Cinco animacoes e video MJPEG de demonstracao.
namespace ClassicSaver {
static const int W=320,H=240;
static const uint16_t cores[]={0xF800,0x07E0,0x001F,0xFFE0,0xF81F,0x07FF,0xFD20};
static uint8_t modo=0;
static unsigned long inicio=0,ultimo=0;
static int frame=0;
struct Estrela {float x,y,z;int px,py;bool vis;};
static Estrela estrelas[85];
static int px=160,py=120,dir=0,passos=0;
static uint16_t corTubo;
static int vx[4],vy[4],dx[4],dy[4];
static int trilhaX[10][4],trilhaY[10][4],nTrilha=0;
static int lx=20,ly=20,ldx=3,ldy=2;
static uint16_t tom(uint16_t c,float a){return tft.color565((uint8_t)(((c>>11)&31)*255/31*a),(uint8_t)(((c>>5)&63)*255/63*a),(uint8_t)((c&31)*255/31*a));}
static void novaEstrela(int i,bool inicial){auto &s=estrelas[i];s.x=random(-320,321);s.y=random(-240,241);s.z=inicial?random(12,320):320;s.vis=false;}
static void novoTubo(){px=random(2,18)*16;py=random(2,13)*16;dir=random(4);corTubo=cores[random(7)];passos=0;}
static void iniciarModo(){
 JohnnyVideo::stop();
 tft.fillScreen(ILI9341_BLACK);frame=0;ultimo=millis();inicio=ultimo;
 if(modo==0)novoTubo();
 if(modo==1)for(int i=0;i<85;i++)novaEstrela(i,true);
 if(modo==2){nTrilha=0;for(int i=0;i<4;i++){vx[i]=random(15,305);vy[i]=random(15,225);dx[i]=random(2,5)*(random(2)?1:-1);dy[i]=random(2,5)*(random(2)?1:-1);}}
 if(modo==3){lx=20;ly=20;ldx=2;ldy=1;}
 if(modo==5 && !JohnnyVideo::begin())JohnnyVideo::unavailable();
 Serial.print("Protetor: ");Serial.println(modo+1);
}
static void tubos(){
 const int ax[]={16,0,-16,0},ay[]={0,16,0,-16};
 if(random(4)==0)dir=(dir+(random(2)?1:3))%4;
 int nx=px+ax[dir],ny=py+ay[dir];
 if(nx<10||nx>310||ny<10||ny>230||passos>48){novoTubo();return;}
 // Cilindros sombreados e juntas arredondadas.
 tft.fillCircle(px,py,7,tom(corTubo,.35f));
 for(int k=-6;k<=6;k++){
  float a=0.35f+0.65f*sqrtf(1.0f-(k*k)/49.0f);
  if(k<0)a*=.88f;
  if(nx!=px)tft.drawFastHLine(min(px,nx),py+k,17,tom(corTubo,a));
  else tft.drawFastVLine(px+k,min(py,ny),17,tom(corTubo,a));
 }
 tft.fillCircle(nx,ny,6,tom(corTubo,.75f));tft.fillCircle(nx-2,ny-2,3,tom(corTubo,1));
 px=nx;py=ny;passos++;if(frame%125==0){tft.fillScreen(ILI9341_BLACK);novoTubo();}
}
static void campo(){
 for(int i=0;i<85;i++)if(estrelas[i].vis)tft.fillRect(estrelas[i].px-1,estrelas[i].py-1,3,3,ILI9341_BLACK);
 for(int i=0;i<85;i++){auto &s=estrelas[i];s.z-=4;if(s.z<5){novaEstrela(i,false);continue;}int x=160+s.x*95/s.z,y=120+s.y*95/s.z;if(x<2||x>317||y<2||y>237){novaEstrela(i,false);continue;}int b=70+(int)((320-s.z)*185/320);uint16_t c=tft.color565(b,b,b);if(s.z<75)tft.fillRect(x-1,y-1,3,3,c);else tft.drawPixel(x,y,c);s.px=x;s.py=y;s.vis=true;}
}
static void poligono(int *x,int *y,uint16_t c){for(int i=0;i<4;i++)tft.drawLine(x[i],y[i],x[(i+1)%4],y[(i+1)%4],c);}
static void mystify(){
 for(int i=0;i<nTrilha;i++)poligono(trilhaX[i],trilhaY[i],ILI9341_BLACK);
 for(int j=min(nTrilha,9);j>0;j--)for(int i=0;i<4;i++){trilhaX[j][i]=trilhaX[j-1][i];trilhaY[j][i]=trilhaY[j-1][i];}
 for(int i=0;i<4;i++){vx[i]+=dx[i];vy[i]+=dy[i];if(vx[i]<4||vx[i]>315){dx[i]=-dx[i];vx[i]=constrain(vx[i],4,315);}if(vy[i]<4||vy[i]>235){dy[i]=-dy[i];vy[i]=constrain(vy[i],4,235);}trilhaX[0][i]=vx[i];trilhaY[0][i]=vy[i];}
 nTrilha=min(nTrilha+1,10);for(int j=nTrilha-1;j>=0;j--)poligono(trilhaX[j],trilhaY[j],tom(cores[(frame/80)%7],1.0f-j*.075f));
}
// Buffer compartilhado, 240 x 88 = 42.240 bytes; sem PSRAM.
static uint16_t bloco[240*88];
static void enviarBloco(int x,int y,int w,int h){
 tft.startWrite();tft.setAddrWindow(x,y,w,h);
 tft.writePixels(bloco,(uint32_t)w*h);tft.endWrite();
}
static void logo(){
 const int w=108,h=75;
 int ox=lx,oy=ly;
 lx+=ldx;ly+=ldy;
 if(lx<0||lx>W-w){ldx=-ldx;lx=constrain(lx,0,W-w);}
 if(ly<0||ly>H-h){ldy=-ldy;ly=constrain(ly,0,H-h);}
 int x=min(ox,lx),y=min(oy,ly),bw=w+abs(lx-ox),bh=h+abs(ly-oy);
 memset(bloco,0,bw*bh*sizeof(uint16_t));
 for(int j=0;j<h;j++)for(int i=0;i<w;i++)
   bloco[(j+ly-y)*bw+i+lx-x]=pgm_read_word(logoRGB+j*w+i);
 enviarBloco(x,y,bw,bh);
}
static uint16_t misturar(uint16_t fundo,uint16_t frente,int a){
 int b=255-a;
 return (((((frente>>11)&31)*a+((fundo>>11)&31)*b+127)/255)<<11)
 | (((((frente>>5)&63)*a+((fundo>>5)&63)*b+127)/255)<<5)
 | (((frente&31)*a+(fundo&31)*b+127)/255);
}
static void texto3D(){
 const int bw=240,bh=88,sw=224,sh=53;
 static const uint8_t metal[4][3]={{255,193,65},{83,169,255},{110,225,128},{220,225,235}};
 float ang=(millis()-inicio)*0.0012f;
 int w= (int)(sw*(.57f+.43f*fabsf(cosf(ang))));
 int x=(bw-w-7)/2,y=12+(int)(sinf(ang)*7);
 const uint8_t* c=metal[((millis()-inicio)/7500)%4];
 memset(bloco,0,sizeof(bloco));
 // Face antialias com interpolacao horizontal; extrusao em 7 camadas.
 for(int d=7;d>=0;d--){
  for(int j=0;j<sh;j++){
   float luz=d?(.24f+.035f*(7-d)):(j<sh/2?1.0f-.25f*j/(sh/2):.67f+.30f*(j-sh/2)/(sh/2));
   uint16_t cor=tft.color565(c[0]*luz,c[1]*luz,c[2]*luz);
   for(int i=0;i<w;i++){
    unsigned u=(unsigned)i*(sw-1)*256/(w-1);int k=u>>8,f=u&255;
    int a=pgm_read_byte(nomeAlpha+j*sw+k);
    int a2=pgm_read_byte(nomeAlpha+j*sw+min(k+1,sw-1));
    a=(a*(256-f)+a2*f+128)>>8;
    if(a){uint16_t &p=bloco[(y+j+d)*bw+x+i+d];p=misturar(p,cor,a);}
   }
  }
 }
 enviarBloco(40,76,bw,bh);
}

}
void iniciarProtetor(){definirEstado(ESTADO_PROTETOR);ClassicSaver::modo=configSaver==PROTETOR_AUTO?0:configSaver;ClassicSaver::iniciarModo();}
void atualizarProtetor(){using namespace ClassicSaver;unsigned long agora=millis();if(configSaver==PROTETOR_AUTO && agora-inicio>=(modo==5?120000UL:TEMPO_TROCA_PROTETOR)){modo=(modo+1)%TOTAL_PROTETORES;iniciarModo();return;}if(modo==5){if(JohnnyVideo::active && !JohnnyVideo::tick()){JohnnyVideo::stop();JohnnyVideo::unavailable();}return;}const unsigned long tempos[]={110,45,65,40,50};if(agora-ultimo<tempos[modo])return;ultimo=agora;frame++;switch(modo){case 0:tubos();break;case 1:campo();break;case 2:mystify();break;case 3:logo();break;case 4:texto3D();break;}}
