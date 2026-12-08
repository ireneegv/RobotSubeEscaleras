----
# RobotSubeEscaleras - Modelo 3
----
En esta práctica hemos creado un robot que cumple con los siguientes requisitos:
- Esquiva obstáculos
- Es capaz de subir 1 peldaño
- Dimensiones: 25x25x25
- Inicio de movimiento mediante una interfaz inalámbrica


----
### Diseño del robot:

<img width="4967" height="3509" alt="print-2_page-0001" src="https://github.com/user-attachments/assets/8529d561-820d-4efb-9626-bb7f93b2dfaf" />

----
### Materiales

| Componente | Cantidad | Corriente de funcionamiento | Corriente de arranque / bloqueo |
|---|:---:|:---:|:---:|
| Servo MG996R 360° (engranajes metálicos) | 5 | $I_m = 0{,}5\ \text{A}$ | $I_a = 2{,}0\ \text{A}$ |
| [ESP32 DevKit](https://www.electrohobby.es/esp32/448-esp32-devkit.html) | 2 | $I_b = 0{,}5\ \text{A}$ | - |
| [Sensor ultrasónico HC-SR04](https://electronicaymas.com/movimiento/modulo-ultrasonido-para-arduino-700) | 1 | $I_d = 0{,}015\ \text{A}$ | - |
| Portapilas 4×AA NiMH recargables (4,8 V, 2800 mAh) | 2 | - | - |

### Selección y cálculo de la batería

Para alimentar cada módulo del robot se ha seleccionado un **portapilas de 4 pilas AA recargables NiMH (1,2 V – 2800 mAh)** conectadas en serie. 

La elección se justifica en tres criterios técnicos:

* **1. Tensión de alimentación ($4{,}8\ \text{V}$ nominales):** Al conectar 4 celdas NiMH de $1{,}2\ \text{V}$ en serie obtenemos $4 \times 1{,}2\ \text{V} = 4{,}8\ \text{V}$ nominales (hasta $\sim 5{,}5\ \text{V}$ recién cargadas). Este voltaje entra dentro del rango operativo de los servos **MG996R** ($4{,}8\text{ V} - 7{,}2\ \text{V}$) y alimenta directamente al **ESP32 DevKit** a través del pin `VIN` ($4{,}5\text{ V} - 12\ \text{V}$), eliminando la necesidad de reguladores de tensión externos.

* **2. Corriente de consumo y tasa de descarga ($C$):** En el módulo principal (3 servos en funcionamiento simultáneo y 1 ESP32, sin sensor ultrasónico), las corrientes de trabajo ($I_t$) y de pico en arranque ($I_{dis}$) son:
  * **Corriente de pico en arranque:** $I_{dis} = I_a \cdot 3 + I_b = 2{,}0 \cdot 3 + 0{,}5 = \mathbf{6{,}5\ \text{A}}$
  * **Corriente continua de trabajo:** $I_t = I_m \cdot 3 + I_b = 0{,}5 \cdot 3 + 0{,}5 = \mathbf{2{,}0\ \text{A}}$
  * **Relación pico / nominal:** $I_{dis} / I_t = 6{,}5 / 2{,}0 = \mathbf{3{,}25}$
  * **Tasa de descarga con capacidad de $2800\ \text{mAh}$ ($2{,}8\ \text{Ah}$):** descarga continua de $2{,}0 / 2{,}8 \approx \mathbf{0{,}71\text{C}}$ y descarga en pico de $6{,}5 / 2{,}8 \approx \mathbf{2{,}32\text{C}}$. Se ha optado por química **NiMH recargable** frente a pilas alcalinas convencionales debido a su baja resistencia interna, lo que permite soportar picos de hasta $2{,}32\text{C}$ sin caídas bruscas de tensión que provoquen el reinicio del ESP32.

* **3. Autonomía estimada:** $\text{Autonomía} = \frac{2{,}8\ \text{Ah}}{2{,}0\ \text{A}} = \mathbf{1{,}40\ \text{h}}$ ($84\ \text{minutos teóricos}$). En condiciones reales de operación con ciclos de carga al subir peldaños, garantiza entre **45 y 60 minutos** de funcionamiento continuo.

# PESOS APROXIMADOS: 

##  Base del robot

| Componente | Cantidad | Peso unitario estimado | Peso total |
|---|---:|---:|---:|
| Servo MG996R 360° | 3 | 55 g | 165 g |
| ESP32 DevKit | 1 | 10 g | 10 g |
| Portapilas 4×AA NiMH (2800 mAh) | 1 | 130 g | 130 g |
| Peso de la carcasa de PLA | 1 | 200 g | 200 g |
| **Total de componentes** | | | **505 g** |


## Soporte del robot (segunda base)

| Componente | Cantidad | Peso unitario estimado | Peso total |
|---|---:|---:|---:|
| Servo MG996R 360° | 2 | 55 g | 110 g |
| ESP32 DevKit | 1 | 10 g | 10 g |
| Sensor ultrasónico HC-SR04 | 1 | 8 g | 8 g |
| Portapilas 4×AA NiMH (2800 mAh) | 1 | 130 g | 130 g |
| Peso de la carcasa de PLA rellena (0.1 X 0.15 X 0.01) | 1 | 180 g | 180 g |
| **Total de componentes** | | | **438 g** |


# MEDIDAS:

| Componente | Cantidad | Dimensiones aproximadas |
|---|---:|---|
| Servo MG996R 360° | 3 | 40,7 × 19,7 × 42,9 mm |
| ESP32 DevKit | 1 | 55 × 28 mm |
| Sensor ultrasónico HC-SR04 | 1 | 45 × 20 × 15 mm |
| Portapilas 4×AA (2×2 o plano) | 1 | 58 × 62 × 16 mm (plano) / 58 × 32 × 30 mm (2×2) |
| brazos PLA (60 g) | 2 | (0.2 x 0.02 x 0.03) |


# CIRCUITO BASE: 

<img width="1423" height="1818" alt="esquematico_1_bb" src="https://github.com/user-attachments/assets/88dfe178-2947-4a02-83bb-5b8df8392401" />

# CIRCUITO SOPORTE:

<img width="1672" height="2270" alt="esquematico_2_bb" src="https://github.com/user-attachments/assets/ca41721b-c29b-4622-841e-55ffe0acec0a" />


# VIDEO SIMULACIÓN: 
https://github.com/user-attachments/assets/e7b172c3-d4eb-400a-bb99-c79db4da110a
