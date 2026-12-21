// =====================================================================
//  PASO ATRAS (parte grande, con giro)
//
//  Une robot_media_vuelta (paso) + Estabilizacion_Atras (estabilizacion)
//  en una sola placa: la de la parte de atras.
//
//  Al llegar "AVANZAR" por MQTT (topic mecatronica/grupoA) entra en BUCLE
//  hasta que llegue APAGAR: mirar/esquivar -> paso completo -> pausa 2 s ->
//  mirar/esquivar -> paso completo -> ... Al empezar cada "mirar" publica
//  "MIRA" en mecatronica/grupoA/sync para que la de delante mande distancias.
//  Cada vuelta del bucle:
//    0) Esquivar (como giro.ino): la de delante manda distancias. Si hay un
//       obstaculo entre 15 y 30 cm, esta gira el plato hasta dejar de verlo
//       (y el siguiente giro sera al lado contrario). Cuando no ve nada
//       (5 lecturas seguidas libres) publica "PASO" en mecatronica/grupoA/sync
//       y las dos placas hacen el paso:
//    Fase 1: esta placa SE ESTABILIZA
//    Pausa de 2 s
//    Fase 2: esta placa DA EL PASO (media vuelta)
//  La parte de DELANTE (ultrasonidos) da el paso primero y la de ATRAS
//  se estabiliza a la vez; luego se cambian los papeles.
//
//  Sincronizacion: las dos placas reciben el AVANZAR a la vez. Cada fase
//  tiene reservado el mismo hueco de tiempo en las dos (TIEMPO_FASE1_MS),
//  asi la fase 2 empieza a la vez en las dos aunque sus movimientos de la
//  fase 1 duren distinto. Fase 2 empieza en TIEMPO_FASE1_MS + PAUSA_MS.
//
//  Al conectarse a MQTT (solo la primera vez) publica "OK giro"
//  en mecatronica/grupoA/OK.
//
//  Al llegar "SUBIR ESCALERAS" (las dos placas lo reciben):
//    1) La de delante empieza a mandar distancias; esta las recoge
//       (mediana de 5 lecturas del topic mecatronica/grupoA/distancia).
//       Cuando las tiene publica "DIST_OK" en mecatronica/grupoA/sync: la de
//       delante deja de mandar y esta ya no hace caso a las distancias.
//    2) Gira el plato (Parallax Feedback 360) el angulo
//       arcsen((50 - d) / 36) + 90   (como en aproximacion.ino).
//    Pausa de 2 s
//    3) Publica "PASO" en mecatronica/grupoA/sync. Las DOS placas arrancan al
//       recibirlo (esta tambien espera a su propio mensaje, asi empiezan a la
//       vez) el paso COMPLETO, igual que con AVANZAR:
//         delante da el paso + atras se estabiliza, pausa 2 s,
//         atras da el paso + delante se estabiliza.
//    Pausa de 2 s
//    4) Vuelve el plato al angulo que tenia antes de girar.
//    Pausa de 2 s
//    5) Segundo paso COMPLETO (otra vez "PASO") para llegar a la escalera.
//    Pausa de 2 s
//    6) SUBIDA DEL ESCALON: publica "SUBE" en mecatronica/grupoA/sync y las
//       dos arrancan al recibirlo. Es solo la PRIMERA parte del un_paso:
//       delante da su paso de escalon y esta (atras) se estabiliza, con los
//       ajustes de escalon (ver AJUSTES DEL ESCALON).
//
//  "SUBIR_SOLO" (las dos placas lo reciben): se salta todo lo anterior y
//  hace solo el punto 6 (subida + estabilizacion).
//  "SUBIR ESCALERAS:37.5" hace lo mismo con d = 37.5 cm (para probar sin sensor).
//  Lo que va pasando se publica en mecatronica/grupoA/estado.
//
//  "UN PASO" (topic mecatronica/grupoA): UN SOLO paso completo, sin mirar
//  obstaculos, sin plato y sin bucle (para subir un escalon):
//    delante da el paso + atras se estabiliza, pausa 2 s,
//    atras da el paso + delante se estabiliza.
//  Las dos placas lo reciben a la vez y arrancan juntas (funcion unPaso()).
//
//  Otras ordenes: APAGAR -> para todo en el acto (brazos y plato).
// =====================================================================

