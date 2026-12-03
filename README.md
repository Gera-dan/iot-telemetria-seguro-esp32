# 📘 Nodo de telemetría seguro con ESP32: CoAP, API REST y AWS IoT Core (MQTT sobre mTLS)

**Institución:** Instituto Tecnológico Superior del Occidente del Estado de Hidalgo (ITSOEH)
**División:** Ingeniería en Tecnologías de la Información y Comunicaciones
**Asignatura:** Internet de las Cosas — Tema 4 (Consumo de APIs y plataformas en la nube para IoT) · 7.° "B"
**Equipo:**

| Integrante | Matrícula |
| :--- | :--- |
| Diego Antonio Badillo Morales | 230110025 |
| Daniel Aldana López | 230110150 |
| Gerardo Daniel Olivares Álvarez | 230110052 |
| Ricardo López Cruz | 230110088 |

> Las tres prácticas base fueron elaboradas por el Prof. Saúl Isaí Soto Ortiz. Este repositorio es la **solución del equipo**: la implementación, nuestras pruebas, nuestras interpretaciones y nuestras propuestas de mejora.

---

## 1. Introducción

Un nodo de monitoreo ambiental (invernadero o parcela) mide temperatura, humedad y luz, y debe actuar sobre algo físico (LED, buzzer, relé, bomba). Un prototipo de laboratorio resuelve la lectura, pero deja tres problemas abiertos: **entregar el dato con el mínimo costo de red y energía**, **exponerlo en una interfaz estándar** y **sacarlo a la nube sin que un tercero lo lea, lo altere o suplante al nodo**.

Este repositorio concentra, en un solo lugar, la evolución de **un mismo nodo ESP32** a través de tres laboratorios. Cada fase corrige una carencia de la anterior; esa secuencia es el hilo conductor:

| Fase | Laboratorio | Qué aporta | Qué le falta (y motiva la siguiente) |
| :--- | :--- | :--- | :--- |
| 1 | **Servidor CoAP** (UDP, puerto 5683) | Costo mínimo por mensaje: cabecera de 4 bytes y dos datagramas por intercambio | Texto plano, sin estructura ni cifrado; un dato por recurso |
| 2 | **API REST** (HTTP, puerto 80) | JSON autodescriptivo, endpoints y códigos de estado; lo consume cualquier cliente | HTTP sin cifrar; solo red local |
| 3 | **AWS IoT Core** (MQTT sobre mTLS, puerto 8883) | Canal cifrado, identidad por certificado X.509, permisos por política | — |

### Objetivo

Implementar, probar y comparar tres mecanismos de integración IoT sobre una misma ESP32, documentando con evidencia reproducible el procedimiento, los resultados y las decisiones de diseño, de modo que **cualquier persona pueda replicar la solución**.

### Alcance y honestidad de las pruebas

Con autorización del docente, las pruebas se hicieron con **datos simulados definidos dentro del firmware** (temperatura, humedad y luz las genera el código en lugar de leerlas de un DHT22 y un LDR). Lo que se evalúa en el tema **sí es real**: la conexión Wi-Fi, los mensajes CoAP capturados con Wireshark, la configuración de AWS IoT Core, la sesión mTLS y la telemetría que llega a la consola.

Por eso, en cada fase indicamos con una tabla **qué retos se hicieron, cuáles no y por qué**. No marcamos como hecho nada que no tenga evidencia.

---

## 2. Archivos de este repositorio

```
.
├── README.md                    ← este documento (solución completa)
├── .gitignore                   ← excluye certificados, claves y credenciales rellenadas
├── coap/                        ← Fase 1: servidor CoAP + cliente Python (aiocoap)
├── api_rest/                    ← Fase 2: API REST + cliente Python + ejemplos curl
├── aws_iot_core/                ← Fase 3: sketch MQTT/mTLS, política y plantillas
│   ├── politica_aws_iot.json    ← política de mínimos privilegios (lista para pegar)
│   ├── credenciales.h           ← PLANTILLA vacía (Wi-Fi, endpoint, Thing)
│   └── certificados.h           ← PLANTILLA vacía (CA, certificado, clave)
├── reto3_store_forward/         ← telemetría con búfer offline (ESP32-C6 + receptor Python)
└── evidencias/                  ← capturas fig01 … fig18 citadas en este README
```

| Carpeta / archivo | Contenido |
| :--- | :--- |
| `coap/Servidor_CoAP_ESP32.ino`, `coap/cliente_coap.py` | Servidor con `/sensor` y `/led`; cliente con `aiocoap` |
| `api_rest/API_REST_ESP32.ino`, `api_rest/cliente_api.py`, `api_rest/ejemplos_curl.txt` | API de 6 endpoints (WebServer + ArduinoJson 7.x) y sus tres formas de consumo |
| `aws_iot_core/ESP32_AWS_IoT.ino`, `cliente_aws.py` | Sketch mTLS (PubSubClient) y cliente de escritorio con el mismo certificado |
| `reto3_store_forward/` | Firmware con búfer + receptor que grafica `grafica_dia.png` |
| `evidencias/` | Capturas de Monitor Serie, Wireshark, consola de AWS y gráficas |

> **Regla de seguridad (no negociable).** La clave privada es la identidad del dispositivo. Aquí solo existen **plantillas vacías** de `credenciales.h` y `certificados.h`. Como `.gitignore` los excluye, las plantillas se subieron con `git add -f`. Tus versiones rellenadas **nunca** deben subirse: una clave publicada queda comprometida para siempre y el certificado debe desactivarse y regenerarse.

---

## 🛠 3. Materiales y requisitos previos

### Hardware

- 1 ESP32 DevKit (NodeMCU). En el Reto 3 de la API REST usamos una **ESP32-C6**.
- Cable USB **de datos** (los de solo carga son la causa núm. 1 de que la placa no aparezca).
- DHT22 (GPIO 15), LDR con divisor de tensión de 10 kΩ (GPIO 34), LED + 220 Ω, protoboard y cables Dupont. *Nuestras pruebas simularon DHT22 y LDR en firmware (ver alcance).*
- Red Wi-Fi de **2.4 GHz**; para la Fase 3, con salida real a Internet (NTP en UDP 123 y AWS en TCP 8883).

### Software y cuentas

