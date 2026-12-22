#include <SPI.h>
#include <TFT_eSPI.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include "config.h"

TFT_eSPI tft = TFT_eSPI();

const char* ssid = WIFI_SSID;
const char* password = WIFI_SENHA;

// IP do PC na rede local rodando o LibreHardwareMonitor (Options > Remote Web Server > Run)
const char* PC_IP = PC_ENDERECO;
const int   PC_PORTA = 8085;

const int CX = 160; // centro horizontal (tela 320x240, rotacao 3)
const unsigned long INTERVALO_MS = 2000;
unsigned long ultimaAtualizacao = 0;

bool conectadoAoPC = false;

float cpuLoad = NAN, cpuTemp = NAN;
float gpuLoad = NAN, gpuTemp = NAN;
float ramLoad = NAN;

// ---------- Extrai um valor de uma linha do formato Prometheus do LibreHardwareMonitor ----------
// Procura a linha que comeca com "nomeMetrica {" e contem sensorName="valorSensor" e (opcional) hardwareIdFiltro
float extraiValor(const String &corpo, const String &nomeMetrica, const String &sensorName, const String &hardwareIdFiltro = "") {
  int pos = 0;
  String marcaSensor = "\"sensorName\"=\"" + sensorName + "\"";
  while (true) {
    int idx = corpo.indexOf(nomeMetrica + " {", pos);
    if (idx == -1) return NAN;
    int fimLinha = corpo.indexOf('\n', idx);
    if (fimLinha == -1) fimLinha = corpo.length();
    String linha = corpo.substring(idx, fimLinha);

    bool nomeOk = linha.indexOf(marcaSensor) != -1;
    bool hwOk = hardwareIdFiltro.length() == 0 || linha.indexOf(hardwareIdFiltro) != -1;

    if (nomeOk && hwOk) {
      int chave = linha.lastIndexOf('}');
      String valorStr = linha.substring(chave + 1);
      valorStr.trim();
      return valorStr.toFloat();
    }
    pos = fimLinha;
  }
}

bool buscaDadosPC() {
  if (WiFi.status() != WL_CONNECTED) return false;

  HTTPClient http;
  String url = String("http://") + PC_IP + ":" + PC_PORTA + "/metrics";
  if (!http.begin(url)) return false;

  int code = http.GET();
  if (code != 200) {
    Serial.printf("[PC] Erro HTTP %d\n", code);
    http.end();
    return false;
  }

  String corpo = http.getString();
  http.end();

  cpuLoad = extraiValor(corpo, "lhm_cpu_load_percent", "CPU Total");
  cpuTemp = extraiValor(corpo, "lhm_cpu_temperature_celsius", "CPU Package");
  gpuLoad = extraiValor(corpo, "lhm_gpunvidia_load_percent", "GPU Core");
  gpuTemp = extraiValor(corpo, "lhm_gpunvidia_temperature_celsius", "GPU Core");
  ramLoad = extraiValor(corpo, "lhm_memory_load_percent", "Memory", "/ram");

  Serial.printf("[PC] CPU %.0f%% %.0fC | GPU %.0f%% %.0fC | RAM %.0f%%\n",
                cpuLoad, cpuTemp, gpuLoad, gpuTemp, ramLoad);
  return true;
}

// ---------- Desenho ----------

uint16_t corPorUso(float pct) {
  if (isnan(pct)) return TFT_DARKGREY;
  if (pct < 50) return TFT_GREEN;
  if (pct < 80) return TFT_YELLOW;
  return TFT_RED;
}

void desenhaBarra(int x, int y, int w, int h, float pct) {
  tft.drawRoundRect(x, y, w, h, 4, 0x7BEF);
  int largura = isnan(pct) ? 0 : (int)((w - 4) * constrain(pct, 0.0f, 100.0f) / 100.0f);
  tft.fillRect(x + 2, y + 2, w - 4, h - 4, TFT_BLACK);
  if (largura > 0) tft.fillRoundRect(x + 2, y + 2, largura, h - 4, 3, corPorUso(pct));
}

void desenhaTextoValor(int x, int y, float pct, const char* sufixo) {
  tft.setTextDatum(ML_DATUM);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  char buf[16];
  if (isnan(pct)) snprintf(buf, sizeof(buf), "--%s", sufixo);
  else snprintf(buf, sizeof(buf), "%.0f%s", pct, sufixo);
  tft.fillRect(x, y - 10, 60, 20, TFT_BLACK);
  tft.drawString(buf, x, y, 2);
}

void desenhaBloco(int y, const char* titulo, float uso, float temp, bool temTemp) {
  tft.setTextDatum(ML_DATUM);
  tft.setTextColor(0x7BEF, TFT_BLACK);
  tft.drawString(titulo, 20, y, 4);

  desenhaBarra(20, y + 22, 220, 20, uso);
  desenhaTextoValor(250, y + 32, uso, "%");

  if (temTemp) {
    desenhaTextoValor(250, y + 8, temp, "C");
  }
}

void desenhaTela() {
  desenhaBloco(30, "CPU", cpuLoad, cpuTemp, true);
  desenhaBloco(100, "GPU", gpuLoad, gpuTemp, true);
  desenhaBloco(170, "RAM", ramLoad, 0, false);

  tft.setTextDatum(MC_DATUM);
  tft.fillRect(0, 218, 320, 20, TFT_BLACK);
  tft.setTextColor(conectadoAoPC ? TFT_GREEN : TFT_RED, TFT_BLACK);
  tft.drawString(conectadoAoPC ? ("PC: " + String(PC_IP)) : "PC offline", CX, 226, 1);
}

void setup() {
  Serial.begin(115200);

  // Desabilita o CS do slot de SD (compartilha o barramento SPI com a tela)
  pinMode(5, OUTPUT);
  digitalWrite(5, HIGH);

  pinMode(21, OUTPUT);
  digitalWrite(21, HIGH); // liga backlight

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

  tft.fillScreen(TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(0xFFE0, TFT_BLACK);
  tft.drawString("MONITOR PC", CX, 12, 2);
  tft.drawFastHLine(20, 22, 280, 0x39C7);

  conectadoAoPC = buscaDadosPC();
  ultimaAtualizacao = millis();
  desenhaTela();
}

void loop() {
  if (millis() - ultimaAtualizacao >= INTERVALO_MS) {
    ultimaAtualizacao = millis();
    conectadoAoPC = buscaDadosPC();
    desenhaTela();
  }
  delay(50);
}
