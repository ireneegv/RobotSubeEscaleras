// =====================================================================
//  PASO DELANTE (parte pequena, con ultrasonidos)
//
//  Une media_vuelta_ultra (paso) + Estabilizacion_Atras (estabilizacion)
//  en una sola placa: la de la parte de delante.
//
//  Al llegar "AVANZAR" por MQTT (topic mecatronica/grupoA):
//    (la de atras lo repite en BUCLE hasta APAGAR; antes de cada paso publica
//     "MIRA" en mecatronica/grupoA/sync y esta vuelve a mandar distancias)
//    0) Manda distancias del ultrasonidos para que la de atras esquive
//       obstaculos (15-30 cm) girando el plato. NO se mueve hasta que la de
//       atras publica "PASO" en mecatronica/grupoA/sync (via libre).
//    Fase 1: esta placa DA EL PASO (media vuelta)
//    Pausa de 2 s
//    Fase 2: esta placa SE ESTABILIZA
//  La parte de DELANTE (ultrasonidos) da el paso primero y la de ATRAS
//  se estabiliza a la vez; luego se cambian los papeles.
//
//  Sincronizacion: las dos placas reciben el AVANZAR a la vez. Cada fase
//  tiene reservado el mismo hueco de tiempo en las dos (TIEMPO_FASE1_MS),
//  asi la fase 2 empieza a la vez en las dos aunque sus movimientos de la
//  fase 1 duren distinto. Fase 2 empieza en TIEMPO_FASE1_MS + PAUSA_MS.
//
//  Al conectarse a MQTT (solo la primera vez) publica "OK ultrasonidos"
//  en mecatronica/grupoA/OK.
//
//  Al llegar "SUBIR ESCALERAS" (las dos placas lo reciben):
//    1) Empieza a medir con el ultrasonidos (HC-SR04, como ultra.ino) y publica
//       la distancia 10 veces por segundo en mecatronica/grupoA/distancia
//       (cm con un decimal, "-1" si no hay eco), hasta que la de atras
//       publica "DIST_OK" en mecatronica/grupoA/sync (o pasan 10 s).
//    2) Cuando la de atras publica "PASO" en mecatronica/grupoA/sync, las dos
//       hacen el paso COMPLETO, igual que con AVANZAR.
//
//  "UN PASO" (topic mecatronica/grupoA): UN SOLO paso completo, sin mirar
//  obstaculos, sin plato y sin bucle (para subir un escalon):
//    delante da el paso + atras se estabiliza, pausa 2 s,
//    atras da el paso + delante se estabiliza.
//  Las dos placas lo reciben a la vez y arrancan juntas (funcion unPaso()).
//
//  Subida del escalon (al final de SUBIR ESCALERAS, cuando la de atras publica
//  "SUBE" en mecatronica/grupoA/sync, o directamente con "SUBIR_SOLO"):
//  solo la PRIMERA parte del un_paso: esta placa da su paso de escalon
//  (ANGULO_PASO_ESC grados, cambio en ANGULO_CAMBIO_ESC) mientras la de atras
//  se estabiliza.
//
//  Otras ordenes: APAGAR -> para todo en el acto.
// =====================================================================

#include <WiFi.h>
#include <ESP32Servo.h>
#include "Adafruit_MQTT.h"
#include "Adafruit_MQTT_Client.h"

#define WIFI_SSID "Coche11"
#define WIFI_PASS "zazuzazu"

#define MQTT_SERVER "broker.emqx.io"
#define MQTT_PORT   1883
#define TOPIC_CMD   "mecatronica/grupoA"
#define TOPIC_OK    "mecatronica/grupoA/OK"
#define TOPIC_DIST  "mecatronica/grupoA/distancia"
#define TOPIC_SYNC  "mecatronica/grupoA/sync"        // sincronizacion entre las dos placas
#define MQTT_ID     "robot-grupoA-delante"     // distinto en cada placa
#define MENSAJE_OK  "OK ultrasonidos"

WiFiClient client;
Adafruit_MQTT_Client mqtt(&client, MQTT_SERVER, MQTT_PORT, MQTT_ID, "", "");
Adafruit_MQTT_Subscribe receptor(&mqtt, TOPIC_CMD);
Adafruit_MQTT_Publish   publicaOK(&mqtt, TOPIC_OK);
Adafruit_MQTT_Publish   distPub(&mqtt, TOPIC_DIST);
Adafruit_MQTT_Subscribe syncSub(&mqtt, TOPIC_SYNC);

