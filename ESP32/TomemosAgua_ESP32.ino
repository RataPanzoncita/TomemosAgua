#include <WiFi.h>
#include <PubSubClient.h>
#include <time.h>
#include "credenciales.h"

const char* mqtt_server = "192.168.0.107";
const int mqtt_port = 1883;
const char* mqtt_topic = "TomemosAgua/mediciones";

WiFiClient espClient;
PubSubClient client(espClient);

const int capacidad_ml = 1000;
const int botella_vacia_g = 150;
const int meta_ml = 1900;
const int limite_diario_ml = 2000;

int agua_ml = 1000;
int consumido_diario_ml = 0;

int dia_actual = -1;
int ultimo_intervalo = -1;
int intervalos_sin_beber = 0;

void conectarWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, wifi_password);

  while (WiFi.status() != WL_CONNECTED) {
    Serial.println("Conectando a WiFi...");
    delay(1000);
  }

  Serial.println("WiFi conectado");
  Serial.print("IP ESP32: ");
  Serial.println(WiFi.localIP());
}

void conectarMQTT() {
  while (!client.connected()) {
    Serial.println("Conectando a Mosquitto...");

    if (client.connect(
          "TomemosAgua01",
          mqtt_user,
          mqtt_password
        )) {
      Serial.println("MQTT conectado");
    } else {
      Serial.print("Error MQTT: ");
      Serial.println(client.state());
      delay(3000);
    }
  }
}

void simularConsumo() {
  if (consumido_diario_ml >= limite_diario_ml) {
    return;
  }

  int probabilidad = random(0, 100);

  if (probabilidad < 65) {
    int bebida_ml = random(70, 181);

    int disponible_diario =
        limite_diario_ml - consumido_diario_ml;

    if (bebida_ml > disponible_diario) {
      bebida_ml = disponible_diario;
    }

    if (bebida_ml > agua_ml) {
      agua_ml = capacidad_ml;
      Serial.println("Botella rellenada");
    }

    agua_ml -= bebida_ml;
    consumido_diario_ml += bebida_ml;

    intervalos_sin_beber = 0;

    Serial.print("Persona bebio: ");
    Serial.print(bebida_ml);
    Serial.println(" ml");

  } else {
    intervalos_sin_beber++;
    Serial.println("Sin consumo de agua");
  }
}

void enviarMedicion() {
  int peso_g = botella_vacia_g + agua_ml;

  bool alerta = intervalos_sin_beber >= 4;

  char mensaje[250];

  snprintf(
    mensaje,
    sizeof(mensaje),
    "{\"dispositivo\":\"TomemosAgua01\","
    "\"peso_g\":%d,"
    "\"agua_ml\":%d,"
    "\"consumido_ml\":%d,"
    "\"meta_ml\":%d,"
    "\"alerta\":%s,"
    "\"bateria_pct\":90}",
    peso_g,
    agua_ml,
    consumido_diario_ml,
    meta_ml,
    alerta ? "true" : "false"
  );

  if (client.publish(mqtt_topic, mensaje)) {
    Serial.print("Enviado: ");
    Serial.println(mensaje);
  } else {
    Serial.println("Error al publicar");
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  randomSeed(esp_random());

  conectarWiFi();

  client.setServer(mqtt_server, mqtt_port);

  conectarMQTT();

  configTime(
    -7 * 3600,
    0,
    "pool.ntp.org",
    "time.google.com"
  );

  Serial.println("Tomemos Agua 2.0 iniciado");
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    conectarWiFi();
  }

  if (!client.connected()) {
    conectarMQTT();
  }

  client.loop();

  struct tm tiempo;

  if (!getLocalTime(&tiempo, 1000)) {
    delay(1000);
    return;
  }

  int dia = tiempo.tm_yday;
  int hora = tiempo.tm_hour;
  int minuto = tiempo.tm_min;

  if (dia_actual != dia) {
    dia_actual = dia;

    agua_ml = capacidad_ml;
    consumido_diario_ml = 0;

    intervalos_sin_beber = 0;
    ultimo_intervalo = -1;

    Serial.println("Nuevo dia de monitoreo");
  }

  if (hora >= 8 && hora <= 22) {
    int intervalo_actual = hora * 2 + minuto / 30;

    if (intervalo_actual != ultimo_intervalo) {
      ultimo_intervalo = intervalo_actual;

      if (hora != 8 || minuto >= 30) {
        simularConsumo();
      }

      enviarMedicion();
    }
  }

  delay(1000);
}
