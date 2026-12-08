# poli-iot-wifi-arduino
Dos placas ESP32 simuladas en Wokwi. El emisor mide la temperatura con un sensor DHT22 y la publica por MQTT. El receptor enciende una alarma si el valor sale del rango de 2 a 8 °C y devuelve una confirmación.
 
## Simulaciones en Wokwi
 
- [Emisor](https://wokwi.com/projects/482863370614419457)
- [Receptor](https://wokwi.com/projects/482865878766724097)
 
## Estructura
 
```
emisor/
  sketch.ino
  diagram.json
receptor/
  sketch.ino
  diagram.json
```
 
## Conexiones
 
| Estación | Componente | Pin |
|---|---|---|
| Emisor | DHT22 (datos) | GPIO 27 |
| Emisor | LED verde con resistencia de 330 Ω | GPIO 25 |
| Receptor | LED rojo con resistencia de 330 Ω | GPIO 26 |
 
## Bibliotecas
 
| Estación | Bibliotecas |
|---|---|
| Emisor | PubSubClient, DHT sensor library for ESPx |
| Receptor | PubSubClient |
 
## Configuración de red
 
| Parámetro | Valor |
|---|---|
| Red Wi-Fi | Wokwi-GUEST |
| Broker MQTT | broker.hivemq.com, puerto 1883 |
| Tema de datos | `poligran/s7/b04-g5-nevera/temperatura` |
| Tema de confirmaciones | `poligran/s7/b04-g5-nevera/recibos` |
 
## Ejecución
 
1. Abrir los dos proyectos en ventanas separadas.
2. Iniciar el receptor y esperar el mensaje `Escuchando`.
3. Iniciar el emisor y esperar el mensaje `Escuchando`.
4. Cambiar la temperatura en el sensor DHT22 y revisar ambos monitores seriales.
 
