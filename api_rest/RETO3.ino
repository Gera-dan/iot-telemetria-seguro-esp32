// ============================================================
// API REST en ESP32-C6 + RETO 3 con MQTT (HiveMQ)
//
// - Sensores SIMULADOS (valores aleatorios, sin hardware)
// - API REST local (mismos endpoints de la practica)
// - Cada 30 s guarda una lectura en un bufer circular
// - Si hay Wi-Fi y broker, publica el bufer EN ORDEN; solo
//   borra lo que se publico con exito
// - Cada lectura lleva id + ts (hora UTC) para que el
//   suscriptor detecte duplicados y acomode huecos
//
// Libreria extra: PubSubClient (Nick O'Leary)
// ============================================================

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <WebServer.h>
#include <ArduinoJson.h>    // ArduinoJson 7.x
#include <PubSubClient.h>
#include <time.h>

// --- Credenciales (CAMBIALAS) --------------------------------
const char* ssid        = "NombreRed";
const char* password    = "ClaveRed";
const char* NOMBRE_NODO = "esp32";

// --- MQTT -------------------------------------------------------
// Broker publico de HiveMQ (sin usuario ni TLS). OJO: es PUBLICO,
// cualquiera puede leer tu topico. Usa un topico unico tuyo.
const char* MQTT_HOST  = "broker.hivemq.com";
const int   MQTT_PORT  = 8883;
const char* MQTT_TOPIC = "esp32/telemetria";
const char* MQTT_USER  = "El usuario que creaste";              // el usuario que creaste
const char* MQTT_PASS  = "La clave que creaste";              // la clave que creaste

// --- Pines ----------------------------------------------------
// Verifica el pin del LED en TU placa ESP32-C6.
#define PIN_LED 2

WebServer server(80);
WiFiClientSecure wifiClient;
PubSubClient mqtt(wifiClient);

// --- Estado compartido (lecturas simuladas) --------------------
float temperatura = 26.0, humedad = 55.0;
int   luzPct = 50;
bool  ledEncendido = false;

// --- Historial local de la API (ultimas 10 lecturas) -----------
struct Lectura { float t, h; int luz; unsigned long seg; };
Lectura historial[10];
int histTotal = 0;

// --- Bufer circular para la nube -------------------------------
struct Reg { uint32_t id; time_t ts; float t, h; int luz; };
const int CAP = 60;                 // minimo pedido: 50
Reg bufer[CAP];
int bIni = 0, bCant = 0;            // bIni = la lectura mas antigua
uint32_t siguienteId = 1;           // id unico por lectura

const unsigned long INTERVALO_NUBE = 30000;  // 30 s
const int LOTE_MAX = 10;                     // publicaciones por vuelta
unsigned long ultimaNube = 0;
unsigned long ultimoIntentoWifi = 0;
unsigned long ultimoIntentoMqtt = 0;
unsigned long ultimaLectura = 0;

// ============================================================
// SENSORES SIMULADOS: caminata aleatoria
// ============================================================
bool leerSensores() {
  temperatura += random(-5, 6) / 10.0;     // +-0.5 C
  humedad     += random(-10, 11) / 10.0;   // +-1.0 %
  temperatura = constrain(temperatura, 22.0, 32.0);
  humedad     = constrain(humedad, 40.0, 70.0);
  luzPct      = random(20, 90);
  return true;
}

// ============================================================
// API REST LOCAL
// ============================================================
void enviarJSON(int codigo, JsonDocument& doc) {
  String cuerpo;
  serializeJson(doc, cuerpo);
  server.send(codigo, "application/json", cuerpo);
}

void handleIndice() {
  JsonDocument doc;
  doc["api"]         = "API REST de sensores - ESP32";
  doc["version"]     = "1.0";
  doc["dispositivo"] = NOMBRE_NODO;
  JsonArray rutas = doc["endpoints"].to<JsonArray>();
  rutas.add("GET /api/estado");
  rutas.add("GET /api/sensores");
  rutas.add("GET /api/sensores/temperatura");
  rutas.add("GET /api/historial");
  rutas.add("POST /api/led  {\"led\":true}");
  enviarJSON(200, doc);
}

