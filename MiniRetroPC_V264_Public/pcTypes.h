#pragma once
#include <Arduino.h>

// Tipos visiveis antes dos prototipos gerados pelo Arduino IDE.
enum EstadoPC { ESTADO_DESLIGADO, ESTADO_BIOS, ESTADO_BOOT,
  ESTADO_BEMVINDO, ESTADO_DESKTOP, ESTADO_PROTETOR, ESTADO_CONFIRMACAO, ESTADO_DESLIGANDO };

struct Botao {
  uint8_t pino;
  bool leitura, estado;
  unsigned long ultimaMudanca, inicioPressao;
  bool longoExecutado;
};
