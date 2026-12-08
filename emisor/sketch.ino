/**
 * Emisor de la alarma de temperatura para una nevera de medicamentos.
 *
 * Lee un sensor DHT22 y publica la temperatura por MQTT cada vez que cambia.
 * El LED verde se enciende cuando el receptor confirma el último mensaje.
 *
 * Formato del mensaje: cliente|secuencia|temperatura
 */

#include <WiFi.h>
#include <esp_system.h>
#include <PubSubClient.h>
#include <DHTesp.h>

#define GRUPO "b04-g5-nevera"

const char* WIFI_RED = "Wokwi-GUEST";
const char* WIFI_CLAVE = "";
const int WIFI_CANAL = 6;

const char* BROKER = "broker.hivemq.com";
const int PUERTO = 1883;
const char* TEMA_DATOS = "poligran/s7/" GRUPO "/temperatura";
const char* TEMA_RECIBOS = "poligran/s7/" GRUPO "/recibos";

const int PIN_SENSOR = 27;
const int PIN_LED_VERDE = 25;

const unsigned long INTERVALO_LECTURA = 2000;
const unsigned long INTERVALO_CONEXION = 5000;
const unsigned long ESPERA_CONFIRMACION = 5000;
const float CAMBIO_MINIMO = 0.1;

WiFiClient transporte;
PubSubClient mqtt(transporte);
DHTesp sensor;

char cliente[30];
char pendiente[80] = "";
float ultimaTemperatura = 0;
bool hayEnvio = false;
bool avisoEmitido = false;
unsigned long contador = 0;
unsigned long ultimaConexion = 0;
unsigned long ultimaLectura = 0;
unsigned long enviadoEn = 0;

/**
 * Procesa los mensajes del tema de confirmaciones.
 * Solo acepta una confirmación idéntica al mensaje pendiente.
 */
void recibirConfirmacion(char* tema, byte* contenido, unsigned int longitud) {
  bool coincide = pendiente[0] && longitud == strlen(pendiente) && memcmp(contenido, pendiente, longitud) == 0;
  if (!coincide) {
    return;
  }
  Serial.print("CONFIRMADO por receptor: ");
  Serial.println(pendiente);
  digitalWrite(PIN_LED_VERDE, HIGH);
  pendiente[0] = 0;
}

/**
 * Inicia la conexión Wi-Fi y configura el cliente MQTT
 * con un identificador aleatorio para cada ejecución.
 */
void prepararRed() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_RED, WIFI_CLAVE, WIFI_CANAL);
  snprintf(cliente, sizeof(cliente), "TX-%08lx", (unsigned long)esp_random());
  mqtt.setServer(BROKER, PUERTO);
  mqtt.setCallback(recibirConfirmacion);
  mqtt.setSocketTimeout(4);
}

/**
 * Conecta con el broker y se suscribe a las confirmaciones.
 * Declara al broker una tolerancia de 60 segundos y envía la señal
 * de actividad cada 15, para compensar la lentitud del simulador.
 */
void conectarBroker() {
  mqtt.setKeepAlive(60);
  if (!mqtt.connect(cliente) || !mqtt.subscribe(TEMA_RECIBOS)) {
    Serial.println("Conexion o suscripcion pendiente");
    mqtt.disconnect();
    return;
  }
  mqtt.setKeepAlive(15);
  Serial.print("IP local: ");
  Serial.println(WiFi.localIP());
  Serial.print("Escuchando: ");
  Serial.println(TEMA_RECIBOS);
}

/**
 * Mantiene la conexión activa y reintenta cada cinco segundos si se pierde.
 */
void atenderRed() {
  bool requiereConexion = WiFi.status() == WL_CONNECTED && !mqtt.connected();
  if (requiereConexion && millis() - ultimaConexion >= INTERVALO_CONEXION) {
    ultimaConexion = millis();
    conectarBroker();
  }
  mqtt.loop();
}

/**
 * Publica una temperatura y la deja pendiente de confirmación.
 */
void publicarTemperatura(float temperatura) {
  snprintf(pendiente, sizeof(pendiente), "%s|%lu|%.1f", cliente, ++contador, temperatura);
  digitalWrite(PIN_LED_VERDE, LOW);
  enviadoEn = millis();
  avisoEmitido = false;

  if (!mqtt.publish(TEMA_DATOS, pendiente)) {
    Serial.print("SIN ENVIO: ");
    Serial.println(pendiente);
    pendiente[0] = 0;
    return;
  }
  ultimaTemperatura = temperatura;
  hayEnvio = true;
  Serial.print("TX: ");
  Serial.println(pendiente);
}

/**
 * Lee el sensor cada dos segundos y publica solo si la temperatura cambió.
 */
void leerSensor() {
  if (!mqtt.connected() || millis() - ultimaLectura < INTERVALO_LECTURA) {
    return;
  }
  ultimaLectura = millis();

  float temperatura = sensor.getTemperature();
  if (isnan(temperatura)) {
    Serial.println("Lectura del sensor no valida");
    return;
  }
  if (!hayEnvio || fabs(temperatura - ultimaTemperatura) >= CAMBIO_MINIMO) {
    publicarTemperatura(temperatura);
  }
}

/**
 * Avisa una sola vez si el mensaje no se confirma en cinco segundos.
 */
void revisarConfirmacion() {
  if (!pendiente[0] || avisoEmitido || millis() - enviadoEn < ESPERA_CONFIRMACION) {
    return;
  }
  Serial.print("Sin confirmacion a los 5 s: ");
  Serial.println(pendiente);
  avisoEmitido = true;
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED_VERDE, OUTPUT);
  digitalWrite(PIN_LED_VERDE, LOW);
  sensor.setup(PIN_SENSOR, DHTesp::DHT22);
  prepararRed();
}

void loop() {
  atenderRed();
  leerSensor();
  revisarConfirmacion();
}
