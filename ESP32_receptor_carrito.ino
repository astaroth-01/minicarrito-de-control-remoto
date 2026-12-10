#include <esp_now.h>
#include <WiFi.h>
#include <esp_wifi.h>   // Para fijar el canal

// Pines de dirección (Puentes H)
const int izqAdelante = 25;
const int izqAtras    = 26;
const int derAdelante = 27;
const int derAtras    = 14;

// Pines de velocidad (PWM -> ENA y ENB)
const int pwmIzq = 32;
const int pwmDer = 33;

// Estructura idéntica a la del emisor
typedef struct {
  int x;   // giro     (-255..255)
  int y;   // avance   (-255..255)
} DatosControl;

DatosControl datosRecibidos = {0, 0};
volatile unsigned long ultimoPaquete = 0;

// Callback según versión del core
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
void alRecibirDatos(const esp_now_recv_info_t *info, const uint8_t *datos, int len) {
#else
void alRecibirDatos(const uint8_t *mac, const uint8_t *datos, int len) {
#endif
  if (len == sizeof(DatosControl)) {
    memcpy(&datosRecibidos, datos, sizeof(DatosControl));
    ultimoPaquete = millis();
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(izqAdelante, OUTPUT);
  pinMode(izqAtras, OUTPUT);
  pinMode(derAdelante, OUTPUT);
  pinMode(derAtras, OUTPUT);
  pinMode(pwmIzq, OUTPUT);
  pinMode(pwmDer, OUTPUT);

  detener();

  WiFi.mode(WIFI_STA);

  // Fijar el mismo canal que el emisor
  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);

  if (esp_now_init() != ESP_OK) {
    Serial.println("Error al iniciar ESP-NOW");
    return;
  }

  esp_now_register_recv_cb(alRecibirDatos);
}

void loop() {
  // Seguridad: detener si se pierde la señal por más de 500 ms
  if (millis() - ultimoPaquete > 500) {
    detener();
    return;
  }

  // El emisor ya envía valores en -255..255
  int aceleracion = datosRecibidos.y;
  int giro        = datosRecibidos.x;

  // Mezcla para control suave
  int velIzq = constrain(aceleracion + giro, -255, 255);
  int velDer = constrain(aceleracion - giro, -255, 255);

  moverLado(izqAdelante, izqAtras, pwmIzq, velIzq);
  moverLado(derAdelante, derAtras, pwmDer, velDer);

  Serial.println(aceleracion);
  Serial.println(giro);

}

// Controla dirección y velocidad PWM de un lado completo
void moverLado(int pinAdelante, int pinAtras, int pinPWM, int velocidad) {
  int potencia = abs(velocidad);

  // Evita zumbidos a velocidades muy bajas
  if (potencia < 60) {
    potencia = 0;
  }

  if (velocidad > 0 && potencia > 0) {
    digitalWrite(pinAdelante, HIGH);
    digitalWrite(pinAtras, LOW);
  } else if (velocidad < 0 && potencia > 0) {
    digitalWrite(pinAdelante, LOW);
    digitalWrite(pinAtras, HIGH);
  } else {
    digitalWrite(pinAdelante, LOW);
    digitalWrite(pinAtras, LOW);
  }

  analogWrite(pinPWM, potencia);
}

void detener() {
  moverLado(izqAdelante, izqAtras, pwmIzq, 0);
  moverLado(derAdelante, derAtras, pwmDer, 0);
}