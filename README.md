# 🖥️ Mini Retro PC ESP32

### V2.6.4 — Turbo Mode Edition
**Developed by Janderled | Made in Brazil 🇧🇷**

![ESP32](https://img.shields.io/badge/Hardware-ESP32-blue)
![Firmware](https://img.shields.io/badge/Firmware-V2.6.4-blue)
![Arduino](https://img.shields.io/badge/Platform-Arduino-00979D)
![Status](https://img.shields.io/badge/Public_Build-Compiled-orange)

<p align="center">
  <img src="photos/01-desktop.webp" width="420" alt="Mini Retro PC ESP32">
</p>

<p align="center">
  <b>Mini Retro PC — V2.6.4 Turbo Mode Edition</b><br>
  Designed and developed by Janderled — Brazil 🇧🇷
</p>

## 🇺🇸 About the Project

A functional miniature retro desktop computer, combining
3D printing, electronics, embedded programming and nostalgia.

Powered by an ESP32, this project recreates the experience
of a classic Windows XP-era desktop computer through a
custom graphical interface.

It is not an actual Windows operating system or emulator.

### Main Features

- Interactive BIOS setup
- Retro desktop interface
- Functional five-direction miniature mouse
- Power, Reset and Turbo buttons
- Persistent Turbo Mode
- Simulated HDD activity LED
- Media Player with seven audio visualizations
- DFPlayer Mini audio system
- MJPEG video screensaver — Retro Orbit
- Wi-Fi connectivity and network clock
- Local Wi-Fi SD Card Manager
- Persistent configuration storage
- Custom 3D-printed enclosure

## 🇧🇷 Sobre o Projeto

Miniatura funcional de um computador retrô, desenvolvida
com ESP32, impressão 3D, eletrônica e programação embarcada.

O projeto nasceu da paixão pela tecnologia e pela nostalgia
dos computadores da época do Windows XP.

### Principais Funcionalidades

- BIOS interativa e configurável
- Interface gráfica retrô
- Mouse funcional de cinco direções
- Botões Power, Reset e Turbo
- Modo Turbo com configuração persistente
- LED de atividade simulada do HD
- Reprodutor de músicas
- Sete visualizadores de áudio
- Proteções de tela
- Reprodução de vídeo MJPEG
- Gerenciador de cartão SD via Wi-Fi
- Relógio sincronizado pela internet

## 🔧 Hardware

| Component | Specification |
|---|---|
| Microcontroller | ESP32 DevKit 30-pin |
| CPU | 240 MHz |
| Flash | 4 MB |
| Display | ILI9488 SPI 3.5-inch |
| Resolution | 480 × 320 |
| Audio | DFPlayer Mini |
| Storage | Two independent SD cards |
| Connectivity | Wi-Fi 2.4 GHz |
| Power supply | Protected 18650 system, regulated 5V |
| Enclosure | 3D printed |

## 📂 Repository Structure

- MiniRetroPC_V264_Public — ESP32 firmware
- SD_AUDIO_DFPLAYER — Synthetic audio and demo music
- SD_DISPLAY — Video demo and music catalog
- LEIA_PRIMEIRO_PT_EN.txt — Installation guide
- PINAGEM.txt — Hardware pinout
- CREDITOS.txt — Credits and dependencies
- VALIDACAO.txt — Validation checklist

## 💻 Software Requirements

- Arduino IDE 2.x
- ESP32 Arduino Core 2.0.9 (reference)
- Adafruit GFX Library
- Adafruit BusIO
- DFRobotDFPlayerMini
- JPEGDEC

Board: ESP32 Dev Module

Partition: Huge APP — No OTA

Before compiling, read LEIA_PRIMEIRO_PT_EN.txt and
check PINAGEM.txt.

Wi-Fi and the SD Manager require local configuration.
Never commit personal Wi-Fi credentials or passwords.

## 🖨️ 3D Printing — MakerWorld

The mechanical models and assembly documentation are published on MakerWorld.

**[Download the 3D models and print profile / Baixar modelos 3D e perfil de impressão](https://makerworld.com/pt/models/3764355-mini-retro-pc-esp32-windows-xp-turbo-edition#profileId-4333313)**

Published on December 7, 2026 / Publicado em 7 de dezembro de 2026.

## ⚠️ Development Status

The private V2.6.4 Turbo Mode prototype was physically
validated on December 6, 2026.

This public edition uses replacement graphical assets,
synthetic audio and the original Retro Orbit video demo.

The public firmware was successfully compiled by the developer.
Physical hardware validation is still pending. This is an experimental public edition.

O firmware público foi compilado com sucesso pelo desenvolvedor.
A validação física ainda está pendente; esta edição é experimental.

## 👨‍💻 Developer

**Jander César Albuquerque Faria**

**Janderled — Brazil 🇧🇷**

Electronics, telecommunications, embedded systems,
retro computing and 3D printing.

Development and integration with AI-assisted engineering.

## 🤝 Credits

Original mechanical model:

**Retro Desktop PC Raspberry Pi Case**

Original designer: **fantasticmrdavid**

https://makerworld.com/en/models/404844-retro-desktop-pc-raspberry-pi-case

Mechanical adaptations, electronic integration,
firmware development and prototype testing by Janderled.

## 📜 Copyright and Licensing

This is an independent enthusiast project.

Windows XP and other third-party trademarks belong
to their respective owners.

The public firmware and included demo media are intended to exclude original Windows XP artwork, system sounds and Johnny Castaway media. Historical prototype photographs show the private build, including third-party visual elements.

Third-party libraries retain their respective licenses.
Original software authored by Janderled is licensed under the [MIT License](LICENSE).
Third-party assets, libraries, trademarks, photographs and mechanical models are not covered by that license.
The original mechanical model is licensed under Creative Commons Attribution-ShareAlike (CC BY-SA), as shown on its MakerWorld page. Mechanical derivatives must retain attribution and use the applicable same or compatible license; verify the exact version via the source license link.

O código original de Janderled está sob a [licença MIT](LICENSE).
Modelos mecânicos, fotografias, marcas, bibliotecas e recursos de terceiros não estão abrangidos por ela.

---

**Created with passion for electronics and retro computing.**

**Janderled — 2026 🇧🇷**

---

## 📸 Project Gallery / Galeria do Projeto

| Front View | Side View | Rear View |
|:---:|:---:|:---:|
| ![Front](photos/02-front-view.webp) | ![Side](photos/03-side-view.webp) | ![Rear](photos/04-rear-view.webp) |

| Connections | Interactive BIOS | Media Player |
|:---:|:---:|:---:|
| ![Connections](photos/05-rear-connections.webp) | ![BIOS](photos/06-bios.webp) | ![Media Player](photos/07-media-player.webp) |

> Photos show the original private V2.6.4 prototype.
> The public firmware uses replacement graphical and audio assets.
>
> As fotos apresentam o protótipo particular V2.6.4.
> O firmware público utiliza recursos gráficos e sonoros substitutos.

**Janderled — Made in Brazil 🇧🇷**

## 📚 Technical Documentation / Documentação Técnica

- [Technical and Assembly Manual (PT/EN)](docs/01_Technical_and_Assembly_Manual_PT_EN.pdf)
- [ESP32 Wiring Diagram (PT/EN)](docs/02_ESP32_Wiring_Diagram_PT_EN.pdf)
- [Bill of Materials (PT/EN)](docs/04_Bill_of_Materials_PT_EN.txt)

---
