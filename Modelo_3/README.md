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

**Batería:** el cálculo de la tensión, la capacidad y la tasa de descarga, junto con la selección final, está en la carpeta [`Bateria`](./Bateria/).

Para elegir la alimentación (4 pilas AA NiMH de 1,2 V y 2800 mAh en serie = 4,8 V nominales) hemos usado este cálculo para sacar la corriente máxima y la tasa de descarga necesaria, teniendo en cuenta los componentes nombrados anteriormente:

```
Idis = Ia * 3 + Ib + Id = 2,0 * 3 + 0,5 + 0,015 = 6,515 A
It = Im * 3 + Ib + Id = 0,5 * 3 + 0,5 + 0,015 = 2,015 A

C = Idis / It = 6,515 / 2,015 = 3,23325062
```
*(Con una capacidad de 2800 mAh = 2,8 Ah, la descarga continua $I_t$ supone ~0,72C y los picos de arranque $I_{dis}$ ~2,33C, perfectamente soportados por celdas AA NiMH de alta capacidad).*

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


# VIDEO SIMULACIÓN: 
https://github.com/user-attachments/assets/e7b172c3-d4eb-400a-bb99-c79db4da110a