// ========== ULTRASONIDOS (de ultra.ino) ==========
const int PIN_TRIG = 5;
const int PIN_ECHO = 18;
const unsigned long PERIODO_DIST_MS = 100;    // cada cuanto mide y publica
unsigned long tMedida = 0;
const unsigned long TIMEOUT_DIST_MS = 30000;   // deja de mandar si la de atras no contesta
bool enviandoDist = false;
unsigned long tInicioDist = 0;

// Devuelve la distancia en cm, o -1 si no hay eco
float medirCm() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  unsigned long duracion = pulseIn(PIN_ECHO, HIGH, 30000);   // 30 ms = unos 5 m
  if (duracion == 0) return -1;
  return duracion * 0.0343f / 2.0f;
}

#define SERVO_IZQ 13
#define SERVO_DER 14
Servo servoIzq;
Servo servoDer;

const int NEUTRO_US = 1500;

// ========== SECUENCIA (IGUAL EN LAS DOS PLACAS) ==========
// Hueco reservado para la fase 1. Tiene que ser >= que el movimiento mas
// largo de la fase 1 de las dos placas (el paso de delante dura ~3.2 s).
const unsigned long TIEMPO_FASE1_MS = 3300;
const unsigned long PAUSA_MS        = 2000;   // sleep entre los dos pasos

// ========== AJUSTES DEL PASO (de media_vuelta_ultra) ==========
// Fase 1 (subida / hasta ANGULO_CAMBIO): de mucha fuerza a poca
const int   VEL_SUBIDA_INICIO_US = 440;
const int   VEL_SUBIDA_FIN_US    = 40;
const float CURVA_SUBIDA         = 2.0;
float       gpsRapida            = 45.0;  // CALIBRAR: grados/s reales en la subida
// Fase 2 (la bajada): frena cada vez mas fuerte en sentido contrario
const int   VEL_BAJADA_INICIO_US = -40;
const int   VEL_BAJADA_FIN_US    = -60;
const float CURVA_BAJADA         = 1.0;
float       gpsLenta             = 70.0;  // CALIBRAR: grados/s reales en la bajada
const float ANGULO_CAMBIO        = 90.0;
float       anguloPaso           = 180.0;

// ========== AJUSTES DE LA ESTABILIZACION (de Estabilizacion_Atras) ==========
const int VEL_ESTAB_US     = 250;      // microsegundos sobre el neutro
float     anguloEstab      = 180.0;
float     gpsEstab         = 77.0;     // CALIBRAR: grados/s reales con esa velocidad
// ========== AJUSTES DEL ESCALON (paso de un_paso_delante) ==========
// Se usan solo en la subida del escalon (SUBE y SUBIR_SOLO)
const float ANGULO_CAMBIO_ESC    = 85.0;
float       anguloPasoEsc        = 110.0;
// ==============================

// ---------- Movimiento actual ----------
enum Movimiento { NINGUNO, PASO, ESTAB };
Movimiento mov = NINGUNO;
int  faseMov = 0;                       // fases dentro del paso (1 subida, 2 bajada)
unsigned long tMov = 0, t1Ms = 0, t2Ms = 0, tEstabMs = 0;

// ---------- Secuencia del AVANZAR ----------
enum Secuencia { REPOSO, FASE1, PAUSA, FASE2 };
Secuencia sec = REPOSO;
unsigned long tSec = 0, tPausa = 0, tPing = 0;
bool okEnviado = false;

// Que hace esta placa en cada fase
const Movimiento MOV_FASE1 = PASO;
const Movimiento MOV_FASE2 = ESTAB;

void aplicarVelocidad(int v) {
  servoIzq.writeMicroseconds(NEUTRO_US - v);
  servoDer.writeMicroseconds(NEUTRO_US + v);   // espejo; si una pata va al reves, cambia el signo
}

int rampa(unsigned long t, unsigned long duracion, int inicio, int fin, float curva) {
  float x = (duracion > 0) ? (float)t / (float)duracion : 1.0;
  if (x > 1.0) x = 1.0;
  x = pow(x, curva);
  return inicio + (int)((fin - inicio) * x);
}

