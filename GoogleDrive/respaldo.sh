#!/bin/bash

# RESPALDO AUTOMATICO - TOMAMOS AGUA

set -e

# Rutas del proyecto
CARPETA="$HOME/TomemosAgua/respaldos"
FECHA=$(date +%Y-%m-%d_%H-%M-%S)
ARCHIVO="$CARPETA/tomemosagua_$FECHA.sql"

# Crear carpeta si no existe
mkdir -p "$CARPETA"

# Generar respaldo de MariaDB
echo "Generando respaldo..."

/usr/bin/mariadb-dump \
  --defaults-extra-file="$HOME/.config/TomemosAgua/mariadb.cnf" \
  --single-transaction \
  --skip-lock-tables \
  tomemosagua > "$ARCHIVO"

# Subir a Google Drive
echo "Subiendo a Google Drive..."

/snap/bin/rclone copy "$ARCHIVO" TomemosAguaDrive:TomemosAgua/

echo "Respaldo completado: $ARCHIVO"