void handleEstado() {
  JsonDocument doc;
  doc["dispositivo"] = NOMBRE_NODO;
  doc["ip"]          = WiFi.localIP().toString();
  doc["rssi_dbm"]    = WiFi.RSSI();
  doc["heap_libre"]  = ESP.getFreeHeap();
  doc["uptime_s"]    = millis() / 1000;
  enviarJSON(200, doc);
}

void handleSensores() {
  Serial.println("GET /api/sensores");
  leerSensores();
  JsonDocument doc;
  doc["dispositivo"]   = NOMBRE_NODO;
  doc["temperatura_c"] = temperatura;
  doc["humedad_pct"]   = humedad;
  doc["luz_pct"]       = luzPct;
  doc["led"]           = ledEncendido;
  doc["uptime_s"]      = millis() / 1000;
  enviarJSON(200, doc);
}

void handleTemperatura() {
  leerSensores();
  JsonDocument doc;
  doc["temperatura_c"] = temperatura;
  enviarJSON(200, doc);
}

void handleHistorial() {
  JsonDocument doc;
  JsonArray arr = doc["historial"].to<JsonArray>();
  for (int i = 0; i < histTotal; i++) {
    JsonObject o = arr.add<JsonObject>();
    o["temperatura_c"] = historial[i].t;
    o["humedad_pct"]   = historial[i].h;
    o["luz_pct"]       = historial[i].luz;
    o["uptime_s"]      = historial[i].seg;
  }
  enviarJSON(200, doc);
}

void handleLed() {
  Serial.println("POST /api/led");
  if (!server.hasArg("plain")) {
    JsonDocument e; e["error"] = "se esperaba JSON {\"led\":true}";
    enviarJSON(400, e); return;
  }
  JsonDocument doc;
  if (deserializeJson(doc, server.arg("plain"))) {
    JsonDocument e; e["error"] = "JSON invalido";
    enviarJSON(400, e); return;
  }
  if (!doc["led"].is<bool>()) {
    JsonDocument e; e["error"] = "falta el campo led (true/false)";
    enviarJSON(400, e); return;
  }
  ledEncendido = doc["led"];
  digitalWrite(PIN_LED, ledEncendido ? HIGH : LOW);
  JsonDocument r; r["led"] = ledEncendido;
  enviarJSON(200, r);
}

void handleNoEncontrada() {
  JsonDocument doc;
  doc["error"] = "ruta no encontrada";
  doc["ruta"]  = server.uri();
  enviarJSON(404, doc);
}

// ============================================================
// RETO 3: BUFER + MQTT
// ============================================================

// Agrega una lectura al bufer circular. Si esta lleno, pisa
// la mas antigua.
void bufferPush(const Reg& r) {
  int pos = (bIni + bCant) % CAP;
  bufer[pos] = r;
  if (bCant < CAP) bCant++;
  else bIni = (bIni + 1) % CAP;
}

// Publica las lecturas pendientes, de la mas vieja a la mas
// nueva. Si una falla, se detiene y la deja en el bufer.
void publicarPendientes() {
  int enviadas = 0;
  while (bCant > 0 && enviadas < LOTE_MAX && mqtt.connected()) {
    Reg& r = bufer[bIni];

    JsonDocument doc;
    doc["dispositivo"]   = NOMBRE_NODO;
    doc["id"]            = r.id;
    doc["ts"]            = (uint32_t)r.ts;   // epoch UTC en segundos
    doc["temperatura_c"] = r.t;
    doc["humedad_pct"]   = r.h;
    doc["luz_pct"]       = r.luz;
    String cuerpo;
    serializeJson(doc, cuerpo);

    if (!mqtt.publish(MQTT_TOPIC, cuerpo.c_str())) {
      Serial.println("[MQTT] fallo al publicar, se conserva en el bufer");
      break;
    }
    Serial.printf("[MQTT] publicada id=%lu | pendientes: %d\n",
                  (unsigned long)r.id, bCant - 1);
    bIni = (bIni + 1) % CAP;
    bCant--;
    enviadas++;
    mqtt.loop();
  }
}