| Fase | Requisitos |
| :--- | :--- |
| Todas | Arduino IDE 2.x + soporte "esp32" de Espressif; Python 3 |
| 1 · CoAP | Librería **CoAPSimple** (hirotakaster); `pip install aiocoap`; Wireshark |
| 2 · API REST | **DHT sensor library** (Adafruit) y **ArduinoJson 7.x**; `pip install requests`; curl |
| 3 · AWS | Librería **PubSubClient** (Nick O'Leary); `pip install paho-mqtt`; cuenta de AWS (nivel gratuito) |

> **Antes de empezar:** computadora y placa en la **misma red** y sin aislamiento entre clientes. En AWS, **una sola región** (nosotros: **us-east-2, Ohio**) para Thing, certificado, política y endpoint.

---

## 4. Marco teórico

### 4.1 CoAP: un protocolo web para dispositivos pequeños

CoAP (RFC 7252) conserva el modelo REST (recursos con URI; métodos GET, POST, PUT, DELETE) y cambia el transporte: **UDP en lugar de TCP**. No hay *handshake*: el primer datagrama ya es la petición.

| Aspecto | HTTP sobre TCP | CoAP sobre UDP |
| :--- | :--- | :--- |
| Conexión previa | Handshake TCP (y TLS en HTTPS) | Ninguna |
| Formato | Texto, cabeceras de cientos de bytes | Binario, cabecera fija de 4 bytes |
| Fiabilidad | Siempre activa (TCP) | Opcional por mensaje: CON con ACK y reintento |
| Consumo | Mayor: conexión abierta, radio activa | Menor: el nodo puede dormir entre datagramas |
| Seguridad | TLS | DTLS (no usado en la práctica) |

**Tipos de mensaje:** CON (exige ACK), NON (se envía y se olvida), ACK (confirmación, puede llevar la respuesta "a cuestas" — *piggyback*) y RST (no se pudo procesar). **Códigos:** `2.05 Content` ≈ 200, `4.04 Not Found`, `4.05 Method Not Allowed`. La **fiabilidad es una decisión por mensaje**, no una propiedad del transporte.

### 4.2 API REST sobre HTTP con JSON

La ESP32 se vuelve **servidor HTTP** (librería `WebServer`, puerto 80) y responde JSON generado con ArduinoJson. El JSON autodescribe cada campo, así que el cliente no necesita conocer el formato de antemano. El costo: TCP con *handshake* y cabeceras de texto en cada petición. Códigos usados: **200**, **400** (JSON inválido o campo faltante), **404** (ruta inexistente), **503** (sensor no disponible).

### 4.3 MQTT, TLS y mTLS

MQTT es publicar/suscribir con un **broker** (aquí, AWS IoT Core) y **topics** como `esp32/ESP32_Mesa_01/telemetria`. **QoS 0** = como mucho una vez; **QoS 1** = al menos una vez; **QoS 2** = exactamente una vez. PubSubClient publica en QoS 0.

**TLS** cifra y permite al cliente validar al servidor. **mTLS** agrega la vuelta: el servidor también exige certificado al cliente y este demuestra poseer la clave privada.

| Pieza | Archivo de AWS | Pregunta que responde |
| :--- | :--- | :--- |
| CA raíz de Amazon | `AmazonRootCA1.pem` | ¿En quién confío para validar al servidor? |
| Certificado del dispositivo | `*-certificate.pem.crt` | ¿Quién soy? |
| Clave privada | `*-private.pem.key` | Lo demuestro: solo yo puedo firmar con ella |

**El reloj manda.** Todo certificado tiene ventana de validez y la ESP32 arranca en 1970. Sin NTP, el certificado de AWS parece "aún no válido" y el *handshake* falla con `rc=-2`, un error que **no menciona la hora**.

**Política de mínimos privilegios.** La variable `${iot:Connection.Thing.ThingName}` la sustituye AWS por el Thing dueño del certificado: una sola política sirve a todos los equipos y cada uno queda encerrado en su espacio. Requiere certificado **adjunto al Thing** y política **adjunta al certificado**.

---

## 5. Esquema de funcionamiento y flujo de información

### Arquitectura del nodo

![Fig. 1 — Diagrama de bloques](evidencias/fig01_arquitectura.png)

*Fig. 1. La capa de percepción (DHT22 en GPIO 15, LDR en GPIO 34, LED) se conserva en todas las fases; solo cambian transporte y presentación.*

| Fase | Percepción | Transporte | Formato |
| :--- | :--- | :--- | :--- |
| 1. CoAP | Temperatura simulada; LED externo (reto 1) | UDP 5683 | Texto plano |
| 2. API REST | Temperatura, humedad, luz y LED (simulados) | HTTP/TCP 80 | JSON |
| 3. MQTT + mTLS | Temp. interna del chip, RSSI, RAM libre y LED | MQTT/TLS, TCP 8883 | JSON |

### Fase 1 — CoAP

```
Cliente (PC/Python)  ──UDP 5683──►  Router Wi-Fi (solo entrega datagramas)  ──►  ESP32
GET coap://<IP>/sensor                                                          coap.loop() despacha
                                                                                ├─ /sensor → callback_sensor()
                                                                                └─ /led    → callback_led()
```

### Fase 2 — API REST

```
DHT22 + LDR → ESP32 (lee cada 10 s) ──HTTP+JSON (80)──► API REST ──► Navegador | curl | cliente_api.py
```

### Fase 3 — MQTT sobre mTLS

```
ESP32 (Wi-Fi + NTP + certificado)  ◄══ mTLS, puerto 8883 ══►  AWS IoT Core  ◄──►  MQTT Test Client / cliente_aws.py
   ├─ PUBLISH esp32/<Thing>/telemetria  (cada 10 s)  ─────────►
   └─ SUBSCRIBE esp32/<Thing>/comandos  (ON / OFF → LED GPIO 2) ◄────
```

**Idea clave:** en MQTT emisor y receptor nunca se conocen; se conocen los topics. La identidad no viaja en el mensaje: está en el certificado con el que se abrió la sesión, y los permisos, en la política.

---

## 6. Configuración del entorno e instalación

### 6.1 Base común (las tres fases)

1. Arduino IDE 2.x → *Administrador de Tarjetas* → instalar **esp32** (Espressif Systems).
2. Seleccionar *ESP32 Dev Module* (o el modelo exacto) y el puerto correcto (si no aparece, cambiar el cable antes de tocar nada más).
3. Monitor Serie a **115200** baudios.

### 6.2 Fase 1 — CoAP

1. Instalar **CoAPSimple** de *hirotakaster* (hay librerías homónimas incompatibles).
2. Escribir SSID y contraseña (2.4 GHz), cargar el sketch, presionar RST y **anotar la IP** (en nuestra prueba: `10.6.0.24`).
3. `pip install aiocoap` y ajustar `IP_ESP32` en `cliente_coap.py`.

### 6.3 Fase 2 — API REST

1. Armar el circuito:

```
DHT22 : VCC→3V3 · GND→GND · DATA→GPIO 15
LDR   : 3V3→LDR→GPIO 34, y 10 kΩ de GPIO 34 a GND
LED   : GPIO 2→220 Ω→ánodo, cátodo→GND
```

2. Instalar **DHT sensor library** y **ArduinoJson 7.x**.
3. Editar SSID, contraseña y `NOMBRE_NODO`; cargar y anotar la IP.
4. `pip install requests` y cambiar `BASE` en `cliente_api.py`.

### 6.4 Fase 3 — AWS IoT Core

**Blindaje contra gastos (antes de crear recursos):** presupuesto *Zero spend* en AWS Budgets, alertas de Free Tier en Billing, una sola región, solo los recursos que pide la práctica, no dejar la placa publicando por días, y **borrar Thing, certificado y política al terminar el curso**.

1. **Thing:** *All devices → Things → Create things → Create single thing*, nombre `ESP32_Mesa_##`, *No shadow*.
2. **Certificado:** *Auto-generate a new certificate*.
3. **Política:** crear `Politica_ESP32_Lab` pegando `aws_iot_core/politica_aws_iot.json` sin modificar.
4. **Adjuntar y crear:** marcar la política y crear el Thing (certificado→Thing, política→certificado).
5. **Descargar** certificado, clave privada y *Amazon Root CA 1* (**la clave no se puede volver a descargar**). Verificar certificado **Active**.
6. **Endpoint:** *Settings → Device data endpoint* → `AWS_ENDPOINT`.
7. Abrir *Test → MQTT test client*.

Con eso en AWS, en la computadora:

1. Instalar **PubSubClient**.
2. Carpeta `ESP32_AWS_IoT/` con **los tres archivos juntos**: `ESP32_AWS_IoT.ino`, `credenciales.h`, `certificados.h`.
3. Rellenar `credenciales.h` y pegar cada archivo descargado en su constante de `certificados.h`.

| Archivo descargado | Va a | ¿Secreto? |
| :--- | :--- | :--- |
| `AmazonRootCA1.pem` | `AWS_CA_RAIZ` | No |
| `*-certificate.pem.crt` | `AWS_CERT_DISPOSITIVO` | No (público por diseño) |
| `*-private.pem.key` | `AWS_CLAVE_PRIVADA` | **SÍ, nunca se comparte** |

### Lista de verificación antes de compilar

- [ ] Placa y puerto correctos; Monitor Serie a 115200.
- [ ] Librerías correctas (CoAPSimple de hirotakaster; ArduinoJson **7.x**; PubSubClient).
- [ ] `THING_NAME` idéntico al Thing de AWS; endpoint de **tu** región terminando en `-ats.iot.<región>.amazonaws.com`.
- [ ] Tus `credenciales.h` y `certificados.h` rellenados **no** se suben (revisar `.gitignore`).

---

## 7. Código explicado por secciones

> Los fragmentos son del firmware real del equipo (capturas en `evidencias/`). Los sketches completos están en sus carpetas.

### 7.1 Fase 1 — Servidor CoAP

El programa tiene `setup()` (configura y arranca el servidor una vez) y `loop()` que **solo llama a `coap.loop()`**. Un `delay()` largo en `loop()` dejaría peticiones sin atender.

- **Librerías:** `WiFi.h` (conexión), `WiFiUdp.h` (datagramas) y `coap-simple.h` (interpreta CoAP y despacha a callbacks).
- **`callback_sensor()`:** genera la temperatura simulada `25.4 + random(0, 50) / 10.0` (rango 25.4–30.3 °C) y la devuelve como texto plano con `coap.sendResponse()`.
- **`setup()`:** conecta al Wi-Fi, registra recursos con `coap.server(callback, "ruta")` (la ruta **distingue mayúsculas**) y arranca con `coap.start()` en el puerto 5683.
- **`callback_led()`:** el núcleo de la fase (Reto 1):

```cpp
void callback_led(CoapPacket &packet, IPAddress ip, int port) {
  Serial.println("Petición CoAP recibida en /led");

  // Copiar el payload (bytes sin '\0') a un texto
  char p[packet.payloadlen + 1];
  memcpy(p, packet.payload, packet.payloadlen);
  p[packet.payloadlen] = '\0';

  String payloadStr(p);
  Serial.print("Payload recibido: ");
  Serial.println(payloadStr);

  if (payloadStr == "ON")  digitalWrite(PIN_LED, HIGH);
  if (payloadStr == "OFF") digitalWrite(PIN_LED, LOW);

  // Se reenvían Message ID Y Token de la petición
  const char* resp = "Estado: OK desde ESP32 CoAP Server";
  coap.sendResponse(ip, port, packet.messageid,
                    resp, strlen(resp),
                    COAP_CONTENT, COAP_TEXT_PLAIN,
                    packet.token, packet.tokenlen);
}
```

**Por qué así:** `packet.payload` es un arreglo de bytes **sin terminador**, por eso se copian `payloadlen` bytes y se agrega `'\0'`. La respuesta reutiliza `messageid` **y** `token`: el cliente empareja petición y respuesta con el Token (lo comprobamos con el caso 4.04, sección 8.1).

![Fig. 3 — callback_led()](evidencias/fig03_callback_led.png)

> **Nota de pines:** en el sketch CoAP el LED está en el **GPIO 18** (`PIN_LED`); en las fases 2 y 3 se usa el **GPIO 2**.

### 7.2 Fase 2 — API REST

Un manejador por ruta y **una sola función de respuesta** (`enviarJSON(código, doc)`, que fija el código de estado y `application/json`). Ese patrón permite agregar endpoints sin repetir la lógica del protocolo.

```cpp
void handleGetLecturas() {
  JsonDocument doc;
  doc["nodo"] = NODO_NOMBRE;
  doc["temperatura"] = lastTemp;
  doc["humedad"] = lastHum;
  doc["luz"] = lastLuz;
  doc["alarma"] = (alarmaTemp || alarmaHum || alarmaLuz);
  doc["uptime_s"] = millis() / 1000;
  enviarJSON(200, doc);
}

void handleGetUmbrales() {
  JsonDocument doc;
  doc["temp_max"]    = umbrales.temp_max;
  doc["humedad_min"] = umbrales.humedad_min;
  doc["luz_min"]     = umbrales.luz_min;
  enviarJSON(200, doc);
}
```

![Fig. 7 — Manejadores de endpoint](evidencias/fig07_handlers_api.png)

**Endpoints:**

| Método | Ruta | Respuesta |
| :--- | :--- | :--- |
| GET | `/api` | Índice con la lista de endpoints |
| GET | `/api/estado` | IP, RSSI, memoria libre, uptime |
| GET | `/api/sensores` | Temperatura, humedad, luz, LED y uptime |
| GET | `/api/sensores/temperatura` | Solo temperatura (°C) |
| GET | `/api/historial` | Últimas 10 lecturas (una cada 10 s) |
| POST | `/api/led` | `{"led": true}` enciende/apaga el LED |

Ejemplo de respuesta de la práctica base (111 bytes en JSON compacto):

```json
{"dispositivo":"esp32-mesa-03","temperatura_c":26.4,"humedad_pct":58.0,"luz_pct":72,"led":false,"uptime_s":145}
```

**Consumo desde tres clientes, sin tocar la ESP32:**

```bash
# navegador
http://<IP>/api/sensores
# curl
curl http://<IP>/api/sensores
curl -X POST -H "Content-Type: application/json" -d '{"led": true}' http://<IP>/api/led
# Python (cliente_api.py): requests.get(...).json() / requests.post(..., json={"led": True})
```

Una ruta inexistente devuelve **404** y un cuerpo no JSON en `/api/led` devuelve **400**: el cliente interpreta por el **código de estado**, no por el texto.

### 7.3 Fase 3 — AWS IoT Core (MQTT sobre mTLS)

- **`sincronizarHora()`:** NTP con desplazamiento **0 (UTC)** (la validación de certificados es contra hora universal), espera hasta que `time()` supere `1700000000` (nov-2023) y hasta **3 rondas** de 10 s.

![Fig. 14 — sincronizarHora()](evidencias/fig14_sincronizar_hora.png)

- **`conectarAWS()`:** carga CA, certificado y clave; fija el puerto 8883; **amplía el búfer MQTT a 512 B** (el handshake no cabe en los 256 por defecto); *keep-alive* de 60 s; y conecta con **el nombre del Thing como Client ID**, porque la política no admite otro.

```cpp
canalSeguro.setCACert(AWS_CA_RAIZ);                  // ¿En quién confío?
canalSeguro.setCertificate(AWS_CERT_DISPOSITIVO);    // ¿Quién soy?
canalSeguro.setPrivateKey(AWS_CLAVE_PRIVADA);        // Lo pruebo con mi clave

clienteMQTT.setServer(AWS_ENDPOINT, PUERTO_MQTTS);
clienteMQTT.setBufferSize(512);
clienteMQTT.setKeepAlive(60);
clienteMQTT.setCallback(alRecibirComando);

if (clienteMQTT.connect(THING_NAME)) {               // Client ID = Thing
  Serial.println("¡Conexión mTLS establecida!");
  clienteMQTT.subscribe(topicComandos);
}
```

![Fig. 15 — conectarAWS()](evidencias/fig15_conectar_aws.png)

- **`alRecibirComando()`:** callback de la suscripción. Copia el payload agregando `'\0'`, compara con `ON`/`OFF` y actúa sobre el GPIO 2; lo desconocido se ignora y se reporta.
- **`publicarTelemetria()`:** arma el JSON con `snprintf` en un búfer fijo de 256 B: `dispositivo`, `temperatura_c` (sensor interno `temperatureRead()`, aproximado), `rssi_dbm`, `heap_libre`, `led` y `contador`.
- **`loop()`:** reconexión **no bloqueante** con `millis()` (un intento cada 5 s, recupera primero el Wi-Fi si cayó la red) y publicación cada 10 s.

**Política de mínimos privilegios** (`aws_iot_core/politica_aws_iot.json`):

| Acción | Recurso permitido | Efecto |
| :--- | :--- | :--- |
| `iot:Connect` | Client ID = nombre del Thing | Un Client ID ajeno es rechazado |
| `iot:Publish` | `esp32/<Thing>/telemetria` | Solo publica en su topic |
| `iot:Subscribe`, `iot:Receive` | `esp32/<Thing>/comandos` | Solo recibe comandos propios |

### 7.4 Reto 3 de API REST — Store-and-forward

Cada 30 s se reenvía una lectura a un broker MQTT gratuito. Cada lectura lleva un **`id`** único y un **`ts`** (marca de tiempo). El firmware **guarda primero en un búfer local y después intenta publicar**; mientras haya pendientes, los reenvía en orden. El receptor en Python (suscrito al broker) imprime cada lectura y al terminar con Ctrl+C genera `grafica_dia.png` con temperatura y humedad.

---

## 8. Procedimiento de pruebas con evidencias

### 8.1 Fase 1 — CoAP

**Puesta en marcha:** cargar, abrir el Monitor Serie (115200), RST y anotar la IP (`10.6.0.24`).

![Fig. 2 — Monitor Serie CoAP](evidencias/fig02_monitor_serie_coap.png)

| # | Petición | Resultado observado | Evidencia |
| :--- | :--- | :--- | :--- |
| **P1** | `GET coap://10.6.0.24/sensor` | `2.05 Content` con `Temp: 27.7 C`; el Monitor Serie registra la petición | Fig. 4, Fig. 2 |
| **P2** | `POST coap://10.6.0.24/led`, payload `ON` | `2.05` con `Estado: OK desde ESP32 CoAP Server`; el Monitor imprime `Payload recibido: ON` | Fig. 4, Fig. 2 |
| **P3** | `GET coap://10.6.0.24/temperatura` (ruta no registrada, a propósito) | El servidor responde `4.04 Not Found` (ACK de 60 bytes); el script **no** lo muestra | Fig. 5, Fig. 17 |
| **P4** | Cinco `GET /sensor` seguidos | 27.6, 28.4, 28.9, 26.6 y 29.9 °C: cinco valores distintos dentro de 25.4–30.3 °C | Fig. 4 |

![Fig. 4 — Cliente CoAP](evidencias/fig04_cliente_coap.png)

**Análisis de P3 (hallazgo del equipo).** El script imprimió *«Sin respuesta en 10 s»* en lugar de `4.04`. En Wireshark el ACK 4.04 **sí llegó** (MID 26739, 60 bytes), pero a diferencia de las respuestas 2.05 su línea **no incluye `TKN`**: la respuesta de error de la librería no copia el Token de la petición. **Nuestra interpretación** (conjetura, no verificada en el código de aiocoap) es que aiocoap descarta esa respuesta porque no puede emparejarla con su petición. Si es cierto, confirma que **el Token, y no el Message ID, es lo que une petición y respuesta**. Por eso P3 se validó en la captura de red y no en la consola.

**Análisis con Wireshark** (filtro `coap`): petición *Confirmable, GET, MID 21779* al puerto UDP 5683; bytes `42 01 55 13 25 fb b6 …` = versión 1, tipo CON, token de 2 bytes, código 0.01 GET, Message ID `0x5513` = 21779. La respuesta es un ACK `2.05 Content` con el mismo Message ID, viajando *piggyback*.

![Fig. 5 — Wireshark CoAP](evidencias/fig05_wireshark_coap.png)

![Fig. 17 — Tiempos CON/ACK](evidencias/fig17_wireshark_tiempos.png)

**Retos de la fase**

| Reto | Estado | Evidencia o justificación |
| :--- | :--- | :--- |
| 1. LED real desde `/led` | Realizado | Fig. 6; código en Fig. 3 |
| 2. Sensor real |  No realizado | Datos simulados con autorización del docente. Solo cambiaría `callback_sensor()` (`dht.readTemperature()` en lugar de `25.4 + random(0,50)/10.0`) |

![Fig. 6 — Montaje del LED](evidencias/fig06_montaje_led.png)

### 8.2 Fase 2 — API REST

| # | Prueba | Resultado esperado |
| :--- | :--- | :--- |
| 1 | `GET /api` y `GET /api/estado` | Índice y estado del nodo en JSON, **200** |
| 2 | `GET /api/sensores` (navegador, curl y Python) | Mismo JSON en los tres clientes |
| 3 | `GET /api/sensores/temperatura` | Solo la temperatura |
| 4 | `GET /api/historial` | Últimas 10 lecturas, una cada 10 s |
| 5 | `POST /api/led` con `{"led": true}` | El LED responde; JSON inválido → **400** |
| 6 | Ruta inexistente | **404** |

> **Honestidad:** en esta fase la evidencia directa de nuestro reporte es la del firmware (Fig. 7) y la del Reto 3. **No tomamos mediciones de tiempo ni de frame** de la API (solo se conoce el tamaño del JSON: 111 bytes). Si replicas esta práctica, agrega aquí tus capturas de las 6 pruebas.

**Retos de la fase**

| Reto | Estado | Evidencia o justificación |
| :--- | :--- | :--- |
| 1. Alarma con umbrales persistentes | Parcial | El firmware incluye `handleGetUmbrales()` y el campo `alarma` (Fig. 7). **No** se hizo la prueba física (buzzer, calentar, reiniciar) por usar datos simulados |
| 2. Red de 3 nodos con tablero |  No realizado | Requiere tres placas y desconectar un nodo en vivo |
| 3. Store-and-forward |  Realizado (con alcance limitado) | Fig. 8 a Fig. 11 |

**Evidencia del Reto 3**

![Fig. 8 — Monitor Serie ESP32-C6](evidencias/fig08_serial_reto3.png)

El Monitor Serie (ESP32-C6) muestra el ciclo para los `id` 8 a 13: `guardada id=… | en bufer: 1` seguido de `publicada id=… | pendientes: 0`. Con conexión estable el búfer nunca acumula más de una lectura, que es lo esperado antes de una caída.

![Fig. 9 — Receptor Python](evidencias/fig09_receptor_python.png)

El receptor imprime las lecturas 8–11 cada 30 s, guarda `grafica_dia.png` al terminar con Ctrl+C y, tras reiniciarlo, recibe la 13 y la 14. **El `id` 12 no aparece en el receptor porque estaba detenido**, pero sí en la consola del broker:

![Fig. 10 — Broker MQTT](evidencias/fig10_broker_mqtt.png)

Es consistente con **QoS 0 y sesión no persistente**: el broker no retiene mensajes para un suscriptor desconectado; por eso `id` y `ts` permiten detectar el hueco (los `ts` consecutivos difieren exactamente 30 s).

![Fig. 11 — Gráfica del día](evidencias/fig11_grafica_dia.png)

> **Alcance real de esta evidencia:** demuestra identificación única de cada lectura, el ciclo guardar-publicar con pendientes en 0 y la gráfica. **No** incluye el apagado del Wi-Fi durante 2 minutos que pide el reto, así que **no demuestra el llenado del hueco** con el búfer. Está listado como mejora (sección 13).

### 8.3 Fase 3 — AWS IoT Core

**Puesta en marcha:** cargar, abrir el Monitor Serie (115200), RST y **no avanzar** hasta leer `¡Conexión mTLS establecida!`.

**Infraestructura creada** (us-east-2, certificado creado el 25-nov-2026, *Active*, vigente hasta el 31-dic-2049):

![Fig. 12 — Certificado activo con política adjunta](evidencias/fig12_aws_certificado.png)

![Fig. 13 — Política en us-east-2](evidencias/fig13_aws_politicas.png)

| # | Acción | Resultado | Evidencia |
| :--- | :--- | :--- | :--- |
| **P1** | Arranque y Monitor Serie | Wi-Fi, hora sincronizada y `¡Conexión mTLS establecida!` | Fig. 16 (**indirecta**: si el JSON llega, todo lo anterior funcionó) |
| **P2** | Test Client suscrito a `esp32/ESP32_Mesa_01/telemetria` | Un JSON cada 10 s con `dispositivo`, `temperatura_c`, `rssi_dbm`, `heap_libre`, `led` y `contador` creciente | Fig. 16, Fig. 18 |
| **P3** | Publicar `ON`/`OFF` en `esp32/ESP32_Mesa_01/comandos` | El LED enciende y apaga; la telemetría siguiente refleja `led` | Observado en laboratorio; **sin captura** |
| **P4** | `cliente_aws.py` con el mismo certificado | Recibe telemetría y envía comandos; **la ESP32 se desconecta mientras el script vive** y se reconecta al cerrarlo | Observado en laboratorio; **sin captura** |
| **P5** | Prueba negativa: Client ID ajeno y topic ajeno | Ambos intentos rechazados | Observado en laboratorio; **sin captura** |

![Fig. 16 — Test Client de AWS](evidencias/fig16_test_client_aws.png)

En la Fig. 16 el mensaje del 25-nov-2026 trae `contador` 61 (61 publicaciones desde el arranque, una cada 10 s). En la Fig. 18: `rssi_dbm` = −61 (señal aceptable), `heap_libre` = 271 128 B (el TLS deja margen) y `led` = false.

![Fig. 18 — JSON en AWS](evidencias/fig18_json_aws.png)

**P4:** AWS IoT Core admite **una sola sesión por Client ID**; el script usa el mismo Client ID que la placa, así que la sesión nueva expulsa a la anterior. No es falla del código, es una regla del broker.
**P5:** el Client ID ajeno lo bloquea `iot:Connect` (solo admite el nombre del Thing) y el publish a un topic ajeno lo bloquea `iot:Publish` (solo cubre `esp32/<Thing>/telemetria`).

> P3, P4 y P5 se observaron en laboratorio pero **no tienen captura en nuestro reporte**. Si replicas la práctica, captúralas (sin mostrar la clave privada ni tu contraseña Wi-Fi).

**Retos de la fase**

| Reto | Estado | Cambio previsto |
| :--- | :--- | :--- |
| 1. Telemetría real con DHT22 | No realizado | Solo `publicarTelemetria()`: `temperatureRead()` → `dht.readTemperature()` y agregar `dht.readHumidity()` |
| 2. Alerta con IoT Rule | No realizado | `SELECT * FROM 'esp32/ESP32_Mesa_01/telemetria' WHERE temperatura_c > 30` → republicar en `…/alertas` o SNS |
| 3. Device Shadow | No realizado | Thing **con** shadow; reportar `led` en `reported` y aplicar `desired` al reconectar |

---

## 9. Solución de problemas frecuentes

| Síntoma | Causa más probable | Qué hacer |
| :--- | :--- | :--- |
| La ESP32 no aparece en el puerto | Cable solo de carga o falta driver | Cable de datos; otro puerto USB |
| Puntos infinitos al conectar al Wi-Fi | SSID/contraseña mal o red de 5 GHz | Revisar mayúsculas; usar 2.4 GHz |
| Caracteres ilegibles en el Monitor | Velocidad distinta | Ajustar a 115200 |
| Error de compilación en `coap-simple.h` | Librería homónima incorrecta | Instalar CoAPSimple de hirotakaster |
| CoAP: *timeout* con IP válida | PC y placa en redes distintas o aislamiento entre clientes; firewall bloqueando UDP | Misma red; probar hotspot; permitir UDP |
| CoAP: `4.04 Not Found` | Ruta distinta a la registrada (`/Sensor`, `/sensor/`) | Coincidir exactamente con `coap.server(...)` |
| CoAP: el cliente dice "sin respuesta" pero la captura muestra un ACK | La respuesta de error no lleva Token (ver 8.1) | Validar en Wireshark |
| CoAP: el servidor deja de responder | `loop()` bloqueado | Quitar retardos de `loop()` |
| API: JSON vacío o error de compilación | ArduinoJson 6.x en lugar de 7.x | Instalar ArduinoJson 7.x |
| API: `400` en `/api/led` | JSON inválido o falta el campo `led` | Enviar `Content-Type: application/json` y `{"led": true}` |
| API: `503` | Falla el sensor | Revisar cableado del DHT22 / tipo DHT11 vs DHT22 |
| AWS: "No se pudo sincronizar el reloj" | Red bloquea NTP (UDP 123) | Hotspot de un teléfono; sin hora no hay TLS |
| AWS: `rc=-2` | Hora, endpoint o certificados mal pegados | Leer `Error TLS:`; revisar en orden hora → endpoint → certificados |
| AWS: `rc=5` | Certificado **inactivo**, política o Thing sin adjuntar | Activar certificado y revisar *Attachments* |
| AWS: `rc=2` | `THING_NAME` ≠ Thing dueño del certificado | Comparar letra por letra |
| AWS: conecta pero se desconecta al publicar | Topic distinto al del Thing | Construir topics con **tu** `THING_NAME` (es la P5 actuando) |
| AWS: la ESP32 cae al abrir el cliente Python | Mismo Client ID, una sesión por Client ID | Esperado (P4); cerrar el script |
| AWS: el Test Client no muestra nada | Otro topic o región | Copiar el topic del Monitor; confirmar región |
| AWS: `credenciales.h: No such file` | `.h` fuera de la carpeta del `.ino` | Dejar los tres archivos juntos |

---

## 10. Preguntas de análisis

### Fase 1 — CoAP

**1. ¿Por qué CoAP puede usar UDP si no garantiza entrega?** Porque la fiabilidad la pone el protocolo, **por mensaje**: un CON exige ACK y el cliente reintenta con el mismo Message ID. En NON no hay garantía y se acepta perder una lectura cuando la siguiente llega en segundos.

**2. En Wireshark, ¿la respuesta de `/sensor` fue ACK independiente o *piggyback*?** *Piggyback*: lo vimos porque el ACK `2.05 Content` trae el payload `Temp: 27.7 C` en el mismo datagrama, con el mismo Message ID de la petición.

**3. ¿Qué campo permitió saber que la respuesta era para mi petición?** El **Token** (y el Message ID para el ACK). El caso del 4.04 sin Token, que aiocoap no mostró, es nuestra evidencia de que el Token es el que empareja.

**4. Bytes de CoAP frente a HTTP.** La petición `GET /sensor` ocupó 55 B en la red (42 de Ethernet/IP/UDP y 13 de CoAP) y la respuesta 64 B (12 de payload). Una petición HTTP/1.1 mínima ocupa varios cientos de bytes solo con cabeceras (dato de la práctica, no medido por nosotros).

**5. Bomba de riego con batería: ¿CON o NON para reportar humedad cada minuto?** NON para la lectura periódica: perder una no es grave porque llega otra en un minuto, y se ahorra el ACK y la espera con la radio activa. Pero el **comando** que abre/cierra la bomba sí debería ser CON, porque no puede perderse.

**6. Riesgo de un servidor CoAP sin DTLS en red compartida.** Cualquiera en la red puede leer los datagramas (en la Fig. 5 el payload es legible) y enviar un `POST /led` sin autenticarse. En el laboratorio, cualquier compañero con la IP.

### Fase 2 — API REST (preguntas propuestas por el equipo)

**1. ¿Qué ganamos y qué perdimos frente a CoAP?** Ganamos autodescripción (el JSON dice qué es cada campo) y cualquier cliente lo consume; perdimos tamaño: 111 B de JSON frente a 12 B del texto de CoAP (≈ 9.3 veces), sin contar cabeceras HTTP ni el handshake TCP.

**2. ¿Por qué el cliente usa el código de estado y no el texto?** Porque el código es el contrato: `400` y `404` se interpretan igual aunque cambie el mensaje.

**3. ¿Qué riesgo tiene exponer `POST /api/led` en HTTP?** Cualquier equipo de la LAN puede accionar el LED (o un actuador real) y leer los datos; es la carencia que motiva la Fase 3.

**4. En el Reto 3, ¿qué permite detectar un hueco?** El `id` consecutivo y el `ts` (30 s exactos). El `id` 12 ausente en el receptor se identifica de inmediato.

### Fase 3 — AWS IoT Core

**1. TLS frente a mTLS.** En HTTPS solo el servidor presenta certificado y el cliente lo valida. Con mTLS el dispositivo también presenta el suyo y prueba poseer la clave privada, lo que bloquea la **suplantación de un nodo**: sin su clave, nadie puede hacerse pasar por él.

**2. Cadena del NTP.** La ESP32 valida la ventana de validez del certificado del servidor contra su reloj; un certificado típico de AWS dice "válido desde 2026 hasta 2049", y con el reloj en 1970 resulta "aún no válido". El error `rc=-2` solo dice que no se abrió el canal seguro, por eso no menciona la hora.

**3. Subir `certificados.h` a un repo público "un ratito".** Borrarlo no sirve: el historial de git y cualquier clon o *fork* ya lo conservan. Con la clave privada, un atacante puede **suplantar al nodo** dentro de lo que su política permita. Remediación: **desactivar y borrar el certificado en AWS** y generar uno nuevo.

**4. Una sola política para todos.** `${iot:Connection.Thing.ThingName}` se resuelve al conectar con el Thing dueño del certificado, así cada equipo solo puede conectar, publicar y recibir en su propio espacio. Deben existir dos adjuntos: **certificado→Thing** y **política→certificado**.

**5. La ESP32 se desconectó al abrir el cliente Python.** Regla del broker: una sola sesión por Client ID. Dos soluciones en producción: (a) **un Client ID distinto por conexión**, ampliando la política (p. ej. permitir `client/${iot:Connection.Thing.ThingName}*`), y (b) que la PC no se conecte como el dispositivo, sino con su **propia identidad** (otro certificado/Thing) o a través de una API/regla de la nube.

**6. QoS.** Si se pierde una telemetría, se pierde un punto, que se compensa con la siguiente (y el `contador` revela el hueco): **QoS 0** es razonable. Si se pierde el `OFF`, el actuador **queda encendido**: para comandos, **QoS 1** (al menos una vez; el comando es idempotente, así que un duplicado no daña).

---

## 11. Resultados y comparación de los tres mecanismos

| Criterio | CoAP | API REST | MQTT con mTLS |
| :--- | :--- | :--- | :--- |
| Protocolo | CoAP (RFC 7252), cliente-servidor | HTTP/1.1, cliente-servidor | MQTT 3.1.1, publicar/suscribir con broker |
| Transporte / puerto | UDP / 5683 | TCP / 80 | TCP con TLS / 8883 |
| Formato | Texto plano | JSON | JSON |
| Seguridad | Ninguna en la práctica (DTLS disponible) | Ninguna en la base; HTTPS posible | TLS + certificado por dispositivo + política por topic |
| Consumo | Mínimo: cabecera de 4 B, sin conexión | Medio: TCP y cabeceras de texto | Alto al conectar; bajo después |
| Escenario | Nodos con batería en LAN | Navegadores, scripts y apps en la LAN | Telemetría a la nube con identidad y control de acceso |

**Mediciones** (misma red Wi-Fi, segmento 10.6.0.0/24):

| Métrica | CoAP | API REST | MQTT con mTLS |
| :--- | :--- | :--- | :--- |
| Muestras | 11 `GET /sensor` | Sin medición | 1 mensaje en AWS y 7 lecturas (id 8–14) |
| Tiempo de respuesta | Prom. **39.8 ms**; mediana 23.2; mín. 9.6; máx. 174.6 | No medido | No aplica (intervalo de 10 s en AWS y 30 s en Reto 3) |
| Payload (bytes) | **12** | **111** | **113** (AWS) y 100 (Reto 3) |
| Frame en red (bytes) | 55 (petición) y 64 (respuesta); POST /led: 55 y 86 | No capturado | No capturado (cifrado) |
| Entrega | 11 de 11 con ACK 2.05 | Garantizada por TCP | Ids 8–14 consecutivos; el receptor no registró el 12 |

**Lectura de los números.** El promedio de CoAP lo eleva un único valor atípico de 174.6 ms; sin él baja a **26.4 ms**. El `4.04` tarda 11.0 y 21.3 ms, sin diferencia con las respuestas exitosas (no hay trabajo extra). El JSON de la API es ≈ 9.3× el payload de CoAP; el de AWS es similar al de la API (ambos son JSON) pero viaja cifrado y con identidad.

**Límites:** los valores provienen de **datos simulados y de una sola red**, y la API REST no tiene medición de tiempo. Sirven para **comparar mecanismos**, no como desempeño absoluto.

---

## 12. Conclusiones

- **Las tres capas comparten la percepción y solo reemplazan el transporte.** Integrar un protocolo ligero, una API y telemetría segura en un nodo ESP32 es viable si cada capa queda separada del resto del firmware.
- **CoAP** redujo el costo de un mensaje a unos pocos bytes (12 de payload, 64 en la red). **REST** facilitó el consumo con JSON y códigos de estado, a costa de tamaño. **MQTT con mTLS** fue el único de los tres con cifrado, autenticación de ambos extremos y permisos por topic.
- **La seguridad se probó, no solo se afirmó:** la prueba negativa P5 demostró que los permisos existen cuando alguien intenta violarlos.
- **El eslabón más frágil no fue el cifrado sino su prerrequisito:** sin hora por NTP el TLS falla, y la mitad del diagnóstico de "no conecta" es verificar región, nombres exactos y reloj antes de tocar el código.
- **Un identificador y una marca de tiempo por lectura bastan para detectar huecos;** la telemetría confiable depende más del diseño del mensaje que de la velocidad del enlace.
- **Límite reconocido:** las pruebas usaron datos simulados, por lo que no se validó el sensado físico ni los retos que lo exigen.

### Reflexión de cada integrante

- **Diego Antonio Badillo Morales.** El nodo no cambió entre fases: la lectura de datos se reutilizó y solo se reemplazó el transporte. Eso hace viable integrar los tres mecanismos en una placa, siempre que cada capa se pueda sustituir sin tocar la percepción.
- **Daniel Aldana López.** En Wireshark vi que una petición CoAP ocupa 55 bytes y la respuesta 64, sin conexión previa; para un nodo con batería esa diferencia frente a HTTP es decisiva. El caso del 4.04 sin Token mostró que un protocolo ligero también deja detalles que hay que revisar en la red.
- **Gerardo Daniel Olivares Álvarez.** La API REST mostró el valor de una interfaz estándar: el mismo JSON sirve al navegador, a curl y a un script. En el reto del búfer vi que `id` y `ts` bastan para detectar huecos.
- **Ricardo López Cruz.** AWS IoT Core mostró que la seguridad es una cadena de piezas (certificado, política, hora, Client ID) en la que una sola mal configurada rompe todo; la nube vale la pena porque el nodo gana identidad y permisos acotados.

---

## 13. Trabajos de mejora

Propuestas del equipo para las prácticas, ordenadas por fase:

| Fase | Mejora propuesta | Por qué |
| :--- | :--- | :--- |
| **CoAP** | Registrar la opción **Observe** (RFC 7641) para que el nodo notifique cambios | Elimina el sondeo; el servidor avisa solo cuando algo cambia |
| **CoAP** | Habilitar **DTLS** | Cifrar los datagramas y cerrar el riesgo de la pregunta 6 |
| **CoAP** | Corregir la respuesta de error para que **copie el Token** de la petición | Hoy el 4.04 llega pero el cliente lo descarta (hallazgo de P3) |
| **API REST** | Servir por **HTTPS** y proteger los endpoints de escritura con clave | `POST /api/led` en HTTP plano es suplantable en la LAN |
| **API REST** | Completar el Reto 1 (umbrales en NVS con histéresis) y el Reto 2 (tablero con 3 nodos en paralelo y token `X-API-Key`) | Quedaron sin prueba física |
| **Reto 3** | Repetir la prueba **apagando el Wi-Fi 2 minutos** y documentar el llenado del hueco sin duplicados | La evidencia actual no demuestra el reenvío |
| **AWS** | **QoS 1** para comandos, sesiones persistentes y un **Client ID distinto por conexión** (ajustando la política) | Un `OFF` perdido no debe dejar el actuador encendido; la PC y la placa deben convivir |
| **AWS** | Crear la **IoT Rule** con alerta por SNS y el **Device Shadow** | Alertas automáticas y estado del LED que sobrevive a desconexiones |
| **Medición** | Automatizar tiempos de respuesta de los tres mecanismos (`time_total` de curl, `time.perf_counter()` en Python, latencia de comando en MQTT) con más muestras | La API REST no tiene medición y CoAP solo 11 muestras |
| **Hardware** | Repetir todo con **DHT22 y LDR físicos** | Validar el sensado real y los retos que lo exigen |
| **Documentación de prácticas** | Agregar a la práctica de API REST preguntas de análisis y, a la de AWS, una captura obligatoria por cada prueba (P3 a P5) | Hoy la API REST no tiene preguntas y varias pruebas quedan "observadas" sin evidencia |
| **Documentación de prácticas** | Unificar el pin del LED (GPIO 18 en CoAP, GPIO 2 en las demás) y la región sugerida de AWS | Evita confusión al replicar |
| **Estructura** | Una sola librería de percepción compartida entre fases (`leerSensores()`) | Hace explícito que solo cambia el transporte |

---

## 14. Referencias

1. S. I. Soto Ortiz, «Prácticas de laboratorio de Internet de las Cosas: Servidor CoAP en ESP32, API REST con ESP32 y ESP32 a AWS IoT Core con MQTT sobre mTLS,» ITSOEH, Mixquiahuala de Juárez, Hgo., México, 2026.
2. Z. Shelby, K. Hartke y C. Bormann, «The Constrained Application Protocol (CoAP),» IETF, RFC 7252, jun. 2014.
3. T. Bray, Ed., «The JSON Data Interchange Format,» IETF, RFC 8259, dic. 2017.
4. R. Fielding y J. Reschke, Eds., «Hypertext Transfer Protocol (HTTP/1.1): Message Syntax and Routing,» IETF, RFC 7230, jun. 2014.
5. OASIS, «MQTT Version 3.1.1,» OASIS Standard, oct. 2014. http://docs.oasis-open.org/mqtt/mqtt/v3.1.1/
6. E. Rescorla, «The Transport Layer Security (TLS) Protocol Version 1.3,» IETF, RFC 8446, ago. 2018.
7. D. Cooper et al., «Internet X.509 Public Key Infrastructure Certificate and CRL Profile,» IETF, RFC 5280, may. 2008.
8. hirotakaster, «CoAP simple library for Arduino (coap-simple).» https://github.com/hirotakaster/CoAP
9. K. Hartke, «Observing Resources in the Constrained Application Protocol (CoAP),» IETF, RFC 7641, sep. 2015.
10. B. Blanchon, «ArduinoJson: JSON library for embedded C++.» https://arduinojson.org/
11. Amazon Web Services, «AWS IoT Core Developer Guide.» https://docs.aws.amazon.com/iot/latest/developerguide/
12. N. O'Leary, «PubSubClient: Arduino Client for MQTT.» https://pubsubclient.knolleary.net/

---

## 🔁 Cómo replicar esta solución (resumen)

1. Clona el repositorio y arma el hardware (sección 6.3) o usa datos simulados como nosotros.
2. **Fase 1:** instala CoAPSimple, carga `coap/Servidor_CoAP_ESP32.ino`, anota la IP y corre `cliente_coap.py`.
3. **Fase 2:** instala ArduinoJson 7.x, carga `api_rest/API_REST_ESP32.ino` y consume la API con navegador, curl y Python.
4. **Fase 3:** blinda tu cuenta de AWS, crea Thing + certificado + `politica_aws_iot.json`, rellena **tus copias locales** de `credenciales.h` y `certificados.h` y carga `ESP32_AWS_IoT.ino`.
5. Ejecuta las pruebas de la sección 8 y guarda una evidencia por paso, **sin secretos visibles**.