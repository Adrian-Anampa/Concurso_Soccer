#include <esp_now.h>
#include <WiFi.h>

// --------- Pines Motor Derecho ---------
const int PWMpin_Der       = 25;
const int directionpin_Der = 32;
const int brakepin_Der     = 33;

// --------- Pines Motor Izquierdo ---------
const int PWMpin_Izq       = 21;
const int directionpin_Izq = 19;
const int brakepin_Izq     = 18;

// --------- Rango de frecuencia ----------
int freqMin = 16000;
int freqMax = 26000;

// ===================================
//   ESP-NOW STRUCT
// ===================================
typedef struct struct_message {
  int fase;
  float intensidad;       // joystick en 0.0–1.0
  char descripcion[32];
} struct_message;

struct_message datosRecepcion;

int fase = 0;
float intensidad = 0.0;

// -------- Variables internas de motores -------
float intensidad_Der = 0.0;
float intensidad_Izq = 0.0;

bool direccion_Der = LOW; 
bool direccion_Izq = LOW;

// MAC address del transmisor
uint8_t broadcastAddress[] = {0x94, 0xB5, 0x55, 0x35, 0x7A, 0xA0}; 

// ===================================
//   CALLBACK RECEPCIÓN ESP-NOW
// ===================================
void OnDataRecv(const esp_now_recv_info_t *recv_info, const uint8_t *data, int len) {
  memcpy(&datosRecepcion, data, sizeof(datosRecepcion));

  fase = datosRecepcion.fase;
  intensidad = datosRecepcion.intensidad;

  /*Serial.print("📥 Señal recibida: ");
  Serial.print(datosRecepcion.descripcion);
  Serial.print(" | Fase: ");
  Serial.print(fase);
  Serial.print(" | Intensidad: ");
  Serial.println(intensidad, 2);
  */
}

// ===================================
//     CONTROL COMPLETO DE 2 MOTORES
// ===================================
void calcularMotoresPorFase() {

  switch (fase) {

    case 0:   // CENTRO
      intensidad_Izq = 0;
      intensidad_Der = 0;
      break;

    case 1:   // IZQUIERDA
      intensidad_Izq = 0.25 * intensidad;
      intensidad_Der = 1.00 * intensidad;
      break;

    case 2:   // ARRIBA-IZQUIERDA
      intensidad_Izq = 0.50 * intensidad;
      intensidad_Der = 1.00 * intensidad;
      break;

    case 3:   // ARRIBA
      intensidad_Izq = 1.00 * intensidad;
      intensidad_Der = 1.00 * intensidad;
      break;

    case 4:   // ARRIBA-DERECHA
      intensidad_Izq = 1.00 * intensidad;
      intensidad_Der = 0.50 * intensidad;
      break;

    case 5:   // DERECHA
      intensidad_Izq = 1.00 * intensidad;
      intensidad_Der = 0.25 * intensidad;
      break;

    case 6:   // ABAJO-DERECHA (atrás)
      intensidad_Izq = -1.00 * intensidad;
      intensidad_Der = -0.50 * intensidad;
      break;

    case 7:   // ABAJO (atrás)
      intensidad_Izq = -1.00 * intensidad;
      intensidad_Der = -1.00 * intensidad;
      break;

    case 8:   // ABAJO-IZQUIERDA (atrás)
      intensidad_Izq = -0.50 * intensidad;
      intensidad_Der = -1.00 * intensidad;
      break;
  }

  // Direcciones según signo
  direccion_Izq = (intensidad_Izq >= 0);
  direccion_Der = (intensidad_Der >= 0);

  // Valor absoluto para la frecuencia
  intensidad_Izq = abs(intensidad_Izq);
  intensidad_Der = abs(intensidad_Der);
}

void moverMotores() {

  // ------- Convertir intensidad en frecuencia -------
  int freqDer = freqMin + intensidad_Der * (freqMax - freqMin);
  int freqIzq = freqMin + intensidad_Izq * (freqMax - freqMin);
 
  // ================= MOTOR IZQUIERDO ================
  digitalWrite(directionpin_Izq, direccion_Izq);
  digitalWrite(brakepin_Izq, HIGH);
  ledcWriteTone(PWMpin_Izq, freqIzq);
  delay(5);
  digitalWrite(brakepin_Izq, LOW);
  delay(10);

  // ================= MOTOR DERECHO =================
  digitalWrite(directionpin_Der, direccion_Der);
  digitalWrite(brakepin_Der, HIGH);
  ledcWriteTone(PWMpin_Der, freqDer);
  delay(5);
  digitalWrite(brakepin_Der, LOW);
  delay(10);

  /*Serial.print("⚙️ Der=");
  Serial.print(freqDer);
  Serial.print(" Hz  | Izq=");
  Serial.print(freqIzq);
  Serial.println(" Hz");
  */
}

// ===================================
//               SETUP
// ===================================
void setup() {
  //Serial.begin(115200);

  pinMode(directionpin_Der, OUTPUT);
  pinMode(brakepin_Der, OUTPUT);

  pinMode(directionpin_Izq, OUTPUT);
  pinMode(brakepin_Izq, OUTPUT);

  ledcAttach(PWMpin_Der, freqMin, 10);
  ledcAttach(PWMpin_Izq, freqMin, 10);

  ledcWrite(PWMpin_Der, 512);
  ledcWrite(PWMpin_Izq, 512);

  WiFi.mode(WIFI_STA);
  delay(500);

  /*if (esp_now_init() != ESP_OK) {
    Serial.println("❌ Error ESP-NOW");
    return;
  }
  */
  esp_now_register_recv_cb(OnDataRecv);

  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, broadcastAddress, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;
  esp_now_add_peer(&peerInfo);

  //Serial.println("✅ Sistema listo con motores");
}

// ===================================
//               LOOP
// ===================================
void loop() {
  calcularMotoresPorFase();
  moverMotores();
}
