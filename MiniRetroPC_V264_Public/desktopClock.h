#pragma once
#include <WiFi.h>
#include <time.h>
#include "wifiConfig.h"
// Brasilia: UTC-3, sem horario de verao. POSIX usa sinal invertido.
static bool wifiIniciado=false, ntpIniciado=false;
static unsigned long ultimoWifi=0;
static char ultimoRelogio[6]="";
static int ultimaRede=-1;
static void iniciarWifiDesktop(){
  if(!biosWifi() || wifiIniciado || !WIFI_SSID[0]) return;
  wifiIniciado=true;
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID,WIFI_PASSWORD);
  ultimoWifi=millis();
}
static void manterWifiDesktop(){
  if(!wifiIniciado) return;
  if(WiFi.status()==WL_CONNECTED){
    if(!ntpIniciado){
      configTzTime(RETRO_TZ,"pool.ntp.org","time.google.com","time.cloudflare.com");
      ntpIniciado=true;
    }
  }else if(millis()-ultimoWifi>=30000UL){
    ultimoWifi=millis(); WiFi.reconnect();
  }
}
// Renderiza as mesmas sobreposicoes dentro do bloco de desktop.
static void desenharRelogioBloco(Adafruit_GFX &g,int x,int y){
  g.setTextWrap(false);g.setTextSize(1);g.setTextColor(ILI9341_WHITE);
  g.setCursor(287-x,224-y);g.print(ultimoRelogio[0]?ultimoRelogio:"--:--");
  uint16_t c=ultimaRede==1?ILI9341_WHITE:0xA514;
  g.drawLine(260-x,224-y,263-x,222-y,c);g.drawFastHLine(264-x,221-y,7,c);g.drawLine(271-x,222-y,275-x,224-y,c);
  g.drawLine(263-x,227-y,266-x,225-y,c);g.drawFastHLine(267-x,225-y,3,c);g.drawLine(270-x,225-y,273-x,227-y,c);
  g.drawLine(266-x,230-y,268-x,229-y,c);g.drawLine(268-x,229-y,270-x,230-y,c);g.fillCircle(268-x,232-y,1,c);
  if(ultimaRede!=1){g.drawLine(271-x,230-y,276-x,235-y,ILI9341_RED);g.drawLine(276-x,230-y,271-x,235-y,ILI9341_RED);}
}
static void atualizarRelogioDesktop(bool forcar=false){
  char hora[6]="--:--"; time_t agora=time(nullptr); struct tm local;
  if(agora>=1704067200 && localtime_r(&agora,&local)) strftime(hora,sizeof(hora),"%H:%M",&local);
  int rede=wifiIniciado && WiFi.status()==WL_CONNECTED ? 1 : 0;
  bool mudouHora=forcar || strcmp(hora,ultimoRelogio);
  bool mudouRede=forcar || rede!=ultimaRede;
  memcpy(ultimoRelogio,hora,sizeof(hora)); ultimaRede=rede;
  if(mudouHora) renderDesktopRegion(285,219,35,20);
  if(mudouRede) renderDesktopRegion(258,219,20,20);
}
