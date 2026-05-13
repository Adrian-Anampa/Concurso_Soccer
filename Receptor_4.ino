#include <esp_now.h>
#include <WiFi.h>

#define PWMA_Der 17
#define AIN1_Der 16
#define AIN2_Der 5
#define PWMB_Der 18
#define BIN2_Der 19
#define BIN1_Der 21

#define PWMA_Izq 25
#define AIN1_Izq 32
#define AIN2_Izq 33
#define PWMB_Izq 27
#define BIN2_Izq 14
#define BIN1_Izq 12

#define FREQ 1000
#define RESOLUTION 8

// =========================
// ESTRUCTURA ESP-NOW
// =========================
typedef struct struct_message {
  int fase;
  float intensidad;
  int boton;           // <<--- ESTADO DEL BOTÓN (0 ó 1)
  char descripcion[32];
} struct_message;

struct_message datosRecepcion;

int fase = 0;
float intensidad = 0.0;
int boton = HIGH;      // almacena el estado del botón

// MAC address del transmisor
uint8_t broadcastAddress[] = {0x94, 0xB5, 0x55, 0x36, 0xE8, 0x08};

// =========================
// CALLBACK DE RECEPCIÓN
// =========================
void OnDataRecv(const esp_now_recv_info_t *recv_info, const uint8_t *data, int len) {
  memcpy(&datosRecepcion, data, sizeof(datosRecepcion));

  fase = datosRecepcion.fase;
  intensidad = datosRecepcion.intensidad * 0.6;
  boton = datosRecepcion.boton;

  Serial.print("📥 Señal recibida | Botón: ");
  Serial.println(boton == HIGH ? "PRESIONADO" : "SUELTO");
}

// =========================
// CONTROL DE MOTORES
// =========================
void moverMotores(int velA_Der, int velB_Der, int velA_Izq, int velB_Izq) {

  // ==== Motor A Derecho ====
  if (velA_Der < 0) {
    digitalWrite(AIN1_Der, LOW);
    digitalWrite(AIN2_Der, HIGH);
    ledcWrite(PWMA_Der, abs(velA_Der));
  } else if (velA_Der > 0) {
    digitalWrite(AIN1_Der, HIGH);
    digitalWrite(AIN2_Der, LOW);
    ledcWrite(PWMA_Der, velA_Der);
  } else {
    digitalWrite(AIN1_Der, LOW);
    digitalWrite(AIN2_Der, LOW);
    ledcWrite(PWMA_Der, 0);
  }

  // ==== Motor B Derecho ====
  if (velB_Der < 0) {
    digitalWrite(BIN1_Der, HIGH);
    digitalWrite(BIN2_Der, LOW);
    ledcWrite(PWMB_Der, abs(velB_Der));
  } else if (velB_Der > 0) {
    digitalWrite(BIN1_Der, LOW);
    digitalWrite(BIN2_Der, HIGH);
    ledcWrite(PWMB_Der, velB_Der);
  } else {
    digitalWrite(BIN1_Der, LOW);
    digitalWrite(BIN2_Der, LOW);
    ledcWrite(PWMB_Der, 0);
  }

  // ==== Motor A Izquierdo ====
  if (velA_Izq < 0) {
    digitalWrite(AIN1_Izq, HIGH);
    digitalWrite(AIN2_Izq, LOW);
    ledcWrite(PWMA_Izq, abs(velA_Izq));
  } else if (velA_Izq > 0) {
    digitalWrite(AIN1_Izq, LOW);
    digitalWrite(AIN2_Izq, HIGH);
    ledcWrite(PWMA_Izq, velA_Izq);
  } else {
    digitalWrite(AIN1_Izq, LOW);
    digitalWrite(AIN2_Izq, LOW);
    ledcWrite(PWMA_Izq, 0);
  }

  // ==== Motor B Izquierdo ====
  if (velB_Izq < 0) {
    digitalWrite(BIN1_Izq, HIGH);
    digitalWrite(BIN2_Izq, LOW);
    ledcWrite(PWMB_Izq, abs(velB_Izq));
  } else if (velB_Izq > 0) {
    digitalWrite(BIN1_Izq, LOW);
    digitalWrite(BIN2_Izq, HIGH);
    ledcWrite(PWMB_Izq, velB_Izq);
  } else {
    digitalWrite(BIN1_Izq, LOW);
    digitalWrite(BIN2_Izq, LOW);
    ledcWrite(PWMB_Izq, 0);
  }
}

// =========================
// SETUP
// =========================
void setup() {
  Serial.begin(115200);

  WiFi.mode(WIFI_STA);
  Serial.print("📡 MAC Receptor: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("❌ Error inicializando ESP-NOW");
    return;
  }

  esp_now_register_recv_cb(OnDataRecv);

  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, broadcastAddress, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  esp_now_add_peer(&peerInfo);

  // Configurar PWM
  ledcAttach(PWMA_Der, FREQ, RESOLUTION);
  ledcAttach(PWMB_Der, FREQ, RESOLUTION);
  ledcAttach(PWMA_Izq, FREQ, RESOLUTION);
  ledcAttach(PWMB_Izq, FREQ, RESOLUTION);

  // Pines de dirección motores
  pinMode(AIN1_Der, OUTPUT);
  pinMode(AIN2_Der, OUTPUT);
  pinMode(BIN1_Der, OUTPUT);
  pinMode(BIN2_Der, OUTPUT);

  pinMode(AIN1_Izq, OUTPUT);
  pinMode(AIN2_Izq, OUTPUT);
  pinMode(BIN1_Izq, OUTPUT);
  pinMode(BIN2_Izq, OUTPUT);

  moverMotores(0, 0, 0, 0);
  Serial.println("🤖 Robot Soccer listo.");
}

// =========================
// LOOP PRINCIPAL
// =========================
void loop() {

  // 🛑 BOTÓN DE EMERGENCIA
  if (boton == HIGH) {
    moverMotores(0, 0, 0, 0);
    Serial.println("🛑 BOTÓN PRESIONADO → STOP TOTAL");
    return;
  }

  // MOVIMIENTOS SEGÚN LA FASE
  switch (fase) {
    case 0:
      moverMotores(0, 0, 0, 0);
      break;

    case 1:
      moverMotores(int(63*intensidad), int(255*intensidad),
                   int(63*intensidad), int(255*intensidad));
      break;

    case 2:
      moverMotores(int(127*intensidad), int(255*intensidad),
                   int(127*intensidad), int(255*intensidad));
      break;

    case 3:
      moverMotores(int(255*intensidad), int(255*intensidad),
                   int(255*intensidad), int(255*intensidad));
      break;

    case 4:
      moverMotores(int(255*intensidad), int(127*intensidad),
                   int(255*intensidad), int(127*intensidad));
      break;

    case 5:
      moverMotores(int(255*intensidad), int(63*intensidad),
                   int(255*intensidad), int(63*intensidad));
      break;

    case 6:
      moverMotores(int(-255*intensidad), int(-127*intensidad),
                   int(-255*intensidad), int(-127*intensidad));
      break;

    case 7:
      moverMotores(int(-255*intensidad), int(-255*intensidad),
                   int(-255*intensidad), int(-255*intensidad));
      break;

    case 8:
      moverMotores(int(-127*intensidad), int(-255*intensidad),
                   int(-127*intensidad), int(-255*intensidad));
      break;
  }
}
