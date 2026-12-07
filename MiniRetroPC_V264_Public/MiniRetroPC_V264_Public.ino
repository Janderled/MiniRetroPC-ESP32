/*************************************************
 * MINI RETRO PC - PUBLIC EDITION
 * V2.6.4 - MakerWorld Public Edition
 * Data: 06/12/2026
 * Desenvolvedor: Jander Cesar Albuquerque Faria
 *************************************************/
#include <Arduino.h>
#include "pcTypes.h"
#include <SPI.h>
#include <SD.h>
#include <JPEGDEC.h>
#define SD_CS 2
#include <Adafruit_GFX.h>
#include "RetroILI9488.h"
#include <DFRobotDFPlayerMini.h>
#include "logos.h"
#include "xpboot.h"
#include "xpWelcome.h"
#include "xpDesktop.h"
#include "xpDesktopNative.h"
#include "xpTurnOff.h"
#include "xpShutdown.h"

#define TFT_CS 27
#define TFT_RST 26
#define TFT_DC 25
#define TFT_MOSI 23
#define TFT_SCK 18
#define TFT_MISO 19
#define TFT_BACKLIGHT 33
#define ROTACAO 3
// Ligacao direta. Para BC558, inverter HIGH e LOW.
#define BACKLIGHT_ON HIGH
#define BACKLIGHT_OFF LOW
#define DF_RX 16
#define DF_TX 17
#define LED_POWER 21
#define LED_HDD 22
#define BOTAO_POWER 32
#define BOTAO_RESET 35 // Entrada apenas, pull-up EXTERNO 10k a 3V3
#define BOTAO_TURBO 34 // Entrada apenas, pull-up EXTERNO 10k a 3V3
#define LED_TURBO 13 // Saida ativa HIGH, resistor em serie com LED
#define TEMPO_BIOS 3000UL
#define TEMPO_XP 10000UL
#define TEMPO_BEMVINDO 3000UL
#define TEMPO_CONFIRMACAO 4000UL
#define TEMPO_DESLIGAR 5000UL
#define TEMPO_POWER_LONGO 4000UL
#define TEMPO_ANIMACAO 40UL
#define TEMPO_LED_BEEP 200UL
#define DEBOUNCE 40UL
#define SPI_FREQUENCIA 27000000
#define VOLUME 28
#include "settings.h"
#define SOM_BIOS 1
#define SOM_INICIALIZACAO 2
#define SOM_DESLIGAMENTO 3
#define SOM_ERRO 4
#define SOM_NOTIFICACAO 5
#define SOM_MEMORIA 6

RetroILI9488 tft(TFT_CS,TFT_DC,TFT_RST);
HardwareSerial serialDF(2);
DFRobotDFPlayerMini dfPlayer;
bool audioDisponivel=false;
// Runtime commands use no ACK and bounded spacing. Keep ACK for initial detection.
static uint32_t audioLastCommand=0;
static bool audioCommandSent=false, audioRestoreSystem=false;
static constexpr uint32_t AUDIO_COMMAND_GAP_MS=100;
static void audioGap(){
  if(audioCommandSent){uint32_t elapsed=millis()-audioLastCommand;if(elapsed<AUDIO_COMMAND_GAP_MS)delay(AUDIO_COMMAND_GAP_MS-elapsed);}
}
static void audioMark(){audioLastCommand=millis();audioCommandSent=true;}
static void audioVolume(int v){if(!audioDisponivel)return;audioGap();dfPlayer.volume(v);audioMark();}
static void audioStop(){if(!audioDisponivel)return;audioGap();dfPlayer.stop();audioMark();}
static void audioPause(){if(!audioDisponivel)return;audioGap();dfPlayer.pause();audioMark();}
static void audioResume(){if(!audioDisponivel)return;audioGap();dfPlayer.start();audioMark();}
static void audioMusic(uint8_t id){if(!audioDisponivel)return;audioGap();dfPlayer.playFolder(2,id);audioMark();audioRestoreSystem=true;}

static void renderDesktopRegion(int x,int y,int w,int h);
#include "desktopClock.h"

