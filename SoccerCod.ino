//pines
int ain1 = 2;
int ain2 = 4;
int stby = 5;
int bin1 = 7;
int bin2 = 6;
int pwmA = 3;
int pwmB = 9;
int receivedChar = 0;
#include <SoftwareSerial.h>
SoftwareSerial WIRED(10, 11);  //RX y TX

void setup() {
  Serial.begin(9600);
  WIRED.begin(38400);
  pinMode(ain1, OUTPUT);
  pinMode(ain2, OUTPUT);
  pinMode(bin1, OUTPUT);
  pinMode(bin2, OUTPUT);
  pinMode(stby, OUTPUT);
  pinMode(pwmA, OUTPUT);
  pinMode(pwmB, OUTPUT);
  //activar stby
  digitalWrite(stby, HIGH);
}

void loop() {
  if (WIRED.available() != 0) {
    receivedChar = WIRED.read();
    
    if (receivedChar == 'A') {//adelante
      motores(255,255);
      //delayMicroseconds(600);
      receivedChar = WIRED.read();
    }
    if (receivedChar == 'B'){//atras
      motores(-255,-255);
      //delayMicroseconds(600);
      receivedChar = WIRED.read();
    }
    if (receivedChar == 'C'){//derecha
      motores(-255,255);
      delayMicroseconds(3600);//lo necesario para girar 180 (creo que no se puede)
      receivedChar = WIRED.read();
    }
    if (receivedChar == 'D'){//izquierda
      motores(255,-255);
      delayMicroseconds(3600);//lo necesario para girar 180
      receivedChar = WIRED.read();
    }

    
    while (receivedChar == 'a') {//adelante
      motores(255,255);
      delayMicroseconds(1600);
      receivedChar = WIRED.read();
      //motores(255,255);
      //delayMicroseconds(50);
    }
    while (receivedChar == 'b'){//atras
      motores(-255,-255);
      delayMicroseconds(1600);
      receivedChar = WIRED.read();
    }
    while (receivedChar == 'c'){//izquierda
      motores(-255,255);
      delayMicroseconds(800);
      receivedChar = WIRED.read();
    }
    while (receivedChar == 'd'){//derecha
      motores(255,-255);
      delayMicroseconds(800);
      receivedChar = WIRED.read();
    }
    motores(0,0);
  }
}

void motores(int vel1, int vel2){
  if(vel1 >= 0){
    analogWrite(pwmA, vel1);
    digitalWrite(ain1, 1);
    digitalWrite(ain2, 0);
  }
  else if(vel1 < 0){
    analogWrite(pwmA, abs(vel1));
    digitalWrite(ain1, 0);
    digitalWrite(ain2, 1);
  }

  //motor 2 gaa
  if(vel2 >= 0){
    analogWrite(pwmB, vel2);
    digitalWrite(bin1, 1);
    digitalWrite(bin2, 0);
  }
  else if(vel2 < 0){
    analogWrite(pwmB, abs(vel2));
    digitalWrite(bin1, 0);
    digitalWrite(bin2, 1);
  }
}
