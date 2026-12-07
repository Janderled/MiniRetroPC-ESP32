#pragma once
// Turbo fisico: GPIO34 entrada com pull-up externo; GPIO13 LED ativo HIGH.
// GPIO35 recebe o RESET anterior (pull-up externo). Nao usar como saida.
namespace TurboMode {
static bool raw=HIGH, stable=HIGH;
static unsigned long changed=0;
static void begin(){
  pinMode(BOTAO_TURBO,INPUT);
  digitalWrite(LED_TURBO,turboAtivo?HIGH:LOW);
  pinMode(LED_TURBO,OUTPUT);
  digitalWrite(LED_TURBO,turboAtivo?HIGH:LOW);
  raw=stable=digitalRead(BOTAO_TURBO);changed=millis();
}
static void tick(){
  const unsigned long now=millis();
  const bool leitura=digitalRead(BOTAO_TURBO);
  if(leitura!=raw){raw=leitura;changed=now;}
  if(now-changed<DEBOUNCE||stable==raw)return;
  stable=raw;
  if(stable!=LOW)return; // Um toggle por pressao; manter apertado nao repete.
  const bool next=!turboAtivo;
  if(!gravarConfig("turbo",next?1U:0U))return;
  turboAtivo=next;
  digitalWrite(LED_TURBO,turboAtivo?HIGH:LOW);
  Serial.printf("Turbo: %s | BIOS normal=%lu ms | boot efetivo=%lu ms\n",turboAtivo?"ON":"OFF",biosBootMs,tempoBootEfetivo());
}
}