EstadoPC estadoAtual=ESTADO_DESLIGADO;
Botao power={BOTAO_POWER,HIGH,HIGH,0,0,false};
Botao reset={BOTAO_RESET,HIGH,HIGH,0,0,false};
bool eventoPower=false, eventoPowerLongo=false, eventoReset=false;
#include "turboMode.h"
unsigned long inicioDesktop=0;
#define TEMPO_PROTETOR 60000UL
#define TEMPO_TROCA_PROTETOR 30000UL
bool hddAceso=false;
unsigned long ultimaAtividadeHDD=0, intervaloHDD=0;
// V2.6.3 - HD realista descompassado (sem nova opcao na BIOS).
// 0: isolada; 1: atividade moderada; 2: rajada intensa.
static uint8_t perfilHDD=0, pulsosHDD=0;

// Prototipos explicitos para os tipos personalizados.
void definirEstado(EstadoPC novoEstado);
void encerrarJohnnyVideo();
static bool aguardarEntradaBIOS();
void lerBotao(Botao &b, bool ehPower);
void linha(int x,int y,const char* texto,uint16_t cor=ILI9341_LIGHTGREY);

void ligarBacklight(){digitalWrite(TFT_BACKLIGHT,BACKLIGHT_ON);}
void desligarBacklight(){digitalWrite(TFT_BACKLIGHT,BACKLIGHT_OFF);}
void iniciarAudio(){
  serialDF.begin(9600,SERIAL_8N1,DF_RX,DF_TX);
  delay(1500);
  dfPlayer.setTimeOut(500);
  bool conectado=dfPlayer.begin(serialDF);
  if(!conectado){delay(1000);conectado=dfPlayer.begin(serialDF);}
  if(conectado){
    audioDisponivel=true;
    // API publica: desativa ACK sem reiniciar o modulo ja detectado.
    dfPlayer.begin(serialDF, false, false);
    audioVolume(configVolume);delay(200);
    dfPlayer.EQ(DFPLAYER_EQ_NORMAL);audioMark();
    Serial.println("DFPlayer conectado!");
  }else{audioDisponivel=false;Serial.println("Inicializando sem audio.");}
}
static bool mediaHasPriority();
static void mediaStop();
void tocarSom(uint16_t numero){
  if(mediaHasPriority()&&estadoAtual==ESTADO_DESKTOP)return;
  if(!audioDisponivel||!biosAudio())return;
  if(audioRestoreSystem){audioVolume(configVolume);audioRestoreSystem=false;Serial.println("Audio: retorno ao sistema, volume restaurado.");}
  audioGap();dfPlayer.playMp3Folder(numero);audioMark();
  Serial.printf("Audio sistema: /mp3/%04u, volume=%d\n",(unsigned)numero,configVolume);
}
void pararSom(){audioStop();}
void definirEstado(EstadoPC novoEstado){
  if(estadoAtual==ESTADO_DESKTOP && novoEstado!=ESTADO_DESKTOP)mediaStop();
  if(estadoAtual==ESTADO_PROTETOR && novoEstado!=ESTADO_PROTETOR) encerrarJohnnyVideo();
  estadoAtual=novoEstado; hddAceso=false;
  digitalWrite(LED_HDD,LOW);
  digitalWrite(LED_POWER,novoEstado==ESTADO_DESLIGADO?LOW:HIGH);
  ultimaAtividadeHDD=millis(); intervaloHDD=0;
  perfilHDD=0; pulsosHDD=0;
}
// HD REALISTA DESCOMPASSADO - grupos de pulsos e pausas, sem delay().
static void atualizarHDDRealista(){
  // Chamado somente quando o intervalo anterior terminou.
  if(hddAceso){
    hddAceso=false;
    digitalWrite(LED_HDD,LOW);
    if(pulsosHDD){
      intervaloHDD=perfilHDD==2?random(45,171):random(140,451);
    }else{
      // Depois de uma leitura isolada/rajada, deixa o disco repousar.
      intervaloHDD=perfilHDD==2?random(400,1901):random(750,3201);
    }
    return;
  }
  if(!pulsosHDD){
    long sorteio=random(100);
    if(sorteio<12){
      // Periodo de inatividade ocasional.
      intervaloHDD=random(1800,4201);
      return;
    }
    if(sorteio<42){perfilHDD=0;pulsosHDD=1;}
    else if(sorteio<78){perfilHDD=1;pulsosHDD=random(2,6);}
    else{perfilHDD=2;pulsosHDD=random(6,15);}
  }
  --pulsosHDD;
  hddAceso=true;
  digitalWrite(LED_HDD,HIGH);
  intervaloHDD=perfilHDD==2?random(25,61):random(35,96);
}
void atualizarHDD(){
  if(estadoAtual==ESTADO_DESLIGADO||estadoAtual==ESTADO_BIOS||!biosHdd())return;
  unsigned long agora=millis();
  if(agora-ultimaAtividadeHDD<intervaloHDD)return;
  ultimaAtividadeHDD=agora;
  // Comportamento novo apenas durante o uso normal do Windows.
  if(estadoAtual==ESTADO_DESKTOP||estadoAtual==ESTADO_PROTETOR||estadoAtual==ESTADO_CONFIRMACAO){
    atualizarHDDRealista();
    return;
  }
  // Preserva integralmente as cadencias de boot, boas-vindas e desligamento.
  hddAceso=!hddAceso;
  digitalWrite(LED_HDD,hddAceso?HIGH:LOW);
  switch(estadoAtual){
    case ESTADO_BOOT: intervaloHDD=hddAceso?random(20,160):random(25,150);break;
    case ESTADO_BEMVINDO: intervaloHDD=hddAceso?random(30,120):random(50,250);break;
    case ESTADO_DESLIGANDO: intervaloHDD=hddAceso?random(30,150):random(50,200);break;
    default:break;
  }
}
void lerBotao(Botao &b,bool ehPower){
  unsigned long agora=millis(); bool leituraAtual=digitalRead(b.pino);
  if(leituraAtual!=b.leitura){b.leitura=leituraAtual;b.ultimaMudanca=agora;}
  if(agora-b.ultimaMudanca>=DEBOUNCE&&b.estado!=b.leitura){
    b.estado=b.leitura;
    if(b.estado==LOW){b.inicioPressao=agora;b.longoExecutado=false;if(!ehPower)eventoReset=true;}
    else if(ehPower&&!b.longoExecutado)eventoPower=true;
  }
  if(ehPower&&b.estado==LOW&&!b.longoExecutado&&agora-b.inicioPressao>=TEMPO_POWER_LONGO){
    b.longoExecutado=true;eventoPowerLongo=true;
  }
}
void atualizarBotoes(){lerBotao(power,true);lerBotao(reset,false);TurboMode::tick();}
void desligarImediato(){
  salvarVolumePendente(true);
  desligarBacklight(); definirEstado(ESTADO_DESLIGADO);
  tft.sendCommand(ILI9341_DISPOFF); pararSom(); eventoPower=false;
  Serial.println("Mini PC desligado. Backlight OFF.");
}
void reiniciarPC(){
  salvarVolumePendente(true);
  digitalWrite(LED_HDD,LOW);desligarBacklight();
  tft.sendCommand(ILI9341_DISPOFF);pararSom();
  Serial.println("Reiniciando Mini PC...");delay(100);ESP.restart();
}
bool atualizarSistema(){
  atualizarBotoes();atualizarHDD();
  if(eventoReset){eventoReset=false;if(estadoAtual!=ESTADO_DESLIGADO)reiniciarPC();}
  if(eventoPowerLongo){
    eventoPowerLongo=false;eventoPower=false;
    if(estadoAtual!=ESTADO_DESLIGADO){desligarImediato();return false;}
  }
  return estadoAtual!=ESTADO_DESLIGADO;
}
bool aguardar(unsigned long tempo){
  unsigned long inicio=millis();
  while(millis()-inicio<tempo){
    if(!atualizarSistema())return false;
    if(estadoAtual!=ESTADO_DESKTOP)eventoPower=false;
    delay(5);
  }
  return estadoAtual!=ESTADO_DESLIGADO;
}
void linha(int x,int y,const char* texto,uint16_t cor){
  tft.setTextSize(1);tft.setTextColor(cor);tft.setCursor(x,y);tft.print(texto);
}
bool mostrarBIOS(){
  definirEstado(ESTADO_BIOS);
  tft.sendCommand(ILI9341_DISPOFF);tft.fillScreen(ILI9341_BLACK);tft.setTextWrap(false);
  tft.drawRGBBitmap(210,5,energyLogo,100,67);tft.drawRGBBitmap(7,8,blueLogo,19,29);
  tft.setTextSize(2);tft.setTextColor(ILI9341_WHITE);tft.setCursor(30,10);tft.print("Mini Retro PC");
  linha(30,29,"Copyright (C) 2026, GrupoJC");
  tft.sendCommand(ILI9341_DISPON);ligarBacklight();
  if(!aguardar(700))return false;
  linha(8,82,"System Model   : Retro Desktop Public Edition");if(!aguardar(350))return false;
  linha(8,103,"Main Processor : ESP32 240MHz");if(!aguardar(350))return false;
  linha(8,117,"Virtual RAM    :");
  tocarSom(SOM_MEMORIA);
  for(long ram=0;ram<=524288;ram+=16384){
    tft.fillRect(110,117,110,8,ILI9341_BLACK);tft.setCursor(110,117);
    tft.setTextColor(ILI9341_WHITE);tft.print(ram);tft.print("K");if(!aguardar(45))return false;
  }
  tft.print(" OK");if(biosHdd())digitalWrite(LED_HDD,HIGH);if(biosPostBeep())tocarSom(SOM_BIOS);
  if(!aguardar(TEMPO_LED_BEEP))return false;
  digitalWrite(LED_HDD,LOW);if(!aguardar(500-TEMPO_LED_BEEP))return false;
  linha(8,144,"Primary Master ... Virtual HDD");if(!aguardar(500))return false;
  linha(8,157,"Primary Slave  ... Virtual CD-ROM");if(!aguardar(500))return false;
  linha(8,222,"Press DEL to enter SETUP",ILI9341_WHITE);return aguardarEntradaBIOS();
}
void enviarImagem(const uint16_t* imagem){
  tft.drawNativeBitmap(0,0,imagem==xpDesktop?xpDesktopNative:imagem,480,320);
}
void mostrarImagem(const uint16_t* imagem){
  tft.sendCommand(ILI9341_DISPOFF);enviarImagem(imagem);tft.sendCommand(ILI9341_DISPON);
}
bool mostrarWindowsXP(){
  definirEstado(ESTADO_BOOT);
  tft.sendCommand(ILI9341_DISPOFF);enviarImagem(xpBoot);
  tft.drawRoundRect(127,175,64,8,3,ILI9341_LIGHTGREY);tft.fillRect(130,177,58,4,ILI9341_BLACK);
  tft.sendCommand(ILI9341_DISPON);
  unsigned long inicio=millis();int passo=0;
  while(millis()-inicio<tempoBootEfetivo()){
    tft.fillRect(130,177,58,4,ILI9341_BLACK);
    for(int i=0;i<3;i++){
      int x=passo-4*i;if(x>=0&&x<=55){tft.fillRect(130+x,177,3,4,0x249F);tft.drawFastHLine(130+x,177,3,0x9DFF);}
    }
    passo=(passo+2)%70;if(!aguardar(TEMPO_ANIMACAO))return false;
  }
  return true;
}
bool mostrarBemVindo(){
  definirEstado(ESTADO_BEMVINDO);mostrarImagem(xpWelcome);tocarSom(SOM_INICIALIZACAO);return aguardar(TEMPO_BEMVINDO);
}
void mostrarDesktop();
void desligarWindows();
void iniciarProtetorEscolhido(int modo);
static bool desktopMountSD();
#include "mediaPlayer.h"
static bool mediaHasPriority(){return MediaPlayer::active();}
static void mediaStop(){MediaPlayer::stop();}
#include "startMenu.h"
#include "miniMouse.h"
#include "biosSetup.h"
void mostrarDesktop(){
  mostrarImagem(xpDesktop);definirEstado(ESTADO_DESKTOP);inicioDesktop=millis();eventoPower=false;
  iniciarWifiDesktop(); prepararMouseDesktop(); renderDesktopRegion(3,153,58,48); atualizarRelogioDesktop(true); desenharMouse(); Serial.println("Retro Desktop iniciado!");
}
// NOVO: tela intermediaria. Segundo toque confirma; sem toque, 4 s.
bool confirmarDesligamento(){
  eventoPower=false;
  definirEstado(ESTADO_CONFIRMACAO);
  mostrarImagem(xpTurnOff);
  unsigned long inicio=millis();
  while(millis()-inicio<TEMPO_CONFIRMACAO){
    if(!atualizarSistema())return false;
    if(eventoPower){eventoPower=false;return true;}
    delay(5);
  }
  eventoPower=false;
  return estadoAtual==ESTADO_CONFIRMACAO;
}
// NOVO: imagem RGB565 original no lugar do desenho por codigo.
void desligarWindows(){
  if(!confirmarDesligamento())return;
  Serial.println("Desligando Retro Desktop...");
  definirEstado(ESTADO_DESLIGANDO);mostrarImagem(xpShutdown);tocarSom(SOM_DESLIGAMENTO);
  if(!aguardar(TEMPO_DESLIGAR))return;
  desligarImediato();
}
void ligarPC(){
  eventoPower=false;Serial.println("Ligando Mini Retro PC...");digitalWrite(LED_POWER,HIGH);desligarBacklight();
  if(!mostrarBIOS())return;if(!mostrarWindowsXP())return;if(!mostrarBemVindo())return;mostrarDesktop();
}
#include "screensavers.h"
static bool desktopMountSD(){return JohnnyVideo::mount();}
 #include "sdManager.h"