#include <WiFi.h>
#include <ESP32Servo.h>
#include <math.h>
#include "Adafruit_MQTT.h"
#include "Adafruit_MQTT_Client.h"

// ---------- Tipos (aqui arriba para que el IDE de Arduino los conozca
//            antes de las funciones; si no da "'Movimiento' was not declared") ----------
enum Movimiento { NINGUNO, PASO, ESTAB };
enum Secuencia { REPOSO, FASE1, PAUSA, FASE2 };
enum Subida { SUB_REPOSO, SUB_MIDIENDO, SUB_GIRANDO, SUB_PAUSA1, SUB_ESPERA_PASO, SUB_PASO, SUB_PAUSA2, SUB_VOLVIENDO,
               SUB_PAUSA3, SUB_PAUSA4, SUB_ESPERA_SUBE, SUB_SUBE };
enum Esquivar { ESQ_REPOSO, ESQ_MIRANDO, ESQ_ESPERA_PASO };

#define WIFI_SSID "Coche11"
#define WIFI_PASS "zazuzazu"

#define MQTT_SERVER "broker.emqx.io"
#define MQTT_PORT   1883
#define TOPIC_CMD   "mecatronica/grupoA"
#define TOPIC_OK    "mecatronica/grupoA/OK"
#define TOPIC_DIST  "mecatronica/grupoA/distancia"   // lo publica paso_delante, en cm ("-1" = sin eco)
#define TOPIC_ESTADO "mecatronica/grupoA/estado"     // aqui se publica lo que hace SUBIR ESCALERAS
#define TOPIC_SYNC  "mecatronica/grupoA/sync"        // sincronizacion entre las dos placas
#define MQTT_ID     "robot-grupoA-atras"     // distinto en cada placa
#define MENSAJE_OK  "OK giro"

WiFiClient client;
Adafruit_MQTT_Client mqtt(&client, MQTT_SERVER, MQTT_PORT, MQTT_ID, "", "");
Adafruit_MQTT_Subscribe receptor(&mqtt, TOPIC_CMD);
Adafruit_MQTT_Publish   publicaOK(&mqtt, TOPIC_OK);
Adafruit_MQTT_Subscribe distSub(&mqtt, TOPIC_DIST);
Adafruit_MQTT_Publish   estadoPub(&mqtt, TOPIC_ESTADO);
Adafruit_MQTT_Subscribe syncSub(&mqtt, TOPIC_SYNC);
Adafruit_MQTT_Publish   syncPub(&mqtt, TOPIC_SYNC);

#define SERVO_IZQ 13
#define SERVO_DER 14
Servo servoIzq;
Servo servoDer;

// ========== PLATO GIRATORIO (Parallax Feedback 360) ==========
#define PIN_PLATO     26
#define PIN_FEEDBACK  25          // el feedback va a 3,3 V: directo al ESP32
Servo servoPlato;

const int NEUTRO_US = 1500;

// ========== SECUENCIA (IGUAL EN LAS DOS PLACAS) ==========
// Hueco reservado para la fase 1. Tiene que ser >= que el movimiento mas
// largo de la fase 1 de las dos placas (el paso de delante dura ~3.2 s).
const unsigned long TIEMPO_FASE1_MS = 3300;
const unsigned long PAUSA_MS        = 2000;   // sleep entre los dos pasos

// ========== AJUSTES DEL PASO (de robot_media_vuelta) ==========
// Fase 1 (subida / hasta ANGULO_CAMBIO): de mucha fuerza a poca
const int   VEL_SUBIDA_INICIO_US = 485;
const int   VEL_SUBIDA_FIN_US    = 40;
const float CURVA_SUBIDA         = 2.0;
float       gpsRapida            = 45.0;  // CALIBRAR: grados/s reales en la subida
// Fase 2 (la bajada): frena cada vez mas fuerte en sentido contrario
const int   VEL_BAJADA_INICIO_US = -35;
const int   VEL_BAJADA_FIN_US    = -60;
const float CURVA_BAJADA         = 1.0;
float       gpsLenta             = 80.0;  // CALIBRAR: grados/s reales en la bajada
const float ANGULO_CAMBIO        = 90.0;
float       anguloPaso           = 180.0;

