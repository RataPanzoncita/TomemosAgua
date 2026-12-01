# 💧 Tomemos Agua

## Descripción del proyecto

Tomemos Agua es un proyecto de Internet Industrial de las Cosas (IIoT) desarrollado para monitorear el consumo de agua de una persona mediante una ESP32.

El objetivo principal es llevar un seguimiento de la cantidad de agua consumida durante el día, considerando una meta de hidratación de entre 1,800 y 2,000 mililitros.

El sistema utiliza comunicación MQTT para transmitir los datos desde la ESP32 hacia un servidor Ubuntu. Posteriormente, un programa desarrollado en Python recibe las mediciones y las almacena en una base de datos MariaDB.

La información puede visualizarse mediante dashboards desarrollados en Streamlit y Grafana. Además, el sistema cuenta con respaldos automáticos de la base de datos en Google Drive.

## Arquitectura del sistema

**ESP32 → Mosquitto (MQTT) → Python → MariaDB**

A partir de MariaDB, la información sigue dos rutas:

**Visualización:** MariaDB → Streamlit / Grafana

**Respaldo:** MariaDB → rclone → Google Drive

## Componentes y herramientas utilizadas

### Hardware

- ESP32.
- Computadora con Windows.
- Máquina virtual Ubuntu mediante VirtualBox.
- Celda de carga y módulo HX711 (pendientes de integración física).

### Software

- Arduino IDE.
- Ubuntu.
- Mosquitto.
- Python.
- MariaDB.
- Streamlit.
- Grafana.
- rclone.
- Google Drive.
- GitHub.

## Funcionamiento del sistema

La ESP32 genera mediciones relacionadas con el consumo de agua y las transmite mediante MQTT al servidor Mosquitto instalado en Ubuntu.

Un programa desarrollado en Python recibe los mensajes y almacena la información en MariaDB.

Los registros contienen información como:

- Identificador del dispositivo.
- Fecha y hora de la medición.
- Peso de la botella.
- Cantidad de agua restante.
- Cantidad de agua consumida.
- Meta de hidratación.
- Estado de alerta.
- Porcentaje de batería.

Posteriormente, estos datos pueden consultarse mediante Streamlit y Grafana.

El sistema también utiliza cron para realizar respaldos automáticos de MariaDB y rclone para enviarlos a Google Drive.

## Organización del repositorio

### ESP32
Contiene el código utilizado para establecer la conexión Wi-Fi, comunicarse con Mosquitto y enviar las mediciones mediante MQTT.

### MQTT
Incluye la configuración del broker Mosquitto.

### Python
Contiene el receptor MQTT encargado de almacenar las mediciones y el programa utilizado para generar el historial de datos.

### MariaDB
Incluye la estructura SQL de la base de datos utilizada para almacenar las mediciones.

### GoogleDrive
Contiene el script de respaldo automático y la programación de cron.

### Streamlit
Incluye el código del dashboard utilizado para consultar las mediciones recientes.

### Grafana
Contiene el dashboard exportado en formato JSON con las gráficas del consumo de agua.

### Ubuntu
Incluye la configuración del servicio systemd utilizado para ejecutar automáticamente el receptor Python.

### Evidencias
Carpeta destinada a capturas de pantalla y resultados de funcionamiento del sistema.

## Características del monitoreo

| Característica | Descripción |
|---|---|
| Capacidad de botella | 1,000 ml |
| Objetivo diario | 1,800 a 2,000 ml |
| Inicio del historial generado | 10 de noviembre de 2026 |
| Final del historial generado | 1 de diciembre de 2026 |
| Intervalo del historial | 30 minutos |
| Horario de monitoreo | 8:00 a. m. a 10:00 p. m. |
| Comunicación | MQTT |
| Base de datos | MariaDB |
| Visualización | Streamlit y Grafana |
| Respaldos | Google Drive mediante rclone |

## Visualización de datos

### Dashboard Streamlit

Permite consultar los indicadores principales del sistema:

- Agua restante en la botella.
- Agua consumida.
- Meta de hidratación.
- Porcentaje de batería.
- Alertas.
- Historial de mediciones.

### Dashboard Grafana

Permite visualizar:

- Consumo diario de agua.
- Agua restante en la botella.
- Progreso hacia la meta diaria de hidratación.

## Base de datos

La base de datos utilizada se llama `tomemosagua`.

La tabla principal es `mediciones`, donde se almacenan los registros recibidos mediante MQTT y los datos históricos generados para las pruebas del sistema.

Se utilizan cuentas con permisos específicos para limitar el acceso a la información.

## Respaldos automáticos

El proyecto cuenta con un script llamado `respaldo.sh`, encargado de generar una copia de seguridad de MariaDB.

Los respaldos se realizan mediante `mariadb-dump` y posteriormente se envían a Google Drive utilizando rclone.

La tarea se encuentra programada mediante cron para ejecutarse diariamente a las 20:00 horas, siempre que Ubuntu permanezca encendido.

## Inicio automático

El receptor MQTT se ejecuta mediante un servicio systemd llamado `tomemosagua.service`.

Esto permite que el programa Python se inicie automáticamente cuando arranca Ubuntu y continúe recibiendo mediciones sin necesidad de ejecutarlo manualmente.

Grafana también se encuentra configurado para iniciar como servicio de Ubuntu.

## Estado actual del proyecto

Actualmente se encuentran implementados y probados:

- Comunicación Wi-Fi de la ESP32.
- Envío y recepción de mensajes MQTT.
- Almacenamiento de información en MariaDB.
- Ejecución automática del receptor Python.
- Visualización de datos en Streamlit.
- Visualización del historial en Grafana.
- Generación de respaldos automáticos.
- Almacenamiento de respaldos en Google Drive.

Para validar la comunicación y el procesamiento de información se utilizan mediciones generadas mediante software.

La integración física de la celda de carga y el módulo HX711 se encuentra pendiente.

## Objetivo final

Desarrollar un sistema capaz de monitorear el consumo de agua de una persona, almacenar sus mediciones y presentar la información mediante herramientas de visualización.

Con ello se busca facilitar el seguimiento de hábitos de hidratación y demostrar la aplicación de tecnologías IIoT en un sistema de monitoreo.
