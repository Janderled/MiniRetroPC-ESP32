#pragma once
// Standalone Setup, entered only during the existing DEL prompt.
namespace RetroBios {
static const uint16_t BLUE=0x0014, GRAY=0xC618, YELLOW=0xFFE0, CYAN=0x07FF;
static const char* const menus[]={"Standard CMOS Features","Advanced BIOS Features","Integrated Peripherals","Power Management Setup","PC Health Status","Load Optimized Defaults","Save & Exit Setup","Exit Without Saving"};
static const char* const savers[]={"Alternar todos","Tubos 3D","Campo de estrelas","Mystify","Retro Desktop","Janderled 3D","Video MJPEG"};
static const int counts[]={0,2,4,3,0};
struct Draft {unsigned int flags; unsigned long boot; int saver; unsigned long idle; int volume;};
static Draft current(){return {biosFlags,biosBootMs,configSaver,configEspera,configVolume};}
static Draft defaults(){return {BIOS_DEFAULT_FLAGS,10000,PROTETOR_AUTO,60,VOLUME};}
static void text(int x,int y,const char* s,uint16_t c=ILI9341_WHITE){tft.setTextSize(1);tft.setTextColor(c);tft.setCursor(x,y);tft.print(s);}
static void header(const char* title){
 tft.fillScreen(BLUE);tft.setTextWrap(false);tft.fillRect(0,0,320,25,GRAY);
 text(19,4,"Janderled - Retro CMOS Setup",BLUE);text(80,15,"Mini Retro PC V2.6.4",BLUE);
 tft.drawRect(5,30,310,170,GRAY);text(12,35,title,YELLOW);tft.drawFastHLine(6,47,308,GRAY);
 text(9,205,"UP/DOWN: Select    LEFT/RIGHT: Change",YELLOW);
 text(9,217,"Click: Enter       Hold click: ESC",YELLOW);
 text(9,230,"Copyright (C) 2026 - GrupoJC",GRAY);
}
static void row(int i,int sel,const char* label,const char* value=nullptr){
 int y=52+i*17;bool hi=i==sel;
 if(hi)tft.fillRect(9,y-2,302,15,0xA800);
 text(12,y,label,hi?ILI9341_WHITE:YELLOW);
 if(value)text(180,y,value,hi?ILI9341_WHITE:CYAN);
}
static const char* flag(const Draft& d,unsigned int f){return d.flags&f?"Enabled":"Disabled";}
static void render(int page,int sel,const Draft& d,const char* status){
 header(page<0?"CMOS Setup Utility":menus[page]);char b[40];
 if(page<0){for(int i=0;i<8;i++)row(i,sel,menus[i]);}
 else if(page==0){
  time_t now=time(nullptr);struct tm local;bool valid=now>=1704067200&&localtime_r(&now,&local);
  if(valid)strftime(b,sizeof(b),"%H:%M:%S",&local);else snprintf(b,sizeof(b),"Not synced");row(0,-1,"System Time",b);
  if(valid)strftime(b,sizeof(b),"%d/%m/%Y",&local);else snprintf(b,sizeof(b),"Not synced");row(1,-1,"System Date",b);
  row(2,-1,"Video","ILI9488 480x320");row(3,-1,"Clock Source","Wi-Fi NTP");text(12,143,"Clock sync starts on desktop.",GRAY);
 }else if(page==1){snprintf(b,sizeof(b),"%lu sec",d.boot/1000);row(0,sel,"Boot Duration",b);row(1,sel,"POST Beep",flag(d,1));}
 else if(page==2){row(0,sel,"Wi-Fi Controller",flag(d,2));row(1,sel,"SD Controller",flag(d,4));row(2,sel,"Audio Output",flag(d,8));snprintf(b,sizeof(b),"%d / 30",d.volume);row(3,sel,"Sound Volume",b);}
 else if(page==3){row(0,sel,"Screen Saver",savers[d.saver==PROTETOR_AUTO?0:d.saver+1]);snprintf(b,sizeof(b),"%lu sec",d.idle);row(1,sel,"Idle Time",b);row(2,sel,"HDD LED",flag(d,16));}
 else if(page==4){
  row(0,-1,"Processor","ESP32");snprintf(b,sizeof(b),"%u MHz",(unsigned)ESP.getCpuFreqMHz());row(1,-1,"CPU Frequency",b);
  snprintf(b,sizeof(b),"%u KB",(unsigned)(ESP.getFlashChipSize()/1024));row(2,-1,"Flash Memory",b);
  snprintf(b,sizeof(b),"%u KB",(unsigned)(ESP.getFreeHeap()/1024));row(3,-1,"Free Heap",b);
  row(4,-1,"DFPlayer",audioDisponivel?"Detected":"Unavailable");row(5,-1,"SD Controller",biosSd()?"On demand":"Disabled");
  if(WiFi.status()==WL_CONNECTED){snprintf(b,sizeof(b),"%ld dBm",(long)WiFi.RSSI());}else snprintf(b,sizeof(b),"Not connected");row(6,-1,"Wi-Fi Signal",b);
  row(7,-1,"Firmware","V2.6.4");
 }
 if(status&&*status){tft.fillRect(9,184,302,14,BLUE);text(12,187,status,CYAN);}
}
static void change(Draft& d,int page,int sel,int step){
 if(page==1){if(sel==0){int i=0;while(i<BIOS_BOOT_COUNT&&BIOS_BOOT_TIMES[i]!=d.boot)i++;if(i==BIOS_BOOT_COUNT)i=0;d.boot=BIOS_BOOT_TIMES[(i+step+BIOS_BOOT_COUNT)%BIOS_BOOT_COUNT];}else d.flags^=1;}
 if(page==2){if(sel<3)d.flags^=(2U<<sel);else d.volume=constrain(d.volume+step,0,30);}
 if(page==3){if(sel==0){int i=d.saver==PROTETOR_AUTO?0:d.saver+1;i=(i+step+7)%7;d.saver=i?i-1:PROTETOR_AUTO;}else if(sel==1){int i=0;while(i<(int)TOTAL_TEMPOS-1&&TEMPOS_ESPERA[i]!=d.idle)i++;d.idle=TEMPOS_ESPERA[(i+step+(int)TOTAL_TEMPOS)%(int)TOTAL_TEMPOS];}else d.flags^=16;}
}
// Save only changed keys; successfully saved values remain consistent with desktop.
static bool save(const Draft& d){
 bool ok=true;
 if(d.flags!=biosFlags){if(gravarConfig("biosflags",d.flags))biosFlags=d.flags;else ok=false;}
 if(d.boot!=biosBootMs){if(gravarConfig("biosboot",d.boot))biosBootMs=d.boot;else ok=false;}
 if(d.saver!=configSaver){if(gravarConfig("saver",d.saver))configSaver=d.saver;else ok=false;}
 if(d.idle!=configEspera){if(gravarConfig("idle",d.idle))configEspera=d.idle;else ok=false;}
 if(d.volume!=configVolume||volumePendente){if(gravarConfig("volume",d.volume)){configVolume=d.volume;volumePendente=false;}else ok=false;}
 menuVolume=configVolume;audioVolume(configVolume);
 if(!biosWifi()&&wifiIniciado){WiFi.disconnect(true);WiFi.mode(WIFI_OFF);wifiIniciado=false;ntpIniciado=false;}
 if(!biosAudio())pararSom();
 return ok;
}
static bool run(){
 Draft d=current();int page=-1,sel=0,mainSel=0;const char* status="";
 bool armed=false,held=false,longDone=false;unsigned long pressed=0,lastDirection=0,lastHealth=0;
 int previousDir=-1;bool rawClick=digitalRead(MOUSE_CLICK),stableClick=rawClick;unsigned long clickChanged=millis();
 render(page,sel,d,status);
 while(atualizarSistema()){
  eventoPower=false;unsigned long now=millis();bool redraw=false;bool click=digitalRead(MOUSE_CLICK);
  if(click!=rawClick){rawClick=click;clickChanged=now;}
  if(now-clickChanged>=30)stableClick=rawClick;
  if(!armed){if(stableClick==HIGH)armed=true;delay(5);continue;}
  if(stableClick==LOW&&!held){held=true;pressed=now;longDone=false;}
  if(held&&stableClick==LOW&&!longDone&&now-pressed>=750){longDone=true;if(page>=0){page=-1;sel=mainSel;status="";redraw=true;}else {status="Use Exit Without Saving";redraw=true;}}
  if(held&&stableClick==HIGH){held=false;if(!longDone){
   if(page<0){mainSel=sel;if(sel<5){page=sel;sel=0;status="";}else if(sel==5){d=defaults();status="Defaults loaded - save to apply";}else if(sel==6){if(save(d))return true;status="NVS error: retry Save";}else return true;}
   else if(counts[page]>0){change(d,page,sel,1);status="Settings modified";}else {page=-1;sel=mainSel;status="";}
   redraw=true;
  }}
  int dir=digitalRead(MOUSE_UP)==LOW?0:digitalRead(MOUSE_DOWN)==LOW?1:digitalRead(MOUSE_LEFT)==LOW?2:digitalRead(MOUSE_RIGHT)==LOW?3:-1;
  if(dir>=0&&(dir!=previousDir||now-lastDirection>=200)){lastDirection=now;int count=page<0?8:counts[page];if(count>0){if(dir<2)sel=(sel+(dir==0?-1:1)+count)%count;else if(page>=0){change(d,page,sel,dir==2?-1:1);status="Settings modified";}redraw=true;}}
  previousDir=dir;
  if(page==4&&now-lastHealth>=2000){lastHealth=now;redraw=true;}
  if(redraw)render(page,sel,d,status);
  delay(5);
 }
 return false;
}
}
static bool aguardarEntradaBIOS(){
 unsigned long start=millis(),lowSince=0;bool armed=digitalRead(MOUSE_CLICK)==HIGH,tracking=false;
 while(millis()-start<TEMPO_BIOS){
  if(!atualizarSistema())return false;eventoPower=false;
  bool down=digitalRead(MOUSE_CLICK)==LOW;
  if(!down){armed=true;tracking=false;}
  else if(armed){if(!tracking){tracking=true;lowSince=millis();}else if(millis()-lowSince>=30)return RetroBios::run();}
  delay(5);
 }
 return estadoAtual!=ESTADO_DESLIGADO;
}
