# suscriptor_mqtt.py - "Tablero" del Reto 3
# Escucha el topico MQTT, guarda cada lectura en un CSV SIN
# duplicados y, al presionar Ctrl+C, dibuja la grafica del dia
# ordenada por la hora de la lectura (no por la hora de llegada),
# asi el hueco del corte de Wi-Fi se ve llenarse.
#
# Instalar:  pip install paho-mqtt matplotlib
# (Escrito para paho-mqtt 2.x. Con 1.x cambia la linea de
#  mqtt.Client(...): verifica tu version con pip show paho-mqtt)

import csv, json, os
from datetime import datetime
import paho.mqtt.client as mqtt
try:
    import matplotlib.pyplot as plt
except ImportError:
    plt = None  # sin matplotlib el script guarda el CSV, pero no grafica

HOST = "broker.hivemq.com"
PORT = 8883
TOPIC = "esp32/telemetria"  # IGUAL que en la ESP32
USER = "El usuario que creaste"                  # el usuario que creaste en HiveMQ
PASS = "La contraseña que creaste"          # la contraseña que creaste
CSV = "lecturas.csv"
COLUMNAS = ["dispositivo", "id", "ts", "fecha_hora",
            "temperatura_c", "humedad_pct", "luz_pct"]

# Claves ya vistas: (dispositivo, id, ts). El id se reinicia si la
# ESP32 se reinicia, por eso se combina con ts.
vistas = set()
if os.path.exists(CSV):
    with open(CSV, newline="") as f:
        for fila in csv.DictReader(f):
            vistas.add((fila["dispositivo"], fila["id"], fila["ts"]))
else:
    with open(CSV, "w", newline="") as f:
        csv.writer(f).writerow(COLUMNAS)

duplicados = 0


def on_connect(client, userdata, flags, reason_code, properties):
    print("Conectado al broker:", reason_code)
    client.subscribe(TOPIC)


def on_message(client, userdata, msg):
    global duplicados
    try:
        d = json.loads(msg.payload)
        clave = (d["dispositivo"], str(d["id"]), str(d["ts"]))
    except (ValueError, KeyError):
        print("Mensaje ignorado (formato inesperado):", msg.payload[:80])
        return
    if clave in vistas:
        duplicados += 1
        print(f"DUPLICADO descartado: id={d['id']} (total {duplicados})")
        return
    vistas.add(clave)
    hora = datetime.fromtimestamp(d["ts"]).strftime("%Y-%m-%d %H:%M:%S")
    with open(CSV, "a", newline="") as f:
        csv.writer(f).writerow([d["dispositivo"], d["id"], d["ts"], hora,
                                d["temperatura_c"], d["humedad_pct"],
                                d["luz_pct"]])
    print(f"id={d['id']} {hora} T={d['temperatura_c']} H={d['humedad_pct']}")


def graficar():
    if plt is None:
        print("matplotlib no esta instalado: solo se guardo lecturas.csv")
        return
    with open(CSV, newline="") as f:
        filas = sorted(csv.DictReader(f), key=lambda r: int(r["ts"]))
    if not filas:
        print("Aun no hay datos para graficar.")
        return
    x = [datetime.fromtimestamp(int(r["ts"])) for r in filas]
    fig, (a1, a2) = plt.subplots(2, 1, sharex=True)
    a1.plot(x, [float(r["temperatura_c"]) for r in filas], marker="o")
    a1.set_ylabel("Temperatura (C)")
    a2.plot(x, [float(r["humedad_pct"]) for r in filas], marker="o")
    a2.set_ylabel("Humedad (%)")
    a2.set_xlabel("Hora")
    fig.suptitle("Telemetria del dia")
    fig.autofmt_xdate()
    fig.savefig("grafica_dia.png")
    print("Guardada grafica_dia.png")
    plt.show()


cliente = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
cliente.on_connect = on_connect
cliente.on_message = on_message
cliente.tls_set()
cliente.username_pw_set(USER, PASS)
cliente.connect(HOST, PORT)
print("Escuchando... (Ctrl+C para terminar y graficar)")
try:
    cliente.loop_forever()
except KeyboardInterrupt:
    cliente.disconnect()
    graficar()