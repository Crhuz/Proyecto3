#include <Arduino.h>
#include <WebServer.h>
#include <Wire.h>
#include "driver/i2c.h"
#include "WebUI.h"

// --- Configuración I2C ---
#define I2C_SLAVE_NUM     I2C_NUM_1
#define I2C_SLAVE_SDA_IO  21
#define I2C_SLAVE_SCL_IO  22
#define I2C_SLAVE_ADDR    0x08
#define RX_BUF_LEN        256
#define TX_BUF_LEN        256

// --- Pines del display 7 segmentos (directo) ---
const int segmentPins[7] = {14, 27, 26, 25, 33, 32, 15};

// --- WebServer ---
WebServer server(80);
uint8_t parking[8] = {0,0,0,0,0,0,0,0};
uint8_t i2c_rx_buf[RX_BUF_LEN];
bool i2cIniciado = false;

// --- Mapa de segmentos (a–g) para dígitos 0–9 (ánodo común)
const byte digits[10][7] = {
  {1,1,1,1,1,1,0}, // 0
  {0,1,1,0,0,0,0}, // 1
  {1,1,0,1,1,0,1}, // 2
  {1,1,1,1,0,0,1}, // 3
  {0,1,1,0,0,1,1}, // 4
  {1,0,1,1,0,1,1}, // 5
  {1,0,1,1,1,1,1}, // 6
  {1,1,1,0,0,0,0}, // 7
  {1,1,1,1,1,1,1}, // 8
  {1,1,1,1,0,1,1}  // 9
};

// --- Actualizar display con un número 0–9 ---
void showDigit(int num) {
  if (num < 0 || num > 9) num = 0; // Seguridad
  for (int i = 0; i < 7; i++) {
    digitalWrite(segmentPins[i], digits[num][i] ? HIGH : LOW); 
  }
}

// --- Calcular y mostrar parqueos libres ---
void updateDisplay() {
  int libres = 0;
  for (int i = 0; i < 8; i++) if (parking[i] == 0) libres++;
  Serial.printf("[DISPLAY] Libres: %d\n", libres);
  showDigit(libres);
}

// --- Procesar mensaje I2C ---
void processReceived(const String& msg)
{
  // Caso 1: inicialización TOTAL:x
  if (msg.startsWith("TOTAL:")) {
    int libres = msg.substring(6).toInt();
    Serial.printf("[I2C] Recibido total de parqueos libres: %d\n", libres);
    showDigit(libres);  // Muestra directamente en el display
    return;
  }

  // Caso 2: formato normal N:V
  int colonIndex = msg.indexOf(':');
  if (colonIndex <= 0) {
    Serial.printf("[I2C] Formato inválido: %s\n", msg.c_str());
    return;
  }

  int parkingNum = msg.substring(0, colonIndex).toInt();
  int value = msg.substring(colonIndex + 1).toInt();

  if (parkingNum < 1 || parkingNum > 8) return;

  parking[parkingNum - 1] = value;
  Serial.printf("[I2C] Parqueo %d -> %s\n", parkingNum, value ? "Ocupado" : "Libre");

  updateDisplay(); // 🔁 Recalcula y muestra número actual de libres
}

// --- Inicialización I2C ---
bool initI2CSlave() {
  i2c_driver_delete(I2C_SLAVE_NUM);
  i2c_config_t conf = {};
  conf.mode = I2C_MODE_SLAVE;
  conf.sda_io_num = I2C_SLAVE_SDA_IO;
  conf.scl_io_num = I2C_SLAVE_SCL_IO;
  conf.sda_pullup_en = GPIO_PULLUP_ENABLE;
  conf.scl_pullup_en = GPIO_PULLUP_ENABLE;
  conf.slave.addr_10bit_en = 0;
  conf.slave.slave_addr = I2C_SLAVE_ADDR;

  if (i2c_param_config(I2C_SLAVE_NUM, &conf) != ESP_OK) return false;
  if (i2c_driver_install(I2C_SLAVE_NUM, conf.mode, RX_BUF_LEN, TX_BUF_LEN, 0) != ESP_OK) return false;

  Serial.println("✅ I2C Slave configurado correctamente.");
  return true;
}

// --- Tarea I2C ---
void taskI2C(void* parameter) {
  while (true) {
    int ret = i2c_slave_read_buffer(I2C_SLAVE_NUM, i2c_rx_buf, RX_BUF_LEN, 10 / portTICK_PERIOD_MS);
    if (ret > 0) {
      String msg = "";
      for (int i = 0; i < ret; i++) {
        char c = (char)i2c_rx_buf[i];
        if (c == '\n' || c == '\r') break;
        msg += c;
      }
      processReceived(msg);
      memset(i2c_rx_buf, 0, RX_BUF_LEN);
    }
    vTaskDelay(20 / portTICK_PERIOD_MS);
  }
}

void setupNativeI2C() {
  pinMode(I2C_SLAVE_SDA_IO, INPUT_PULLUP);
  pinMode(I2C_SLAVE_SCL_IO, INPUT_PULLUP);
  delay(10);
  if (digitalRead(I2C_SLAVE_SDA_IO) == HIGH && digitalRead(I2C_SLAVE_SCL_IO) == HIGH) {
    if (initI2CSlave()) {
      xTaskCreatePinnedToCore(taskI2C, "taskI2C", 4096, NULL, 1, NULL, 0);
      i2cIniciado = true;
    }
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("\n🚗 Iniciando sistema de parqueo...");

  for (int i = 0; i < 7; i++) {
    pinMode(segmentPins[i], OUTPUT);
    digitalWrite(segmentPins[i], HIGH); // Apaga todo (ánodo común)
  }

  WiFi.begin("CRTSTDS", "ngmc6126");
  while (WiFi.status() != WL_CONNECTED) { delay(300); Serial.print("."); }
  Serial.printf("\nWiFi conectado: %s\n", WiFi.localIP().toString().c_str());

  WebUI::begin(&server, parking);
  server.begin();

  updateDisplay(); // Mostrar valor inicial
}

void loop() {
  server.handleClient();
  if (!i2cIniciado) {
    setupNativeI2C();
    delay(250);
  }
}
