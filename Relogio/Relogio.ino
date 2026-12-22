#include <SPI.h>
#include <TFT_eSPI.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <time.h>
#include "config.h"

TFT_eSPI tft = TFT_eSPI();

const char* ssid = WIFI_SSID;
const char* password = WIFI_SENHA;

const char* ntpServer = "pool.ntp.org";
const long  gmtOffset_sec = -3 * 3600; // Horário de Brasília (UTC-3)
const int   daylightOffset_sec = 0;

const char* diasSemana[] = {"Domingo", "Segunda-feira", "Terca-feira", "Quarta-feira", "Quinta-feira", "Sexta-feira", "Sabado"};

enum Condicao { COND_LIMPO, COND_NUBLADO, COND_CHUVA, COND_TEMPESTADE, COND_NEVE, COND_NEVOA };

const int CX = 160; // centro horizontal (tela 320x240, rotacao 3)

// Brilho automatico da tela (PWM no pino do backlight)
const int TFT_BL_PIN = 21;
const int BRILHO_DIA = 255;       // 100% - das 10h as 22h
const int BRILHO_NOITE = 64;      // 25%  - das 22h as 10h
const int HORA_INICIO_DIA = 10;
const int HORA_INICIO_NOITE = 22;
int brilhoAtual = -1;

void atualizaBrilho(int hora) {
  bool horarioDiurno = (hora >= HORA_INICIO_DIA && hora < HORA_INICIO_NOITE);
  int alvo = horarioDiurno ? BRILHO_DIA : BRILHO_NOITE;
  if (alvo != brilhoAtual) {
    brilhoAtual = alvo;
    ledcWrite(TFT_BL_PIN, brilhoAtual);
    Serial.printf("[BRILHO] %d (hora %d)\n", brilhoAtual, hora);
  }
}

// Montenegro, RS
const char* WEATHER_URL =
  "https://api.open-meteo.com/v1/forecast?latitude=-29.68861&longitude=-51.46111&current=temperature_2m,weather_code,is_day&timezone=America%2FSao_Paulo";

float temperaturaAtual = NAN;
int codigoClima = -1;
bool ehDia = true;
unsigned long ultimaAtualizacaoClima = 0;
const unsigned long INTERVALO_CLIMA_MS = 10UL * 60UL * 1000UL; // 10 minutos

// Posicao do bloco clima (icone + temperatura), no topo
const int ICON_CX = 195;
const int ICON_CY = 26;
const int TEMP_CX = 118;
const int TEMP_CY = 25;

Condicao classificaClima(int codigo) {
  if (codigo == 0) return COND_LIMPO;
  if (codigo == 45 || codigo == 48) return COND_NEVOA;
  if (codigo >= 51 && codigo <= 67) return COND_CHUVA;
  if (codigo >= 71 && codigo <= 77) return COND_NEVE;
  if (codigo >= 80 && codigo <= 82) return COND_CHUVA;
  if (codigo >= 85 && codigo <= 86) return COND_NEVE;
  if (codigo >= 95) return COND_TEMPESTADE;
  return COND_NUBLADO; // 1,2,3 e demais
}

void atualizaClima() {
  if (WiFi.status() != WL_CONNECTED) return;

  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;

  if (!http.begin(client, WEATHER_URL)) return;
  int code = http.GET();
  if (code == 200) {
    String payload = http.getString();
    JsonDocument doc;
    if (!deserializeJson(doc, payload)) {
      temperaturaAtual = doc["current"]["temperature_2m"].as<float>();
      codigoClima = doc["current"]["weather_code"].as<int>();
      ehDia = doc["current"]["is_day"].as<int>() == 1;
      Serial.printf("[CLIMA] %.1f C, codigo=%d, dia=%d\n", temperaturaAtual, codigoClima, ehDia);
    }
  } else {
    Serial.printf("[CLIMA] Erro HTTP %d\n", code);
  }
  http.end();
}

// ---------- Icones de clima (desenhados com formas, sem imagens) ----------

void desenhaSol(int cx, int cy) {
  tft.fillCircle(cx, cy, 9, TFT_YELLOW);
  for (int i = 0; i < 8; i++) {
    float a = i * PI / 4.0;
    int x0 = cx + cos(a) * 12, y0 = cy + sin(a) * 12;
    int x1 = cx + cos(a) * 16, y1 = cy + sin(a) * 16;
    tft.drawLine(x0, y0, x1, y1, TFT_YELLOW);
  }
}

void desenhaLua(int cx, int cy) {
  tft.fillCircle(cx, cy, 10, 0xFFDB);
  tft.fillCircle(cx + 5, cy - 4, 9, TFT_BLACK);
}

void desenhaNuvem(int cx, int cy, uint16_t cor) {
  tft.fillCircle(cx - 9, cy + 3, 7, cor);
  tft.fillCircle(cx + 2, cy - 4, 9, cor);
  tft.fillCircle(cx + 12, cy + 3, 7, cor);
  tft.fillRoundRect(cx - 15, cy, 34, 10, 4, cor);
}

void desenhaChuva(int cx, int cy) {
  desenhaNuvem(cx, cy - 4, 0xC618);
  for (int i = -1; i <= 1; i++) {
    int x = cx + i * 9;
    tft.drawLine(x, cy + 13, x - 3, cy + 20, 0x051F);
  }
}

