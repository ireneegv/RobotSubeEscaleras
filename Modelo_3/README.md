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
| Portapilas 4×AA alcalinas (6,0 V nominales, ~2200 mAh) | 2 | - | - |

### Selección y cálculo de la batería

Para alimentar cada módulo del robot se ha seleccionado un **portapilas de 4 pilas AA alcalinas (1,5 V – ~2000–2500 mAh)** conectadas en serie.

La elección se justifica en tres criterios técnicos:

- **1. Tensión de alimentación ($6{,}0\ \text{V}$ nominales):** Al conectar 4 pilas alcalinas de $1{,}5\ \text{V}$ en serie obtenemos $4 \times 1{,}5\ \text{V} = 6{,}0\ \text{V}$ nominales (hasta $\sim 6{,}4\ \text{V}$ recién estrenadas). Este voltaje entra dentro del rango operativo de los servos **MG996R** ($4{,}8\text{ V} - 7{,}2\ \text{V}$), permitiendo alcanzar su par máximo ($\sim 11{,}0\ \text{kg·cm}$ / $550\ \text{g}$ en la punta de un brazo de $20\ \text{cm}$), y alimenta directamente al **ESP32 DevKit** a través del pin `VIN` ($4{,}5\text{ V} - 12\ \text{V}$). Para proteger el sensor ultrasónico clásico **HC-SR04** ($5\ \text{V}$), se añade un **diodo `1N4007`** en serie con su pin `VCC` ($\sim 5{,}3\ \text{V}$) y un **divisor de tensión** ($1\ \text{k}\Omega + 2\ \text{k}\Omega$) en el pin `ECHO` para proteger los pines de $3{,}3\ \text{V}$ de la ESP32.

- **2. Corriente de consumo y tasa de descarga ($C$):** En el módulo principal (3 servos en funcionamiento simultáneo y 1 ESP32, sin sensor ultrasónico), las corrientes de trabajo ($I_t$) y de pico en arranque ($I_{dis}$) son:
  - **Corriente de pico en arranque:** $I_{dis} = I_a \cdot 3 + I_b = 2{,}0 \cdot 3 + 0{,}5 = \mathbf{6{,}5\ \text{A}}$
  - **Corriente continua de trabajo:** $I_t = I_m \cdot 3 + I_b = 0{,}5 \cdot 3 + 0{,}5 = \mathbf{2{,}0\ \text{A}}$
  - **Relación pico / nominal:** $I_{dis} / I_t = 6{,}5 / 2{,}0 = \mathbf{3{,}25}$
  - **Tasa de descarga con capacidad de referencia de $2200\ \text{mAh}$ ($2{,}2\ \text{Ah}$):** descarga continua de $2{,}0 / 2{,}2 \approx \mathbf{0{,}91\text{C}}$ y descarga en pico de $6{,}5 / 2{,}2 \approx \mathbf{2{,}95\text{C}}$.

- **3. Autonomía estimada:** $\text{Autonomía teórica} = \frac{2{,}2\ \text{Ah}}{2{,}0\ \text{A}} = \mathbf{1{,}10\ \text{h}}$ ($66\ \text{minutos}$). En condiciones reales de operación con ciclos de carga al subir peldaños ($\sim 1{,}2 - 1{,}5\ \text{Ah}$ útiles en alcalinas bajo alta descarga), la previsión ronda entre **45 y 60 minutos** de movimiento exigente (y hasta $\sim 2\ \text{horas}$ con uso intermitente).

# PESOS APROXIMADOS: 

## Base del robot

| Componente | Cantidad | Peso unitario estimado | Peso total |
|---|---:|---:|---:|
| Servo MG996R 360° | 3 | 55 g | 165 g |
| ESP32 DevKit | 1 | 10 g | 10 g |
| Portapilas 4×AA alcalinas (~2200 mAh) | 1 | 100 g | 100 g |
| Peso de la carcasa de PLA | 1 | 200 g | 200 g |
| **Total de componentes** | | | **475 g** |


## Soporte del robot (segunda base)

| Componente | Cantidad | Peso unitario estimado | Peso total |
|---|---:|---:|---:|
| Servo MG996R 360° | 2 | 55 g | 110 g |
| ESP32 DevKit | 1 | 10 g | 10 g |
| Sensor ultrasónico HC-SR04 | 1 | 8 g | 8 g |
| Portapilas 4×AA alcalinas (~2200 mAh) | 1 | 100 g | 100 g |
| Peso de la carcasa de PLA rellena (0.1 X 0.15 X 0.01) | 1 | 180 g | 180 g |
| **Total de componentes** | | | **408 g** |


# MEDIDAS:

| Componente | Cantidad | Dimensiones aproximadas |
|---|---:|---|
| Servo MG996R 360° | 5 | 40,7 × 19,7 × 42,9 mm |
| ESP32 DevKit | 2 | 55 × 28 mm |
| Sensor ultrasónico HC-SR04 | 1 | 45 × 20 × 15 mm |
| Portapilas 4×AA (2×2 o plano) | 2 | 58 × 62 × 16 mm (plano) / 58 × 32 × 30 mm (2×2) |
| Brazos PLA (60 g) | 2 | 0,2 × 0,02 × 0,03 m |


# CIRCUITO BASE: 

<img width="1423" height="1818" alt="esquematico_1_bb" src="https://github.com/user-attachments/assets/88dfe178-2947-4a02-83bb-5b8df8392401" />

# CIRCUITO SOPORTE:

<img width="1672" height="2270" alt="esquematico_2_bb" src="https://github.com/user-attachments/assets/ca41721b-c29b-4622-841e-55ffe0acec0a" />


# VIDEO SIMULACIÓN: 
https://github.com/user-attachments/assets/e7b172c3-d4eb-400a-bb99-c79db4da110a

# VIDEO: 


https://github.com/user-attachments/assets/31dec757-7490-4354-b773-b1b88d65a536


https://github.com/user-attachments/assets/f3f985ac-e9cf-4c78-a536-13a3fb463bdd


https://github.com/user-attachments/assets/8354764e-fad1-4b4d-9e0a-f159a48c13a8


https://github.com/user-attachments/assets/09aec97a-dcec-4bb0-ab9c-2d20b29d7d29