// ========== AJUSTES DE LA ESTABILIZACION (de Estabilizacion_Atras) ==========
const int VEL_ESTAB_US     = 265;      // microsegundos sobre el neutro
float     anguloEstab      = 180.0;
float     gpsEstab         = 77.0;     // CALIBRAR: grados/s reales con esa velocidad
// ========== AJUSTES DEL GIRO (de aproximacion.ino) ==========
const float KP_PLATO      = 3.0;   // us por grado de error (mas alto = frena mas tarde)
const int   MIN_PLATO_US  = 145;   // por debajo de esto el plato no se mueve (medido por Martin)
const int   MAX_PLATO_US  = 175;   // velocidad maxima del plato
const float TOL_PLATO     = 3.0;   // grados: dentro de esto (o al pasarse del objetivo) frena
const float TOL_FINAL     = 8.0;   // grados: tras frenar y asentarse, si el error es menor, da por llegado
const unsigned long T_ASENTAR_MS = 300;   // espera tras frenar antes de medir el error final
const int   MAX_CORRECCIONES = 3;  // correcciones si se pasa mucho; luego da por llegado igual
const int   SIGNO_PLATO   = 1;     // CALIBRAR: 1 si +us hace CRECER el angulo del encoder, si no -1
const int   SENTIDO_GIRO  = 1;     // 1 o -1: hacia que lado gira el robot (cambialo si va al reves)
const unsigned long TIMEOUT_GIRO_MS = 10000;   // si no llega en este tiempo, se para
// Formula: angulo = arcsen((OFFSET_CM - d) / RADIO_CM) + 90
const float OFFSET_CM     = 50.0;
const float RADIO_CM      = 36.0;
const int   N_LECTURAS    = 5;     // lecturas del sensor para la mediana
const unsigned long TIMEOUT_MEDIDA_MS = 3000;
const unsigned long TIMEOUT_SYNC_MS   = 1500;   // si no vuelve el "PASO" del broker, arranca igual

// ========== AJUSTES DE ESQUIVAR (de giro.ino, solo en AVANZAR) ==========
const int   VEL_ESQUIVAR_US  = 175;    // pulso SOBRE el neutro: cuanto mas bajo, mas lento
const int   SENTIDO_ESQUIVAR = 1;      // 1 o -1: sentido del PRIMER giro
const float OBST_MIN_CM      = 15;     // menos de esto: no cuenta como obstaculo
const float OBST_MAX_CM      = 30;     // mas de esto: no cuenta como obstaculo
const int   CONFIRMAR_GIRAR  = 2;      // lecturas seguidas CON obstaculo para empezar a girar
const int   CONFIRMAR_LIBRE  = 5;      // lecturas seguidas SIN obstaculo para dar el paso
const unsigned long GIRO_EXTRA_MS = 1000;      // sigue girando esto tras dejar de ver el obstaculo
const unsigned long TIMEOUT_DATOS_MS = 1500;   // si dejan de llegar distancias, se para y no avanza
// ========== AJUSTES DEL ESCALON (estabilizacion de un_paso_atras) ==========
// Se usan solo en la subida del escalon (SUBIR ESCALERAS punto 6 y SUBIR_SOLO)
const int VEL_ESTAB_ESC_US  = 270;
float     anguloEstabEsc    = 136.0;
// ==============================

// ---------- Movimiento actual ----------
Movimiento mov = NINGUNO;
int  faseMov = 0;                       // fases dentro del paso (1 subida, 2 bajada)
unsigned long tMov = 0, t1Ms = 0, t2Ms = 0, tEstabMs = 0;

// ---------- Secuencia del AVANZAR ----------
Secuencia sec = REPOSO;
unsigned long tSec = 0, tPausa = 0, tPing = 0;
bool okEnviado = false;

// ---------- Secuencia del SUBIR ESCALERAS ----------
bool segundoPaso = false;               // false: paso tras el giro; true: paso que acerca a la escalera
Subida subida = SUB_REPOSO;
unsigned long tSub = 0;
float anguloInicialPlato = 0;
float bufDist[N_LECTURAS];
int   nDist = 0;

