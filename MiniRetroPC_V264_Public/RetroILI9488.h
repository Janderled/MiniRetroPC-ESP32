#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
// Compatibility layer: logical 320x240, physical 480x320; SPI RGB666.
#define ILI9341_BLACK 0x0000
#define ILI9341_WHITE 0xFFFF
#define ILI9341_RED 0xF800
#define ILI9341_LIGHTGREY 0xC618
#define ILI9341_DISPOFF 0x28
#define ILI9341_DISPON 0x29
class RetroILI9488 : public Adafruit_GFX {
  int cs,dc,rst; uint32_t hz=27000000; unsigned depth=0;
  int ax=0,ay=0,aw=0,ah=0,col=0,row=0;
  uint16_t line[320]; uint8_t out[1440];
  static int sx(int x){return x*3/2;}
  static int sy(int y){return y*4/3;}
  void cmd(uint8_t c,const uint8_t* data=nullptr,size_t n=0){digitalWrite(dc,LOW);SPI.transfer(c);digitalWrite(dc,HIGH);if(n)SPI.writeBytes(data,n);}
  void window(int x,int y,int w,int h){
    int xe=x+w-1,ye=y+h-1;
    uint8_t a[]={uint8_t(x>>8),uint8_t(x),uint8_t(xe>>8),uint8_t(xe)};
    uint8_t b[]={uint8_t(y>>8),uint8_t(y),uint8_t(ye>>8),uint8_t(ye)};
    cmd(0x2A,a,4);cmd(0x2B,b,4);cmd(0x2C);
  }
  static void rgb(uint16_t c,uint8_t* p){p[0]=((c>>8)&0xF8)|((c>>13)&0x04);p[1]=(c>>3)&0xFC;p[2]=((c<<3)&0xF8)|((c>>2)&0x04);}
  void emitRow(int x,int y,int w,const uint16_t* p){
    if(y<0||y>=240||w<=0)return;
    int left=max(0,x),right=min(320,x+w);if(right<=left)return;
    int k=0;for(int i=left;i<right;i++){for(int j=sx(i);j<sx(i+1);j++){rgb(p[i-x],out+k);k+=3;}}
    int n=sy(y+1)-sy(y);window(sx(left),sy(y),sx(right)-sx(left),n);
    for(int j=0;j<n;j++)SPI.writeBytes(out,k);
  }
  void fillPhysical(int x,int y,int w,int h,uint16_t color){
    if(w<=0||h<=0)return;window(x,y,w,h);for(int i=0;i<w;i++)rgb(color,out+3*i);
    for(int j=0;j<h;j++)SPI.writeBytes(out,3*w);
  }
 public:
  RetroILI9488(int c,int d,int r):Adafruit_GFX(320,240),cs(c),dc(d),rst(r){}
  static uint16_t color565(uint8_t r,uint8_t g,uint8_t b){return ((r&0xF8)<<8)|((g&0xFC)<<3)|(b>>3);}
  void setSPIFrequency(uint32_t freq){if(depth==0)hz=freq;}
  void startWrite() override {if(depth++==0){SPI.beginTransaction(SPISettings(hz,MSBFIRST,SPI_MODE0));digitalWrite(cs,LOW);}}
  void endWrite() override {if(depth && --depth==0){digitalWrite(cs,HIGH);SPI.endTransaction();}}
  void sendCommand(uint8_t c,const uint8_t* p=nullptr,uint8_t n=0){startWrite();cmd(c,p,n);endWrite();}
  void begin(uint32_t freq=27000000){
    hz=freq;pinMode(cs,OUTPUT);digitalWrite(cs,HIGH);pinMode(dc,OUTPUT);digitalWrite(dc,HIGH);
    pinMode(rst,OUTPUT);digitalWrite(rst,HIGH);delay(10);digitalWrite(rst,LOW);delay(20);digitalWrite(rst,HIGH);delay(150);
    sendCommand(0x01);delay(150);
    const uint8_t gp[]={0x00,0x03,0x09,0x08,0x16,0x0A,0x3F,0x78,0x4C,0x09,0x0A,0x08,0x16,0x1A,0x0F};
    const uint8_t gn[]={0x00,0x16,0x19,0x03,0x0F,0x05,0x32,0x45,0x46,0x04,0x0E,0x0D,0x35,0x37,0x0F};
    sendCommand(0xE0,gp,sizeof(gp));sendCommand(0xE1,gn,sizeof(gn));
    const uint8_t p1[]={0x17,0x15},p2[]={0x41},vcom[]={0x00,0x12,0x80},fmt[]={0x66},ifm[]={0x00},fr[]={0xA0},inv[]={0x02},df[]={0x02,0x02},adj[]={0xA9,0x51,0x2C,0x82};
    sendCommand(0xC0,p1,2);sendCommand(0xC1,p2,1);sendCommand(0xC5,vcom,3);sendCommand(0x3A,fmt,1);sendCommand(0xB0,ifm,1);sendCommand(0xB1,fr,1);sendCommand(0xB4,inv,1);sendCommand(0xB6,df,2);sendCommand(0xF7,adj,4);
    setRotation(3);sendCommand(0x11);delay(120);sendCommand(0x29);delay(20);
  }
  // The application always uses landscape. 1 and 3 are opposite orientations.
  void setRotation(uint8_t r) override {rotation=(r==1)?1:3;_width=320;_height=240;uint8_t m=(rotation==1)?0x28:0xE8;sendCommand(0x36,&m,1);}
  void writeFillRect(int16_t x,int16_t y,int16_t w,int16_t h,uint16_t c) override {
    if(w<=0||h<=0)return;int l=max(0,int(x)),t=max(0,int(y)),r=min(320,int(x)+w),b=min(240,int(y)+h);if(r<=l||b<=t)return;
    fillPhysical(sx(l),sy(t),sx(r)-sx(l),sy(b)-sy(t),c);
  }
  void fillRect(int16_t x,int16_t y,int16_t w,int16_t h,uint16_t c) override {startWrite();writeFillRect(x,y,w,h,c);endWrite();}
  void fillScreen(uint16_t c) override {fillRect(0,0,320,240,c);}
  void writePixel(int16_t x,int16_t y,uint16_t c) override {writeFillRect(x,y,1,1,c);}
  void drawPixel(int16_t x,int16_t y,uint16_t c) override {fillRect(x,y,1,1,c);}
  void writeFastHLine(int16_t x,int16_t y,int16_t w,uint16_t c) override {writeFillRect(x,y,w,1,c);}
  void writeFastVLine(int16_t x,int16_t y,int16_t h,uint16_t c) override {writeFillRect(x,y,1,h,c);}
  void drawFastHLine(int16_t x,int16_t y,int16_t w,uint16_t c) override {fillRect(x,y,w,1,c);}
  void drawFastVLine(int16_t x,int16_t y,int16_t h,uint16_t c) override {fillRect(x,y,1,h,c);}
  void setAddrWindow(uint16_t x,uint16_t y,uint16_t w,uint16_t h){ax=x;ay=y;aw=w<=320?w:0;ah=h;col=row=0;}
  void writePixels(const uint16_t* p,uint32_t n){if(!aw)return;while(n&&row<ah){int count=min((uint32_t)(aw-col),n);memcpy(line+col,p,count*2);p+=count;n-=count;col+=count;if(col==aw){emitRow(ax,ay+row,aw,line);col=0;row++;}}}
  // Physical pixel path, bypasses legacy coordinate scaling.
  void drawNativeBitmap(int x,int y,const uint16_t* p,int w,int h){
    if(x<0||y<0||w<=0||h<=0||x+w>480||y+h>320)return;
    startWrite();window(x,y,w,h);
    for(int j=0;j<h;j++){for(int i=0;i<w;i++)rgb(pgm_read_word(p+(size_t)j*w+i),out+3*i);SPI.writeBytes(out,3*w);}
    endWrite();
  }
  void beginNativeTile(int x,int y,int w,int h){startWrite();window(x,y,w,h);}
  void nativeTileRow(const uint16_t* p,int w){for(int i=0;i<w;i++)rgb(p[i],out+3*i);SPI.writeBytes(out,3*w);}
  void endNativeTile(){endWrite();}
  // JPEG tile: one address window, then contiguous RGB666 rows.
  void drawVideoBlock(int x,int y,const uint16_t* p,int w,int h,int stride=0){
    if(w<=0||h<=0)return;
    if(stride<=0)stride=w;
    if(stride<w)return;
    int l=max(0,x),r=min(320,x+w),t=max(0,y),b=min(240,y+h);
    if(r<=l||b<=t)return;
    startWrite();window(sx(l),sy(t),sx(r)-sx(l),sy(b)-sy(t));
    for(int j=t;j<b;j++){
      int k=0;const uint16_t* src=p+(size_t)(j-y)*stride;
      for(int i=l;i<r;i++)for(int q=sx(i);q<sx(i+1);q++){rgb(src[i-x],out+k);k+=3;}
      for(int q=sy(j);q<sy(j+1);q++)SPI.writeBytes(out,k);
    }
    endWrite();
  }
  using Adafruit_GFX::drawRGBBitmap;
  void drawRGBBitmap(int16_t x,int16_t y,const uint16_t* p,int16_t w,int16_t h){if(w<=0||h<=0)return;startWrite();for(int j=0;j<h;j++)emitRow(x,y+j,w,p+(size_t)j*w);endWrite();}
  void drawRGBBitmap(int16_t x,int16_t y,uint16_t* p,int16_t w,int16_t h){drawRGBBitmap(x,y,(const uint16_t*)p,w,h);}
};
