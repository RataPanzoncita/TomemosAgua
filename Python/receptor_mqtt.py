import json
import pymysql
import paho.mqtt.client as mqtt
import configparser
from pathlib import Path

# CONFIGURACION MQTT
BROKER = "localhost"
PUERTO = 1883
TOPICO = "TomemosAgua/mediciones"
USUARIO_MQTT = "tomemosagua"

# CONFIGURACION MARIADB
USUARIO_DB = "raspi"
BASE_DATOS = "tomemosagua"

# LEER CREDENCIALES AUTOMATICAMENTE
carpeta_config = Path.home() / ".config" / "TomemosAgua"

config_mqtt = configparser.ConfigParser(interpolation=None)
config_mqtt.read(carpeta_config / "mqtt.cnf")

config_db = configparser.ConfigParser(interpolation=None)
config_db.read(carpeta_config / "mariadb.cnf")

USUARIO_MQTT = config_mqtt["client"]["username"]
password_mqtt = config_mqtt["client"]["password"]

USUARIO_DB = config_db["client"]["user"]
password_db = config_db["client"]["password"]


# CONEXION CON MARIADB
def guardar_medicion(datos):
    conexion = None

    try:
        conexion = pymysql.connect(
            host="localhost",
            user=USUARIO_DB,
            password=password_db,
            database=BASE_DATOS
        )

        with conexion.cursor() as cursor:
            sql = """
                INSERT INTO mediciones
                (dispositivo, peso_g, agua_ml,
                 consumido_ml, meta_ml, alerta, bateria_pct)
                VALUES (%s, %s, %s, %s, %s, %s, %s)
            """

            valores = (
                datos.get("dispositivo", "TomemosAgua01"),
                datos.get("peso_g"),
                datos.get("agua_ml"),
                datos.get("consumido_ml"),
                datos.get("meta_ml"),
                datos.get("alerta", False),
                datos.get("bateria_pct")
            )

            cursor.execute(sql, valores)

        conexion.commit()
        print("Medicion guardada en MariaDB")

    except pymysql.MySQLError as error:
        print("Error en MariaDB:", error)

    finally:
        if conexion is not None:
            conexion.close()


# CONEXION MQTT
def al_conectar(client, userdata, flags, reason_code, properties):
    if reason_code == 0:
        print("Conectado correctamente al broker MQTT")
        client.subscribe(TOPICO)
    else:
        print("Error de conexion MQTT:", reason_code)


# RECEPCION DE MENSAJES
def al_recibir(client, userdata, msg):
    try:
        mensaje = msg.payload.decode("utf-8")
        datos = json.loads(mensaje)

        if not isinstance(datos, dict):
            print("El mensaje no contiene un objeto JSON")
            return

        print("Mensaje recibido:", datos)

        guardar_medicion(datos)

    except (UnicodeDecodeError, json.JSONDecodeError) as error:
        print("Error al interpretar mensaje:", error)


# INICIAR CLIENTE MQTT
cliente = mqtt.Client(
    mqtt.CallbackAPIVersion.VERSION2
)

cliente.username_pw_set(USUARIO_MQTT, password_mqtt)

cliente.on_connect = al_conectar
cliente.on_message = al_recibir

cliente.connect(BROKER, PUERTO, 60)

print("Esperando mediciones de Tomemos Agua...")

cliente.loop_forever()
