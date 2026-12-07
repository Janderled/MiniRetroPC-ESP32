#pragma once
#include <math.h>
// Synthetic visual effects, not measurements of the DFPlayer signal.
// Same phase for every tile; no framebuffer, PSRAM, FFT, or extra GPIO.
namespace MediaViz {
static constexpr int MODE_COUNT=7;
static const char* const names[MODE_COUNT]={"Frequency Bars","Circular Spectrum","Waveform","Oscilloscope","VU Meter","Particles","Tunnel 3D Lite"};
static uint8_t mode=0;
static uint32_t lastFrame=0, frame=0;
static constexpr uint32_t FRAME_MS=140;
static bool advance(uint32_t now){if(now-lastFrame<FRAME_MS)return false;lastFrame=now;frame++;return true;}
static void change(int dir){mode=(mode+dir+MODE_COUNT)%MODE_COUNT;}
static float amplitude(int i,float t){return 0.12f+0.88f*(0.5f+0.5f*sinf(t*1.37f+i*0.63f))*(0.55f+0.45f*sinf(t*0.79f-i*1.28f));}
static uint16_t hue(int i){const uint16_t c[]={0x07FF,0x47F0,0xFFE0,0xFBA0,0xF81F,0xADFF};return c[(i%6+6)%6];}
static void draw(Adafruit_GFX &g,int x,int y,int w,int h,bool playing){
 if(x>=g.width()||y>=g.height()||x+w<=0||y+h<=0)return;
 const uint16_t bg=0x0083,grid=0x1928,cyan=0x07FF,green=0x47F0;
 g.fillRect(x,y,w,h,bg);g.drawRect(x,y,w,h,0x420B);
 const int cx=w/2,cy=h/2;const float t=(frame%10000)*0.31f;
 auto line=[&](int a,int b,int c,int d,uint16_t color){g.drawLine(x+a,y+b,x+c,y+d,color);};
 auto fill=[&](int a,int b,int c,int d,uint16_t color){if(c>0&&d>0)g.fillRect(x+a,y+b,c,d,color);};
 if(mode==0){
  for(int j=1;j<4;j++)line(2,j*h/4,w-3,j*h/4,grid);
  const int n=32,step=(w-8)/n;
  for(int i=0;i<n;i++){int ht=playing?2+(int)((h-8)*amplitude(i,t)):2;int left=4+i*step;for(int k=0;k<ht;k+=4){int hh=min(3,ht-k);fill(left,h-4-k-hh,step-2,hh,k>h*2/3?0xFBE0:k>h/3?0xFFE0:green);} }
 }else if(mode==1){
  const int r=9,maxR=cy-3;
  g.drawCircle(x+cx,y+cy,r-2,grid);g.drawCircle(x+cx,y+cy,maxR,grid);
  for(int i=0;i<36;i++){float a=i*6.2831853f/36;float cs=cosf(a),sn=sinf(a);int r2=playing?r+2+(int)((maxR-r-2)*amplitude(i,t)):r+2;line(cx+(int)(r*cs),cy+(int)(r*sn),cx+(int)(r2*cs),cy+(int)(r2*sn),hue(i/6));}
 }else if(mode==2||mode==3){
  for(int i=1;i<8;i++)line(i*w/8,2,i*w/8,h-3,grid);
  for(int j=1;j<4;j++)line(2,j*h/4,w-3,j*h/4,grid);
  int prev=cy;
  for(int i=2;i<w-2;i+=3){float a=i*0.084f;float v=mode==2?0.58f*sinf(a*1.2f+t)+0.25f*sinf(a*2.6f-t*1.3f):sinf(a+t)*(.48f+.3f*cosf(a*.45f-t*.8f));int yy=cy+(playing?(int)(v*(cy-4)):0);if(i>2)line(i-3,prev,i,yy,mode==2?cyan:green);prev=yy;}
 }else if(mode==4){
  // Twin segmented VU meters, synthetic L/R levels, with peak zones.
  for(int c=0;c<2;c++){int top=8+c*24;int n=26,step=(w-30)/n;int level=playing?3+(int)(23*amplitude(c*4,t)):0;
   g.setTextWrap(false);g.setTextSize(1);g.setTextColor(0xFFFF);g.setCursor(x+5,y+top+3);g.print(c?"R":"L");
   for(int i=0;i<n;i++)fill(19+i*step,top,step-2,14,i<level?(i>22?0xF800:i>17?0xFFE0:green):grid);
  }
 }else if(mode==5){
  // Stateless particles: deterministic paths allow tiled drawing.
  for(int i=0;i<46;i++){uint32_t f=playing?frame:0;int px=3+(int)((i*97UL+f*(1+i%4))%(w-6));int py=3+(int)((i*37UL+f*(1+i%3))%(h-6));uint16_t col=hue(i);fill(px,py,i%7==0?3:1,i%7==0?3:1,col);if(playing&&i%5==0&&px>5)line(px-3,py,px,py,col);}
 }else{
  // Perspective tunnel: concentric projected octagons and connecting rays.
  const int rings=8;float phase=playing?(frame%16)/16.0f:0.0f;
  int prevX[8],prevY[8];bool have=false;
  for(int r=0;r<rings;r++){float q=(r+phase)/rings;float k=q*q;int rx=3+(int)((cx-8)*k),ry=2+(int)((cy-5)*k);int px[8],py[8];
   for(int j=0;j<8;j++){float a=j*0.78539816f+0.10f*sinf(t*.25f);px[j]=cx+(int)(rx*cosf(a));py[j]=cy+(int)(ry*sinf(a));}
   for(int j=0;j<8;j++){int n=(j+1)%8;line(px[j],py[j],px[n],py[n],hue(r));if(have&&j%2==0)line(prevX[j],prevY[j],px[j],py[j],grid);prevX[j]=px[j];prevY[j]=py[j];}have=true;
  }
 }
}
}
