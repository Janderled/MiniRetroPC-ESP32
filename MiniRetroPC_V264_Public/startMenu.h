#pragma once
#include "iePortal.h"
#include "iePortalNative.h"
// Luna: menu e janelas compostos sobre o desktop, sem apagar o cursor.
static int menuTela=0, menuVolume=VOLUME;
static bool menuOrigemDesktop=false;
static int docFonte=0,docPagina=0,docTotal=0;
static bool docOK=false,docLimit=false,menuSDOK=false;
static unsigned long menuSDMB=0;
static const int DOC_MAX=96,DOC_ROWS=8;
static char docNomes[DOC_MAX][37];
static const char* docPastas[]={"/Video/Dia","/Video/Noite","/Video/Amanhecer","/Video/Entardecer","/Video"};
static void carregarDocumentos(){
 docPagina=0;docTotal=0;docLimit=false;docOK=false;
 if(docFonte==0){
  const char* base[]={"0001.mp3","0002.mp3","0003.mp3","0004.mp3","0005.mp3","0006.mp3"};
  for(int i=0;i<6;i++)snprintf(docNomes[docTotal++],37,"%s",base[i]);
  snprintf(docNomes[docTotal++],37,"0101.mp3");
  docOK=true;return;
 }
 if(!desktopMountSD())return;
 File dir=SD.open(docPastas[docFonte-1]);
 if(!dir||!dir.isDirectory()){dir.close();return;}
 docOK=true;
 for(File entry=dir.openNextFile();entry;entry=dir.openNextFile()){
  if(docTotal>=DOC_MAX){docLimit=true;entry.close();break;}
  const char* n=entry.name();const char* slash=strrchr(n,'/');if(slash)n=slash+1;
  snprintf(docNomes[docTotal++],37,"%s%.30s",entry.isDirectory()?"[DIR] ":"",n);
  entry.close();
 }dir.close();
}
static int menuVolumeDirecao=0;
static unsigned long menuVolumeProximo=0;
static bool menuVolumeSegurando=false;
static char menuSSID[40],menuRSSI[30],menuIP[32],menuDNS1[24],menuDNS2[24];
static char menuHora[24],menuData[72],menuData2[24];
static unsigned long menuHeapLivre=0,menuHeapUsada=0;
static const char* menuItens[]={"Meu computador","Proteção de Tela","Controle de volume","Rede Wi-Fi","Data e hora","Sobre o Mini PC","Reiniciar","Desligar"};
static const char* saverItens[]={"Tubos 3D","Campo de estrelas","Mystify","Retro Desktop","Janderled 3D","Video MJPEG"};
static void menuDados(){
 bool online=WiFi.status()==WL_CONNECTED;
 if(online){
  snprintf(menuSSID,sizeof(menuSSID),"SSID: %.32s",WiFi.SSID().c_str());
  snprintf(menuRSSI,sizeof(menuRSSI),"Sinal: %ld dBm",(long)WiFi.RSSI());
  snprintf(menuIP,sizeof(menuIP),"IP: %s",WiFi.localIP().toString().c_str());
  snprintf(menuDNS1,sizeof(menuDNS1),"DNS 1: %s",WiFi.dnsIP(0).toString().c_str());
  snprintf(menuDNS2,sizeof(menuDNS2),"DNS 2: %s",WiFi.dnsIP(1).toString().c_str());
 }else{snprintf(menuSSID,sizeof(menuSSID),"SSID: %.32s",WIFI_SSID[0]?WIFI_SSID:"--");strcpy(menuRSSI,"Sinal: desconectado");strcpy(menuIP,"IP: --");strcpy(menuDNS1,"DNS 1: --");strcpy(menuDNS2,"DNS 2: --");}
 time_t now=time(nullptr);struct tm local;
 static const char* dias[]={"domingo","segunda-feira","terça-feira","quarta-feira","quinta-feira","sexta-feira","sábado"};
 static const char* meses[]={"janeiro","fevereiro","março","abril","maio","junho","julho","agosto","setembro","outubro","novembro","dezembro"};
 if(now>=1704067200 && localtime_r(&now,&local)){
  strftime(menuHora,sizeof(menuHora),"%H:%M:%S",&local);
  snprintf(menuData,sizeof(menuData),"%s, %d de %s",dias[local.tm_wday],local.tm_mday,meses[local.tm_mon]);
  snprintf(menuData2,sizeof(menuData2),"de %d",local.tm_year+1900);
 }else{strcpy(menuHora,"--:--:--");strcpy(menuData,"Aguardando sincronização NTP");menuData2[0]=0;}
 menuHeapLivre=ESP.getFreeHeap();unsigned long total=ESP.getHeapSize();menuHeapUsada=total>=menuHeapLivre?total-menuHeapLivre:0;
}
// CP437 para os acentos existentes; til e cedilha desenhados explicitamente.
static void menuTexto(Adafruit_GFX &g,int x,int y,const char* s,uint16_t c=0,int size=1){
 g.setTextWrap(false);g.setTextSize(size);g.setTextColor(c);g.cp437(true);
 while(*s){
  uint8_t ch=(uint8_t)*s++; const uint8_t* glyph=nullptr;
  static const uint8_t aT[]={0x0D,0x16,0x00,0x0E,0x01,0x0F,0x11,0x0F};
  static const uint8_t oT[]={0x0D,0x16,0x00,0x0E,0x11,0x11,0x11,0x0E};
  if(ch==0xC3 && *s){uint8_t b=(uint8_t)*s++;switch(b){
   case 0xA3:glyph=aT;break;case 0xB5:glyph=oT;break;
   case 0xA1:ch=160;break;case 0xA9:ch=130;break;case 0xAD:ch=161;break;case 0xB3:ch=162;break;case 0xBA:ch=163;break;case 0xA7:ch=135;break;case 0xA2:ch=131;break;case 0xAA:ch=136;break;case 0xB4:ch=147;break;case 0xA0:ch=133;break;case 0x81:ch=65;break;default:ch='?';break;}}
  if(glyph){for(int yy=0;yy<8;yy++)for(int xx=0;xx<5;xx++)if(glyph[yy]&(1<<(4-xx)))g.fillRect(x+xx*size,y+yy*size,size,size,c);}
  else {g.setCursor(x,y);g.write(ch);}
  x+=6*size;
 }
}
// Mesmas medidas para desenho, clique e atualizacao periodica.
static int janelaAltura(){switch(menuTela){case 11:return 216;case 2:return 184;case 8:return 190;case 9:return 216;case 10:return 158;case 3:return 190;case 4:return 120;case 5:return 144;case 6:return 108;default:return 132;}}
static int janelaY(){return (216-janelaAltura())/2;}
static int janelaX(){return menuTela==9?0:menuTela==11?8:22;}
static int janelaW(){return menuTela==9?320:menuTela==11?304:276;}
static const int menuY=42, menuW=210;
#include "mediaVisualizer.h"
// Copy at most n glyphs, never split a UTF-8 sequence; reserve dots on truncation.
static void mediaFit(char* dst,size_t cap,const char* src,int n){
 size_t used=0;int chars=0;const char* q=src;
 while(*q && chars<n){unsigned char c=(unsigned char)*q;int len=c<128?1:(c>=0xC2&&c<=0xDF?2:1);if(len==2&&(!q[1]||((unsigned char)q[1]&0xC0)!=0x80))len=1;
 if(used+len>=cap)break;for(int i=0;i<len;i++)dst[used++]=*q++;chars++;}
 if(*q&&n>=3){while(chars>n-3&&used){do{used--;}while(used&&((unsigned char)dst[used]&0xC0)==0x80);chars--;}
 if(used+3<cap){dst[used++]='.';dst[used++]='.';dst[used++]='.';}}
 dst[used]=0;
}
static void desenharMenuBloco(Adafruit_GFX &g,int ox,int oy){
 const uint16_t azul=0x1359,claro=0xD71F,creme=0xEF5B;
 auto txt=[&](int x,int y,const char* s,uint16_t c=0,int size=1){menuTexto(g,x-ox,y-oy,s,c,size);};
 auto rect=[&](int x,int y,int w,int h,uint16_t c){g.fillRect(x-ox,y-oy,w,h,c);};
 auto round=[&](int x,int y,int w,int h,int r,uint16_t c){g.fillRoundRect(x-ox,y-oy,w,h,r,c);};
 auto button=[&](int x,int y,int w,int h,const char* s){round(x,y,w,h,4,0x8CB4);round(x+1,y+1,w-2,h-2,3,0xFFFF);round(x+2,y+2,w-4,h-4,3,claro);txt(x+(w-(int)strlen(s)*6)/2,y+(h-8)/2,s,azul);};
 if(menuTela==1){
  round(0,menuY,menuW,174,5,azul);round(2,menuY+2,menuW-4,170,4,creme);
  round(2,menuY+2,menuW-4,24,4,0x237E);
  for(int i=4;i<22;i++)rect(2,menuY+2+i,menuW-4,1,tft.color565(18+i*2,65+i*2,185+i*2));
  round(7,menuY+5,18,17,3,0xFFFF);round(9,menuY+7,14,13,2,0x6DFF);txt(13,menuY+9,"J",azul);txt(32,menuY+7,"Janderled",0xFFFF,2);
  rect(3,menuY+26,menuW-6,114,0xFFFF);rect(menuW-25,menuY+26,22,114,0xD71F);
  const uint16_t iconColors[]={0x4DBF,0x7BEF,0xFDA0,0x35D9,0x7DFF,0x7BEF};const char* iconLetters[]={"M","P","V","W","H","i"};
  for(int i=0;i<6;i++){int y=menuY+27+i*18;round(8,y+2,12,12,2,iconColors[i]);txt(11,y+4,iconLetters[i],0xFFFF);txt(26,y+4,menuItens[i]);g.drawFastHLine(4-ox,y+17-oy,menuW-29,0xE71C);}
  round(3,menuY+140,menuW-6,32,3,azul);round(9,menuY+148,14,14,2,0xFCA0);round(109,menuY+148,14,14,2,0xE986);txt(13,menuY+151,"R",0xFFFF);txt(113,menuY+151,"X",0xFFFF);txt(28,menuY+151,"Reiniciar",0xFFFF);txt(128,menuY+151,"Desligar",0xFFFF);
 }else{
  const int x=janelaX(),y=janelaY(),w=janelaW(),h=janelaAltura();
  round(x,y,w,h,5,azul);round(x+2,y+2,w-4,h-4,4,creme);
  round(x+2,y+2,w-4,21,4,0x237E);
  for(int i=4;i<19;i++)rect(x+2,y+2+i,w-4,1,tft.color565(14+i*3,65+i*3,185+i*3));
  const char* titulo=menuTela==11?"Media Player":menuTela==8?"Meus documentos":menuTela==9?"Retro Portal - Offline":menuTela==10?"Lixeira":menuItens[menuTela-2];
  txt(x+8,y+8,titulo,0xFFFF);round(x+w-20,y+5,14,14,3,0xD904);txt(x+w-16,y+8,"X",0xFFFF);
  rect(x+4,y+23,w-8,h-43,0xFFFF);char b[64];
  const int tx=x+10, ty=y+29;
  switch(menuTela){
   case 11: {
    using namespace MediaPlayer;
    rect(x+4,y+23,w-8,h-43,0xC65C);
    round(x+8,y+27,w-16,119,5,0x294B);round(x+10,y+29,w-20,115,4,0x08A5);
    mediaFit(b,sizeof(b),count?tracks[selected].artist:"Sem musicas",23);
    txt(x+14,y+31,b,0xFAAA,2);txt(x+15,y+31,b,0xFAAA,2);
    mediaFit(b,sizeof(b),count?tracks[selected].title:"Envie musicas.txt pelo SD Manager",46);txt(x+14,y+49,b,0xFFFF);
    snprintf(b,sizeof(b),"Faixa %02d/%02d %s",count?selected+1:0,count,playing?"PLAY":paused?"PAUSE":"STOP");txt(x+14,y+60,b,0xADDF);
    uint32_t sec=elapsed()/1000;unsigned total=count?tracks[selected].seconds:0;
    if(total)snprintf(b,sizeof(b),"%02lu:%02lu/%02u:%02u",(unsigned long)(sec/60),(unsigned long)(sec%60),total/60,total%60);
    else snprintf(b,sizeof(b),"%02lu:%02lu/--:--",(unsigned long)(sec/60),(unsigned long)(sec%60));txt(x+140,y+60,b,0xFFFF);
    rect(x+228,y+60,58,5,0x4208);if(total)rect(x+228,y+60,(int)(58UL*min(sec,(uint32_t)total)/total),5,0x2DFF);
    MediaViz::draw(g,x+14-ox,y+72-oy,w-28,59,playing);
    txt(x+14,y+135,"Spectrum Analyzer",0xADDF);
    txt(x+130,y+135,MediaViz::names[MediaViz::mode],0xFFFF);
    button(x+244,y+132,20,13,"<");button(x+268,y+132,20,13,">");
    button(x+9,y+149,50,18,"|<<");button(x+63,y+149,65,18,playing?"Pause":"Play");button(x+132,y+149,50,18,"Stop");button(x+186,y+149,50,18,">>|");button(x+240,y+149,55,18,"Ler SD");
    button(x+9,y+171,61,16,shuffle?"Aleat*":"Aleat");button(x+74,y+171,61,16,repeat?"Repet*":"Repet");button(x+143,y+171,26,16,"-");snprintf(b,sizeof(b),"Vol %02d",configVolume);txt(x+176,y+175,b,azul);button(x+221,y+171,26,16,"+");
    mediaFit(b,sizeof(b),message,46);txt(x+10,y+189,b,azul);txt(x+10,y+201,"Efeitos simulados",0x4208);break;
   }
   case 2:
    txt(tx,ty,"ESP32 DevKit V1");snprintf(b,sizeof(b),"CPU: %u MHz",(unsigned)ESP.getCpuFreqMHz());txt(tx,ty+14,b);
    snprintf(b,sizeof(b),"RAM usada: %lu KB (heap)",menuHeapUsada/1024);txt(tx,ty+28,b);
    snprintf(b,sizeof(b),"RAM livre: %lu KB (heap)",menuHeapLivre/1024);txt(tx,ty+42,b);
    txt(tx,ty+56,"Mouse: Janderled Mini Mouse");
    txt(tx,ty+70,audioDisponivel?"DFPlayer: conectado":"DFPlayer: indisponivel");
    snprintf(b,sizeof(b),"Flash: %lu MB | ILI9488 480x320",(unsigned long)(ESP.getFlashChipSize()/1048576));txt(tx,ty+84,b);
    if(menuSDOK)snprintf(b,sizeof(b),"SD video: %lu MB",menuSDMB);else snprintf(b,sizeof(b),"SD video: %s",biosSd()?"indisponivel":"desativado");txt(tx,ty+98,b);
    txt(tx,ty+112,WiFi.status()==WL_CONNECTED?"Wi-Fi: conectado | V2.6.4":"Wi-Fi: offline | V2.6.4");break;
   case 3:
    for(int i=0;i<=TOTAL_PROTETORES;i++){int by=y+26+i*16;int id=i==0?PROTETOR_AUTO:i-1;
     round(x+12,by,w-24,14,3,0x8CB4);round(x+13,by+1,w-26,12,2,configSaver==id?0xADDF:claro);
     g.drawCircle(x+21-ox,by+7-oy,4,azul);if(configSaver==id)g.fillCircle(x+21-ox,by+7-oy,2,azul);
     txt(x+31,by+3,i==0?"Alternar todos":saverItens[i-1]);}
    snprintf(b,sizeof(b),"Aguardar: %lu s",configEspera);button(x+12,y+141,126,15,b);button(x+146,y+141,118,15,"Visualizar");break;
   case 4:
    snprintf(b,sizeof(b),"Volume: %d / 30",menuVolume);txt(tx,ty,b,azul,2);round(x+12,y+49,w-24,9,3,0xC618);if(menuVolume)rect(x+15,y+52,(w-30)*menuVolume/30,3,0x345F);
    button(x+32,y+63,85,19,"-");button(x+w-117,y+63,85,19,"+");txt(tx,y+87,audioDisponivel?"DFPlayer conectado":"DFPlayer indisponível");break;
   case 5: txt(tx,ty,menuSSID);txt(tx,ty+15,menuRSSI);txt(tx,ty+30,"Wi-Fi 2.4 GHz");txt(tx,ty+45,menuIP);txt(tx,ty+60,menuDNS1);txt(tx,ty+75,menuDNS2);break;
   case 6: txt(tx,y+27,"Hora local");txt(x+66,y+40,menuHora,azul,3);txt(tx,y+66,menuData);txt(tx,y+76,menuData2);break;
   case 7: txt(tx,ty,"Mini Retro PC",azul,2);txt(tx,ty+21,"Retro Desktop - Public Edition");txt(tx,ty+35,"V2.6.4 - ILI9488");txt(tx,ty+49,"Janderled - GrupoJC");txt(tx,ty+63,"Brasil - 2026");break;
   case 8: {
    button(x+7,y+26,65,15,"Audio");button(x+76,y+26,65,15,"Video");button(x+145,y+26,123,15,"Trocar pasta");
    txt(tx,y+44,docFonte==0?"/mp3 (lista prevista)":docPastas[docFonte-1],azul);
    if(!docOK)txt(tx,y+61,"SD/pasta indisponivel");
    else if(!docTotal)txt(tx,y+61,"Pasta vazia");
    for(int i=0;i<DOC_ROWS&&docPagina*DOC_ROWS+i<docTotal;i++){
     int by=y+56+i*12;rect(tx,by+1,7,8,0xBDF7);txt(tx+11,by,docNomes[docPagina*DOC_ROWS+i]);
    }
    button(x+7,y+154,30,14,"<");button(x+42,y+154,30,14,">");
    snprintf(b,sizeof(b),"%d%s arq. | %d/%d",docTotal,docLimit?"+":"",docPagina+1,max(1,(docTotal+DOC_ROWS-1)/DOC_ROWS));txt(x+80,y+157,b,azul);break;
   }
   case 9: {
    rect(x+4,y+23,w-8,13,creme);txt(x+8,y+26,"Arquivo Editar Exibir Favoritos Ajuda");
    rect(x+4,y+36,w-8,20,creme);
    const int bx=x+9,by=y+38;
    for(int i=0;i<5;i++)round(bx+i*31,by,27,15,3,0xE71C);
    g.fillTriangle(bx+4-ox,by+7-oy,bx+13-ox,by+2-oy,bx+13-ox,by+12-oy,0x34A6);rect(bx+12,by+5,10,5,0x34A6);
    g.fillTriangle(bx+52-ox,by+7-oy,bx+43-ox,by+2-oy,bx+43-ox,by+12-oy,0xA514);rect(bx+35,by+5,10,5,0xA514);
    txt(bx+70,by+4,"X",0xC904);txt(bx+99,by+4,"R",0x34A6);
    g.fillTriangle(bx+128-ox,by+7-oy,bx+137-ox,by-oy,bx+146-ox,by+7-oy,0xA345);rect(bx+131,by+7,12,7,0xA345);
    txt(x+177,y+42,"Portal offline",azul);
    rect(x+4,y+56,w-8,15,creme);txt(x+8,y+59,"Endereco:");rect(x+65,y+57,w-72,12,0xFFFF);txt(x+68,y+59,"retro://local",azul);
    // Renderiza somente os pixels da imagem dentro do bloco do cursor.
    const int px=x+6,py=y+72;
    for(int iy=max(0,oy-py);iy<min(126,oy+g.height()-py);iy++)
      for(int ix=max(0,ox-px);ix<min(308,ox+g.width()-px);ix++)
        g.drawPixel(px+ix-ox,py+iy-oy,pgm_read_word(&iePortal[iy*308+ix]));
    txt(x+7,y+202,"Concluido | Offline",0x4208);break;
   }
   case 10: {
    const char* nomes[]={"foto_antiga.bmp","audio_teste.wav","texto1.txt","desktop.ini","rascunho.doc"};
    txt(tx,ty,"Nome                         Tipo",azul);
    for(int i=0;i<5;i++){int by=ty+15+i*13;rect(tx,by,7,9,0xBDF7);txt(tx+11,by,nomes[i]);txt(x+190,by,i==0?"Imagem":i==1?"Audio":"Arquivo");}
    txt(tx,ty+83,"5 objetos (simulados)",azul);break;
   }
  }
  button(x+w-64,y+h-17,57,13,menuTela==11?"Minimizar":"Voltar");
 }
}
static void abrirMenu(int tela,bool desktop=false){
 menuTela=tela;menuOrigemDesktop=desktop;menuVolumeSegurando=false;menuDados();
 if(tela==11 && !MediaPlayer::active())MediaPlayer::load();
 if(tela==2){menuSDOK=desktopMountSD();menuSDMB=menuSDOK?(unsigned long)(SD.cardSize()/1048576ULL):0;}
 if(tela==8){docFonte=0;carregarDocumentos();}
 renderDesktopRegion(0,0,320,216);
}
static void atualizarMenuPeriodico(){
 if(menuTela==11)renderDesktopRegion(janelaX()+12,janelaY()+59,janelaW()-24,10);
 if(menuTela==5){char antigo[sizeof(menuSSID)+sizeof(menuRSSI)+sizeof(menuIP)+sizeof(menuDNS1)+sizeof(menuDNS2)+8];snprintf(antigo,sizeof(antigo),"%s|%s|%s|%s|%s",menuSSID,menuRSSI,menuIP,menuDNS1,menuDNS2);menuDados();char novo[sizeof(antigo)];snprintf(novo,sizeof(novo),"%s|%s|%s|%s|%s",menuSSID,menuRSSI,menuIP,menuDNS1,menuDNS2);if(strcmp(antigo,novo))renderDesktopRegion(janelaX()+4,janelaY()+23,janelaW()-8,janelaAltura()-43);}
 if(menuTela==6){char antigo[24];strcpy(antigo,menuHora);menuDados();if(strcmp(antigo,menuHora))renderDesktopRegion(janelaX()+4,janelaY()+23,janelaW()-8,janelaAltura()-43);}
}
// Draw one narrow strip per loop. Mouse input takes priority; retain the
// phase until all strips are drawn. No extra framebuffer or SPI task.
static void atualizarVisualizador(bool mouseBusy){
 static int nextX=0;
 if(menuTela!=11||!MediaPlayer::playing){nextX=0;return;}
 if(mouseBusy)return;
 const int w=janelaW()-28;
 if(nextX==0&&!MediaViz::advance(millis()))return;
 const int chunk=min(40,w-nextX);
 renderDesktopRegion(janelaX()+14+nextX,janelaY()+72,chunk,59);
 nextX+=chunk;if(nextX>=w)nextX=0;
}
static int menuDeltaVolume(int x,int y){int a=janelaX(),b=janelaY();return menuTela==4&&y>=b+63&&y<b+82?(x>=a+32&&x<a+117?-1:x>=a+janelaW()-117&&x<a+janelaW()-32?1:0):0;}
static void menuAlterarVolume(int delta){int novo=constrain(menuVolume+delta,0,30);if(novo==menuVolume)return;menuVolume=novo;registrarVolume(novo);audioVolume(menuVolume);renderDesktopRegion(janelaX()+4,janelaY()+23,janelaW()-8,38);}
static void menuRepetirVolume(int x,int y,bool pressed,unsigned long agora){
 if(!pressed||menuDeltaVolume(x,y)!=menuVolumeDirecao){menuVolumeSegurando=false;return;}
 if(menuVolumeSegurando&&(int32_t)(agora-menuVolumeProximo)>=0){menuVolumeProximo=agora+140UL;menuAlterarVolume(menuVolumeDirecao);}
}
static bool menuClique(int x,int y){
 if(y>=219){if(x>=285){abrirMenu(6);return true;}if(x>=258&&x<285){abrirMenu(5);return true;}if(x>=236&&x<258){abrirMenu(4);return true;}}
 if(!menuTela)return false;
 if(menuTela==1){
  if(x<0||x>=menuW||y<menuY||y>=216){abrirMenu(0);return true;}
  if(y>=menuY+27&&y<menuY+135){int n=(y-menuY-27)/18;if(n<6)abrirMenu(n+2);}
  else if(y>=menuY+140&&y<216){if(x<105){menuTela=0;reiniciarPC();}else{menuTela=0;desligarWindows();}}
 }else{
  int a=janelaX(),b=janelaY(),w=janelaW(),h=janelaAltura();
  if(x<a||x>=a+w||y<b||y>=b+h){abrirMenu(0);return true;}
  if(menuTela==11){
   using namespace MediaPlayer;
   if(x>=a+w-20&&x<a+w-6&&y>=b+5&&y<b+19){stop();abrirMenu(0);return true;}
   if(x>=a+w-64&&x<a+w-7&&y>=b+h-17&&y<b+h-4){abrirMenu(0);return true;}
   int px=x-a,py=y-b;
   if(py>=132&&py<145){if(px>=244&&px<264)MediaViz::change(-1);else if(px>=268&&px<288)MediaViz::change(1);}
   else if(py>=149&&py<167){if(px>=9&&px<59)step(-1);else if(px>=63&&px<128)toggle();else if(px>=132&&px<182)stop();else if(px>=186&&px<236)step(1);else if(px>=240&&px<295)load();}
   else if(py>=171&&py<187){if(px>=9&&px<70)shuffle=!shuffle;else if(px>=74&&px<135)repeat=!repeat;else if(px>=143&&px<169)volume(-1);else if(px>=221&&px<247)volume(1);menuVolume=configVolume;}
   renderDesktopRegion(a,b,w,h);return true;
  }
  if((x>=a+w-20&&x<a+w-6&&y>=b+5&&y<b+19)||(x>=a+w-64&&x<a+w-7&&y>=b+h-17&&y<b+h-4)){abrirMenu(menuOrigemDesktop?0:1);return true;}
  if(menuTela==9){
   if(y>=b+38&&y<b+53&&x>=a+102&&x<a+164)renderDesktopRegion(a,b,w,h);
   return true;
  }
  if(menuTela==8){
   if(y>=b+26&&y<b+41){if(x>=a+7&&x<a+72)docFonte=0;else if(x>=a+76&&x<a+141)docFonte=1;else if(x>=a+145&&x<a+268)docFonte=docFonte==0?1:docFonte%5+1;else return true;carregarDocumentos();renderDesktopRegion(a,b,w,h);}
   else if(y>=b+154&&y<b+168){if(x>=a+7&&x<a+37&&docPagina>0)docPagina--;else if(x>=a+42&&x<a+72&&(docPagina+1)*DOC_ROWS<docTotal)docPagina++;renderDesktopRegion(a,b,w,h);}
   return true;
  }
  if(menuTela==3){
   if(x>=a+12&&x<a+w-12&&y>=b+26&&y<b+26+(TOTAL_PROTETORES+1)*16){int n=(y-b-26)/16;if((y-b-26)%16<14){selecionarSaver(n==0?PROTETOR_AUTO:n-1);renderDesktopRegion(a,b,w,h);}return true;}
   if(y>=b+141&&y<b+156){if(x>=a+12&&x<a+138){trocarEspera();renderDesktopRegion(a,b,w,h);}else if(x>=a+146&&x<a+264){menuTela=0;iniciarProtetorEscolhido(configSaver==PROTETOR_AUTO?0:configSaver);}return true;}
  }
  int delta=menuDeltaVolume(x,y);if(delta){menuAlterarVolume(delta);menuVolumeDirecao=delta;menuVolumeSegurando=true;menuVolumeProximo=millis()+350UL;}
 }
 return true;
}