void tareaNube() {
  // 1) Reconexion Wi-Fi sin bloquear la API
  if (WiFi.status() != WL_CONNECTED) {
    if (millis() - ultimoIntentoWifi > 10000) {
      ultimoIntentoWifi = millis();
      Serial.println("[WIFI] sin conexion, reintentando...");
      WiFi.disconnect();
      WiFi.begin(ssid, password);
    }
  } else {
    // 2) Reconexion al broker (solo si hay Wi-Fi)
    if (!mqtt.connected() && millis() - ultimoIntentoMqtt > 5000) {
      ultimoIntentoMqtt = millis();
      String cid = String(NOMBRE_NODO) + "-" +
                   String((uint32_t)ESP.getEfuseMac(), HEX);
      Serial.println("[MQTT] conectando al broker...");
      if (mqtt.connect(cid.c_str(), MQTT_USER, MQTT_PASS)) Serial.println("[MQTT] conectado");
      else Serial.printf("[MQTT] fallo, estado=%d\n", mqtt.state());
    }
    mqtt.loop();
  }

  // 3) Cada 30 s: guardar una lectura SIEMPRE en el bufer
  if (millis() - ultimaNube >= INTERVALO_NUBE) {
    ultimaNube = millis();
    time_t ahora = time(nullptr);
    if (ahora > 1700000000) {          // hora NTP ya valida
      leerSensores();
      bufferPush({ siguienteId++, ahora, temperatura, humedad, luzPct });
      Serial.printf("[BUFER] guardada id=%lu T=%.1f H=%.1f L=%d | en bufer: %d\n",
                    (unsigned long)(siguienteId - 1),
                    temperatura, humedad, luzPct, bCant);
    } else {
      Serial.println("[HORA] aun sin hora NTP, no se guarda lectura");
    }
  }

  // 4) Si hay broker y hay pendientes, publicar
  if (mqtt.connected() && bCant > 0) publicarPendientes();
}

// ============================================================
// setup() y loop()
// ============================================================
void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);

  temperatura = 26.0;
  humedad = 55.0;

  WiFi.begin(ssid, password);
  Serial.print("Conectando a Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); Serial.print(".");
  }
  Serial.println("\nConectado a la red");
  Serial.print("Tu API vive en: http://");
  Serial.println(WiFi.localIP());

  configTime(0, 0, "pool.ntp.org", "time.nist.gov");  // hora UTC

  wifiClient.setInsecure();
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setBufferSize(512);   // el default (256) queda justo

  server.on("/api", HTTP_GET, handleIndice);
  server.on("/api/estado", HTTP_GET, handleEstado);
  server.on("/api/sensores", HTTP_GET, handleSensores);
  server.on("/api/sensores/temperatura", HTTP_GET, handleTemperatura);
  server.on("/api/historial", HTTP_GET, handleHistorial);
  server.on("/api/led", HTTP_POST, handleLed);
  server.onNotFound(handleNoEncontrada);

  server.begin();
  Serial.println("Servidor HTTP iniciado (puerto 80)");
}

void loop() {
  server.handleClient();   // la API sigue viva siempre
  tareaNube();             // bufer + MQTT

  // Historial local de la API: una lectura cada 10 s
  if (millis() - ultimaLectura >= 10000) {
    ultimaLectura = millis();
    leerSensores();
    if (histTotal < 10) histTotal++;
    for (int i = 0; i < 9; i++) historial[i] = historial[i + 1];
    historial[9] = { temperatura, humedad, luzPct, millis() / 1000 };
  }
}