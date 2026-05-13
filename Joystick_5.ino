#include <esp_now.h>
#include <WiFi.h>

// =====================
//  ESTRUCTURA ESP-NOW
// =====================
typedef struct struct_message {
  int fase;               
  float intensidad;       
  char descripcion[32];
  bool boton;             // <<< NUEVO CAMPO
} struct_message;

struct_message datosEnvio;
struct_message datosRecepcion;

// =====================
//   MAC DEL RECEPTOR
// =====================
//uint8_t broadcastAddress[] = {0x94, 0xB5, 0x55, 0x35, 0x7A, 0xA0}; // 2 
//uint8_t broadcastAddress[] = {0x3C, 0xE9, 0x0E, 0x94, 0x4E, 0xA4}; // X2
uint8_t broadcastAddress[] = {0x94, 0xB5, 0x55, 0x17, 0xF9, 0x80}; // 4

// =====================
//     PINES JOYSTICK
// =====================
const int JOY_VRx = 34;
const int JOY_VRy = 35;
const int JOY_SW  = 22;

// =====================
//     VARIABLES
// =====================
int xValue = 0, yValue = 0;
bool buttonState = HIGH;

unsigned long lastSendTime = 0;
const long sendInterval = 150;  // ms

// =====================
//  CONFIG JOYSTICK
// =====================
const int centro = 2048;
const int deadX = 200;
const int deadY = 200;

// =====================
//  CALLBACKS ESP-NOW
// =====================
void OnDataSent(const esp_now_send_info_t *send_info, esp_now_send_status_t status) {
  // Serial.println(status == ESP_NOW_SEND_SUCCESS ? "OK" : "Fail");
}

void OnDataRecv(const esp_now_recv_info_t *recv_info, const uint8_t *data, int len) {
  memcpy(&datosRecepcion, data, sizeof(datosRecepcion));

  Serial.print("📥 Confirmación: ");
  Serial.print(datosRecepcion.descripcion);
  Serial.print(" | Botón: ");
  Serial.println(datosRecepcion.boton ? "PRESIONADO" : "SUELTO");
}

// =====================
//       SETUP
// =====================
void setup() {
  Serial.begin(115200);
  pinMode(JOY_SW, INPUT_PULLUP);

  WiFi.mode(WIFI_STA);
  delay(1000);

  Serial.print("📡 MAC Transmisor: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("❌ Error inicializando ESP-NOW");
    return;
  }

  esp_now_register_send_cb(OnDataSent);
  esp_now_register_recv_cb(OnDataRecv);

  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, broadcastAddress, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("❌ Error emparejando dispositivo");
    return;
  }

  Serial.println("🎮 SISTEMA DE JOYSTICK INICIADO");
}

// =====================
//       LOOP
// =====================
void loop() {
  xValue = analogRead(JOY_VRx);
  yValue = analogRead(JOY_VRy);
  buttonState = digitalRead(JOY_SW);  // <<< LEEMOS EL BOTÓN

  detectarYEnviarMovimiento();
  delay(50);
}

// ================================
// DETECCIÓN DIRECCIÓN + INTENSIDAD
// ================================
void detectarYEnviarMovimiento() {

  unsigned long currentTime = millis();
  if (currentTime - lastSendTime < sendInterval) return;

  int dx = xValue - centro;
  int dy = yValue - centro;

  bool up    = (dx < deadX);
  bool down  = (dx > -deadX);
  bool right = (dy > deadY);
  bool left  = (dy < -deadY);

  int fase = 0;
  String dir = "CENTRO";

  if (up && left)           { fase = 2; dir = "ARRIBA-IZQUIERDA"; }
  else if (up && right)     { fase = 4; dir = "ARRIBA-DERECHA"; }
  else if (down && right)   { fase = 6; dir = "ABAJO-DERECHA"; }
  else if (down && left)    { fase = 8; dir = "ABAJO-IZQUIERDA"; }
  else if (left)            { fase = 1; dir = "IZQUIERDA"; }
  else if (up)              { fase = 3; dir = "ARRIBA"; }
  else if (right)           { fase = 5; dir = "DERECHA"; }
  else if (down)            { fase = 7; dir = "ABAJO"; }

  float maxDist = 2048.0;
  float intensidad = max(abs(dx), abs(dy)) / maxDist;
  if (intensidad > 1.0) intensidad = 1.0;

  enviarFase(fase, dir.c_str(), intensidad, buttonState);
}

// ================================
//   FUNCIÓN DE ENVÍO ESP-NOW
// ================================
void enviarFase(int numeroFase, const char* texto, float intensidad, bool boton) {

  datosEnvio.fase = numeroFase;
  datosEnvio.intensidad = intensidad;
  datosEnvio.boton = boton;  // <<< SE AGREGA AL PAQUETE
  strcpy(datosEnvio.descripcion, texto);

  Serial.print("🎮 Movimiento: ");
  Serial.print(texto);
  Serial.print(" | Intensidad: ");
  Serial.print(intensidad, 2);
  Serial.print(" | Botón: ");
  Serial.println(boton == LOW ? "PRESIONADO" : "SUELTO");

  esp_err_t result = esp_now_send(broadcastAddress, (uint8_t*)&datosEnvio, sizeof(datosEnvio));

  if (result == ESP_OK) {
    lastSendTime = millis();
  } else {
    Serial.println("❌ Error al enviar comando");
  }
}
