import streamlit as st
import pandas as pd
import pymysql
import configparser
from pathlib import Path

from streamlit_autorefresh import st_autorefresh

st.set_page_config(
    page_title="Tomemos Agua",
    page_icon="💧",
    layout="wide"
)

st.title("💧 Tomemos Agua")
st.write("Sistema de monitoreo de consumo de agua con ESP32, MQTT y MariaDB")

st_autorefresh(interval=5000, limit=None, key="actualizacion_automatica")

carpeta_config = Path.home() / ".config" / "TomemosAgua"

config = configparser.ConfigParser(interpolation=None)
config.read(carpeta_config / "mariadb.cnf")

@st.cache_data(ttl=5)
def obtener_mediciones():
    conexion = pymysql.connect(
        host="localhost",
        user=config["client"]["user"],
        password=config["client"]["password"],
        database="tomemosagua"
    )

    try:
        consulta = """
    SELECT id, fecha_hora, dispositivo, peso_g, agua_ml,
           consumido_ml, meta_ml, alerta, bateria_pct
    FROM mediciones
    ORDER BY id DESC
    LIMIT 500
"""

        datos = pd.read_sql(consulta, conexion)
        return datos

    finally:
        conexion.close()


st.sidebar.header("⚙️ Configuración")

actualizacion = st.sidebar.button("🔄 Actualizar mediciones")

if actualizacion:
    st.cache_data.clear()

try:
    datos = obtener_mediciones()

    if datos.empty:
        st.warning("Todavía no hay mediciones registradas.")
        st.stop()

    ultima = datos.iloc[0]

    st.subheader("📊 Estado actual de la botella")

    columna1, columna2, columna3, columna4 = st.columns(4)

    columna1.metric(
        "💧 Agua restante",
        f"{ultima['agua_ml']:.0f} ml"
    )

    columna2.metric(
        "🥤 Agua consumida",
        f"{ultima['consumido_ml']:.0f} ml"
    )

    columna3.metric(
        "🎯 Meta de consumo",
        f"{ultima['meta_ml']:.0f} ml"
    )

    columna4.metric(
        "🔋 Batería",
        f"{ultima['bateria_pct']:.0f}%"
    )

    st.divider()

    st.subheader("🎯 Progreso de hidratación")

    meta = float(ultima["meta_ml"])
    consumido = float(ultima["consumido_ml"])

    if meta > 0:
        progreso = min(max(consumido / meta, 0.0), 1.0)
        st.progress(progreso)
        st.write(f"Has alcanzado el {consumido / meta * 100:.1f}% de tu meta.")
    else:
        st.info("No se ha configurado una meta de consumo.")

    if bool(ultima["alerta"]):
        st.warning("⚠️ Alerta de hidratación activada.")
    else:
        st.success("✅ Sin alerta de hidratación.")

    st.divider()

    st.subheader("📈 Historial de consumo de agua")

    historial = datos.head(50).sort_values("fecha_hora")

    st.line_chart(
        historial,
        x="fecha_hora",
        y=["agua_ml", "consumido_ml"]
    )

    st.subheader("📋 Últimas mediciones")

    st.dataframe(
        datos,
        use_container_width=True,
        hide_index=True
    )

    st.caption(
        f"Última medición registrada: {ultima['fecha_hora']}"
    )

except Exception as error:
    st.error(f"No se pudieron consultar las mediciones: {error}")
