#include <ESP32Servo.h>

// Definimos solo el servo 3 (el central)
Servo servoCentral;

// Pines del servo central
const int pinCtrlCentral = 26; // Cable BLANCO
const int pinFbCentral   = 25; // Cable AMARILLO

void setup() {
  Serial.begin(9600);

  // Configuración para Parallax Feedback 360°
  servoCentral.setPeriodHertz(50);
  servoCentral.attach(pinCtrlCentral, 1280, 1720);
  pinMode(pinFbCentral, INPUT);

  // Empezamos detenido (1500 us = punto muerto)
  servoCentral.writeMicroseconds(1500);
  Serial.println("Iniciando prueba del servo central (pines 26 y 25)...");
  delay(1000);
}

void loop() {
  // 1. Girar hacia un lado suavemente
  Serial.println("Central: girando a un lado...");
  servoCentral.writeMicroseconds(1420);
  delay(1500);

  // 2. Detenerse y leer su posición (feedback)
  servoCentral.writeMicroseconds(1500);
  unsigned long fbCentral = pulseIn(pinFbCentral, HIGH, 2000);
  
  Serial.print("Central detenido - Feedback (us): ");
  Serial.println(fbCentral);
  delay(1500);

  // 3. Girar hacia el otro lado suavemente
  Serial.println("Central: girando al otro lado...");
  servoCentral.writeMicroseconds(1580);
  delay(1500);

  // 4. Detenerse
  servoCentral.writeMicroseconds(1500);
  delay(1500);
}