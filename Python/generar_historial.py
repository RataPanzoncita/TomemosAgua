import random
import configparser
from pathlib import Path
from datetime import datetime, date, time, timedelta

import pymysql

INICIO = date(2026, 11, 10)
FIN = date(2026, 12, 1)

CAPACIDAD = 1000
PESO_BOTELLA = 150
META = 1900

DISPOSITIVO = "TomemosAguaHistoricoGenerado"

config = configparser.ConfigParser(interpolation=None)
config.read(Path.home() / ".config/TomemosAgua/mariadb.cnf")


def generar_cantidades(rng, objetivo, cantidad_eventos):
    cantidades = [60] * cantidad_eventos
    restante = objetivo - sum(cantidades)

    while restante > 0:
        indice = rng.randrange(cantidad_eventos)
        disponible = 220 - cantidades[indice]

        if disponible > 0:
            incremento = min(
                restante,
                disponible,
                rng.randint(1, 40)
            )

            cantidades[indice] += incremento
            restante -= incremento

    return cantidades


def generar_dia(fecha):
    rng = random.Random(fecha.toordinal())

    objetivo = rng.randint(1800, 2000)
    cantidad_eventos = rng.randint(12, 16)

    posiciones = sorted(
        rng.sample(range(1, 29), cantidad_eventos)
    )

    cantidades = generar_cantidades(
        rng,
        objetivo,
        cantidad_eventos
    )

    bebidas = dict(zip(posiciones, cantidades))

    agua = CAPACIDAD
    consumido = 0
    registros = []

    for indice in range(29):
        momento = datetime.combine(
            fecha,
            time(8, 0)
        ) + timedelta(minutes=30 * indice)

        if momento > datetime.now():
            break

        if indice in bebidas:
            bebida = bebidas[indice]

            if bebida > agua:
                agua = CAPACIDAD

            agua -= bebida
            consumido += bebida

        peso = PESO_BOTELLA + agua

        alerta = consumido < META and indice >= 20

        registros.append((
            momento,
            DISPOSITIVO,
            peso,
            agua,
            consumido,
            META,
            alerta,
            90
        ))

    return registros


def main():
    conexion = pymysql.connect(
        host="localhost",
        user=config["client"]["user"],
        password=config["client"]["password"],
        database="tomemosagua"
    )

    total = 0
    fecha = INICIO

    try:
        with conexion.cursor() as cursor:
            while fecha <= FIN:
                cursor.execute(
                    """
                    SELECT COUNT(*)
                    FROM mediciones
                    WHERE dispositivo = %s
                    AND DATE(fecha_hora) = %s
                    """,
                    (DISPOSITIVO, fecha)
                )

                if cursor.fetchone()[0] == 0:
                    registros = generar_dia(fecha)

                    cursor.executemany(
                        """
                        INSERT INTO mediciones
                        (fecha_hora, dispositivo, peso_g,
                         agua_ml, consumido_ml, meta_ml,
                         alerta, bateria_pct)
                        VALUES (%s, %s, %s, %s,
                                %s, %s, %s, %s)
                        """,
                        registros
                    )

                    total += len(registros)

                fecha += timedelta(days=1)

        conexion.commit()

        print("Historial generado correctamente")
        print("Registros nuevos:", total)
        print("Tabla: mediciones")

    finally:
        conexion.close()


if __name__ == "__main__":
    main()
