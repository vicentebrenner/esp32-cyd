# ESP32 com tela touch / ESP32 touchscreen projects

🇧🇷 Projetos em C++ para a ESP32-2432S028R (a "Cheap Yellow Display"), com tela de 2,8" e touch.
🇺🇸 C++ projects for the ESP32-2432S028R ("Cheap Yellow Display"), a 2.8" touchscreen board.

| Projeto / Project | 🇧🇷 | 🇺🇸 |
|---|---|---|
| [MacroDeck](MacroDeck) | Painel de atalhos Bluetooth para o PC, com menus, relógio e clima. Baseado no FreeTouchDeck | Bluetooth shortcut panel for the PC, with menus, clock and weather. Based on FreeTouchDeck |
| [Relogio](Relogio) | Relógio com hora por NTP, clima e brilho por horário | Clock with NTP time, weather and brightness by time of day |
| [MonitorPC](MonitorPC) | Uso e temperatura de CPU e GPU, e uso de RAM, em tempo real | Real-time CPU and GPU load and temperature, plus RAM usage |

## Tecnologias / Tech stack

C++ · Arduino (ESP32 core 3) · TFT_eSPI · ArduinoJson · Bluetooth LE · Wi-Fi · SPI · PWM

## Como executar / How to run

1. Instale o Arduino IDE com o pacote `esp32` e as bibliotecas TFT_eSPI e ArduinoJson.
2. Configure o `User_Setup.h` da TFT_eSPI para a placa ([exemplo](MacroDeck/docs/User_Setup.h)).
3. Em `Relogio` ou `MonitorPC`, copie `config.example.h` para `config.h` e preencha a sua rede. O `config.h` fica fora do git.
4. Compile e grave na placa.

O MonitorPC lê os dados do [LibreHardwareMonitor](https://github.com/LibreHardwareMonitor/LibreHardwareMonitor), com o servidor web dele ligado no PC (porta 8085). O MacroDeck tem o [próprio passo a passo](MacroDeck/README.md).

## Autor / Author

Vicente Brenner — [@vicentebrenner](https://github.com/vicentebrenner)