void desenhaTempestade(int cx, int cy) {
  desenhaNuvem(cx, cy - 4, 0x7BEF);
  tft.fillTriangle(cx - 2, cy + 11, cx + 6, cy + 11, cx - 2, cy + 20, TFT_YELLOW);
  tft.fillTriangle(cx - 2, cy + 20, cx + 4, cy + 14, cx + 6, cy + 20, TFT_YELLOW);
}

void desenhaNeve(int cx, int cy) {
  desenhaNuvem(cx, cy - 4, 0xC618);
  for (int i = -1; i <= 1; i++) {
    int x = cx + i * 9;
    tft.fillCircle(x, cy + 17, 2, TFT_WHITE);
  }
}

void desenhaNevoa(int cx, int cy) {
  for (int i = 0; i < 3; i++) {
    tft.drawFastHLine(cx - 16, cy - 4 + i * 6, 32, 0xAD55);
    tft.drawFastHLine(cx - 16, cy - 3 + i * 6, 32, 0xAD55);
  }
}

void desenhaIconeClima(int cx, int cy) {
  if (codigoClima < 0) return; // ainda nao carregou
  Condicao c = classificaClima(codigoClima);
  switch (c) {
    case COND_LIMPO:      ehDia ? desenhaSol(cx, cy) : desenhaLua(cx, cy); break;
    case COND_NUBLADO:    desenhaNuvem(cx, cy, TFT_WHITE); break;
    case COND_CHUVA:      desenhaChuva(cx, cy); break;
    case COND_TEMPESTADE: desenhaTempestade(cx, cy); break;
    case COND_NEVE:       desenhaNeve(cx, cy); break;
    case COND_NEVOA:      desenhaNevoa(cx, cy); break;
  }
}

// ---------- Desenho da secao de clima (topo) ----------

void desenhaTemperatura() {
  tft.fillRect(0, 2, 320, 46, TFT_BLACK);

  desenhaIconeClima(ICON_CX, ICON_CY);

  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(0x07FF, TFT_BLACK);

  if (isnan(temperaturaAtual)) {
    tft.drawString("--", TEMP_CX, TEMP_CY, 4);
    return;
  }

  char numBuf[8];
  snprintf(numBuf, sizeof(numBuf), "%.0f", temperaturaAtual);
  String texto = String(numBuf) + "C";
  tft.drawString(texto, TEMP_CX, TEMP_CY, 4);

  // Simbolo de grau desenhado a parte (as fontes nao tem o caractere '°')
  int w = tft.textWidth(texto, 4);
  int cxGrau = TEMP_CX + w / 2 + 5;
  tft.drawCircle(cxGrau, TEMP_CY - 10, 3, 0x07FF);
}

void setup() {
  Serial.begin(115200);

  // Desabilita o CS do slot de SD (compartilha o barramento SPI com a tela)
  pinMode(5, OUTPUT);
  digitalWrite(5, HIGH);

  ledcAttach(TFT_BL_PIN, 5000, 8); // PWM: pino, frequencia, resolucao (8 bits = 0-255)
  ledcWrite(TFT_BL_PIN, BRILHO_DIA); // comeca no brilho normal

  tft.init();
  tft.setRotation(3);
  tft.fillScreen(TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString("Conectando Wi-Fi...", CX, 120, 4);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi conectado!");

  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  atualizaClima();
  ultimaAtualizacaoClima = millis();

  // Layout fixo, desenhado uma unica vez
  tft.fillScreen(TFT_BLACK);
  tft.drawFastHLine(30, 52, 260, 0x39C7);
  tft.drawFastHLine(30, 168, 260, 0x39C7);
  desenhaTemperatura(); // desenha uma vez; so redesenha quando o clima for atualizado de novo
}

String ultimaLinhaData = "";

void loop() {
  if (millis() - ultimaAtualizacaoClima >= INTERVALO_CLIMA_MS) {
    ultimaAtualizacaoClima = millis();
    atualizaClima();
    desenhaTemperatura();
  }

  struct tm timeinfo;
  tft.setTextDatum(MC_DATUM);

  if (getLocalTime(&timeinfo)) {
    atualizaBrilho(timeinfo.tm_hour);

    char horaBuf[16];
    strftime(horaBuf, sizeof(horaBuf), "%H:%M:%S", &timeinfo);

    char dataBuf[16];
    strftime(dataBuf, sizeof(dataBuf), "%d/%m/%Y", &timeinfo);

    // Meio: hora grande, estilo digital
    tft.setTextColor(TFT_GREEN, TFT_BLACK);
    tft.drawString(horaBuf, CX - 1, 110, 7);

    // Baixo: data e dia da semana lado a lado, fonte menor
    // (so redesenha quando o texto muda, evitando flicker todo segundo)
    char linha[48];
    snprintf(linha, sizeof(linha), "%s - %s", dataBuf, diasSemana[timeinfo.tm_wday]);
    if (ultimaLinhaData != linha) {
      ultimaLinhaData = linha;
      tft.fillRect(0, 185, 320, 26, TFT_BLACK);
      tft.setTextColor(TFT_WHITE, TFT_BLACK);
      tft.drawString(linha, CX, 198, 2);
    }
  } else {
    tft.fillScreen(TFT_BLACK);
    tft.setTextColor(TFT_RED, TFT_BLACK);
    tft.drawString("Falha ao obter hora", CX, 120, 4);
  }
  delay(1000);
}
