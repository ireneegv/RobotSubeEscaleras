#include <ESP32Servo.h>

Servo servo1; // Izquierda
Servo servo2; // Derecha

const int pinCtrl1 = 13; // Blanco Servo 1
const int pinCtrl2 = 14; // Blanco Servo 2

// NOTA: Si usas D12 para S1 y te da error al subir código, cámbialo a D33
const int pinFb1   = 12; // Amarillo Servo 1
const int pinFb2   = 27; // Amarillo Servo 2

// Variables de interrupción para leer el PWM de feedback sin bloquear
volatile unsigned long tRise1 = 0, tHigh1 = 0, tPeriod1 = 0;
volatile unsigned long tRise2 = 0, tHigh2 = 0, tPeriod2 = 0;

void IRAM_ATTR isrFb1() {
  unsigned long ahora = micros();
  if (digitalRead(pinFb1) == HIGH) {
    tPeriod1 = ahora - tRise1;
    tRise1 = ahora;
  } else {
    tHigh1 = ahora - tRise1;
  }
}

void IRAM_ATTR isrFb2() {
  unsigned long ahora = micros();
  if (digitalRead(pinFb2) == HIGH) {
    tPeriod2 = ahora - tRise2;
    tRise2 = ahora;
  } else {
    tHigh2 = ahora - tRise2;
  }
}

// Convierte la señal del cable amarillo a ángulo (0° a 360°)
float obtenerAngulo(int servoNum) {
  noInterrupts();
  unsigned long highT = (servoNum == 1) ? tHigh1 : tHigh2;
  unsigned long perT  = (servoNum == 1) ? tPeriod1 : tPeriod2;
  interrupts();

  if (perT == 0 || perT > 2500) return -1.0; // Sin señal válida aún

  float duty = (100.0 * highT) / perT;
  float angulo = ((duty - 2.9) * 360.0) / (97.1 - 2.9);
  return constrain(angulo, 0.0, 360.0);
}

// Mueve ambos motores sincronizados usando el feedback real
// dir1 = +1 (1580) y dir2 = -1 (1420) para avanzar según tu configuración
void moverConFeedback(int dir1, int dir2, int velocidadBase, int duracionMs) {
  float angAnt1 = obtenerAngulo(1);
  float angAnt2 = obtenerAngulo(2);
  float recorrido1 = 0.0;
  float recorrido2 = 0.0;

  unsigned long tInicio = millis();
  while (millis() - tInicio < duracionMs) {
    float angAct1 = obtenerAngulo(1);
    float angAct2 = obtenerAngulo(2);

    if (angAct1 >= 0 && angAnt1 >= 0) {
      float delta1 = angAct1 - angAnt1;
      if (delta1 < -180) delta1 += 360;
      if (delta1 > 180)  delta1 -= 360;
      recorrido1 += abs(delta1); // Sumamos grados reales avanzados
    }
    if (angAct1 >= 0) angAnt1 = angAct1;

    if (angAct2 >= 0 && angAnt2 >= 0) {
      float delta2 = angAct2 - angAnt2;
      if (delta2 < -180) delta2 += 360;
      if (delta2 > 180)  delta2 -= 360;
      recorrido2 += abs(delta2); // Sumamos grados reales avanzados
    }
    if (angAct2 >= 0) angAnt2 = angAct2;

    // Diferencia en grados entre ambos motores
    float error = recorrido1 - recorrido2;
    
    // Corrección proporcional suave (Kp = 1.5)
    int correccion = constrain((int)(error * 1.5), -40, 40);

    // Si S1 ha recorrido más grados que S2, reducimos S1 y aumentamos S2
    int vel1 = constrain(velocidadBase - correccion, 35, 180);
    int vel2 = constrain(velocidadBase + correccion, 35, 180);

    servo1.writeMicroseconds(1500 + (dir1 * vel1));
    servo2.writeMicroseconds(1500 + (dir2 * vel2));

    delay(15);
  }

  // Detener ambos
  servo1.writeMicroseconds(1500);
  servo2.writeMicroseconds(1500);

  Serial.print("Grados recorridos -> S1 (Izq): ");
  Serial.print(recorrido1, 1);
  Serial.print("° | S2 (Der): ");
  Serial.print(recorrido2, 1);
  Serial.println("°");
}

void setup() {
  Serial.begin(9600);

  servo1.setPeriodHertz(50);
  servo2.setPeriodHertz(50);

  servo1.attach(pinCtrl1, 1280, 1720);
  servo2.attach(pinCtrl2, 1280, 1720);

  pinMode(pinFb1, INPUT);
  pinMode(pinFb2, INPUT);

  attachInterrupt(digitalPinToInterrupt(pinFb1), isrFb1, CHANGE);
  attachInterrupt(digitalPinToInterrupt(pinFb2), isrFb2, CHANGE);

  servo1.writeMicroseconds(1500);
  servo2.writeMicroseconds(1500);

  Serial.println("Iniciando control por retroalimentacion (interrupciones)...");
  delay(1000);
}

void loop() {
  Serial.println("Avanzando sincronizados...");
  // dir1 = +1 (1580), dir2 = -1 (1420), velocidad base = 80, tiempo = 2000 ms
  moverConFeedback(1, -1, 80, 2000);
  delay(1500);

  Serial.println("Retrocediendo sincronizados...");
  // dir1 = -1 (1420), dir2 = +1 (1580)
  moverConFeedback(-1, 1, 80, 2000);
  delay(1500);
}