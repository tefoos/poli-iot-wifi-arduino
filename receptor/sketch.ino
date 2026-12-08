/**
 * Receptor de la alarma de temperatura para una nevera de medicamentos.
 *
 * Recibe la temperatura por MQTT, enciende el LED rojo si está fuera
 * del rango permitido y devuelve el mismo mensaje como confirmación.
 *
 * Formato del mensaje: cliente|secuencia|temperatura
 */

#include <WiFi.h>
#include <esp_system.h>
#include <PubSubClient.h>

#define GRUPO "b04-g5-nevera"

const char* WIFI_RED = "Wokwi-GUEST";
const char* WIFI_CLAVE = "";
const int WIFI_CANAL = 6;

const char* BROKER = "broker.hivemq.com";
const int PUERTO = 1883;
const char* TEMA_DATOS = "poligran/s7/" GRUPO "/temperatura";
const char* TEMA_RECIBOS = "poligran/s7/" GRUPO "/recibos";

const int PIN_LED_ROJO = 26;

const float TEMPERATURA_MINIMA = 2.0;
const float TEMPERATURA_MAXIMA = 8.0;
const unsigned long INTERVALO_CONEXION = 5000;

WiFiClient transporte;
PubSubClient mqtt(transporte);

char cliente[30];
unsigned long ultimaConexion = 0;

/**
 * Enciende la alarma si la temperatura está fuera del rango permitido.
 */
void actualizarAlarma(float temperatura) {
  bool fueraDeRango = temperatura < TEMPERATURA_MINIMA || temperatura > TEMPERATURA_MAXIMA;
  digitalWrite(PIN_LED_ROJO, fueraDeRango ? HIGH : LOW);
  Serial.println(fueraDeRango ? "ALARMA: fuera de rango" : "Temperatura en rango");
}

/**
 * Devuelve al emisor el mismo mensaje recibido.
 */
void enviarConfirmacion(const char* mensaje) {
  if (!mqtt.publish(TEMA_RECIBOS, mensaje)) {
    Serial.print("ACK no enviado: ");
    Serial.println(mensaje);
    return;
  }
  Serial.print("ACK enviado: ");
  Serial.println(mensaje);
}

/**
 * Procesa cada temperatura recibida y descarta los mensajes mal formados.
 */
void recibirTemperatura(char* tema, byte* contenido, unsigned int longitud) {
  char mensaje[80];
  if (longitud >= sizeof(mensaje)) {
    Serial.println("Mensaje descartado por longitud");
    return;
  }
  memcpy(mensaje, contenido, longitud);
  mensaje[longitud] = 0;

  const char* separador = strrchr(mensaje, '|');
  if (separador == nullptr) {
    Serial.println("Mensaje descartado por formato");
    return;
  }

  Serial.print("RX: ");
  Serial.println(mensaje);
  actualizarAlarma(atof(separador + 1));
  enviarConfirmacion(mensaje);
}

/**
 * Inicia la conexión Wi-Fi y configura el cliente MQTT
 * con un identificador aleatorio para cada ejecución.
 */
void prepararRed() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_RED, WIFI_CLAVE, WIFI_CANAL);
  snprintf(cliente, sizeof(cliente), "RX-%08lx", (unsigned long)esp_random());
  mqtt.setServer(BROKER, PUERTO);
  mqtt.setCallback(recibirTemperatura);
  mqtt.setSocketTimeout(4);
}

/**
 * Conecta con el broker y se suscribe a las temperaturas.
 * Declara al broker una tolerancia de 60 segundos y envía la señal
 * de actividad cada 15, para compensar la lentitud del simulador.
 */
void conectarBroker() {
  mqtt.setKeepAlive(60);
  if (!mqtt.connect(cliente) || !mqtt.subscribe(TEMA_DATOS)) {
    Serial.println("Conexion o suscripcion pendiente");
    mqtt.disconnect();
    return;
  }
  mqtt.setKeepAlive(15);
  Serial.print("IP local: ");
  Serial.println(WiFi.localIP());
  Serial.print("Escuchando: ");
  Serial.println(TEMA_DATOS);
  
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

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED_ROJO, OUTPUT);
  digitalWrite(PIN_LED_ROJO, LOW);
  prepararRed();
}

void loop() {
  atenderRed();
}
