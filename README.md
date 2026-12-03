# Nodo de telemetría seguro con ESP32: CoAP, API REST y AWS IoT Core (MQTT sobre mTLS)

**Institución:** Instituto Tecnológico Superior del Occidente del Estado de Hidalgo (ITSOEH)
**División:** Ingeniería en Tecnologías de la Información y Comunicaciones
**Asignatura:** Internet de las Cosas — Tema 4 (Consumo de APIs y plataformas en la nube para IoT) · 7.° "B"

| Integrante | Matrícula |
| :--- | :--- |
| Diego Antonio Badillo Morales | 230110025 |
| Daniel Aldana López | 230110150 |
| Gerardo Daniel Olivares Álvarez | 230110052 |
| Ricardo López Cruz | 230110088 |

> Las tres prácticas base fueron elaboradas por el Prof. Saúl Isaí Soto Ortiz. Este repositorio es la **solución del equipo**: implementación, pruebas, interpretaciones y propuestas.

## Contenido

1. [Introducción](#1-introducción)
2. [Estructura del repositorio](#2-estructura-del-repositorio)
3. [Materiales e instalación base](#3-materiales-e-instalación-base)
4. [Práctica 1: CoAP](#4-práctica-1-coap)
5. [Práctica 2: API REST](#5-práctica-2-api-rest)
6. [Práctica 3: AWS IoT Core](#6-práctica-3-aws-iot-core)
7. [Comparación de resultados](#7-comparación-de-resultados)
8. [Solución de problemas](#8-solución-de-problemas)
9. [Conclusiones](#9-conclusiones)

---

## 1. Introducción

Un nodo de monitoreo ambiental (invernadero o parcela) mide temperatura, humedad y luz, y actúa sobre algo físico. Quedan tres problemas: **entregar el dato con poco costo de red**, **exponerlo en una interfaz estándar** y **sacarlo a la nube sin que un tercero lo lea, altere o suplante al nodo**.

| Fase | Práctica | Qué aporta | Qué le falta |
| :--- | :--- | :--- | :--- |
| 1 | Servidor CoAP (UDP 5683) | Costo mínimo por mensaje | Texto plano, sin cifrado |
| 2 | API REST (HTTP 80) | JSON, endpoints y códigos de estado | HTTP sin cifrar, red local |
| 3 | AWS IoT Core (MQTT 8883) | Cifrado, identidad X.509 y permisos | — |

**Objetivo:** implementar, probar y comparar tres mecanismos de integración IoT sobre ESP32, con un procedimiento que cualquier persona pueda replicar.

**Alcance de las pruebas:** con autorización del docente, temperatura, humedad y luz son **datos simulados en el firmware**. La conexión Wi-Fi, los mensajes de red y la configuración de la nube sí son reales.

---

## 2. Estructura del repositorio

```
.
├── README.md
├── .gitignore
├── coap/                  ← Práctica 1
│   ├── coap.ino
│   └── cliente_coap.py
├── api_rest/              ← Práctica 2: API base + Reto 3
│   ├── RETO3.ino
│   └── suscriptor_mqtt.py
├── X-API-Key/             ← Práctica 2: Retos 1 y 2
│   ├── Mesa3.ino
│   ├── cliente.py
│   └── Tablero.py
├── aws_iot_core/          ← Práctica 3
│   ├── ESP32_AWS_IoT.ino
│   ├── cliente_aws.py
│   ├── politica_aws_iot.json
│   ├── credenciales.h     
│   └── certificados.h    
└── evidencias/
```

> **Seguridad:** nunca subas contraseñas, certificados rellenados ni la clave privada. Si una clave privada se publica, desactiva el certificado en AWS y genera otro.

---

## 3. Materiales e instalación base

**Hardware:** ESP32 DevKit, ESP32-C6 (Reto 3), cable USB de datos, LED con resistencia de 220 Ω, protoboard, cables y Wi-Fi de 2.4 GHz.

**Software:** Arduino IDE 2.x con el soporte *esp32* de Espressif, Python 3, curl y Wireshark.

| Práctica | Librerías de Arduino | Paquetes de Python |
| :--- | :--- | :--- |
| CoAP | CoAPSimple (hirotakaster) | `aiocoap` |
| API REST (`RETO3.ino`) | ArduinoJson 7.x, PubSubClient | `paho-mqtt` 2.x, `matplotlib` |
| X-API-Key | ArduinoJson 7.x | `requests` |
| AWS | PubSubClient | `paho-mqtt` |

1. Instala el soporte *esp32* en el Administrador de Tarjetas.
2. Selecciona tu placa y puerto.
3. Abre el Monitor Serie a **115200** baudios.

> Arduino IDE pide que cada `.ino` esté en una carpeta con su mismo nombre. Para compilar, copia el sketch a una carpeta así (en AWS, junto con los dos `.h`).

---

## 4. Práctica 1: CoAP

### 4.1 Fundamento

CoAP (RFC 7252) conserva el modelo REST (recursos y métodos) sobre **UDP**, sin *handshake* y con cabecera fija de 4 bytes. La fiabilidad se decide por mensaje: **CON** exige ACK y **NON** no. La respuesta puede viajar dentro del ACK (*piggyback*). Códigos: `2.05 Content` y `4.04 Not Found`. La seguridad se obtiene con DTLS, que no se usó.

### 4.2 Esquema

```
Cliente Python ──UDP 5683──► Router Wi-Fi ──► ESP32
                                              ├─ /sensor → callback_sensor()
                                              └─ /led    → callback_led()
```

![Arquitectura del nodo](evidencias/fig01_arquitectura.png)

### 4.3 Configuración

1. LED con 220 Ω en el **GPIO 18**.
2. En `coap/coap.ino` escribe tu SSID y contraseña, carga y anota la IP.
3. `pip install aiocoap`
4. En `cliente_coap.py` ajusta `IP_ESP32` y ejecuta `python cliente_coap.py`.

### 4.4 Código

- `setup()` conecta al Wi-Fi, ejecuta `WiFi.setSleep(false)` para no perder datagramas, registra `led` y `sensor`, y llama a `coap.start()`.
- `loop()` solo llama a `coap.loop()`; un `delay()` largo dejaría peticiones sin atender.
- `callback_sensor()` genera una temperatura entre 25.4 y 30.3 °C y la devuelve como texto.
- `callback_led()` copia el payload, agrega `'\0'`, actúa con `ON`/`OFF` y responde con el mismo **Message ID y Token**.

```cpp
coap.sendResponse(ip, port, packet.messageid,
                  resp, strlen(resp),
                  COAP_CONTENT, COAP_TEXT_PLAIN,
                  packet.token, packet.tokenlen);
```

![callback_led()](evidencias/fig03_callback_led.png)

### 4.5 Pruebas y evidencias

![Monitor Serie CoAP](evidencias/fig02_monitor_serie_coap.png)

| # | Petición | Resultado | Evidencia |
| :--- | :--- | :--- | :--- |
| P1 | `GET /sensor` | `2.05` con `Temp: 27.7 C` | Fig. 2 y 4 |
| P2 | `POST /led` con `ON` | `2.05` con `Estado: OK desde ESP32 CoAP Server` | Fig. 2 y 4 |
| P3 | `GET /temperatura` (no existe) | `4.04` visible en Wireshark; el script no lo muestra | Fig. 5 y 17 |
| P4 | Cinco `GET /sensor` | 27.6, 28.4, 28.9, 26.6 y 29.9 °C | Fig. 4 |

![Cliente CoAP](evidencias/fig04_cliente_coap.png)

**Hallazgo en P3:** el script mostró *Sin respuesta en 10 s*, pero el ACK 4.04 sí llegó (MID 26739, 60 bytes) y su línea no incluye `TKN`. Nuestra hipótesis, no verificada en el código de las librerías, es que aiocoap no pudo emparejar la respuesta porque no trae el Token.

**Wireshark** (filtro `coap`): petición CON GET con MID 21779; bytes `42 01 55 13 …` = versión 1, CON, token de 2 bytes, código GET, MID `0x5513`. La respuesta es un ACK `2.05` con el mismo MID (*piggyback*).

![Wireshark CoAP](evidencias/fig05_wireshark_coap.png)

![Tiempos CON/ACK](evidencias/fig17_wireshark_tiempos.png)

### 4.6 Retos

| Reto | Estado | Detalle |
| :--- | :--- | :--- |
| 1. LED real desde `/led` | Realizado | Fig. 3 y 6 |
| 2. Sensor real | No realizado | Datos simulados con autorización |

![Montaje del LED](evidencias/fig06_montaje_led.png)

### 4.7 Preguntas de análisis

1. **¿Por qué CoAP puede usar UDP?** La fiabilidad la pone CoAP por mensaje: un CON exige ACK y se reintenta con el mismo Message ID.
2. **¿ACK independiente o *piggyback*?** *Piggyback*: el ACK `2.05` trae el payload en el mismo datagrama.
3. **¿Qué campo une la respuesta con la petición?** El Token; el Message ID empareja el CON con su ACK.
4. **Bytes en la red:** `GET /sensor` ocupó 55 B (13 de CoAP) y la respuesta 64 B (12 de payload).
5. **Bomba de riego con batería:** NON para la lectura periódica y CON para el comando de la bomba.
6. **Riesgo sin DTLS:** cualquiera en la red puede leer los datos o enviar `POST /led`.

---

## 5. Práctica 2: API REST

La ESP32 funciona como **servidor HTTP** y responde JSON con ArduinoJson. El cliente interpreta el resultado por el código de estado: 200, 400, 401 o 404. Hay dos programas distintos:

| Programa | Carpeta | Contenido |
| :--- | :--- | :--- |
| `RETO3.ino` | `api_rest/` | API base y store-and-forward |
| `Mesa3.ino` | `X-API-Key/` | Umbrales, eventos, token y tablero de 3 nodos |

Cada placa ejecuta **uno u otro**; sus endpoints no son los mismos.

### 5.1 API base (`RETO3.ino`)

```
ESP32 (datos simulados) ──HTTP/JSON, puerto 80──► Navegador | curl
```

| Método | Ruta | Respuesta |
| :--- | :--- | :--- |
| GET | `/api` | Índice de endpoints |
| GET | `/api/estado` | IP, RSSI, memoria y uptime |
| GET | `/api/sensores` | Temperatura, humedad, luz, LED y uptime |
| GET | `/api/sensores/temperatura` | Solo temperatura |
| GET | `/api/historial` | Hasta 10 lecturas, una cada 10 s |
| POST | `/api/led` | Cambia el LED (GPIO 2) |

```bash
curl http://<IP>/api/sensores
curl -X POST -H "Content-Type: application/json" -d '{"led":true}' http://<IP>/api/led
```

Los sensores se simulan con una caminata aleatoria. Cada consulta a `/api/sensores` genera una lectura nueva.

> **Limitación conocida:** mientras el historial tiene menos de 10 lecturas, `/api/historial` devuelve posiciones vacías (ceros), porque las lecturas se guardan al final del arreglo y se leen desde el inicio.

### 5.2 Reto 3: store-and-forward

```
ESP32-C6 ─► búfer en RAM (60) ─► MQTT/TLS 8883 ─► HiveMQ ─► suscriptor_mqtt.py ─► CSV y gráfica
```

**Configuración**

1. Crea un usuario y contraseña en HiveMQ.
2. En `RETO3.ino` rellena Wi-Fi, `MQTT_HOST`, `MQTT_USER`, `MQTT_PASS` y `MQTT_TOPIC`.
3. En `suscriptor_mqtt.py` usa el **mismo** host, usuario, contraseña y topic.
4. `pip install paho-mqtt matplotlib` y ejecuta `python suscriptor_mqtt.py`.

**Funcionamiento**

- Cada 30 s guarda una lectura con `id` y `ts` (UTC, obtenido por NTP).
- El búfer circular admite 60 lecturas (unos 30 min); lleno, reemplaza la más antigua.
- Publica en orden, hasta 10 por vuelta, y conserva la lectura si `publish()` falla.
- El suscriptor descarta duplicados por `(dispositivo, id, ts)`, guarda `lecturas.csv` y al presionar Ctrl+C genera `grafica_dia.png`.

**Limitaciones:** el búfer se pierde al reiniciar; PubSubClient publica en QoS 0, sin confirmación del broker; y `setInsecure()` cifra el canal pero **no valida la identidad del servidor**.

**Evidencias**

El Monitor Serie muestra los `id` 8 a 13 guardados y publicados, con 0 pendientes.

![Monitor Serie ESP32-C6](evidencias/fig08_serial_reto3.png)

El receptor muestra las lecturas 8–11 y, tras reiniciarlo, la 13 y 14.

![Receptor Python](evidencias/fig09_receptor_python.png)

El `id` 12 aparece en la consola del broker, pero no en el receptor porque estaba detenido.

![Broker MQTT](evidencias/fig10_broker_mqtt.png)

![Gráfica del día](evidencias/fig11_grafica_dia.png)

> **Alcance:** la evidencia no incluye el corte de Wi-Fi de 2 minutos, así que **no demuestra el llenado del hueco**.

### 5.3 Retos 1 y 2: umbrales, token y tablero

```
Nodos Mesa 1, 2 y 3 ──HTTP + X-API-Key──► Tablero.py ──► consola y lecturas.csv
```

| Método | Ruta | Función |
| :--- | :--- | :--- |
| GET | `/api/lecturas` | Lecturas y estado de alarma |
| GET | `/api/umbrales` | Umbrales actuales |
| POST | `/api/umbrales` | Cambia `temp_max`, `humedad_min` o `luz_min` |
| GET | `/api/eventos` | Hasta 20 eventos de alarma |

Todas las rutas registradas exigen el encabezado `X-API-Key`; sin él responden **401**.

```bash
curl -H "X-API-Key: <CLAVE>" http://<IP>/api/lecturas
curl -X POST -H "X-API-Key: <CLAVE>" -H "Content-Type: application/json" \
     -d '{"temp_max":30}' http://<IP>/api/umbrales
```

**Configuración**

1. Carga `Mesa3.ino` en cada placa cambiando `NODO_ID` y `NODO_NOMBRE`.
2. Usa la misma `API_KEY` en el firmware y en `cliente.py`.
3. Escribe las tres IP en `NODOS` (`cliente.py`).
4. `pip install requests` y ejecuta `python Tablero.py` desde `X-API-Key/`.

`python cliente.py` prueba el primer nodo y **modifica sus umbrales** (30, 40 y 20).

**Funcionamiento**

- Los umbrales se guardan en memoria no volátil (`Preferences`).
- Las alarmas usan histéresis y encienden el LED (GPIO 18).
- El tablero consulta los 3 nodos en paralelo, marca los caídos y conserva su última lectura.

![Manejadores de endpoint](evidencias/fig07_handlers_api.png)

> La clave viaja por HTTP sin cifrar: controla el acceso, pero puede capturarse en la red.

### 5.4 Estado de los retos

| Reto | Estado | Detalle |
| :--- | :--- | :--- |
| 1. Alarma con umbrales persistentes | Implementado; sin evidencia de prueba | `Mesa3.ino` |
| 2. Tres nodos con tablero | Implementado; sin evidencia con 3 placas | `Mesa3.ino`, `cliente.py`, `Tablero.py` |
| 3. Store-and-forward | Parcial en pruebas | Falta demostrar el corte de Wi-Fi |

**Pendiente de evidencia:** capturas de los 6 endpoints base, respuesta 401, persistencia tras reiniciar y tablero con un nodo desconectado.

### 5.5 Preguntas de análisis

1. **¿Qué cambia frente a CoAP?** El JSON se describe solo y lo consume cualquier cliente, pero pesa más y requiere TCP.
2. **¿Por qué usar códigos de estado?** Son el contrato: se interpretan igual aunque cambie el texto.
3. **¿Qué riesgo tiene HTTP?** Los datos, comandos y la clave pueden leerse en la LAN.
4. **¿Cómo se detecta un hueco?** Por el `id` consecutivo y el `ts`.

---

## 6. Práctica 3: AWS IoT Core

### 6.1 Fundamento

MQTT publica y suscribe mediante un broker. Con **mTLS**, el dispositivo valida a AWS y AWS valida al dispositivo.

| Pieza | Función |
| :--- | :--- |
| `AmazonRootCA1.pem` | Validar al servidor |
| `*-certificate.pem.crt` | Identificar al dispositivo |
| `*-private.pem.key` | Demostrar esa identidad (**secreta**) |

El reloj debe sincronizarse por NTP: los certificados tienen un periodo de validez.

### 6.2 Esquema

```
ESP32 ◄══ mTLS 8883 ══► AWS IoT Core ◄──► MQTT test client / cliente_aws.py
  publica  esp32/<Thing>/telemetria  (cada 10 s)
  escucha  esp32/<Thing>/comandos    (ON / OFF)
```

### 6.3 Configuración

1. Crea un presupuesto *Zero spend* y usa una sola región (**us-east-2**).
2. Crea el Thing `ESP32_Mesa_01` sin shadow y genera su certificado.
3. Crea `Politica_ESP32_Lab` y adjúntala al certificado; el certificado debe quedar adjunto al Thing y **Active**.
4. Descarga certificado, clave privada y Amazon Root CA 1.
5. Copia el *Device data endpoint* de **Settings**.
6. Rellena `credenciales.h` (`WIFI_SSID`, `WIFI_PASSWORD`, `AWS_ENDPOINT`, `THING_NAME`).
7. Rellena `certificados.h` (`AWS_CA_RAIZ`, `AWS_CERT_DISPOSITIVO`, `AWS_CLAVE_PRIVADA`).
8. LED en el **GPIO 5** (`PIN_LED`).
9. En `cliente_aws.py` ajusta endpoint, Thing y rutas de los tres archivos.

| Acción de la política | Recurso permitido |
| :--- | :--- |
| `iot:Connect` | Client ID = nombre del Thing |
| `iot:Publish` | `esp32/<Thing>/telemetria` |
| `iot:Subscribe`, `iot:Receive` | `esp32/<Thing>/comandos` |

![Certificado activo](evidencias/fig12_aws_certificado.png)

![Política en us-east-2](evidencias/fig13_aws_politicas.png)

### 6.4 Código

- `sincronizarHora()`: NTP en UTC, hasta 3 rondas de 10 s.
- `conectarAWS()`: carga CA, certificado y clave; usa el Thing como Client ID; búfer MQTT de 512 B y *keep-alive* de 60 s.
- `alRecibirComando()`: copia el payload y actúa con `ON`/`OFF`.
- `publicarTelemetria()`: temperatura **simulada** (22 a 28 °C); RSSI, memoria libre, LED y contador reales.
- `loop()`: reintenta MQTT cada 5 s y publica cada 10 s con `millis()`.

![sincronizarHora()](evidencias/fig14_sincronizar_hora.png)

![conectarAWS()](evidencias/fig15_conectar_aws.png)

### 6.5 Pruebas y evidencias

| # | Prueba | Resultado | Evidencia |
| :--- | :--- | :--- | :--- |
| P1 | Arranque | Conexión mTLS establecida | Indirecta (Fig. 16) |
| P2 | Suscripción en MQTT test client | Un JSON cada 10 s | Fig. 16 y 18 |
| P3 | `ON` / `OFF` | El LED responde | Observado, sin captura |
| P4 | Dos sesiones con el mismo Client ID | AWS desconecta la anterior | Observado, sin captura |
| P5 | Client ID y topic ajenos | Rechazados | Observado, sin captura |

![Test Client de AWS](evidencias/fig16_test_client_aws.png)

En la Fig. 18: `rssi_dbm` = −61, `heap_libre` = 271 128 B y `led` = false.

![JSON en AWS](evidencias/fig18_json_aws.png)

> **Nota sobre P4:** la versión actual de `cliente_aws.py` usa el Client ID `<Thing>_PC`. Con la política de la tabla, esa conexión debería ser rechazada y no expulsaría a la ESP32. Para reproducir P4 se debe usar `client_id=THING_NAME`.

### 6.6 Retos

| Reto | Estado | Cambio previsto |
| :--- | :--- | :--- |
| 1. DHT22 real | No realizado | Sustituir la temperatura simulada |
| 2. Alerta con IoT Rule | No realizado | Regla para temperatura > 30 °C |
| 3. Device Shadow | No realizado | Estado `reported` y `desired` del LED |

### 6.7 Preguntas de análisis

1. **TLS frente a mTLS:** en TLS habitual se valida al servidor; en mTLS también al dispositivo, lo que dificulta suplantarlo.
2. **¿Por qué NTP?** Con el reloj en 1970 el certificado parece aún no válido y la conexión falla (`rc=-2`).
3. **¿Y si se publica la clave?** Borrar el archivo no basta, queda en el historial. Hay que desactivar el certificado y generar otro.
4. **¿Una política para todos?** `${iot:Connection.Thing.ThingName}` limita a cada equipo a su Thing.
5. **¿Por qué se desconecta con dos clientes?** AWS admite una sesión por Client ID. Conviene dar a la PC su propia identidad y permisos.
6. **¿Qué QoS usar?** QoS 0 para telemetría; QoS 1 para comandos como `OFF`.

---

## 7. Comparación de resultados

| Criterio | CoAP | API REST | MQTT con mTLS |
| :--- | :--- | :--- | :--- |
| Modelo | Cliente-servidor | Cliente-servidor | Publicar/suscribir |
| Transporte | UDP 5683 | TCP 80 | TCP/TLS 8883 |
| Formato | Texto | JSON | JSON |
| Seguridad usada | Ninguna | Ninguna o token | Certificados y política |
| Escenario | Nodos con batería en LAN | Apps en LAN | Telemetría a la nube |
| Tiempo de respuesta | Promedio 39.8 ms (11 muestras) | No medido | No medido |
| Payload | 12 B | 111 B (ejemplo de la práctica base) | 113 B |
| Frame en red | 55 B y 64 B | No capturado | No capturado |

En CoAP la mediana fue 23.2 ms (mínimo 9.6, máximo 174.6); sin el valor atípico el promedio baja a 26.4 ms. En el Reto 3 (MQTT con TLS, **sin mTLS**) el payload fue de 100 B.

Los valores vienen de datos simulados y una sola red: sirven para comparar, no como desempeño absoluto.

---

## 8. Solución de problemas

| Síntoma | Qué revisar |
| :--- | :--- |
| La placa no aparece | Cable de datos, puerto y driver |
| No conecta al Wi-Fi | SSID, contraseña y red de 2.4 GHz |
| CoAP sin respuesta | Misma red, aislamiento de clientes y firewall |
| CoAP `4.04` | Ruta exacta, con mayúsculas y minúsculas |
| API `400` | JSON válido y campos correctos |
| API `401` | Misma `API_KEY` en firmware y cliente |
| HiveMQ no conecta | Host, usuario, contraseña y puerto 8883 |
| El suscriptor no recibe | Mismo topic en ambos programas |
| AWS sin hora | Salida a Internet por UDP 123 |
| AWS `rc=-2` | Hora, endpoint y certificados |
| AWS `rc=5` o `rc=2` | Certificado activo, adjuntos, política y `THING_NAME` |
| `credenciales.h: No such file` | Los `.h` junto al `.ino` |

---

## 9. Conclusiones

- CoAP redujo el costo de un mensaje a pocos bytes.
- REST facilitó el consumo con JSON y códigos de estado.
- MQTT con mTLS aportó cifrado, autenticación de ambos extremos y permisos por topic.
- Un TLS correcto depende de la hora, los nombres y los certificados.
- Un identificador y una marca de tiempo permiten detectar huecos.
- Límite reconocido: no se validó el sensado físico.

### Reflexiones

- **Diego Antonio Badillo Morales.** El nodo no cambió entre fases: la lectura de datos se reutilizó y solo se reemplazó el transporte. Eso hace viable integrar los tres mecanismos en una placa, siempre que cada capa se pueda sustituir sin tocar la percepción.
- **Daniel Aldana López.** En Wireshark vi que una petición CoAP ocupa 55 bytes y la respuesta 64, sin conexión previa; para un nodo con batería esa diferencia frente a HTTP es decisiva. El caso del 4.04 sin Token mostró que un protocolo ligero también deja detalles que hay que revisar en la red.
- **Gerardo Daniel Olivares Álvarez.** La API REST mostró el valor de una interfaz estándar: el mismo JSON sirve al navegador, a curl y a un script. En el reto del búfer vi que `id` y `ts` bastan para detectar huecos.
- **Ricardo López Cruz.** AWS IoT Core mostró que la seguridad es una cadena de piezas (certificado, política, hora, Client ID) en la que una sola mal configurada rompe todo; la nube vale la pena porque el nodo gana identidad y permisos acotados.