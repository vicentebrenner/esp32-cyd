# MacroDeck

🇧🇷 Painel de atalhos com tela touch, tipo um Stream Deck. Liga no PC por Bluetooth, como se fosse um teclado, e abre programas, controla mídia, OBS e atalhos do Windows.
🇺🇸 Touchscreen shortcut panel, similar to a Stream Deck. It pairs with the PC over Bluetooth as a keyboard and opens apps, controls media, OBS and Windows shortcuts.

Baseado no [FreeTouchDeck](https://github.com/DustinWatts/FreeTouchDeck), de Dustin Watts (licença MIT, mantida em [LICENSE](LICENSE)). A base do firmware, o configurador web e parte dos ícones são dele.
Based on [FreeTouchDeck](https://github.com/DustinWatts/FreeTouchDeck) by Dustin Watts (MIT, kept in [LICENSE](LICENSE)). The firmware base, the web configurator and some of the icons are his.

## O que eu mudei / What I changed

- **Leitura do touch / Touch reading:** leitura própria do XPT2046 por SPI, porque o pino de interrupção não era confiável nesta placa, e debounce de 60 ms para segurar o dedo não repetir o comando.
- **Relógio com clima / Clock with weather:** aparece após 1 minuto parado, com hora por NTP e temperatura do Open-Meteo.
- **Wi-Fi e Bluetooth juntos / Wi-Fi alongside Bluetooth:** o Wi-Fi liga só por alguns segundos para atualizar o clima, sem derrubar o teclado Bluetooth.
- **Brilho por horário / Brightness by time of day:** três níveis, sem sensor de luz.
- **Menus por categoria / Menus by category:** Trabalho, Jogos, Mídia, Sistema e OBS, com ícones novos.

## Como gravar / How to flash

1. Instale as bibliotecas TFT_eSPI, ArduinoJson, AsyncTCP, ESPAsyncWebServer e ESP32 BLE Keyboard.
2. Use [docs/User_Setup.h](docs/User_Setup.h) como base para o `User_Setup.h` da TFT_eSPI.
3. Copie `data/config/wificonfig.example.json` para `wificonfig.json` e preencha a sua rede.
4. Compile com a partição **No OTA (2MB APP/2MB SPIFFS)** e grave também a pasta `data` no SPIFFS.
5. Para abrir programas no PC, use o [FreeTouchDeck-Helper](FreeTouchDeck-Helper/LEIAME.txt).
