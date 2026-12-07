#pragma once
// Janderled Mini Mouse - cinco contatos ativos em LOW.
#define MOUSE_UP 5
#define MOUSE_DOWN 14
#define MOUSE_LEFT 15
#define MOUSE_RIGHT 12
#define MOUSE_CLICK 4
static const uint8_t mousePins[]={MOUSE_UP,MOUSE_DOWN,MOUSE_LEFT,MOUSE_RIGHT,MOUSE_CLICK};
static const char* mouseLabels[]={"UP - D5","DWN - D14","LFT - D15","RHT - D12","RST - D4"};
static bool mouseRaw[5],mouseStable[5];
static unsigned long mouseChanged[5];
static bool mouseBloqueado=false, mouseMovendo=false;
static unsigned long mouseUltimo=0, mouseInicioMov=0, mouseUltimoClique=0;
static int mouseX=160,mouseY=120,mouseSelecionado=-1,mouseAlvoAnterior=-1;
static bool mouseCliqueAnterior=false;
static uint32_t mouseLastInput=0;
static bool mouseEmUso(){return (uint32_t)(millis()-mouseLastInput)<120UL;}
// Coordenadas dos icones no desktop aprovado (320 x 240).
static const int mouseAreas[5][4]={{3,1,58,50},{3,51,58,51},{3,103,58,50},{3,153,58,48},{0,216,77,24}};
static const char* mouseAlvos[]={"Meu computador","Meus documentos","Portal offline","Media Player","Iniciar"};
// Cursor 12 x 18: B = contorno preto, W = branco, ponto transparente.
static const char mouseCursor[18][13]={
 "B...........","BB..........","BWB.........","BWWB........",
 "BWWWB.......","BWWWWB......","BWWWWWB.....","BWWWWWWB....",
 "BWWWWWWWB...","BWWWWWWWWB..","BWWWWWWWWWB.","BWWWWWBBBBBB",
 "BWWBWWB.....","BWB.BWWB....","BB..BWWB....","B....BWWB...",
 ".....BWWB...","......BB...."};
