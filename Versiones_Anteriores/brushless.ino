const int PWMpin = 25;
const int directionpin = 27;
const int brakepin = 32;

int freqMin = 16000;
int freqMax = 26000;
int paso = 1000;
int duracion = 3000;
bool directionstate = LOW;

void setup() {
  pinMode(directionpin, OUTPUT);
  digitalWrite(directionpin, directionstate);
  pinMode(brakepin, OUTPUT);
  ledcAttach(PWMpin, freqMin, 10);
  ledcWrite(PWMpin, 512);
}

void loop() {
  for (int f = freqMax; f >= freqMin; f -= paso) {
    digitalWrite(brakepin, HIGH);
    ledcWriteTone(PWMpin, f);
    delay(duracion);
    digitalWrite(brakepin, LOW);
    delay(10);
  }
  for (int f = freqMin; f <= freqMax; f += paso) {
    digitalWrite(brakepin, HIGH);
    ledcWriteTone(PWMpin, f);
    delay(duracion);
    digitalWrite(brakepin, LOW);
    delay(10);
  }
  directionstate = !directionstate;
  digitalWrite(directionpin, directionstate);
}