void iniciarProtetorEscolhido(int modo){if(SDManager::busy())return;mouseBloqueado=true;definirEstado(ESTADO_PROTETOR);ClassicSaver::modo=modo;ClassicSaver::iniciarModo();}

void setup(){
  Serial.begin(115200);randomSeed(esp_random());
  digitalWrite(TFT_BACKLIGHT,BACKLIGHT_OFF);pinMode(TFT_BACKLIGHT,OUTPUT);desligarBacklight();
  pinMode(LED_POWER,OUTPUT);pinMode(LED_HDD,OUTPUT);digitalWrite(LED_POWER,HIGH);digitalWrite(LED_HDD,LOW);
  pinMode(BOTAO_POWER,INPUT_PULLUP);pinMode(BOTAO_RESET,INPUT);
  iniciarMouse();
  pinMode(SD_CS,OUTPUT);digitalWrite(SD_CS,HIGH);
  pinMode(TFT_CS,OUTPUT);digitalWrite(TFT_CS,HIGH);
  SPI.begin(TFT_SCK,TFT_MISO,TFT_MOSI);tft.begin(SPI_FREQUENCIA);tft.setRotation(ROTACAO);
  tft.fillScreen(ILI9341_BLACK);tft.setTextWrap(false);
  Serial.println("MINI RETRO PC - PUBLIC EDITION - V2.6.4 PUBLIC - TURBO MODE");
  carregarConfig();TurboMode::begin();menuVolume=configVolume;iniciarAudio();ligarPC();
}
void loop(){
  atualizarSistema();
  manterWifiDesktop();
  SDManager::tick();
  atualizarMouse();
  salvarVolumePendente();
  if(eventoPower){
    eventoPower=false;
    if(estadoAtual==ESTADO_DESLIGADO)ligarPC();else if(estadoAtual==ESTADO_DESKTOP)desligarWindows();else if(estadoAtual==ESTADO_PROTETOR)mostrarDesktop();
  }
  if(estadoAtual==ESTADO_DESKTOP){
    atualizarVisualizador(mouseEmUso());
    static unsigned long ultimaAtualizacao=0;
    if(millis()-ultimaAtualizacao>=1000UL){ultimaAtualizacao=millis();atualizarRelogioDesktop(); atualizarMenuPeriodico();}
  }
  if(!SDManager::busy() && !MediaPlayer::active() && estadoAtual==ESTADO_DESKTOP && power.estado==HIGH && millis()-inicioDesktop>=configEspera*1000UL) iniciarProtetor();
  if(estadoAtual==ESTADO_PROTETOR) atualizarProtetor();
  if(audioDisponivel&&dfPlayer.available()){
    uint8_t tipo=dfPlayer.readType();int valor=dfPlayer.read();
    bool mediaEvent=MediaPlayer::onEvent(tipo,valor);
    if(mediaEvent && estadoAtual==ESTADO_DESKTOP && menuTela==11)renderDesktopRegion(janelaX(),janelaY(),janelaW(),janelaAltura());
    if(tipo==DFPlayerPlayFinished)Serial.println("Audio finalizado.");
    if(tipo==DFPlayerError){Serial.print("Erro de audio: ");Serial.println(valor);}
    if(tipo==DFPlayerCardRemoved)Serial.println("Audio: cartao removido ou desconectado.");
    if(tipo==TimeOut||tipo==WrongStack)Serial.printf("Audio: falha serial tipo=%u valor=%d\n",(unsigned)tipo,valor);
  }
  delay(5);
}