// Buffer pequeno, nao usa PSRAM nem le pixels do LCD.
static GFXcanvas16 mouseCanvas(40,32);
static uint16_t mouseLinha[40];
static bool mouseIntersect(int x,int y,int w,int h,int a,int b,int c,int d){
  return x<a+c && a<x+w && y<b+d && b<y+h;
}
static void renderDesktopRegion(int x,int y,int w,int h){
  int x1=max(0,x),y1=max(0,y),x2=min(320,x+w),y2=min(240,y+h);
  if(x1>=x2||y1>=y2||!mouseCanvas.getBuffer())return;
  for(int yy=y1;yy<y2;yy+=32)for(int xx=x1;xx<x2;xx+=40){
    int tw=min(40,x2-xx),th=min(32,y2-yy);
    uint16_t* buf=mouseCanvas.getBuffer();
    for(int j=0;j<th;j++)for(int i=0;i<tw;i++)buf[j*40+i]=pgm_read_word(&xpDesktop[(yy+j)*320+xx+i]);
    if(mouseIntersect(xx,yy,tw,th,258,219,62,20))desenharRelogioBloco(mouseCanvas,xx,yy);
    if(mouseIntersect(xx,yy,tw,th,3,153,58,48))MediaPlayer::icon(mouseCanvas,xx,yy);
    if(mouseSelecionado>=0){
      const int* a=mouseAreas[mouseSelecionado];
      if(mouseIntersect(xx,yy,tw,th,a[0],a[1],a[2],a[3])){
        mouseCanvas.drawRect(a[0]-xx,a[1]-yy,a[2],a[3],ILI9341_WHITE);
        mouseCanvas.drawRect(a[0]+1-xx,a[1]+1-yy,a[2]-2,a[3]-2,0x329F);
      }
    }
    if(menuTela && mouseIntersect(xx,yy,tw,th,0,0,320,216)) desenharMenuBloco(mouseCanvas,xx,yy);
    if(mouseIntersect(xx,yy,tw,th,mouseX,mouseY,12,18)){
      for(int j=0;j<18;j++)for(int i=0;i<12;i++){
        char c=mouseCursor[j][i];if(c!='.')mouseCanvas.drawPixel(mouseX+i-xx,mouseY+j-yy,c=='W'?ILI9341_WHITE:ILI9341_BLACK);
      }
    }
    // Compose at physical resolution: retain native art under unchanged logical pixels.
    // Existing overlays and hitboxes remain in logical coordinates.
    const int px0=xx*3/2,px1=(xx+tw)*3/2,py0=yy*4/3,py1=(yy+th)*4/3;
    uint16_t nativeRow[60];
    tft.beginNativeTile(px0,py0,px1-px0,py1-py0);
    for(int py=py0;py<py1;py++){
      const int ly=((py+1)*3-1)/4;
      for(int px=px0;px<px1;px++){
        const int lx=((px+1)*2-1)/3;
        uint16_t c=buf[(ly-yy)*40+lx-xx];
        const bool cursorHere=lx>=mouseX&&lx<mouseX+12&&ly>=mouseY&&ly<mouseY+18&&mouseCursor[ly-mouseY][lx-mouseX]!='.';
        if(!cursorHere){
          if(menuTela==9 && lx>=6&&lx<314&&ly>=72&&ly<198 && c==pgm_read_word(&iePortal[(ly-72)*308+lx-6]))
            c=pgm_read_word(&iePortalNative[(py-96)*462+px-9]);
          else if(!(menuTela && ly<216 && (menuTela==1 || (lx>=janelaX()&&lx<janelaX()+janelaW()&&ly>=janelaY()&&ly<janelaY()+janelaAltura()))) && !(ly>=219&&lx>=258) && c==pgm_read_word(&xpDesktop[ly*320+lx]))
            c=pgm_read_word(&xpDesktopNative[py*480+px]);
        }
        nativeRow[px-px0]=c;
      }
      tft.nativeTileRow(nativeRow,px1-px0);
    }
    tft.endNativeTile();
  }
}
static void iniciarMouse(){
  for(int i=0;i<5;i++){pinMode(mousePins[i],INPUT_PULLUP);mouseRaw[i]=mouseStable[i]=digitalRead(mousePins[i]);mouseChanged[i]=millis();}
  Serial.println("Janderled Mini Mouse: COM - GND / UP - D5 / DWN - D14 / LFT - D15 / RHT - D12 / RST - D4");
  if(!mouseCanvas.getBuffer())Serial.println("Mouse: falha ao alocar buffer grafico.");
}
static void prepararMouseDesktop(){
  menuTela=0; menuOrigemDesktop=false; menuVolumeSegurando=false; mouseX=160;mouseY=120;mouseSelecionado=-1;mouseMovendo=false;mouseCliqueAnterior=false;
  mouseBloqueado=false;
  for(int i=0;i<5;i++)if(digitalRead(mousePins[i])==LOW||mouseStable[i]==LOW)mouseBloqueado=true;
}
static void desenharMouse(){renderDesktopRegion(mouseX,mouseY,12,18);}
static void mouseRedesenharAlvo(int n){if(n>=0){const int* a=mouseAreas[n];renderDesktopRegion(a[0],a[1],a[2],a[3]);}}
static void mouseClicar(unsigned long agora){
  if(menuClique(mouseX,mouseY)) {mouseCliqueAnterior=false;return;}
  int alvo=-1;
  for(int i=0;i<5;i++){const int* a=mouseAreas[i];if(mouseIntersect(mouseX,mouseY,1,1,a[0],a[1],a[2],a[3])){alvo=i;break;}}
  if(alvo==4){abrirMenu(1);mouseCliqueAnterior=false;return;}
  bool duplo=alvo>=0 && mouseCliqueAnterior && alvo==mouseAlvoAnterior && agora-mouseUltimoClique<=400UL;
  int antigo=mouseSelecionado;mouseSelecionado=alvo;
  if(antigo!=alvo){mouseRedesenharAlvo(antigo);mouseRedesenharAlvo(alvo);}
  Serial.print("RST - D4 | ");Serial.print(duplo?"DUPLO CLIQUE":"CLIQUE");
  Serial.print(" | ");Serial.println(alvo>=0?mouseAlvos[alvo]:"Desktop");
  mouseCliqueAnterior=!duplo;mouseAlvoAnterior=alvo;mouseUltimoClique=agora;
  if(duplo && alvo==3){abrirMenu(11,true);return;}
  if(duplo && alvo>=0 && alvo<3){
    const int telas[]={2,8,9};
    abrirMenu(telas[alvo],true);
  }
}
static void atualizarMouse(){
  unsigned long agora=millis();bool pressionado=false, clique=false;
  for(int i=0;i<5;i++){
    bool r=digitalRead(mousePins[i]);
    if(r!=mouseRaw[i]){mouseRaw[i]=r;mouseChanged[i]=agora;}
    if(r!=mouseStable[i] && agora-mouseChanged[i]>=18UL){
      mouseStable[i]=r;
      if(r==LOW){Serial.print(mouseLabels[i]);Serial.println(" - PRESSIONADO");if(i==4)clique=true;}
    }
    if(mouseStable[i]==LOW)pressionado=true;
    if(r==LOW||mouseStable[i]==LOW)mouseLastInput=agora;
  }
  if(estadoAtual==ESTADO_PROTETOR){
    if(mouseBloqueado){if(!pressionado)mouseBloqueado=false;return;}
    if(pressionado){mostrarDesktop();mouseBloqueado=true;}return;
  }
  if(estadoAtual!=ESTADO_DESKTOP)return;
  if(pressionado)inicioDesktop=agora;
  if(mouseBloqueado){if(!pressionado)mouseBloqueado=false;return;}
  int dx=(mouseStable[3]==LOW)-(mouseStable[2]==LOW);
  int dy=(mouseStable[1]==LOW)-(mouseStable[0]==LOW);
  if(dx||dy){
    if(!mouseMovendo){mouseMovendo=true;mouseInicioMov=agora;mouseUltimo=agora-16UL;}
    if(agora-mouseUltimo>=16UL){
      mouseUltimo=agora;unsigned long dur=agora-mouseInicioMov;
      int vel=dur<100?2:dur<300?4:dur<600?6:8;
      int ox=mouseX,oy=mouseY;
      mouseX=constrain(mouseX+dx*vel,0,319);mouseY=constrain(mouseY+dy*vel,0,239);
      if(ox!=mouseX||oy!=mouseY)renderDesktopRegion(min(ox,mouseX),min(oy,mouseY),12+abs(ox-mouseX),18+abs(oy-mouseY));
    }
  }else mouseMovendo=false;
  if(clique)mouseClicar(agora);
  if(estadoAtual==ESTADO_DESKTOP)menuRepetirVolume(mouseX,mouseY,mouseStable[4]==LOW,agora);
}
