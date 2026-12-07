#pragma once
// V2.6.0: player via UART DFPlayer. Catalogo /musicas.txt no SD do LCD.
namespace MediaPlayer {
static constexpr int MAX_TRACKS=64;
struct Track {uint8_t id; uint16_t seconds; char artist[33]; char title[49];};
static Track tracks[MAX_TRACKS];
static int count=0, selected=0;
static bool playing=false, paused=false, shuffle=false, repeat=false;
static uint32_t startedAt=0, accumulated=0, commandAt=0;
static const char* message="Carregue /musicas.txt via Wi-Fi";
static bool active(){return playing||paused;}
static uint32_t elapsed(){return accumulated+(playing?millis()-startedAt:0);}
static void stop(){if(active()&&audioDisponivel)audioStop();playing=paused=false;accumulated=0;inicioDesktop=millis();message="Parado";}
static void drain(){if(!audioDisponivel)return;for(int i=0;i<8&&dfPlayer.available();i++){dfPlayer.readType();dfPlayer.read();}}
static bool numeric(const char* s,unsigned maxValue,unsigned &out){if(!*s)return false;out=0;for(;*s;s++){if(*s<'0'||*s>'9')return false;out=out*10+(*s-'0');if(out>maxValue)return false;}return true;}
static void load(){
 if(active()){message="Pare antes de atualizar a lista";return;}
 count=0;selected=0;accumulated=0;
 if(!desktopMountSD()){message="SD do display indisponivel";return;}
 File f=SD.open("/musicas.txt",FILE_READ);if(!f||f.isDirectory()){f.close();message="Envie /musicas.txt via Wi-Fi";return;}
 char line[160];int len=0;bool overflow=false;unsigned rejected=0;size_t bytes=0;
 // Limite de leitura protege o loop de arquivos incorretos ou muito grandes.
 while(f.available()&&count<MAX_TRACKS&&bytes<16384){
  int c=f.read();if(c<0)break;bytes++;
  if(c!='\n'&&c!='\r'){if(len<(int)sizeof(line)-1)line[len++]=(char)c;else overflow=true;if(f.available())continue;}
  line[len]=0;char* p=line;if(len>=3&&(uint8_t)p[0]==0xEF&&(uint8_t)p[1]==0xBB&&(uint8_t)p[2]==0xBF)p+=3;
  if(*p&&*p!='#'){
   char *b=strchr(p,'|'),*a=b?strchr(b+1,'|'):nullptr,*t=a?strchr(a+1,'|'):nullptr;
   if(!overflow&&b&&a&&t){*b++=0;*a++=0;*t++=0;unsigned id=0,secs=0;bool duplicate=false;
    if(numeric(p,255,id)&&id&&numeric(b,65535,secs)&&*t&&!strchr(t,'|')){
     for(int i=0;i<count;i++)if(tracks[i].id==id)duplicate=true;
     if(!duplicate){Track &r=tracks[count++];r.id=id;r.seconds=secs;snprintf(r.artist,sizeof(r.artist),"%s",a);snprintf(r.title,sizeof(r.title),"%s",t);}else rejected++;
    }else rejected++;
   }else rejected++;
  }
  len=0;overflow=false;yield();
 }
 f.close();message=count?(rejected?"Lista carregada (linhas ignoradas)":"Pronto para reproduzir"):"Catalogo vazio ou invalido";
 Serial.printf("WMP: %d faixas, %u linhas invalidas\n",count,rejected);
}
static void play(int index){
 if(!count){message="Envie /musicas.txt via Wi-Fi";return;}
 if(!audioDisponivel||!biosAudio()){message="Audio indisponivel ou desativado";return;}
 // playFolder seleciona a nova faixa diretamente, sem STOP seguido de PLAY.
 drain();selected=constrain(index,0,count-1);
 audioMusic(tracks[selected].id);startedAt=commandAt=millis();accumulated=0;playing=true;paused=false;message="Reproduzindo";
 Serial.printf("WMP: /02/%03u.mp3\n",(unsigned)tracks[selected].id);
}
static void toggle(){if(playing){accumulated=elapsed();audioPause();playing=false;paused=true;message="Pausado";}else if(paused){audioResume();startedAt=commandAt=millis();playing=true;paused=false;message="Reproduzindo";}else play(selected);}
static int nextIndex(int dir){if(count<2)return 0;if(shuffle&&dir>0)return (selected+1+random(count-1))%count;return (selected+dir+count)%count;}
static void step(int dir){if(!count)return;int n=nextIndex(dir);if(active())play(n);else{selected=n;accumulated=0;message="Faixa selecionada";}}
static bool onEvent(uint8_t type,int value){
 if(!active())return false;
 if(type==DFPlayerPlayFinished&&playing){if(millis()-commandAt<1200UL)return true;
  // O numero retornado varia entre modulos: nao usar como ID de pasta.
  if(count&&(shuffle||selected<count-1||repeat))play(nextIndex(1));else{stop();message="Lista finalizada";}return true;
 }
 if(type==DFPlayerError){Serial.printf("WMP erro DFPlayer: %d\n",value);if(value==FileIndexOut||value==FileMismatch||value==Busy||millis()-commandAt>=1200UL){stop();message="Erro DFPlayer: confira o SD /02";}return true;}
 return false;
}
static void volume(int delta){int v=constrain(configVolume+delta,0,30);if(v!=configVolume){registrarVolume(v);audioVolume(v);}}
// Icon at the former recycle-bin position, logical 320x240.
static void icon(Adafruit_GFX &g,int ox,int oy){
 const int x=18-ox,y=155-oy;
 g.fillCircle(x+14,y+13,13,0xC618);g.drawCircle(x+14,y+13,12,0xFFFF);
 g.fillCircle(x+14,y+13,10,0x237F);g.fillTriangle(x+11,y+7,x+11,y+19,x+21,y+13,0xFFFF);
 g.setTextWrap(false);g.setTextSize(1);
 g.setTextColor(0);g.setCursor(18-ox,183-oy);g.print("Media");g.setCursor(15-ox,192-oy);g.print("Player");
 g.setTextColor(0xFFFF);g.setCursor(17-ox,182-oy);g.print("Media");g.setCursor(14-ox,191-oy);g.print("Player");
}
}
