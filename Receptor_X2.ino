#include <esp_now.h>
#include <WiFi.h>

#define PWMA 27
#define AIN1 12
#define AIN2 13
#define PWMB 26
#define BIN2 25
#define BIN1 14

//#define BUTTON 23
#define FREQ 1000
#define RESOLUTION 8

int count = 0;
//bool lastButtonState = HIGH;

unsigned long ledtime = 0;

// Estructura para comunicación ESP-NOW
typedef struct struct_message {
  int fase;
  float intensidad;       // 0.0 a 1.0
  char descripcion[32];
} struct_message;

struct_message datosRecepcion;
int fase = 0;
float intensidad = 0.0;

// MAC address del transmisor (debes cambiar esto)
uint8_t broadcastAddress[] = {0xA0, 0xB7, 0x65, 0x56, 0x01, 0x50};  // X1
//uint8_t broadcastAddress[] = {0xEC, 0x64, 0xC9, 0x96, 0x83, 0xE0}; // 3
//uint8_t broadcastAddress[] = {0x94, 0xB5, 0x55, 0x36, 0xE8, 0x08};  // 5

// CALLBACK para recepción de datos
void OnDataRecv(const esp_now_recv_info_t *recv_info, const uint8_t *data, int len) {
  memcpy(&datosRecepcion, data, sizeof(datosRecepcion));
  
  // Almacenar la fase en la variable
  fase = datosRecepcion.fase;
  intensidad = datosRecepcion.intensidad;
  
  Serial.print("📥 Señal recibida: ");
  Serial.print(datosRecepcion.descripcion);
  Serial.print(" | Fase almacenada: ");
  Serial.println(fase);
}

// Control motores
void moverMotores(int velA, int velB) {
  // Motor A
  if (velA < 0) {
    digitalWrite(AIN1, HIGH);
    digitalWrite(AIN2, LOW);
    ledcWrite(PWMA, abs(velA));
  } else if (velA > 0) {
    digitalWrite(AIN1, LOW);
    digitalWrite(AIN2, HIGH);
    ledcWrite(PWMA, velA);
  } else {
    digitalWrite(AIN1, LOW);
    digitalWrite(AIN2, LOW);
    ledcWrite(PWMA, 0);
  }

  // Motor B
  if (velB < 0) {
    digitalWrite(BIN1, HIGH);
    digitalWrite(BIN2, LOW);
    ledcWrite(PWMB, abs(velB));
  } else if (velB > 0) {
    digitalWrite(BIN1, LOW);
    digitalWrite(BIN2, HIGH);
    ledcWrite(PWMB, velB);
  } else {
    digitalWrite(BIN1, LOW);
    digitalWrite(BIN2, LOW);
    ledcWrite(PWMB, 0);
  }
}

// =======================
// Setup
// =======================
void setup() {
  Serial.begin(115200);
  // Inicializar WiFi
  WiFi.mode(WIFI_STA);
  delay(1000);
  Serial.print("📡 MAC Receptor: ");
  Serial.println(WiFi.macAddress());
  
  // Inicializar ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("❌ Error inicializando ESP-NOW");
    return;
  }

  // Registrar callback de recepción
  esp_now_register_recv_cb(OnDataRecv);
  
  // Configurar peer para poder enviar confirmaciones si es necesario
  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, broadcastAddress, 6);
  peerInfo.channel = 0;  
  peerInfo.encrypt = false;
  
  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("❌ Error emparejando dispositivo");
  }
  
  Serial.println("✅ ESP32 #2 - Receptor listo");
  Serial.println("La variable 'fase' se actualizará con los valores:");
  Serial.println("0 = Centro");
  Serial.println("1 = Izquierda");
  Serial.println("2 = Arriba-Izquierda");
  Serial.println("3 = Arriba");
  Serial.println("4 = Arriba-Derecha");
  Serial.println("5 = Derecha");
  Serial.println("6 = Abajo-Derecha");
  Serial.println("7 = Abajo");
  Serial.println("8 = Abajo-Izquierda");

  ledcAttach(PWMA, FREQ, RESOLUTION);
  ledcAttach(PWMB, FREQ, RESOLUTION);

  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);
  pinMode(BIN1, OUTPUT);
  pinMode(BIN2, OUTPUT);
  //pinMode(BUTTON, INPUT_PULLUP);
  //pinMode(LED_INDICADOR, OUTPUT);

  Serial.println("Robot Soccer listo.");

  moverMotores(0, 0);
  
  ledtime = millis();
}

// =======================
// Loop principal
// =======================
void loop() {

  switch (fase) {
    case 0:
      Serial.println("fase 0");
      moverMotores(0, 0);
      break;
    case 1:
      Serial.println("fase 1");
      moverMotores(int(255*intensidad), int(63*intensidad));
      break;
    case 2: 
      Serial.println("fase 2");
      moverMotores(int(255*intensidad), int(127*intensidad));
      break;
    case 3: 
      Serial.println("fase 3");
      moverMotores(int(255*intensidad), int(255*intensidad));
      break;
    case 4:
      Serial.println("fase 4");
      moverMotores(int(127*intensidad), int(255*intensidad));
      break;
    case 5:
      Serial.println("fase 5");
      moverMotores(int(63*intensidad), int(255*intensidad));
      break;
    case 6: 
      Serial.println("fase 6");
      moverMotores(int(-127*intensidad), int(-255*intensidad));
      break;
    case 7: 
      Serial.println("fase 7");
      moverMotores(int(-255*intensidad), int(-255*intensidad));
      break;
    case 8:
      Serial.println("fase 8");
      moverMotores(int(-255*intensidad), int(-127*intensidad));
      break;
  }
}