void enganchar() {
  if (!servoIzq.attached()) servoIzq.attach(SERVO_IZQ, 500, 2500);
  if (!servoDer.attached()) servoDer.attach(SERVO_DER, 500, 2500);
}

void iniciarPasoCon(float total, float cambio) {
  float a1 = min(total, cambio);
  float a2 = max(0.0f, total - cambio);
  t1Ms = (unsigned long)(a1 / gpsRapida * 1000.0);
  t2Ms = (unsigned long)(a2 / gpsLenta  * 1000.0);
  enganchar();
  aplicarVelocidad(VEL_SUBIDA_INICIO_US);
  mov = PASO; faseMov = 1; tMov = millis();
  Serial.println("PASO: subida");
}

void iniciarPaso() { iniciarPasoCon(anguloPaso, ANGULO_CAMBIO); }

// Subida del escalon, parte de DELANTE: solo el paso con ajustes de escalon
void subidaEscalon() {
  if (sec != REPOSO || mov != NINGUNO) { Serial.println("Ocupado, ignoro la subida"); return; }
  enviandoDist = false;
  Serial.println("SUBIDA ESCALON: paso de escalon");
  iniciarPasoCon(anguloPasoEsc, ANGULO_CAMBIO_ESC);
}

void iniciarEstab() {
  tEstabMs = (unsigned long)(anguloEstab / gpsEstab * 1000.0);
  enganchar();
  aplicarVelocidad(VEL_ESTAB_US);
  mov = ESTAB; tMov = millis();
  Serial.print("ESTABILIZANDO ");
  Serial.print(tEstabMs);
  Serial.println(" ms");
}

void iniciar(Movimiento m) {
  if (m == PASO) iniciarPaso();
  else if (m == ESTAB) iniciarEstab();
}

void pararMovimiento() {
  if (mov == NINGUNO) return;
  aplicarVelocidad(0);
  delay(30);
  servoIzq.detach();             // al acabar CUALQUIER accion (paso o estabilizacion)
  servoDer.detach();             // suelta los servos para que queden en horizontal
  mov = NINGUNO; faseMov = 0;
  Serial.println("PARADO");
}

// Avanza el movimiento en curso. Llamar en cada vuelta del loop.
void actualizarMovimiento() {
  unsigned long t = millis() - tMov;
  if (mov == ESTAB) {
    if (t >= tEstabMs) pararMovimiento();
  } else if (mov == PASO) {
    if (faseMov == 1) {
      if (t < t1Ms) {
        aplicarVelocidad(rampa(t, t1Ms, VEL_SUBIDA_INICIO_US, VEL_SUBIDA_FIN_US, CURVA_SUBIDA));
      } else if (t2Ms == 0) {
        pararMovimiento();
      } else {
        faseMov = 2; tMov = millis();
        aplicarVelocidad(VEL_BAJADA_INICIO_US);
        Serial.println("PASO: bajada (frenado progresivo)");
      }
    } else if (faseMov == 2) {
      if (t >= t2Ms) pararMovimiento();
      else aplicarVelocidad(rampa(t, t2Ms, VEL_BAJADA_INICIO_US, VEL_BAJADA_FIN_US, CURVA_BAJADA));
    }
  }
}

void avanzar() {
  if (sec != REPOSO) { Serial.println("Ya estoy avanzando, ignoro"); return; }
  sec = FASE1; tSec = millis();
  Serial.println("AVANZAR -> fase 1");
  iniciar(MOV_FASE1);
}

// UN PASO: un solo paso completo (las dos fases), sin distancias
void unPaso() {
  Serial.println("UN PASO: paso completo");
  avanzar();                                     // ya ignora si esta ocupada
}

void pararTodo() {
  enviandoDist = false;
  pararMovimiento();
  sec = REPOSO;
}

void actualizarSecuencia() {
  if (sec == FASE1) {
    // espera a que acabe su movimiento Y a que pase el hueco comun de la fase 1
    if (mov == NINGUNO && millis() - tSec >= TIEMPO_FASE1_MS) {
      if (millis() - tSec > TIEMPO_FASE1_MS + 50)
        Serial.println("AVISO: la fase 1 ha durado mas que TIEMPO_FASE1_MS, subelo");
      sec = PAUSA; tPausa = millis();
      Serial.println("PAUSA 2 s");
    }
  } else if (sec == PAUSA) {
    if (millis() - tPausa >= PAUSA_MS) {
      sec = FASE2;
      Serial.println("FASE 2");
      iniciar(MOV_FASE2);
    }
  } else if (sec == FASE2) {
    if (mov == NINGUNO) {
      sec = REPOSO;
      Serial.println("PASO COMPLETO");
    }
  }
}

