#pragma once
#include <Preferences.h>
static const int TOTAL_PROTETORES=6; // Video: ID 5
static const int PROTETOR_AUTO=255;
static int configSaver=PROTETOR_AUTO, configVolume=VOLUME;
static unsigned long configEspera=60;
static constexpr unsigned long TEMPOS_ESPERA[]={10,15,20,30,60,120,300};
static constexpr size_t TOTAL_TEMPOS=sizeof(TEMPOS_ESPERA)/sizeof(TEMPOS_ESPERA[0]);
static bool esperaValida(unsigned long e){for(size_t i=0;i<TOTAL_TEMPOS;i++)if(TEMPOS_ESPERA[i]==e)return true;return false;}
// BIOS flags: default retains original behaviour.
static constexpr unsigned int BIOS_DEFAULT_FLAGS=31;
static unsigned int biosFlags=BIOS_DEFAULT_FLAGS;
static unsigned long biosBootMs=10000;
static bool turboAtivo=false;
static unsigned long tempoBootEfetivo(){return turboAtivo?1000UL:biosBootMs;}
static constexpr unsigned long BIOS_BOOT_TIMES[]={3000,4000,5000,6000,8000,10000,15000,20000,25000,30000};
static constexpr int BIOS_BOOT_COUNT=sizeof(BIOS_BOOT_TIMES)/sizeof(BIOS_BOOT_TIMES[0]);
static bool bootValido(unsigned long b){for(int i=0;i<BIOS_BOOT_COUNT;i++)if(BIOS_BOOT_TIMES[i]==b)return true;return false;}
static bool biosPostBeep(){return biosFlags&1;}
static bool biosWifi(){return biosFlags&2;}
static bool biosSd(){return biosFlags&4;}
static bool biosAudio(){return biosFlags&8;}
static bool biosHdd(){return biosFlags&16;}
static bool volumePendente=false;
static unsigned long volumeAlterado=0;
static bool gravarConfig(const char* chave, unsigned int valor){
 Preferences pref;
 if(!pref.begin("retroPC",false)){Serial.println("NVS: falha ao abrir");return false;}
 bool ok=pref.putUInt(chave,valor)==sizeof(uint32_t);pref.end();
 if(!ok)Serial.println("NVS: falha ao gravar");return ok;
}
static void carregarConfig(){
 Preferences pref;
 if(pref.begin("retroPC",false)){
  unsigned int a=pref.getUInt("saver",PROTETOR_AUTO), e=pref.getUInt("idle",60), v=pref.getUInt("volume",VOLUME);
  unsigned int flags=pref.getUInt("biosflags",BIOS_DEFAULT_FLAGS), boot=pref.getUInt("biosboot",10000);
  turboAtivo=pref.getUInt("turbo",0)==1;
  // Migracao das duas opcoes antigas removidas: minimo normal de 3 s.
  if(boot==1000||boot==2000){boot=3000;if(pref.putUInt("biosboot",boot)!=sizeof(uint32_t))Serial.println("NVS: falha ao migrar tempo BIOS");}
  pref.end();
  if(flags<=31)biosFlags=flags;
  if(bootValido(boot))biosBootMs=boot;
  if(a<TOTAL_PROTETORES||a==PROTETOR_AUTO)configSaver=a;
  if(esperaValida(e))configEspera=e;
  if(v<=30)configVolume=v;
 }else Serial.println("NVS indisponivel: usando padroes");
 Serial.printf("Config: saver=%d espera=%lu volume=%d\n",configSaver,configEspera,configVolume);
 Serial.printf("Turbo: %s | BIOS normal=%lu ms | boot efetivo=%lu ms\n",turboAtivo?"ON":"OFF",biosBootMs,tempoBootEfetivo());
}
static void selecionarSaver(int id){if(id!=configSaver && gravarConfig("saver",id))configSaver=id;}
static void trocarEspera(){size_t i=0;while(i<TOTAL_TEMPOS && TEMPOS_ESPERA[i]!=configEspera)i++;unsigned long n=TEMPOS_ESPERA[i<TOTAL_TEMPOS?(i+1)%TOTAL_TEMPOS:0];if(gravarConfig("idle",n))configEspera=n;}
static void registrarVolume(int v){configVolume=v;volumePendente=true;volumeAlterado=millis();}
static void salvarVolumePendente(bool forcar=false){if(volumePendente&&(forcar||millis()-volumeAlterado>=1000UL)){if(gravarConfig("volume",configVolume))volumePendente=false;else volumeAlterado=millis();}}
