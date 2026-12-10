#include <esp_now.h>
#include <WiFi.h>
#include <esp_wifi.h>   // Para fijar el canal

// MAC del receptor (cámbiala por la real)
uint8_t macReceptor[] = {0x58, 0x2a, 0xbd, 0xd3, 0xc3, 0xf8};

const int pinX = 34;
const int pinY = 35;

// Centro calibrado del joystick
int centroX = 2048;
int centroY = 2048;

// Zona muerta alrededor del centro (ajusta si es necesario)
const int ZONA_MUERTA = 0;

// Estructura: ahora x e y ya van en rango -255..255
typedef struct {
  int x;
  int y;
} DatosControl;

DatosControl datos;
esp_now_peer_info_t peerInfo;

// Lee el centro promedio de un eje (joystick en reposo)
int leerCentro(int pin) {
  long suma = 0;
  for (int i = 0; i < 50; i++) {
    suma += analogRead(pin);
    delay(5);
  }
  return suma / 50;
}

// Convierte lectura cruda a -255..255 con zona muerta
int mapearEje(int lectura, int centro) {
  int delta = lectura - centro;

  if (abs(delta) < ZONA_MUERTA) {
    return 0;
  }

  if (delta > 0) {
    return map(delta, ZONA_MUERTA, 4095 - centro, 0, 255);
  } else {
    return map(delta, -ZONA_MUERTA, -centro, 0, -255);
  }
}

void setup() {
  Serial.begin(115200);

  // Calibración: no muevas el joystick durante este tiempo
  Serial.println("Calibrando joystick... no lo muevas");
  delay(1000);
  centroX = leerCentro(pinX);
  centroY = leerCentro(pinY);
  Serial.print("Centro X: "); Serial.println(centroX);
  Serial.print("Centro Y: "); Serial.println(centroY);

  WiFi.mode(WIFI_STA);

  // Fijar canal WiFi (debe coincidir con el receptor)
  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);

  if (esp_now_init() != ESP_OK) {
    Serial.println("Error al iniciar ESP-NOW");
    return;
  }

  memcpy(peerInfo.peer_addr, macReceptor, 6);
  peerInfo.channel = 1;          // Mismo canal
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Error al agregar el receptor");
    return;
  }
}

void loop() {
  datos.x = mapearEje(analogRead(pinX), centroX);
  datos.y = mapearEje(analogRead(pinY), centroY);

  esp_now_send(macReceptor, (uint8_t *)&datos, sizeof(datos));
  delay(30);

}