#include <esp_now.h>
#include <WiFi.h>

// MAC del receptor
uint8_t broadcastAddress[] = {0x94, 0xB5, 0x55, 0x17, 0xF9, 0x80};

typedef struct struct_message {
  int fase;
  float intensidad;
  char descripcion[32];
} struct_message;

struct_message datosEnviar;

void OnDataSent(const wifi_tx_info_t *info, esp_now_send_status_t status) {

  Serial.print("Estado envio: ");

  if (status == ESP_NOW_SEND_SUCCESS) {
    Serial.println("OK");
  } else {
    Serial.println("ERROR");
  }
}

void setup() {

  Serial.begin(115200);

  WiFi.mode(WIFI_STA);

  Serial.print("MAC transmisor: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("Error ESP-NOW");
    return;
  }

  esp_now_register_send_cb(OnDataSent);

  esp_now_peer_info_t peerInfo = {};

  memcpy(peerInfo.peer_addr, broadcastAddress, 6);

  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Error agregando peer");
    return;
  }

  Serial.println("Listo.");
  Serial.println("Enviar:");
  Serial.println("w -> adelante");
  Serial.println("s -> atras");
}

void loop() {

  if (Serial.available()) {

    char c = Serial.read();

    // STOP por defecto
    datosEnviar.fase = 0;
    datosEnviar.intensidad = 1.0;
    strcpy(datosEnviar.descripcion, "STOP");

    // W
    if (c == 'w') {

      datosEnviar.fase = 1;
      strcpy(datosEnviar.descripcion, "ADELANTE");
    }

    // S
    else if (c == 's') {

      datosEnviar.fase = 2;
      strcpy(datosEnviar.descripcion, "ATRAS");
    }

    esp_err_t result = esp_now_send(
      broadcastAddress,
      (uint8_t *) &datosEnviar,
      sizeof(datosEnviar)
    );

    if (result == ESP_OK) {

      Serial.print("Enviado: ");
      Serial.println(datosEnviar.descripcion);

    } else {

      Serial.println("Error enviando");
    }
  }
}