void conectarMQTT() {
  while (!mqtt.connected()) {
    Serial.println("Conectando MQTT...");
    int8_t r = mqtt.connect();
    if (r == 0) {
      Serial.println("MQTT CONECTADO");
    } else {
      Serial.print("Error MQTT: ");
      Serial.println(mqtt.connectErrorString(r));
      mqtt.disconnect();
      delay(3000);
    }
  }
  if (!okEnviado) {                       // solo una vez, tras la primera conexion
    if (publicaOK.publish(MENSAJE_OK)) {
      okEnviado = true;
      Serial.println("OK enviado: " MENSAJE_OK);
    }
  }
}

void setup() {
  Serial.begin(115200);
  servoIzq.setPeriodHertz(50);
  servoDer.setPeriodHertz(50);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  mqtt.subscribe(&receptor);
  mqtt.subscribe(&syncSub);

  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nWiFi conectado");

  conectarMQTT();
  Serial.println("ROBOT PREPARADO (delante)");
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) { pararTodo(); delay(1000); return; }
  if (!mqtt.connected()) { pararTodo(); conectarMQTT(); }

  Adafruit_MQTT_Subscribe *sub;
  while ((sub = mqtt.readSubscription(10))) {
    if (sub == &syncSub) {
      String t = "";
      for (int i = 0; i < syncSub.datalen; i++) t += (char)syncSub.lastread[i];
      t.trim();
      if (t == "DIST_OK" && enviandoDist) {
        enviandoDist = false;
        Serial.println("SUBIR: la de atras ya tiene la distancia, dejo de mandar");
      } else if (t == "MIRA") {                // AVANZAR en bucle: siguiente paso
        if (!enviandoDist) {
          enviandoDist = true; tInicioDist = millis();
          Serial.println("MIRA: mando distancias para esquivar");
        }
      } else if (t == "SUBE") {                // final de SUBIR ESCALERAS
        subidaEscalon();
      } else if (t == "PASO") {                // en AVANZAR y en SUBIR ESCALERAS
        enviandoDist = false;
        Serial.println("PASO -> paso completo");
        avanzar();
      }
    } else if (sub == &receptor) {
      String mensaje = "";
      for (int i = 0; i < receptor.datalen; i++) mensaje += (char)receptor.lastread[i];
      mensaje.trim();
      Serial.print("MQTT RECIBIDO: ");
      Serial.println(mensaje);

      if (mensaje == "UN PASO" || mensaje == "UN_PASO") unPaso();
      else if (mensaje == "AVANZAR") {               // primero distancias; el paso va con "PASO"
        if (sec == REPOSO && mov == NINGUNO) {
          enviandoDist = true; tInicioDist = millis();
          Serial.println("AVANZAR: mando distancias para esquivar");
        } else Serial.println("Ocupado, ignoro AVANZAR");
      }
      else if (mensaje == "APAGAR") pararTodo();
      else if (mensaje == "SUBIR_SOLO") subidaEscalon();   // solo subida + estabilizacion
      else if (mensaje == "SUBIR ESCALERAS" || mensaje == "SUBIR_ESCALERAS") {   // con ":d" no hacen falta
        enviandoDist = true; tInicioDist = millis();
        Serial.println("SUBIR: mando distancias");
      }
    }
  }

  actualizarMovimiento();
  actualizarSecuencia();

  if (enviandoDist && millis() - tInicioDist > TIMEOUT_DIST_MS) {
    enviandoDist = false;
    Serial.println("SUBIR: la de atras no contesta, dejo de mandar distancias");
  }
  if (enviandoDist && millis() - tMedida >= PERIODO_DIST_MS) {
    tMedida = millis();
    char buf[12];
    snprintf(buf, sizeof(buf), "%.1f", medirCm());
    distPub.publish(buf);
  }

  if (millis() - tPing > 60000) {
    tPing = millis();
    if (!mqtt.ping()) mqtt.disconnect();
  }
}
