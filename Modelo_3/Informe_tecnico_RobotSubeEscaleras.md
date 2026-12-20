# Robot sube escaleras · Informe técnico del Modelo 3

**Mecatrónica · Grado en Ingeniería Robótica de Software · Universidad Rey Juan Carlos**

**Equipo** — Yassir El Kasmi, Mateo Ferreira e Irene Garrido  
**Portavoz** — Martin Antonio Novo

[Repositorio](https://github.com/ireneegv/RobotSubeEscaleras) · [Diseño en FreeCAD](https://github.com/ireneegv/RobotSubeEscaleras/blob/45446c05f47cbd040e30527e12c54196bcfc6c9f/Modelo_3/Dise%C3%B1o_final/Dise%C3%B1o3D.FCStd) · [Vídeo de la simulación](https://github.com/user-attachments/assets/e7b172c3-d4eb-400a-bb99-c79db4da110a)

## Resumen

Hemos construido un robot sin ruedas que utiliza dos plataformas unidas por brazos laterales para superar un peldaño. El reto consiste en trasladar el peso de una plataforma a la otra sin perder el apoyo. Para ello, cuatro servos accionan los brazos y un quinto permite girar la base. Cada plataforma lleva su propia placa ESP32 y su propio paquete de pilas.

El diseño plantea dos problemas de control distintos. Durante el avance, si un brazo se adelanta, el soporte puede llegar torcido al borde del escalón. Durante el giro, necesitamos orientar el conjunto sin confundir el giro del eje con el desplazamiento del robot. Por eso ensayamos por separado la sincronización de dos servos y el accionamiento del eje central.

La [memoria del Modelo 3](https://github.com/ireneegv/RobotSubeEscaleras/blob/45446c05f47cbd040e30527e12c54196bcfc6c9f/Modelo_3/README.md) declara la subida de un peldaño, la esquiva de obstáculos y el arranque inalámbrico. En este informe distinguimos esos resultados declarados de los que se pueden reproducir con los programas de ejemplo y la simulación.

## 1. Requisitos y elección del mecanismo

| Requisito | Solución de diseño | Cómo comprobarlo |
|---|---|---|
| Desplazarse sin ruedas | Alternar el apoyo entre dos plataformas articuladas | Observar el avance neto al completar un ciclo |
| Superar al menos un peldaño | Elevar una plataforma, apoyarla en la huella y trasladar la otra | Verificar que ambas quedan arriba y el robot se mantiene estable |
| Aproximarse evitando obstáculos | Sensor frontal HC-SR04 y base giratoria | Registrar la distancia de detección y la trayectoria de esquiva |
| Respetar el volumen límite | Distribuir los componentes entre ambas bases | Medir el conjunto con pilas, tornillería y cableado |
| Iniciar y detener el movimiento | Interfaz inalámbrica prevista para el arranque y mando de parada requerido | Comprobar ambas órdenes durante un ciclo |
| Alimentación autónoma | Un paquete de 4×AA alcalinas (6,0 V) independiente por módulo | Medir la tensión bajo carga y la duración del ensayo |

La ficha indica unas dimensiones de **25 × 25 × 25**. Interpretamos estas cotas en centímetros. El volumen ocupado cambia al desplegar los brazos, por lo que conviene registrar la posición del mecanismo al medirlo.

Al principio adelantamos la simulación para comparar propuestas antes de fabricar las piezas. El [Modelo 2](https://github.com/ireneegv/RobotSubeEscaleras/blob/45446c05f47cbd040e30527e12c54196bcfc6c9f/Modelo_2/README.md) contemplaba tres servos. En el Modelo 3 pasamos a cinco, con dos articulaciones por lado y un eje central. Esta disposición permite compensar el giro del brazo en el extremo opuesto para mantener la orientación del soporte. A cambio, exige coordinar los dos lados y alimentar más actuadores.

![Plano del Modelo 3 con las dos plataformas y los brazos laterales](https://github.com/user-attachments/assets/8529d561-820d-4efb-9626-bb7f93b2dfaf)

*Figura 1. Diseño mecánico del Modelo 3. [Abrir el plano a tamaño completo](https://github.com/user-attachments/assets/8529d561-820d-4efb-9626-bb7f93b2dfaf).*

## 2. Diseño mecánico y fabricación

### 2.1. Función de cada conjunto

| Conjunto | Función | Archivos de fabricación |
|---|---|---|
| Base principal | Aloja tres actuadores, la electrónica y la alimentación del primer módulo | [Base](https://github.com/ireneegv/RobotSubeEscaleras/blob/45446c05f47cbd040e30527e12c54196bcfc6c9f/Modelo_3/piezas/Dise%C3%B1o3D-base.stl) |
| Brazos laterales | Transmiten el movimiento entre los ejes de ambas plataformas | [Brazo editable](https://github.com/ireneegv/RobotSubeEscaleras/blob/45446c05f47cbd040e30527e12c54196bcfc6c9f/Modelo_3/piezas/Brazo.FCStd) · [STL](https://github.com/ireneegv/RobotSubeEscaleras/blob/45446c05f47cbd040e30527e12c54196bcfc6c9f/Modelo_3/piezas/Brazo.stl) |
| Conjunto giratorio | Permite cambiar la orientación alrededor del eje vertical | [Base giratoria](https://github.com/ireneegv/RobotSubeEscaleras/blob/45446c05f47cbd040e30527e12c54196bcfc6c9f/Modelo_3/piezas/base_giratoria.stl) · [Apoyo](https://github.com/ireneegv/RobotSubeEscaleras/blob/45446c05f47cbd040e30527e12c54196bcfc6c9f/Modelo_3/piezas/Apoyo_base_giratoria.stl) |
| Segunda plataforma | Sirve de apoyo durante la transferencia de peso y porta dos actuadores y el sensor | [Plataforma](https://github.com/ireneegv/RobotSubeEscaleras/blob/45446c05f47cbd040e30527e12c54196bcfc6c9f/Modelo_3/piezas/Dise%C3%B1o3D-soporte.stl) · [Soporte del sensor](https://github.com/ireneegv/RobotSubeEscaleras/blob/45446c05f47cbd040e30527e12c54196bcfc6c9f/Modelo_3/piezas/soporteUltrasonido.FCStd) |

Modelamos la estructura en FreeCAD y exportamos las piezas a STL para su fabricación en PLA. En el [ensamblaje](https://github.com/ireneegv/RobotSubeEscaleras/blob/45446c05f47cbd040e30527e12c54196bcfc6c9f/Modelo_3/Dise%C3%B1o_final/assembly.stl) interesa comprobar especialmente la alineación de los ejes. Si los soportes izquierdo y derecho quedan a alturas distintas, dos recorridos angulares iguales pueden producir alturas de apoyo diferentes. La corrección electrónica por sí sola no elimina ese defecto de montaje.

### 2.2. Secuencia mecánica de subida

El ciclo previsto se entiende siguiendo qué parte sostiene el peso en cada fase.

1. **Aproximación.** Orientamos el robot hacia el frente del peldaño. Una entrada oblicua haría que un brazo alcanzase el borde antes que el otro.
2. **Elevación.** Con la base principal apoyada, los brazos desplazan la segunda plataforma hasta que su parte inferior salva el borde.
3. **Apoyo superior.** Depositamos la segunda plataforma sobre la huella. Antes de transferir el peso, debe haber superficie de contacto suficiente para evitar que bascule.
4. **Transferencia.** La plataforma superior pasa a sostener el conjunto mientras los brazos elevan la base principal.
5. **Estabilización.** El ciclo termina cuando ambas bases quedan sobre el nivel superior y el robot conserva el equilibrio al detener los motores.

El instante crítico es el cambio de apoyo. En una maniobra lenta, la proyección vertical del centro de masas debe permanecer dentro del polígono formado por los contactos que soportan el peso. Si se acerca al borde, una pequeña diferencia entre los brazos puede provocar el vuelco.

### 2.3. Balance de masas y esfuerzo de elevación

| Elemento | Base principal | Segunda plataforma |
|---|---:|---:|
| Servos según el presupuesto MG996R | 165 g | 110 g |
| ESP32 | 10 g | 10 g |
| HC-SR04 | — | 8 g |
| Portapilas con cuatro celdas | 100 g | 100 g |
| Estructura de PLA | 200 g | 180 g |
| **Subtotal** | **475 g** | **408 g** |

Las dos plataformas suman **883 g**, aparte de los dos brazos de 60 g. El peso total estimado asciende a **1 003 g**. El [modelo URDF](https://github.com/ireneegv/RobotSubeEscaleras/blob/45446c05f47cbd040e30527e12c54196bcfc6c9f/Modelo_3/simulacion/robot/urdf/robot.urdf) estimado en las primeras sesiones suma **1 024 g** entre sus siete cuerpos. Los 21 g de diferencia no supondrán gran cambio en el funcionamiento, es decir, funcionará en el robot real.

Para estimar el par necesario, consideramos una elevación lenta con reparto simétrico entre los dos lados. Si la masa elevada es $m$ y la distancia horizontal entre el eje y su centro de masas es $d$, el par por lado es aproximadamente

$$
\tau = \frac{m g d}{2}
$$

Por ejemplo, con un brazo de palanca efectivo de **20 cm** y elevando la base de 475 g, cada lado necesitaría unos **0,466 N·m**. Para elevar la plataforma de 408 g en la misma geometría serían **0,400 N·m**. La primera maniobra exige alrededor de un 16.5 % más de par. Estos valores ilustran el efecto del reparto de masas. El cálculo omite la inercia, el peso de los brazos y las pérdidas por rozamiento.

La [ficha del Parallax](https://github.com/ireneegv/RobotSubeEscaleras/blob/45446c05f47cbd040e30527e12c54196bcfc6c9f/Componentes/Servomotores/README.md) indica un par máximo aproximado de 0,22 N·m a 6 V. En el primer ejemplo se superaría incluso ese máximo. Para evaluar el montaje real necesitamos identificar el actuador y medir la distancia horizontal en el punto más desfavorable del ciclo. La longitud total del brazo y esa distancia solo coinciden en geometrías concretas.

## 3. Electrónica y alimentación

Cada ESP32 controla los actuadores de su plataforma. El módulo principal agrupa los dos servos laterales y el central. El segundo reúne los otros dos servos y el sensor ultrasónico. El reparto permite analizar por separado la demanda de cada batería.

| Base principal | Segunda plataforma |
|:---:|:---:|
| ![Esquema de la base con tres servos](https://github.com/user-attachments/assets/88dfe178-2947-4a02-83bb-5b8df8392401) | ![Esquema del soporte con dos servos y sensor](https://github.com/user-attachments/assets/ca41721b-c29b-4622-841e-55ffe0acec0a) |
| [Ampliar circuito de la base](https://github.com/user-attachments/assets/88dfe178-2947-4a02-83bb-5b8df8392401) | [Ampliar circuito del soporte](https://github.com/user-attachments/assets/ca41721b-c29b-4622-841e-55ffe0acec0a) |

*Figura 2. Esquemas de conexión incluidos en la documentación del equipo.*

> **Identificación de los servos.** La lista de materiales del Modelo 3 utiliza cinco MG996R de 360°. Los programas de prueba y la ficha de actuadores describen Parallax Feedback 360° con una salida de posición independiente. Los cálculos siguientes corresponden al presupuesto MG996R. Para ejecutar el control de posición descrito en el apartado 5 se necesita una señal de retorno compatible.

### 3.1. Consumo por módulo

Cada paquete contiene cuatro pilas AA alcalinas de 1,5 V (entre 2 000 y 2 500 mAh nominales a baja descarga) en serie. Se suman las tensiones y se conserva la capacidad de una celda. Obtenemos **6,0 V nominales** (hasta ~6,4 V recién estrenadas) y tomamos **2,2 Ah** como valor de referencia nominal por módulo, equivalentes a **13,2 Wh** por paquete.

Para proteger el sensor ultrasónico clásico **HC-SR04** (diseñado para 5 V) en la segunda plataforma, se tendría que añadir un **diodo `1N4007`** en serie con su pin `VCC` (que reduce la tensión a ~5,3 V) y añadimos un **divisor de tensión** (1 kΩ + 2 kΩ) en el pin `ECHO` para proteger los pines de 3,3 V de la ESP32. La propia ESP32 se alimenta a través del pin `VIN` (regulador interno hasta 12 V).

Tomamos de la memoria 0,5 A por servo en marcha, 2 A por servo al arrancar o bloquearse, 0,5 A por placa y 0,015 A para el sensor.

| Magnitud | Base principal | Segunda plataforma |
|---|---:|---:|
| Corriente de trabajo | 3 × 0,5 + 0,5 = **2 A** | 2 × 0,5 + 0,5 + 0,015 = **1,515 A** |
| Pico simultáneo estimado | 3 × 2 + 0,5 = **6,5 A** | 2 × 2 + 0,5 + 0,015 = **4,515 A** |
| Descarga en el pico (sobre 2,2 Ah) | 2,95 C | 2,05 C |
| Autonomía ideal a consumo constante | 2,2 / 2 = **66 min** | 2,2 / 1,515 ≈ **87 min** |

El módulo principal limita la duración del conjunto porque ambos deben permanecer operativos. Su pico calculado equivale a 3,25 veces la corriente de trabajo. En las pilas alcalinas, las descargas elevadas provocan una mayor caída de tensión interna y reducen la capacidad útil real (~1 200–1 500 mAh efectivos en movimiento frente a los ~2 200 mAh nominales). Por ello, la comprobación más útil consiste en registrar la tensión mínima en la placa durante la elevación, justo cuando varios servos demandan corriente a la vez, para verificar que no cae lo suficiente como para reiniciar la ESP32.

Con un uso intermitente normal, la previsión de autonomía ronda los **45–60 minutos** de movimiento exigente (y hasta ~2 horas si los servos solo actúan de forma puntual). Para obtener la autonomía experimental habría que repetir ciclos completos y registrar el tiempo hasta que uno de los módulos deje de completarlos correctamente.

## 4. Simulación del mecanismo en PyBullet

El [script de simulación](https://github.com/ireneegv/RobotSubeEscaleras/blob/45446c05f47cbd040e30527e12c54196bcfc6c9f/Modelo_3/simulacion/sym.py) carga un plano, el robot y tres instancias fijas del [peldaño](https://github.com/ireneegv/RobotSubeEscaleras/blob/45446c05f47cbd040e30527e12c54196bcfc6c9f/Modelo_3/simulacion/escalon/urdf/escalon.urdf). Configura la gravedad en −9,8 m/s² y sitúa los orígenes de los peldaños a 0,50, 0,80 y 1,10 m en el eje X. La separación entre orígenes es de 30 cm.

El robot tiene cinco articulaciones continuas y una unión fija. Para estudiar el mecanismo reducimos las cinco consignas a dos controles manuales.

| Control | Articulaciones | Consigna | Límite de esfuerzo configurado |
|---|---|---|---:|
| `mover_base` | 1 y 3 | Ángulo seleccionado | 3 por eje |
| `mover_base` | 2 y 4 | Ángulo opuesto | 3 por eje |
| `girar_base` | 0 | Giro independiente | 2 |

Cuando un brazo gira un ángulo determinado respecto a la base, la articulación del extremo recibe el ángulo contrario. En el modelo ideal, la suma de ambos giros es cero y la plataforma conserva su orientación durante el desplazamiento. Esta compensación explica por qué hace falta actuar en los dos extremos de cada brazo.

El script fija los coeficientes de rozamiento lateral, de rodadura y de giro en 1, 0,2 y 0,1. Son parámetros de simulación. Para valorar la estabilidad sobre una escalera real habría que ajustarlos al contacto entre el material de apoyo y el peldaño.

**Alcance de la simulación.** PyBullet impone objetivos de posición con límites de esfuerzo configurados por software. El prototipo emplea pulsos de mando y necesita medir el recorrido. Además, el URDF fija el soporte al extremo izquierdo y no cierra explícitamente la unión con el extremo derecho. Esto limita la interpretación del reparto de cargas. El vídeo permite estudiar la secuencia de movimiento, pero por sí solo no acredita el par disponible en el montaje físico.

[Ver la simulación del equipo](https://github.com/user-attachments/assets/e7b172c3-d4eb-400a-bb99-c79db4da110a)

<details>
<summary>Cómo reproducir la simulación desde la raíz del repositorio</summary>

En un entorno Python con interfaz gráfica, ejecutamos los siguientes comandos.

```bash
python3 -m pip install pybullet
cd Modelo_3/simulacion
python3 sym.py
```

El directorio de ejecución importa porque el programa carga las rutas relativas de los URDF. Primero se puede desplazar lentamente `mover_base` y observar la orientación del soporte. Después se puede variar `girar_base` con las plataformas apoyadas para aislar el efecto del eje central. La simulación se cierra con Ctrl+C en la terminal.

</details>

## 5. Programación y control de los servomotores

Los dos programas de ejemplo utilizan la biblioteca `ESP32Servo`, una frecuencia de mando de 50 Hz y comunicación serie a 9 600 baudios. Configuran pulsos entre 1 280 y 1 720 µs, con 1 500 µs como punto de parada.

| Actuador en los ejemplos | GPIO de mando | GPIO de retorno | Método de lectura |
|---|---:|---:|---|
| Izquierdo | 13 | 12 | Interrupciones en ambos flancos |
| Derecho | 14 | 27 | Interrupciones en ambos flancos |
| Central | 26 | 25 | Duración del pulso alto con `pulseIn` |

### 5.1. Prueba del eje central

En [giro_simple.ino](https://github.com/ireneegv/RobotSubeEscaleras/blob/45446c05f47cbd040e30527e12c54196bcfc6c9f/codigos/giro_simple/giro_simple.ino) el servo arranca detenido. Tras un segundo, el programa repite cuatro fases de 1,5 s cada una.

| Fase | Pulso | Comportamiento esperado |
|---|---:|---|
| 1 | 1 420 µs | Giro en un sentido |
| 2 | 1 500 µs | Parada y lectura del retorno |
| 3 | 1 580 µs | Giro en sentido contrario |
| 4 | 1 500 µs | Parada antes de repetir |

El dato que aparece en el monitor serie es la duración del nivel alto en microsegundos. Para obtener un ángulo también necesitamos conocer el periodo de la señal. Esta prueba permite comprobar la inversión de giro y la presencia de retorno antes de intentar controlar una orientación concreta.

### 5.2. Sincronización de los brazos

En [movimiento_simple.ino](https://github.com/ireneegv/RobotSubeEscaleras/blob/45446c05f47cbd040e30527e12c54196bcfc6c9f/codigos/movimiento_simple/movimiento_simple.ino) el objetivo es igualar el recorrido angular de dos motores que giran en sentidos opuestos por su disposición en el montaje. El programa avanza durante 2 s, se detiene 1,5 s, retrocede 2 s y vuelve a detenerse 1,5 s.

**Lectura de posición.** En cada flanco ascendente medimos el periodo entre dos pulsos. En el descendente calculamos el tiempo que la señal ha permanecido en alto. A partir de esos dos valores obtenemos el ciclo de trabajo $D$ en porcentaje y el ángulo estimado.

$$
D = 100 \frac{t_{alto}}{T}
\qquad
\theta = 360^\circ \frac{D-2{,}9}{97{,}1-2{,}9}
$$

El programa descarta periodos nulos o superiores a 2 500 µs y limita el ángulo al intervalo de 0° a 360°.

**Acumulación del recorrido.** Si un eje pasa de 358° a 2°, la resta directa da −356°. Al sumar 360° recuperamos el desplazamiento correcto de 4°. El programa corrige ambos sentidos de cruce y acumula el valor absoluto de cada incremento. Así puede comparar los recorridos aunque los ejes giren en sentidos contrarios.

**Corrección proporcional.** En cada iteración calculamos la diferencia entre los recorridos acumulados, $e = R_{izq} - R_{der}$. Multiplicamos el error por 1,5 µs/° y limitamos la corrección a ±40 µs. A continuación, restamos la corrección al mando izquierdo y la sumamos al derecho. El bucle incluye una espera de 15 ms.

| Ejemplo de avance | Izquierdo | Derecho |
|---|---:|---:|
| Recorrido acumulado de ejemplo | 120° | 110° |
| Desviación inicial respecto al neutro | 80 µs | 80 µs |
| Desviación tras corregir 10° de error | 65 µs | 95 µs |
| Pulso que recibe cada servo | 1 565 µs | 1 405 µs |

El eje izquierdo lleva 10° de ventaja. Su pulso se acerca al neutro y el derecho se aleja de él. De este modo, el eje retrasado puede recuperar parte de la diferencia. Los valores de la tabla son un ejemplo calculado a partir del código.

**Límite del controlador.** Dos motores pueden recorrer los mismos grados y acabar en posiciones distintas si partieron desalineados. Además, el movimiento termina por tiempo. Para repetir la subida con precisión interesa referenciar los brazos al arrancar, detener cada fase por posición y detectar si deja de llegar una señal de retorno válida.

## 6. Validación del prototipo

La prueba decisiva consiste en completar el ciclo con el robot cargado y comprobar dónde queda al retirar la orden de movimiento. Que un brazo salve el borde es solo una parte de la maniobra.

| Función | Evidencia disponible | Medida que permitiría evaluar el resultado |
|---|---|---|
| Giro central | Programa con inversión y lectura del pulso | Ángulo final y deriva durante la parada |
| Avance sincronizado | Programa que imprime el recorrido de ambos ejes | Diferencia angular final y desviación lateral |
| Transferencia de apoyo | Modelo articulado y vídeo de simulación | Deslizamiento y distancia mínima al borde |
| Subida de un peldaño | Resultado declarado en la memoria del Modelo 3 | Altura, tiempo de subida y aciertos por intento |
| Esquiva e inicio inalámbrico | Funciones declaradas en la memoria | Distancia de reacción y tiempo de respuesta al mando |
| Autonomía | Cálculo por módulo | Duración bajo carga y tensión mínima de cada paquete |

### Protocolo propuesto para repetir la prueba

1. Medir la altura y profundidad del peldaño. Marcar en el suelo la posición de partida para repetir la distancia y la orientación.
2. Registrar el estado de carga de ambos paquetes y la posición inicial de los brazos. Grabar una vista lateral del borde y una frontal de los dos apoyos.
3. Iniciar el cronómetro con la orden inalámbrica. Anotar por separado el instante de primer apoyo arriba y el de estabilización de la segunda base.
4. Contar como éxito la subida completa sin intervención manual, dentro del tiempo del enunciado y con ambas bases estables en la huella superior.
5. Repetir diez veces en las mismas condiciones. Informar del número de éxitos sobre diez y de la mediana de tiempo de los intentos correctos. Clasificar los fallos por fase para distinguir una mala aproximación de un fallo de elevación o de apoyo.

Para evaluar el sincronismo, conviene guardar también el error al final de cada movimiento. Un error angular pequeño acompañado de una desviación lateral grande señalaría que hay que revisar la geometría y el deslizamiento antes de aumentar la ganancia del controlador.

## 7. Conclusiones

La decisión de dividir el robot en dos plataformas permite utilizar una de ellas como apoyo mientras la otra cambia de nivel. La simulación muestra cómo coordinar los giros de los extremos de cada brazo para conservar la orientación del soporte. En el prototipo, la realimentación añade una segunda corrección que reduce la diferencia de recorrido entre izquierda y derecha. Ambas funciones son necesarias para llegar al borde con la plataforma nivelada.

El análisis de masas identifica la elevación de la base principal como la maniobra más exigente a igualdad de geometría. Esa misma base concentra tres servos y presenta el mayor pico de corriente previsto. Por tanto, el ensayo que más información aportaría es registrar simultáneamente el ángulo de los brazos y la tensión de alimentación durante esa transferencia. Si el robot se detiene, esas medidas ayudarían a distinguir una caída de tensión de un problema mecánico o de sincronización.

La siguiente mejora consiste en integrar la lectura del HC-SR04, las órdenes de inicio y parada y la coordinación entre placas en una secuencia común. Los dos programas de ejemplo permiten estudiar los actuadores por separado. Para reproducir la maniobra autónoma completa queda por documentar cómo se comunican los módulos y qué condición autoriza cada cambio de apoyo.

---

*Documentación técnica basada en la [revisión 45446c0 del proyecto](https://github.com/ireneegv/RobotSubeEscaleras/tree/45446c05f47cbd040e30527e12c54196bcfc6c9f). Las cifras de consumo y masa proceden del presupuesto del equipo. Los ejemplos de par y control son cálculos ilustrativos y el protocolo de repetición es una propuesta de validación.*

