/*
Fundación Kinal
Centro Educativo Técnico Laboral Kinal
Perito en Electrónica de Computación
Sexto perito
Taller de electrónica digital y reparación de computadoras II
Proyecto: uServidores
Integrantes:  Luis Garrido
              Brayan Gil
              Henry Gil
              Héber Pirir
              Gadiel Tucubal

Soporte: Ing. Alejandro López Navas
Fecha: 19/05/2026
Rev:    Init 19/05/2026
        Wifi Manager 19/05/2026
        CPU Frecuency            20/05/2026
        Preference (storage NVM) 20/05/2026
        MQTT Publisher/Subscriber 20/05/2026
        Reconnect function MQTT   20/05/2026
        Multi-Core
        Handler Callbacks
        Queque task
*/

//Librerias
#include <WiFiManager.h>   //Gestión de WiFi
#include <Preferences.h>   //NVM
#include <PubSubClient.h>  //MQTT
#include <stdint.h>        //standar values

//Objetos
WiFiManager ESP32_AccPoint;         //WiFi Manager
Preferences NonVolatileMemory;      //Non volatile memory storage
WiFiClient ESP32_client;            //Client TCP/IP
PubSubClient client(ESP32_client);  //Client Pubsub - Handler MQTT - TCP/IP

//Mnemonics
#define config_pin 4


//variables
String mqtt_Server = "";  //string donde almaceno la dirección IP del servidor MOTT
String mqtt_port = "";    //string donde almaceno el puerto utilizado para los servicios del servidor MOQQ



//Prototype Functions
void reset_config(uint8_t pin_rst);
void setFrecuencyCPU(uint8_t frecuency_cpu);
void reconnectMQTT(void);
String generateID(void);


//
void setup() {
  setFrecuencyCPU(80);                        //CPU run 80Mhz
  Serial.begin(115200);                       //Debug console
  NonVolatileMemory.begin("storage", false);  //Init Storage, W/R enabled

  //W/R NVM
  mqtt_Server = NonVolatileMemory.getString("IP_SERVER", "192.168.100.1");
  mqtt_port = NonVolatileMemory.getString("PORT", "1883");

  pinMode(config_pin, INPUT_PULLDOWN);  //Factory Restore pin

  Serial.println("Proyecto de uServidores - ExpoKinal 2026");  //debug
  Serial.println("Iniciando conexión Wifi.......");            //debug

  //Add textBox as parameter in Cautive Portal
  WiFiManagerParameter wifi_custom_mqtt_server("SERVER", "IP MQTT SERVER", mqtt_Server.c_str(), 40);
  WiFiManagerParameter wifi_custom_mqtt_port("PORT", "MQTT PORT", mqtt_port.c_str(), 6);

  ESP32_AccPoint.addParameter(&wifi_custom_mqtt_server);
  ESP32_AccPoint.addParameter(&wifi_custom_mqtt_port);

  Serial.println("Conectando al WiFi....");  //debug
  reset_config(config_pin);                  //Factory Reset

  //ESP connect to WiFi? Generate Cautive Portal with SSID an Password.
  if (!ESP32_AccPoint.autoConnect("AP MicroServidores", "NavasGod2026")) {
    Serial.println("Conexión defectuosa. Reiniciando el ESP32");  //debug
    delay(3000);                                                  //delay
    ESP.restart();                                                //Stack pointer 0. (Upper)
  }

  Serial.println("ESP32 conectado exitosamente");  //debug
  Serial.print("Dirección IP del microNodo: ");    //debug
  Serial.println(WiFi.localIP());                  //debug

  //Capture values IP MQTT server an MQTT server por, textBox in Cautive Portal
  String new_mqtt_Server = wifi_custom_mqtt_server.getValue();
  String new_mqtt_port = wifi_custom_mqtt_port.getValue();


  //new IP server and new Port server?
  if (new_mqtt_Server != mqtt_Server || new_mqtt_port != mqtt_port) {

    //Update ip and port
    mqtt_Server = new_mqtt_Server;
    mqtt_port = new_mqtt_port;
    NonVolatileMemory.putString("IP_SERVER", mqtt_Server);    //Write new IP in file IP_SERVER - NVM
    NonVolatileMemory.putString("PORT", mqtt_port);           //Write new PORT in file PORT - NVM
    Serial.println("Ip del servidor y puerto actualizados");  //debug
    Serial.print("La dirección del servidor MQTT es: ");      //debug
    Serial.println(mqtt_Server);                              //debug
    Serial.print("El puerto del servidor MQTT es: ");         //debug
    Serial.println(mqtt_port);                                //debug
  }

  //MQTT
  //Connect ESP32 to MQTT Server - NodeRed
  client.setServer(mqtt_Server.c_str(), mqtt_port.toInt());
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    if (!client.connected()) {
      reconnectMQTT();
    }
  }

  if (client.connected()) {
    client.loop();
  }
}



//Funciones

//Reset configuration - Default OutOfBox
void reset_config(uint8_t pin_rst) {

  if (digitalRead(pin_rst) == HIGH) {
    delay(3000);

    if (digitalRead(pin_rst) == HIGH) {
      ESP32_AccPoint.resetSettings();
      NonVolatileMemory.clear();
      ESP.restart();
    }
  }
  return;
}

/*
Set Frecuency of CPU
Frecuency could be: 240, 160, 80, 40, 20, 10, 2.
*/
void setFrecuencyCPU(uint8_t frecuency_cpu) {
  setCpuFrequencyMhz(frecuency_cpu);
}

/*
Check Connection between MQTT Broker and ESP32
*/
void reconnectMQTT(void) {
  while (!client.connected()) {
    Serial.println("Intentando conexión con el servidor" + mqtt_Server + "....");
    String clientID = generateID();

    //PEND. Integrate security
    //Check connection with aedes broker MQTT
    if (client.connect(clientID.c_str())) {
      Serial.println("Conectado al servidor MQTT local!");  //debug

      String topicTest = "kinal/uServidores/" + clientID + "statups";
      client.publish(topicTest.c_str(), "En linea y reportando");


    } else {
      Serial.print("Fallo la conexión!");
      Serial.println(client.state());
    }
  }
}

/*
Generate unic ID for each uSupervisorNode
*/
String generateID(void) {
  String mac_addr = WiFi.macAddress();
  mac_addr.replace(":", "");
  Serial.println("ID: " + mac_addr);  //debug

  String clientID = mac_addr;
  return clientID;
}