// ---------- Esquivar antes del AVANZAR ----------
Esquivar esq = ESQ_REPOSO;
bool esqGirando = false;
bool esqExtra = false;                  // girando el tiempo extra tras dejar de ver el obstaculo
unsigned long tExtra = 0;
int  esqSentido = SENTIDO_ESQUIVAR;     // se invierte al terminar cada giro
int  cuentaObst = 0, cuentaLibre = 0;
unsigned long tUltimoDato = 0, tEsq = 0;
bool avanzando = false;                 // modo AVANZAR en bucle (hasta APAGAR)
bool esperandoSiguiente = false;        // pausa entre un paso y el siguiente
unsigned long tSiguiente = 0;

// ---------- Control del plato ----------
bool  platoActivo = false;         // true mientras va hacia platoObjetivo
bool  platoLlego  = false;         // resultado del ultimo giro
float platoObjetivo = 0;
bool  platoAsentando = false;      // frenado, esperando T_ASENTAR_MS
int   platoSigno = 0;              // signo del error al arrancar el tramo
int   platoCorrecciones = 0;
unsigned long tAsentar = 0;
unsigned long tPlato = 0;

// Que hace esta placa en cada fase
const Movimiento MOV_FASE1 = ESTAB;
const Movimiento MOV_FASE2 = PASO;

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

void estado(const String &txt) {
  Serial.println(txt);
  estadoPub.publish(txt.c_str());
}

// ---------- ENCODER DEL PLATO ----------
// Angulo 0..360 segun el datasheet de Parallax (ciclo 2,9 % a 97,1 %, 910 Hz)
float leerAnguloCrudo() {
  for (int i = 0; i < 5; i++) {
    unsigned long alto = pulseIn(PIN_FEEDBACK, HIGH, 2500);
    unsigned long bajo = pulseIn(PIN_FEEDBACK, LOW, 2500);
    unsigned long T = alto + bajo;
    if (alto == 0 || bajo == 0 || T < 1000 || T > 1200) continue;   // ~1099 us
    float dc = (float)alto / (float)T;
    if (dc < 0.019 || dc > 0.981) continue;                           // salto 0/360
    float a = (dc - 0.029) * 360.0 / (0.971 - 0.029);
    if (a < 0) a = 0;
    if (a > 359.9) a = 359.9;
    return a;
  }
  return -1;   // lectura mala
}

// Angulo acumulado contando vueltas, relativo a la posicion al encender.
// Se llama en cada vuelta del loop para no perder la cuenta de vueltas.
float anguloPrev = -1, anguloTotal = 0, ceroPlato = 0;
int vueltas = 0;
float anguloPlato() {
  float a = leerAnguloCrudo();
  if (a < 0) return anguloTotal - ceroPlato;
  if (anguloPrev >= 0) {
    if (a - anguloPrev > 180) vueltas--;
    else if (a - anguloPrev < -180) vueltas++;
  }
  anguloPrev = a;
  anguloTotal = vueltas * 360.0 + a;
  return anguloTotal - ceroPlato;
}

// angulo = arcsen((50 - d) / 36) + 90, en grados. Recorta si se sale del dominio.
float anguloAproximacion(float d) {
  float x = (OFFSET_CM - d) / RADIO_CM;
  if (x > 1.0 || x < -1.0) {
    estado("AVISO: d = " + String(d, 1) + " cm fuera de 14..86 cm, se recorta");
    x = constrain(x, -1.0f, 1.0f);
  }
  return asin(x) * 180.0 / PI + 90.0;
}

void moverPlatoA(float objetivo) {
  platoObjetivo = objetivo;
  platoActivo = true; platoLlego = false;
  platoAsentando = false; platoSigno = 0; platoCorrecciones = 0;
  tPlato = millis();
}

void pararPlato() {
  servoPlato.writeMicroseconds(NEUTRO_US);
  platoActivo = false;
}

