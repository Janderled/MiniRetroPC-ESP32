#pragma once
// MJPEG raw: JPEG baseline concatenados, 320x240, 15 FPS, audio MP3 opcional por ID.
#include <new>
#include "johnnyIndex.h"
namespace JohnnyVideo {
static constexpr size_t MAX_JPEG=65536;
static constexpr uint32_t SD_TEST_HZ=4000000UL;
static constexpr uint32_t FRAME_US=1000000UL/15;
static bool mounted=false,active=false;
static JPEGDEC* decoder=nullptr;
static uint8_t* jpg=nullptr;
static uint8_t* input=nullptr;
static File clip;
static int pos=0,len=0;
static uint32_t nextFrame=0, born=0, playbackStart=0;
static unsigned long sourceFrames=0, dropped=0;
static String lastPath;
static unsigned long frames=0;
static unsigned int failures=0;
static uint32_t retryAt=0;
static bool soundStarted=false;
static uint32_t reportAt=0, reportFrames=0;
static constexpr uint32_t SKIP_BUDGET_US=400000UL;
static constexpr unsigned MAX_SKIP_PER_TICK=20;
static uint32_t bytesFetched=0, johnnyLcdHz=20000000UL;
static const JohnnyClipIndex* clipIndex=nullptr;
// Cache de assinaturas RGB565 dos blocos logicos de 8x8.
// 1200 assinaturas + 1200 flags = 6000 bytes; sem framebuffer completo.
static uint32_t tileHash[30][40];
static uint8_t tileValid[30][40];
static uint32_t tilesSent=0, tilesSkipped=0;
static bool unalignedDraw=false;
static void invalidateTiles(){memset(tileValid,0,sizeof(tileValid));}
static uint32_t hashTile(const uint16_t* p,int stride){
 uint32_t h=2166136261UL;
 for(int y=0;y<8;y++)for(int x=0;x<8;x++)h=(h^p[y*stride+x])*16777619UL;
 return h;
}
static int indexedFrame(unsigned long frame){
 if(!clipIndex||frame>=clipIndex->count)return 0;
 uint32_t start=clipIndex->offsets[frame], end=clipIndex->offsets[frame+1];
 size_t n=end-start;
 if(n<4||n>MAX_JPEG)return -1;
 digitalWrite(TFT_CS,HIGH);
 if(clip.position()!=start && !clip.seek(start)){
  Serial.printf("Video INDEX: seek falhou, quadro=%lu offset=%lu\n",frame,(unsigned long)start);return -1;
 }
 size_t got=0;
 while(got<n){int r=clip.read(jpg+got,n-got);if(r<=0){Serial.printf("Video INDEX: leitura falhou, quadro=%lu bytes=%lu/%lu pos=%lu\n",frame,(unsigned long)got,(unsigned long)n,(unsigned long)clip.position());return -1;}got+=(size_t)r;}
 if(jpg[0]!=255||jpg[1]!=216||jpg[n-2]!=255||jpg[n-1]!=217){Serial.printf("Video INDEX: SOI/EOI invalido, quadro=%lu\n",frame);return -1;}
 return (int)n;
}
static void stopAudio(){if(soundStarted){pararSom();soundStarted=false;}}
static void unavailable(){tft.fillScreen(ILI9341_BLACK);tft.setTextSize(1);tft.setTextColor(ILI9341_WHITE);tft.setCursor(20,105);tft.println("Video: SD/video indisponivel");tft.setCursor(20,125);tft.println("Mova o mouse para sair.");}
// Nome numerico 0101.mjpeg -> /mp3/0101.mp3 no DFPlayer.
static void startAudio(const String& path){int slash=path.lastIndexOf('/');String n=path.substring(slash+1);int dot=n.lastIndexOf('.');if(dot!=4)return;for(int i=0;i<4;i++)if(n[i]<'0'||n[i]>'9')return;int id=n.substring(0,4).toInt();if(id>=100 && audioDisponivel && biosAudio()){tocarSom(id);soundStarted=true;}}
static bool mount(){
 if(!biosSd())return false;
 if(mounted)return true;
 digitalWrite(TFT_CS,HIGH); digitalWrite(SD_CS,HIGH);
 mounted=SD.begin(SD_CS,SPI,SD_TEST_HZ);
 Serial.printf("Video SPI SD: %lu Hz\n", (unsigned long)SD_TEST_HZ);
 Serial.println(mounted?"Video SD OK":"Video SD indisponivel");
 return mounted;
}
static void stop(){
 stopAudio();
 if(clip)clip.close();
 delete decoder;decoder=nullptr;
 free(jpg);jpg=nullptr;free(input);input=nullptr;
 active=false;clipIndex=nullptr;pos=len=0;invalidateTiles(); tft.setSPIFrequency(SPI_FREQUENCIA);
}
static const char* folder(){
 time_t now=time(nullptr);struct tm tmLocal;
 int h=12;
 if(now>=1704067200 && localtime_r(&now,&tmLocal))h=tmLocal.tm_hour;
 else {const int simulated[]={12,18,22,7};h=simulated[((millis()-born)/120000UL)%4];}
 return h<6||h>=19?"/Video/Noite":h<8?"/Video/Amanhecer":h<17?"/Video/Dia":"/Video/Entardecer";
}
static String pick(const char* dir){
 File root=SD.open(dir);if(!root||!root.isDirectory()){root.close();return String();}
 String choice,repeat;unsigned int count=0;
 for(File f=root.openNextFile();f;f=root.openNextFile()){
  if(!f.isDirectory()){
   String n=f.name();int slash=n.lastIndexOf('/');if(slash>=0)n=n.substring(slash+1);
   String lower=n;lower.toLowerCase();
   if(lower.endsWith(".mjpeg")||lower.endsWith(".mjpg")){
    String path=String(dir)+"/"+n;
    if(path==lastPath)repeat=path;
    else if(random(++count)==0)choice=path;
   }
  } f.close();
 }root.close();return choice.length()?choice:repeat;
}
static bool openNext(){
 stopAudio();
 if(clip)clip.close();
 String path=pick(folder());
 if(!path.length())path=pick("/Video");
 if(!path.length())path=pick("/Video/Dia");
 if(!path.length())path=pick("/Video/Noite");
 if(!path.length())path=pick("/Video/Amanhecer");
 if(!path.length())path=pick("/Video/Entardecer");
 if(!path.length())return false;
 lastPath=path;
 clip=SD.open(path.c_str(),FILE_READ);if(!clip){Serial.println("Video: falha ao abrir "+path);return false;}
pos=len=0;bytesFetched=0;frames=0;sourceFrames=0;dropped=0;playbackStart=0;nextFrame=micros();
 reportAt=0;reportFrames=0;
 tilesSent=tilesSkipped=0;invalidateTiles();
 clipIndex=nullptr;
 for(const auto& idx:johnnyClipIndices)if(path==idx.path && clip.size()==idx.size){clipIndex=&idx;break;}
 Serial.print("Video MJPEG: ");Serial.println(path);
 Serial.printf("Video INDEX: %s; LCD=%lu Hz\n",clipIndex?"OK, salto direto":"arquivo diferente, leitura sequencial",(unsigned long)johnnyLcdHz);
 return true;
}
static bool begin(){
 stop();born=millis();failures=0;retryAt=0;
 if(!mount())return false;
 jpg=(uint8_t*)malloc(MAX_JPEG);input=(uint8_t*)malloc(4096);
 decoder=new(std::nothrow) JPEGDEC;
 if(!jpg||!input||!decoder||!openNext()){
  Serial.println("Video: sem video valido ou memoria; reproducao indisponivel");stop();return false;
 }
 active=true;Serial.printf("Video LCD durante video: %lu Hz\n",(unsigned long)johnnyLcdHz);return true;
}
static int readByte(){
 if(pos>=len){
  uint32_t before=bytesFetched; digitalWrite(TFT_CS,HIGH);
  len=clip.read(input,4096);pos=0;
  if(len<=0){
   Serial.printf("Video READ: retorno=%d, offset=%lu, pos=%lu/%lu\n",len,(unsigned long)before,(unsigned long)clip.position(),(unsigned long)clip.size());
   return -1;
  }
  bytesFetched+=(uint32_t)len;
 }
 return input[pos++];
}
static int readFrame(){
 int prev=-1,b;size_t scanned=0;
 while((b=readByte())>=0){if(prev==255&&b==216)break;prev=b;if(++scanned>MAX_JPEG){Serial.println("Video: marcador SOI nao encontrado em 64 KiB");return -1;}}
 if(b<0)return 0;
 jpg[0]=255;jpg[1]=216;size_t n=2;prev=216;
 while((b=readByte())>=0){if(n>=MAX_JPEG){Serial.println("Video: quadro excedeu 65536 bytes, EOI ausente");return -1;}jpg[n++]=b;if(prev==255&&b==217)return (int)n;prev=b;}
 Serial.printf("Video: quadro truncado, EOI ausente, bytes=%lu\n",(unsigned long)n);
 return -1;
}
static int draw(JPEGDRAW* p){
 const int x=p->x,y=p->y,w=p->iWidth,h=p->iHeight;
 const uint16_t* pixels=p->pPixels;
 // Se o decoder usar uma geometria nao alinhada, conserva o caminho original.
 if(x<0||y<0||w<=0||h<=0||x+w>320||y+h>240||((x|y|w|h)&7)){
  unalignedDraw=true;
  tft.drawVideoBlock(x,y,pixels,w,h);
  return 1;
 }
 static bool changed[30][40]; // somente as entradas correspondentes ao callback sao usadas
 unsigned count=0,total=(w/8)*(h/8);
 for(int j=0;j<h;j+=8)for(int i=0;i<w;i+=8){
  int ty=(y+j)/8,tx=(x+i)/8;
  uint32_t hash=hashTile(pixels+j*w+i,w);
  bool dirty=!tileValid[ty][tx]||tileHash[ty][tx]!=hash;
  changed[j/8][i/8]=dirty;
  tileHash[ty][tx]=hash;tileValid[ty][tx]=1;
  if(dirty)count++;
 }
 tilesSent+=count;tilesSkipped+=total-count;
 if(!count)return 1;
 // Se todos mudaram, usa a janela original inteira; caso contrario agrupa
 // blocos vizinhos alterados em uma unica janela horizontal por faixa.
 if(count==total){tft.drawVideoBlock(x,y,pixels,w,h);return 1;}
 for(int j=0;j<h;j+=8){
  for(int i=0;i<w;){
   if(!changed[j/8][i/8]){i+=8;continue;}
   int first=i;do{i+=8;}while(i<w&&changed[j/8][i/8]);
   tft.drawVideoBlock(x+first,y+j,pixels+j*w+first,i-first,8,w);
  }
 }
 return 1;
}
// Um quadro por chamada. O loop principal continua atendendo mouse e botoes.
static bool recover(bool videoFault=false){
 if(videoFault && johnnyLcdHz>8000000UL){
  johnnyLcdHz=johnnyLcdHz>16000000UL?16000000UL:(johnnyLcdHz>12000000UL?12000000UL:8000000UL);
  tft.setSPIFrequency(johnnyLcdHz);
  Serial.printf("Video FALLBACK: LCD reduzido para %lu Hz\n",(unsigned long)johnnyLcdHz);
 }
 stopAudio(); if(clip)clip.close();
 if(++failures>=8){Serial.println("Video: limite de tentativas");return false;}
 retryAt=millis()+300;return true;
}
static bool tick(){
 if(!active)return false;
 tft.setSPIFrequency(johnnyLcdHz);
 if(retryAt){if((int32_t)(millis()-retryAt)<0)return true;retryAt=0;if(!openNext())return recover();}
 uint32_t now=micros();if((int32_t)(now-nextFrame)<0)return true;
 // Relogio absoluto de 15 FPS; descarta quadros atrasados sem decodificar.
 unsigned long target=frames? (uint32_t)(now-playbackStart)/FRAME_US:0;
 int n=0;
 if(clipIndex){
  // Direct seek: no reading or decoding the intervening skipped frames.
  if(frames && target>=clipIndex->count){stopAudio();clip.close();if(!openNext())return recover();return true;}
  if(sourceFrames>target)target=sourceFrames;
  if(target>=clipIndex->count){return true;} // wait for the original clip duration
  dropped+=target-sourceFrames;sourceFrames=target;
  n=indexedFrame(target);
 }else{
 // Evita ficar apenas descartando quadros quando o SPI nao acompanha o relogio.
 uint32_t skipStart=micros();
 for(unsigned i=0;frames && sourceFrames<target && i<MAX_SKIP_PER_TICK && (uint32_t)(micros()-skipStart)<SKIP_BUDGET_US;i++){
  int skip=readFrame();
  if(skip<0){Serial.printf("Video: erro ao descartar quadro, origem=%lu, pos=%lu/%lu\n",sourceFrames,(unsigned long)clip.position(),(unsigned long)clip.size());return recover(true);}
  if(skip==0){stopAudio();clip.close();if(!openNext())return recover();return true;}
  sourceFrames++;dropped++;
 }
 // Mesmo atrasado, decodifica um quadro apos o lote limitado de descartes.
 n=readFrame();
 }
 if(n==0){if(!frames)return recover();Serial.printf("Video: exibidos %lu, descartados %lu\n",frames,dropped);stopAudio();clip.close();if(!openNext())return recover();return true;}
 if(n<0){Serial.printf("Video: quadro invalido (leitura/estrutura), origem=%lu, exibidos=%lu, pos=%lu/%lu\n",sourceFrames,frames,(unsigned long)clip.position(),(unsigned long)clip.size());return recover(true);}
 // Atualizacao integral periodica para renovar toda a imagem.
 if(frames%60==0)invalidateTiles();
 unalignedDraw=false;
 uint32_t decodeStart=micros();
 if(!decoder->openRAM(jpg,n,draw)){Serial.printf("Video: quadro invalido (openRAM), bytes=%d, origem=%lu, pos=%lu/%lu\n",n,sourceFrames,(unsigned long)clip.position(),(unsigned long)clip.size());return recover(true);}
 if(decoder->getWidth()!=320||decoder->getHeight()!=240){Serial.printf("Video: dimensoes invalidas %d x %d\n",decoder->getWidth(),decoder->getHeight());decoder->close();return recover(true);}
 decoder->setPixelType(RGB565_LITTLE_ENDIAN);
 int ok=decoder->decode(0,0,0);decoder->close();if(unalignedDraw)invalidateTiles();if(!ok){Serial.printf("Video: falha decode, origem=%lu, bytes=%d\n",sourceFrames,n);return recover(true);}
 uint32_t decodeMs=(micros()-decodeStart)/1000UL;
 if(frames==0){startAudio(lastPath);playbackStart=micros();reportAt=millis();}
 sourceFrames++;frames++;nextFrame=playbackStart+sourceFrames*FRAME_US;failures=0;
 uint32_t reportNow=millis(), interval=reportNow-reportAt;
 if(interval>=2000UL){
  uint32_t elapsed=(micros()-playbackStart)/1000UL;
  uint32_t videoMs=(uint64_t)sourceFrames*FRAME_US/1000UL;
  uint32_t lag=elapsed>videoMs?elapsed-videoMs:0;
  Serial.printf("Video FLUIDEZ: exibidos=%lu descartados=%lu origem=%lu FPS=%.2f atraso=%lu ms decodeLCD=%lu ms\n",frames,dropped,sourceFrames,1000.0*(frames-reportFrames)/interval,(unsigned long)lag,(unsigned long)decodeMs);
  Serial.printf("Video DELTA: blocos enviados=%lu poupados=%lu economia=%.1f%%\n",(unsigned long)tilesSent,(unsigned long)tilesSkipped,(tilesSent+tilesSkipped)?100.0*tilesSkipped/(tilesSent+tilesSkipped):0.0);
  tilesSent=tilesSkipped=0;
  reportAt=reportNow;reportFrames=frames;
 }
 return true;
}
}
