
#include <WiFi.h>
#include <PubSubClient.h>
#include "HX711.h"
#include "credenciales.h"
#include <time.h>

#define DOUT 19
#define SCK 18

HX711 balanza;
WiFiClient espClient;
PubSubClient mqtt(espClient);

const char* broker = "192.168.0.107";
const int puertoMQTT = 1883;
const char* topico = "TomemosAgua/mediciones";
const char* dispositivo = "TomemosAgua01";

const float FACTOR_CALIBRACION = 262.49;
const float PESO_BOTELLA_VACIA = 50.0;
const float CAPACIDAD_BOTELLA = 1000.0;
const float META_DIARIA = 1900.0;

const unsigned long INTERVALO = 180000UL;

unsigned long ultimaPublicacion = 0;
unsigned long ultimoIntentoWiFi = 0;
unsigned long ultimoIntentoMQTT = 0;

bool primeraPublicacion = true;
bool horaConfigurada = false;
bool primeraMedicion = true;

float aguaAnterior = 0;
float consumidoHoy = 0;

int diaAnterior = -1;

void conectarWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  if (millis() - ultimoIntentoWiFi < 10000 &&
      ultimoIntentoWiFi != 0) {
    return;
  }

  ultimoIntentoWiFi = millis();

  Serial.println("Conectando WiFi...");
  WiFi.begin(ssid, wifi_password);
}

void conectarMQTT() {
  if (WiFi.status() != WL_CONNECTED) {
    return;
  }

  if (mqtt.connected()) {
    return;
  }

  if (millis() - ultimoIntentoMQTT < 5000 &&
      ultimoIntentoMQTT != 0) {
    return;
  }

  ultimoIntentoMQTT = millis();

  Serial.println("Conectando a Mosquitto...");

  if (mqtt.connect(dispositivo, mqtt_user, mqtt_password)) {
    Serial.println("MQTT conectado");
  } else {
    Serial.print("Error MQTT: ");
    Serial.println(mqtt.state());
  }
}

float medirPeso() {
  if (!balanza.wait_ready_timeout(2000)) {
    return -1;
  }

  float peso = balanza.get_units(10);

  if (!isfinite(peso)) {
    return -1;
  }

  if (peso < 0) {
    peso = 0;
  }

  return peso;
}

void actualizarConsumo(float aguaActual) {
  struct tm fecha;

  if (getLocalTime(&fecha, 100)) {
    int diaActual = fecha.tm_year * 1000 + fecha.tm_yday;

    if (diaAnterior != diaActual) {
      consumidoHoy = 0;
      primeraMedicion = true;
      diaAnterior = diaActual;
    }
  }

  if (primeraMedicion) {
    aguaAnterior = aguaActual;
    primeraMedicion = false;
    return;
  }

  float diferencia = aguaAnterior - aguaActual;

  if (diferencia >= 10.0) {
    consumidoHoy += diferencia;
  }

  aguaAnterior = aguaActual;
}

void publicarMedicion() {
  float peso = medirPeso();

  if (peso < 0) {
    Serial.println("Error: no se pudo leer HX711");
    return;
  }

  float agua = peso - PESO_BOTELLA_VACIA;

  if (agua < 0) {
    agua = 0;
  }

  if (agua > CAPACIDAD_BOTELLA) {
    agua = CAPACIDAD_BOTELLA;
  }

  actualizarConsumo(agua);

  bool alerta = agua < 200.0;

  char mensaje[300];

  int longitud = snprintf(
    mensaje,
    sizeof(mensaje),
    "{\"dispositivo\":\"%s\","
    "\"peso_g\":%.2f,"
    "\"agua_ml\":%.2f,"
    "\"consumido_ml\":%.2f,"
    "\"meta_ml\":%.2f,"
    "\"alerta\":%s,"
    "\"bateria_pct\":null}",
    dispositivo,
    peso,
    agua,
    consumidoHoy,
    META_DIARIA,
    alerta ? "true" : "false"
  );

  if (longitud <= 0 || longitud >= sizeof(mensaje)) {
    Serial.println("Error al generar JSON");
    return;
  }

  Serial.println("----------------------");

  Serial.print("Peso real: ");
  Serial.print(peso, 2);
  Serial.println(" g");

  Serial.print("Agua estimada: ");
  Serial.print(agua, 2);
  Serial.println(" ml");

  Serial.print("Consumo acumulado: ");
  Serial.print(consumidoHoy, 2);
  Serial.println(" ml");

  if (mqtt.publish(topico, mensaje)) {
    Serial.println("Medicion enviada por MQTT");
    Serial.println(mensaje);

    ultimaPublicacion = millis();
    primeraPublicacion = false;
  } else {
    Serial.println("No se pudo publicar por MQTT");
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("Tomemos Agua - Sistema fisico");

  balanza.begin(DOUT, SCK);
  balanza.set_scale(FACTOR_CALIBRACION);

  if (!balanza.wait_ready_timeout(5000)) {
    Serial.println("HX711 no detectado");
    return;
  }

  Serial.println("Deja la balanza sin peso");
  delay(5000);

  balanza.tare(20);

  Serial.println("Balanza en cero");

  WiFi.mode(WIFI_STA);

  mqtt.setServer(broker, puertoMQTT);
  mqtt.setBufferSize(512);

  conectarWiFi();
}

void loop() {
  conectarWiFi();

  if (WiFi.status() == WL_CONNECTED) {
    if (!horaConfigurada) {
      configTime(-7 * 3600, 0,
                 "pool.ntp.org",
                 "time.google.com");
      horaConfigurada = true;
    }

    conectarMQTT();

    if (mqtt.connected()) {
      mqtt.loop();

      if (primeraPublicacion ||
          millis() - ultimaPublicacion >= INTERVALO) {
        publicarMedicion();
      }
    }
  }

  delay(100);
}