// Control P del plato con el encoder. Llamar en cada vuelta del loop.
// Con MIN_PLATO_US alto el plato va rapido y se pasa: no se puede exigir
// que se quede dentro de 1 grado. Por eso: frena al entrar en TOL_PLATO o
// al PASARSE del objetivo, espera T_ASENTAR_MS y si el error es < TOL_FINAL
// da por llegado. Si se ha pasado mucho, corrige (hasta MAX_CORRECCIONES).
void actualizarPlato(float angulo) {
  if (!platoActivo) return;
  if (millis() - tPlato > TIMEOUT_GIRO_MS) { pararPlato(); platoLlego = false; return; }
  float err = platoObjetivo - angulo;

  if (platoAsentando) {
    if (millis() - tAsentar < T_ASENTAR_MS) return;
    platoAsentando = false;
    if (fabs(err) < TOL_FINAL || platoCorrecciones >= MAX_CORRECCIONES) {
      platoActivo = false; platoLlego = true;
      Serial.print("PLATO: llegado, error "); Serial.println(err, 1);
      return;
    }
    platoCorrecciones++;
    platoSigno = 0;                              // nuevo tramo de correccion
    Serial.print("PLATO: corrijo, error "); Serial.println(err, 1);
  }

  int signo = (err > 0) ? 1 : -1;
  if (platoSigno == 0) platoSigno = signo;
  if (fabs(err) < TOL_PLATO || signo != platoSigno) {   // dentro o se ha pasado: frena
    servoPlato.writeMicroseconds(NEUTRO_US);
    platoAsentando = true; tAsentar = millis();
    return;
  }
  int u = (int)(KP_PLATO * fabs(err));
  if (u < MIN_PLATO_US) u = MIN_PLATO_US;
  if (u > MAX_PLATO_US) u = MAX_PLATO_US;
  servoPlato.writeMicroseconds(NEUTRO_US + SIGNO_PLATO * (err > 0 ? u : -u));
}

void enganchar() {
  if (!servoIzq.attached()) servoIzq.attach(SERVO_IZQ, 500, 2500);
  if (!servoDer.attached()) servoDer.attach(SERVO_DER, 500, 2500);
}

void iniciarPaso() {
  float a1 = min(anguloPaso, ANGULO_CAMBIO);
  float a2 = max(0.0f, anguloPaso - ANGULO_CAMBIO);
  t1Ms = (unsigned long)(a1 / gpsRapida * 1000.0);
  t2Ms = (unsigned long)(a2 / gpsLenta  * 1000.0);
  enganchar();
  aplicarVelocidad(VEL_SUBIDA_INICIO_US);
  mov = PASO; faseMov = 1; tMov = millis();
  Serial.println("PASO: subida");
}

void iniciarEstabCon(int vel, float angulo) {
  tEstabMs = (unsigned long)(angulo / gpsEstab * 1000.0);
  enganchar();
  aplicarVelocidad(vel);
  mov = ESTAB; tMov = millis();
  Serial.print("ESTABILIZANDO ");
  Serial.print(tEstabMs);
  Serial.println(" ms");
}

void iniciarEstab() { iniciarEstabCon(VEL_ESTAB_US, anguloEstab); }

// Subida del escalon, parte de ATRAS: solo estabilizacion con ajustes de escalon
void subidaEscalon() {
  estado("SUBIDA ESCALON: me estabilizo");
  iniciarEstabCon(VEL_ESTAB_ESC_US, anguloEstabEsc);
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

void empezarSecuencia() {
  sec = FASE1; tSec = millis();
  Serial.println("AVANZAR -> fase 1");
  iniciar(MOV_FASE1);
}

bool quieto() {
  return sec == REPOSO && subida == SUB_REPOSO && esq == ESQ_REPOSO && mov == NINGUNO;
}
bool ocupado() {
  return !quieto() || avanzando;
}

// Mira si hay obstaculo (la de delante manda distancias al recibir "MIRA")
void empezarMirar() {
  syncPub.publish("MIRA");
  esq = ESQ_MIRANDO;
  esqGirando = false; esqExtra = false; cuentaObst = 0; cuentaLibre = 0;
  tUltimoDato = millis();
  estado("AVANZAR: mirando obstaculos (15-30 cm)");
}

// UN PASO: un solo paso completo (las dos fases) y se queda quieto
void unPaso() {
  if (ocupado()) { Serial.println("Ocupado, ignoro UN PASO"); return; }
  estado("UN PASO: paso completo");
  empezarSecuencia();
}

// AVANZAR: entra en bucle mirar -> paso -> mirar -> paso ... hasta APAGAR
void avanzar() {
  if (ocupado()) { Serial.println("Ocupado, ignoro AVANZAR"); return; }
  avanzando = true; esperandoSiguiente = false;
  empezarMirar();
}

// Cuando acaba un paso completo, espera PAUSA_MS y vuelve a mirar
void actualizarBucle() {
  if (!avanzando) return;
  if (!esperandoSiguiente) {
    if (quieto()) {
      esperandoSiguiente = true; tSiguiente = millis();
      estado("AVANZAR: paso completo. Pausa 2 s");
    }
  } else if (millis() - tSiguiente >= PAUSA_MS) {
    esperandoSiguiente = false;
    empezarMirar();
  }
}

void esquivarListo() {
  syncPub.publish("PASO");                      // las dos arrancan el paso al recibirlo
  esq = ESQ_ESPERA_PASO; tEsq = millis();
  estado("AVANZAR: via libre, PASO");
}

// Logica de giro.ino con cada distancia que llega
void procesarEsquivar(float d) {
  tUltimoDato = millis();
  bool detecta = (d >= OBST_MIN_CM && d <= OBST_MAX_CM);   // -1 (sin eco) = libre
  if (detecta) { cuentaObst++; cuentaLibre = 0; }
  else         { cuentaLibre++; cuentaObst = 0; }

  if (!esqGirando) {
    if (cuentaObst >= CONFIRMAR_GIRAR) {
      servoPlato.writeMicroseconds(NEUTRO_US + esqSentido * VEL_ESQUIVAR_US);
      esqGirando = true;
      estado(String("AVANZAR: obstaculo a ") + String(d, 1) + " cm, girando hacia " + (esqSentido == 1 ? "+" : "-"));
    } else if (cuentaLibre >= CONFIRMAR_LIBRE) {
      esquivarListo();
    }
  } else if (!esqExtra && cuentaLibre >= CONFIRMAR_LIBRE) {
    esqExtra = true; tExtra = millis();         // ya no lo ve: sigue girando GIRO_EXTRA_MS
    estado("AVANZAR: obstaculo perdido, sigo girando 1.5 s");
  }
}

void actualizarEsquivar() {
  if (esq == ESQ_MIRANDO && esqExtra && millis() - tExtra >= GIRO_EXTRA_MS) {
    servoPlato.writeMicroseconds(NEUTRO_US);
    esqGirando = false; esqExtra = false;
    esqSentido = -esqSentido;                   // el siguiente giro sera hacia el lado contrario
    esquivarListo();
    return;
  }
  if (esq == ESQ_MIRANDO && millis() - tUltimoDato > TIMEOUT_DATOS_MS) {
    servoPlato.writeMicroseconds(NEUTRO_US);
    esqGirando = false;
    esq = ESQ_REPOSO;
    avanzando = false;                          // sin sensor no sigue el bucle
    estado("AVANZAR: sin datos del sensor, paro el bucle");
  } else if (esq == ESQ_ESPERA_PASO && millis() - tEsq > TIMEOUT_SYNC_MS) {
    estado("AVISO: no volvio el PASO del broker, arranco igual");
    esq = ESQ_REPOSO;
    empezarSecuencia();
  }
}

void pararTodo() {
  pararMovimiento();
  pararPlato();
  sec = REPOSO;
  esq = ESQ_REPOSO; esqGirando = false; esqExtra = false;
  avanzando = false; esperandoSiguiente = false;
  if (subida != SUB_REPOSO) estado("SUBIR: parado");
  subida = SUB_REPOSO;
}

// ---------- SUBIR ESCALERAS ----------

void girarConDistancia(float d, float angulo) {
  syncPub.publish("DIST_OK");                   // la de delante deja de mandar distancias
  segundoPaso = false;
  float ang = anguloAproximacion(d);
  anguloInicialPlato = angulo;                  // donde esta el plato antes de girar
  estado("SUBIR: d=" + String(d, 1) + " cm -> girar " + String(ang, 1) + " grados");
  moverPlatoA(anguloInicialPlato + SENTIDO_GIRO * ang);
  subida = SUB_GIRANDO;
}

void subirEscaleras(float d, float angulo) {
  if (ocupado()) { Serial.println("Ocupado, ignoro SUBIR ESCALERAS"); return; }
  if (!isnan(d)) { girarConDistancia(d, angulo); return; }
  nDist = 0; tSub = millis();                   // espera lecturas nuevas del sensor
  subida = SUB_MIDIENDO;
  estado("SUBIR: midiendo distancia");
}

void actualizarSubida(float angulo) {
  switch (subida) {
    case SUB_REPOSO: break;

    case SUB_MIDIENDO:
      if (nDist >= N_LECTURAS || millis() - tSub > TIMEOUT_MEDIDA_MS) {
        if (nDist == 0) { estado("SUBIR: sin lecturas del sensor, no giro"); subida = SUB_REPOSO; break; }
        for (int i = 1; i < nDist; i++)          // ordenar (son pocas) y coger la del medio
          for (int j = i; j > 0 && bufDist[j] < bufDist[j - 1]; j--) {
            float t = bufDist[j]; bufDist[j] = bufDist[j - 1]; bufDist[j - 1] = t;
          }
        girarConDistancia(bufDist[nDist / 2], angulo);
      }
      break;

    case SUB_GIRANDO:
      if (!platoActivo) {
        if (!platoLlego) estado("AVISO: el plato no llego del todo (timeout), en " + String(angulo, 1) + ". Sigo");
        estado("SUBIR: girado, plato en " + String(angulo, 1) + ". Pausa 2 s");
        subida = SUB_PAUSA1; tSub = millis();
      }
      break;

    case SUB_PAUSA1:
      if (millis() - tSub >= PAUSA_MS) {
        estado("SUBIR: PASO completo (como AVANZAR, las dos placas a la vez)");
        syncPub.publish("PASO");                 // las dos arrancan al recibirlo
        subida = SUB_ESPERA_PASO; tSub = millis();
      }
      break;

    case SUB_ESPERA_PASO:                        // arranca al recibir su "PASO" (ver loop)
      if (millis() - tSub > TIMEOUT_SYNC_MS) {
        estado("AVISO: no volvio el PASO del broker, arranco igual");
        empezarSecuencia();
        subida = SUB_PASO;
      }
      break;

    case SUB_PASO:                               // espera a que acaben las dos fases
      if (sec == REPOSO && mov == NINGUNO) {
        if (!segundoPaso) {
          estado("SUBIR: paso hecho. Pausa 2 s");
          subida = SUB_PAUSA2;
        } else {
          estado("SUBIR: segundo paso hecho, en la escalera. Pausa 2 s");
          subida = SUB_PAUSA4;
        }
        tSub = millis();
      }
      break;

    case SUB_PAUSA2:
      if (millis() - tSub >= PAUSA_MS) {
        estado("SUBIR: volviendo el plato a " + String(anguloInicialPlato, 1));
        moverPlatoA(anguloInicialPlato);
        subida = SUB_VOLVIENDO;
      }
      break;

    case SUB_VOLVIENDO:
      if (!platoActivo) {
        if (!platoLlego) estado("AVISO: el plato no volvio del todo (timeout), en " + String(angulo, 1) + ". Sigo");
        estado("SUBIR: plato vuelto a " + String(angulo, 1) + ". Pausa 2 s");
        subida = SUB_PAUSA3; tSub = millis();
      }
      break;

    case SUB_PAUSA3:                             // segundo paso para llegar a la escalera
      if (millis() - tSub >= PAUSA_MS) {
        estado("SUBIR: segundo PASO completo (acercarse a la escalera)");
        segundoPaso = true;
        syncPub.publish("PASO");
        subida = SUB_ESPERA_PASO; tSub = millis();
      }
      break;

    case SUB_PAUSA4:                             // subida del escalon
      if (millis() - tSub >= PAUSA_MS) {
        estado("SUBIR: SUBE (delante paso de escalon + atras estabiliza)");
        syncPub.publish("SUBE");                 // las dos arrancan al recibirlo
        subida = SUB_ESPERA_SUBE; tSub = millis();
      }
      break;

    case SUB_ESPERA_SUBE:                        // arranca al recibir su "SUBE" (ver loop)
      if (millis() - tSub > TIMEOUT_SYNC_MS) {
        estado("AVISO: no volvio el SUBE del broker, arranco igual");
        subidaEscalon();
        subida = SUB_SUBE;
      }
      break;

    case SUB_SUBE:
      if (mov == NINGUNO) {
        estado("SUBIR: escalon terminado");
        subida = SUB_REPOSO;
      }
      break;
  }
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
  servoPlato.setPeriodHertz(50);
  servoPlato.attach(PIN_PLATO, 500, 2500);
  servoPlato.writeMicroseconds(NEUTRO_US);      // el plato arranca parado
  pinMode(PIN_FEEDBACK, INPUT);
  mqtt.subscribe(&receptor);
  mqtt.subscribe(&distSub);
  mqtt.subscribe(&syncSub);

  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nWiFi conectado");

  conectarMQTT();
  anguloPlato();
  ceroPlato = anguloTotal;                      // la posicion del plato al encender es el 0
  Serial.println("ROBOT PREPARADO (atras)");
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) { pararTodo(); delay(1000); return; }
  if (!mqtt.connected()) { pararTodo(); conectarMQTT(); }

  Adafruit_MQTT_Subscribe *sub;
  while ((sub = mqtt.readSubscription(10))) {
    if (sub == &distSub) {
      String t = "";
      for (int i = 0; i < distSub.datalen; i++) t += (char)distSub.lastread[i];
      float d = t.toFloat();
      if (subida == SUB_MIDIENDO && nDist < N_LECTURAS) {
        if (d > 0) bufDist[nDist++] = d;        // -1 (sin eco) no cuenta
      } else if (esq == ESQ_MIRANDO) {
        procesarEsquivar(d);
      }
    } else if (sub == &syncSub) {
      String t = "";
      for (int i = 0; i < syncSub.datalen; i++) t += (char)syncSub.lastread[i];
      t.trim();
      if (t == "PASO" && subida == SUB_ESPERA_PASO) {
        empezarSecuencia();
        subida = SUB_PASO;
      } else if (t == "SUBE" && subida == SUB_ESPERA_SUBE) {
        subidaEscalon();
        subida = SUB_SUBE;
      } else if (t == "PASO" && esq == ESQ_ESPERA_PASO) {
        esq = ESQ_REPOSO;
        empezarSecuencia();
      }
    } else if (sub == &receptor) {
      String mensaje = "";
      for (int i = 0; i < receptor.datalen; i++) mensaje += (char)receptor.lastread[i];
      mensaje.trim();
      Serial.print("MQTT RECIBIDO: ");
      Serial.println(mensaje);

      if (mensaje == "AVANZAR")     avanzar();
      else if (mensaje == "UN PASO" || mensaje == "UN_PASO") unPaso();
      else if (mensaje == "APAGAR") pararTodo();
      else if (mensaje == "SUBIR_SOLO") {         // solo subida + estabilizacion
        if (ocupado()) Serial.println("Ocupado, ignoro SUBIR_SOLO");
        else { subidaEscalon(); subida = SUB_SUBE; }
      }
      else if (mensaje == "SUBIR ESCALERAS" || mensaje == "SUBIR_ESCALERAS")
        subirEscaleras(NAN, anguloPlato());
      else if (mensaje.startsWith("SUBIR ESCALERAS:"))      // ej: SUBIR ESCALERAS:37.5
        subirEscaleras(mensaje.substring(16).toFloat(), anguloPlato());
    }
  }

  float angulo = anguloPlato();                 // en cada vuelta, para no perder la cuenta de vueltas
  actualizarMovimiento();
  actualizarSecuencia();
  actualizarPlato(angulo);
  actualizarSubida(angulo);
  actualizarEsquivar();
  actualizarBucle();

  if (millis() - tPing > 60000) {
    tPing = millis();
    if (!mqtt.ping()) mqtt.disconnect();
  }
}
