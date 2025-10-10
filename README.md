# Visualización Analítica de Métricas de Acelerómetro y Giroscopio en Tiempo Real

**Autores**

- Braulio Nayap Maldonado Casilla
- Sergio Daniel Mogollon Caceres
- Paul Antony Parizaca Mozo
- Avelino Lupo Condori
- Leon Felipe Davis Coropuna
- Aldo Raul Martinez Choque

Este proyecto implementa una solución integral para la **adquisición, transmisión y visualización en tiempo real** de métricas provenientes de sensores de **acelerómetro y giroscopio** en dispositivos IoT. Los datos son capturados por hardware especializado, transmitidos mediante **MQTT** y presentados en una interfaz web que permite el monitoreo continuo y analítico de las condiciones dinámicas del entorno.

---

## Código de Dispositivos IoT

### **ESP32 + MPU6050 (Acelerómetro y Giroscopio)**

El dispositivo **ESP32** se configura para leer datos de aceleración y rotación a través del sensor **MPU6050**, sincronizar la hora mediante **NTP** y enviar la información a un **broker MQTT** en formato JSON.

- **Configuración de credenciales y parámetros**

  Se definen:

  - Credenciales de **WiFi** y **broker MQTT**.
  - Dirección I2C y parámetros de inicialización para el **MPU6050**.
  - Servidor y zona horaria para sincronización **NTP**.

  ```cpp
  // WiFi
  const char *WIFI_SSID = "wifi";
  const char *WIFI_PASS = "password";

  // MQTT
  const char *MQTT_BROKER = "IP";
  const int   MQTT_PORT   = 1883;
  const char *MQTT_TOPIC  = "esp32/mpu6050";

  // NTP
  const char *ntpServer = "pool.ntp.org";
  const long gmtOffset_sec    = -5 * 3600;
  const int  daylightOffset_sec = 0;

  // Sensor MPU6050
  #include <Wire.h>
  #include <MPU6050.h>
  MPU6050 mpu;
  ```

- **Objetos de comunicación y variables**

  - `espClient` y `mqtt` gestionan la conexión MQTT.
  - `INTERVAL_MS` define el intervalo de envío de datos (ej. 500 ms).
  - Variables para almacenar lecturas de aceleración (`ax, ay, az`) y giro (`gx, gy, gz`).

  ```cpp
  WiFiClient espClient;
  PubSubClient mqtt(espClient);

  unsigned long lastPublish = 0;
  const unsigned long INTERVAL_MS = 500;
  ```

- **Conexión a WiFi**

  El dispositivo intenta conectarse a la red y muestra la **IP local** una vez establecida la conexión.

  ```cpp
  void connectWiFi() {
    Serial.print("Conectando a WiFi");
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    while (WiFi.status() != WL_CONNECTED) {
      delay(500);
      Serial.print(".");
    }
    Serial.print("\nWiFi conectado, IP: ");
    Serial.println(WiFi.localIP());
  }
  ```

- **Sincronización de hora (NTP)**

  Solicita la hora actual a `pool.ntp.org` y espera hasta recibir un **timestamp válido**, necesario para enviar datos con marca de tiempo.

  ```cpp
  void initTime() {
    configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
    Serial.print("Sincronizando NTP");
    time_t now = 0;
    int retries = 0;
    while (now < 1700000000 && retries < 20) {
      delay(500);
      Serial.print(".");
      now = time(nullptr);
      retries++;
    }
    Serial.println("\nHora sincronizada");
  }
  ```

- **Conexión al broker MQTT**

  Configura el servidor MQTT y mantiene la reconexión hasta que el ESP32 esté suscrito.

  ```cpp
  void connectMQTT() {
    mqtt.setServer(MQTT_BROKER, MQTT_PORT);
    Serial.print("Conectando a MQTT");
    while (!mqtt.connected()) {
      String clientId = "ESP32-" + String((uint32_t)ESP.getEfuseMac(), HEX);
      if (mqtt.connect(clientId.c_str())) {
        Serial.println("\nMQTT conectado");
      } else {
        Serial.print(".");
        delay(1000);
      }
    }
  }
  ```

- **Inicialización**

  - Inicia el puerto serial, el sensor MPU6050, WiFi, NTP y MQTT.
  - Se ejecuta una sola vez al encender el dispositivo.

  ```cpp
  void setup() {
    Serial.begin(115200);
    Wire.begin();
    mpu.initialize();
    connectWiFi();
    initTime();
    connectMQTT();
  }
  ```

- **Función principal**

  1. Revisa y reconecta WiFi/MQTT si es necesario.
  2. Cada intervalo definido:
     - Lee **aceleración** (`ax, ay, az`) y **giroscopio** (`gx, gy, gz`).
     - Obtiene la **hora actual en milisegundos**.
     - Crea un mensaje JSON con las variables.
     - Publica el mensaje en el **tópico MQTT** configurado.

  ```cpp
  void loop() {
    if (WiFi.status() != WL_CONNECTED) connectWiFi();
    if (!mqtt.connected()) connectMQTT();
    mqtt.loop();

    unsigned long nowMs = millis();
    if (nowMs - lastPublish >= INTERVAL_MS) {
      lastPublish = nowMs;

      mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);

      unsigned long ts = (unsigned long)time(nullptr) * 1000UL;
      char payload[256];
      snprintf(payload, sizeof(payload),
        "{\"ax\":%d,\"ay\":%d,\"az\":%d,\"gx\":%d,\"gy\":%d,\"gz\":%d,\"ts\":%lu}",
        ax, ay, az, gx, gy, gz, ts);

      if (mqtt.publish(MQTT_TOPIC, payload)) {
        Serial.print("Publicado: ");
        Serial.println(payload);
      } else {
        Serial.println("Error publicando en MQTT");
      }
    }
  }
  ```

- **Ejecución**

  El mensaje publicado tiene la siguiente estructura:

  ```json
  { "ax": 123, "ay": -456, "az": 789, "gx": 12, "gy": -34, "gz": 56, "ts": 1706482000000 }
  ```

  - **ax, ay, az**: aceleración en los tres ejes (raw o en g).
  - **gx, gy, gz**: velocidad angular en los tres ejes (raw o en °/s).
  - **ts**: marca de tiempo en milisegundos desde 1970 (UNIX epoch).

---

## MQTT

El protocolo **MQTT** es el puente de comunicación entre los **dispositivos IoT** y el **servidor web/dashboard**.

- **Dispositivos** (por ejemplo, ESP32 + MPU6050):

  - Publican mensajes en un _topic_ (`esp32/mpu6050`).
  - Los mensajes contienen datos en formato JSON: aceleración, giro, timestamp, etc.

- **Broker MQTT**:

  - Es el “centro de mensajes” (puede ser Mosquitto, EMQX, etc.).
  - Recibe las publicaciones de los nodos IoT y las distribuye a todos los clientes suscritos a los mismos _topics_.

- **Servidor Node.js**:

  - Se **suscribe** al _topic_ para recibir las lecturas.
  - Procesa los datos y los envía en tiempo real a los navegadores mediante **Socket.IO** (websockets).
  - Ofrece una **API HTTP** para consultar lecturas históricas.

Esto permite que el dashboard muestre las mediciones **en vivo**, sin que el navegador tenga que estar preguntando constantemente.

---

## Servidor

- **Configuración MQTT**

  - URL del broker MQTT (puede ser un contenedor Docker o IP local).
  - Credenciales de usuario/contraseña (si el broker las requiere).
  - _Topic_ al que el servidor se suscribe para recibir los datos de los sensores.

  ```js
  const MQTT_URL = process.env.MQTT_URL || "mqtt://mqtt-broker:1883";
  const MQTT_USER = process.env.MQTT_USER || "";
  const MQTT_PASS = process.env.MQTT_PASS || "";
  const MQTT_TOPIC = process.env.MQTT_TOPIC || "esp32/mpu6050";
  ```

- **Creación del servidor HTTP y Socket.IO**

  - **app**: instancia de Express para manejar las rutas HTTP.
  - **server**: servidor HTTP que también usará Socket.IO.
  - **io**: instancia de Socket.IO que permite emitir eventos en tiempo real.

  ```js
  const app = express();
  const server = http.createServer(app);
  const io = new SocketIOServer(server, { cors: { origin: "*" } });
  ```

- **Memoria de lecturas**

  - Guarda hasta **200 lecturas recientes** en memoria.
  - Si se excede el límite, elimina la más antigua (`shift()`).

  ```js
  const MAX_READINGS = 200;
  const readings = []; // { ts, ax, ay, az, gx, gy, gz, raw }
  const pushReading = (r) => {
    readings.push(r);
    if (readings.length > MAX_READINGS) readings.shift();
  };
  ```

- **Conexión al broker MQTT**

  Crea un cliente que se conecta al broker con las credenciales configuradas.

  ```js
  const mqttClient = mqtt.connect(MQTT_URL, {
    username: MQTT_USER || undefined,
    password: MQTT_PASS || undefined,
  });
  ```

- **Eventos de MQTT**

  - Al conectarse, se **suscribe al topic** para recibir mensajes de los sensores.

    ```js
    mqttClient.on("connect", () => {
      console.log("[MQTT] Conectado a", MQTT_URL);
      mqttClient.subscribe(MQTT_TOPIC, (err) => {
        if (err) console.error("[MQTT] Error suscripción:", err.message);
        else console.log(`[MQTT] Suscrito a ${MQTT_TOPIC}`);
      });
    });
    ```

  - Maneja errores de conexión.

    ```js
    mqttClient.on("error", (err) =>
      console.error("[MQTT] Error:", err.message)
    );
    ```

  - Cada vez que llega un mensaje:

    1. Lo **parsea** como JSON.
    2. Valida los campos (`ax`, `ay`, `az`, `gx`, `gy`, `gz`, `ts`).
    3. Lo guarda en `readings`.
    4. Lo **emite por websockets** a todos los navegadores conectados.

    ```js
    mqttClient.on("message", (_topic, payload) => {
      try {
        const data = JSON.parse(payload.toString());
        const reading = {
          ts: Number.isFinite(data.ts) ? data.ts : Date.now(),
          ax: typeof data.ax === "number" ? data.ax : null,
          ay: typeof data.ay === "number" ? data.ay : null,
          az: typeof data.az === "number" ? data.az : null,
          gx: typeof data.gx === "number" ? data.gx : null,
          gy: typeof data.gy === "number" ? data.gy : null,
          gz: typeof data.gz === "number" ? data.gz : null,
          raw: data,
        };
        pushReading(reading);
        io.emit("reading", reading); // broadcast en tiempo real
      } catch (e) {
        console.warn("[MQTT] Mensaje inválido:", payload.toString());
      }
    });
    ```

- **Rutas HTTP**

  - Sirve los archivos estáticos del directorio `public` (HTML, JS, CSS del dashboard).
  - API `/api/readings`: devuelve las últimas lecturas en formato JSON (útil para histórico o debug).

  ```js
  app.use(express.static(path.join(__dirname, "public")));
  app.get("/api/readings", (_req, res) => res.json(readings));
  ```

- **Inicio del servidor**

  - Levanta el servidor en el puerto 3000 (por defecto).
  - Muestra la URL para acceder al dashboard.

  ```js
  const PORT = process.env.PORT || 3000;
  server.listen(PORT, () => {
    console.log(`Dashboard en  http://localhost:${PORT}`);
  });
  ```

---

## **Ejecución**

### Ejecución local

1. **Clonar el repositorio**

   ```bash
   git clone https://github.com/PaulParizacaMozo/iot-fallingObjetcs.git
   cd iot-fallingObjetcs
   ```

2. **Instalar dependencias**

   ```bash
   npm install
   ```

3. **Configurar variables de entorno**

   - Crear un archivo `.env` o exportar variables antes de iniciar:

     ```bash
     export MQTT_URL=mqtt://<IP_BROKER>:1883
     export MQTT_TOPIC=esp32/mpu6050
     ```

   - Si el broker corre en tu LAN, reemplaza `<IP_BROKER>` con su dirección.

4. **Iniciar el servidor**

   ```bash
   npm run start
   ```

   El dashboard estará disponible en [http://localhost:3000](http://localhost:3000)

### Despliegue con **Docker Compose**

La solución incluye un `Dockerfile` para el servidor **Node.js** y un `docker-compose.yml` que levanta automáticamente **dos servicios** dentro de una misma red:

- **`mqtt-broker`** → Broker MQTT basado en **Eclipse Mosquitto**.
- **`iot-dashboard`** → Servidor **Node.js/Socket.IO** que sirve el dashboard web y retransmite las lecturas.

#### Pasos

1. **Ubicarse en la carpeta raíz del proyecto**

   ```bash
   cd iot-fallingObjetcs
   ```

2. **Construir e iniciar los contenedores**

   ```bash
   docker compose up --build
   ```

3. **Acceder a los servicios**

   - **Dashboard web:** [http://localhost:3000](http://localhost:3000)
   - **Broker MQTT (para ESP32):**
     `mqtt://<IP_HOST>:1883`
     _(o `mqtt://mqtt-broker:1883` si se conecta desde otro contenedor en la misma red Docker)_

---

## Dashboard

Una vez iniciado el **dashboard** (localmente o en Docker), conecta el dispositivo IoT para comenzar a recibir y visualizar los datos en tiempo real.

### Conexión de dispositivos

- **ESP32 + MPU6050**
  Dispositivo midiendo aceleración y velocidad angular, y enviando los datos por MQTT.

### Visualización en tiempo real

Después de que el dispositivo esté conectado y publicando datos, el dashboard web mostrará las métricas de manera continua:

- **Lecturas de aceleración y giro**
  Visualización gráfica y tabular de los valores recibidos en tiempo real.

---

# Cálculo Analítico de la Altura de Caída mediante Acelerómetro y Giroscopio

El núcleo de este proyecto es la **estimación precisa de la altura de caída de un objeto** utilizando datos de aceleración y velocidad angular obtenidos en tiempo real por el sensor **MPU6050**. Esta solución aborda el problema de determinar la altura desde la que cae un objeto, sin necesidad de sistemas ópticos o sensores de distancia, empleando únicamente la información de movimiento capturada por el dispositivo IoT.

## Fundamento Matemático del Cálculo de Altura de Caída

El cálculo de la **altura de caída** se basa en la física clásica del movimiento rectilíneo uniformemente acelerado y en la integración numérica de señales discretas provenientes del acelerómetro.

### 1. Ecuación de Movimiento

La posición vertical \(h(t)\) de un objeto en caída libre se expresa como:

$$
h(t) = h_0 + v_0 t + \frac{1}{2} a t^2
$$

Donde:
- \( h_0 \): altura inicial (m)  
- \( v_0 \): velocidad inicial (m/s), normalmente \( v_0 = 0 \)  
- \( a \): aceleración (m/s²), idealmente \( a = -g \) (gravedad)  
- \( t \): tiempo de caída (s)  

Si el objeto parte del reposo y desde \( h_0 = 0 \):

$$
h(t) = \frac{1}{2} a t^2
$$

### 2. Integración Numérica de Datos Discretos

El acelerómetro entrega muestras discretas \(a_i\) en instantes \(t_i\). Para obtener la velocidad y posición, se aplica integración numérica:

#### a) Velocidad instantánea

$$
v_{i+1} = v_i + a_i \cdot \Delta t
$$

Donde \(\Delta t = t_{i+1} - t_i\).

#### b) Posición (altura) acumulada

$$
h_{i+1} = h_i + v_i \cdot \Delta t + \frac{1}{2} a_i \cdot (\Delta t)^2
$$

Este método se conoce como **integración por Euler** y es adecuado para señales discretas de sensores.

### 3. Aceleración Promedio

Si la aceleración es aproximadamente constante durante la caída:

$$
a_{\text{prom}} = \frac{1}{N} \sum_{i=1}^{N} a_i
$$

La altura se estima como:

$$
h = \frac{1}{2} a_{\text{prom}} t^2
$$

### 4. Corrección por Orientación

Si el objeto rota, el acelerómetro mide la aceleración en el sistema de referencia del objeto. El giroscopio permite calcular la matriz de rotación \(R(t)\) y transformar la aceleración al eje vertical global:

$$
\vec{a}_{\text{global}} = R(t) \cdot \vec{a}_{\text{sensor}}
$$

Donde \(R(t)\) se obtiene integrando la velocidad angular \(\vec{\omega}\):

$$
R(t+\Delta t) = R(t) \cdot \exp([\vec{\omega}] \Delta t)
$$

### 5. Ejemplo Numérico

Suponga 4 muestras:

| \( a_i \) (m/s²) | \( t_i \) (s) |
|------------------|---------------|
| -9.5             | 0.00          |
| -9.7             | 0.10          |
| -9.8             | 0.20          |
| -9.6             | 0.30          |


- Promedio de aceleración:

$$
a_{\text{prom}} = \frac{-9.5 - 9.7 - 9.8 - 9.6}{4} = -9.65 \, \text{m/s}^2
$$

- Tiempo de caída:

$$
t = 0.30 \, \text{s}
$$

- Altura estimada:

$$
h = \frac{1}{2} \cdot 9.65 \cdot (0.3)^2 \approx 0.433 \, \text{m}
$$


### 6. Error y Ruido

El error acumulado por integración depende de:
- Precisión temporal (\(\Delta t\))  
- Ruido del sensor (\(a_i\))  
- Calibración y compensación de gravedad  

Se recomienda aplicar filtros (media móvil, Kalman) para mejorar la estimación.

**En resumen:**  
El sistema resuelve el problema de estimar la altura de caída aplicando integración numérica sobre datos discretos de aceleración, corrigiendo por orientación con el giroscopio, y empleando fundamentos matemáticos de la física clásica y álgebra de matrices para obtener resultados precisos en tiempo real.

## Fundamento Matemático de la Detección de Caída en main.ino

La detección de caída en el archivo `main.ino` se basa en el análisis de las magnitudes de aceleración y velocidad angular obtenidas del sensor IMU (LSM6DS3). El algoritmo implementa criterios umbral para identificar eventos de caída, utilizando las siguientes fórmulas:

### 1. Magnitud de la Aceleración Total

La aceleración total ($a_{\text{total}}$) se calcula como la norma euclidiana de los componentes de aceleración en los tres ejes ($a_x, a_y, a_z$):

$$
a_{\text{total}} = \sqrt{a_x^2 + a_y^2 + a_z^2}
$$

Donde:
- $a_x, a_y, a_z$: aceleraciones medidas por el IMU en los ejes X, Y y Z (en m/s²).

### 2. Magnitud de la Velocidad Angular Total

La velocidad angular total ($g_{\text{total}}$) se calcula de manera análoga, como la norma euclidiana de los componentes de velocidad angular ($g_x, g_y, g_z$):

$$
g_{\text{total}} = \sqrt{g_x^2 + g_y^2 + g_z^2}
$$

Donde:
- $g_x, g_y, g_z$: velocidades angulares medidas por el IMU en los ejes X, Y y Z (en °/s).

### 3. Criterio de Detección de Caída

El evento de caída se detecta si se cumplen simultáneamente los siguientes criterios umbral:

$$
a_{\text{total}} < 2.0 \quad (\text{m/s}^2)
$$

$$
g_{\text{total}} > 200.0 \quad (\text{°/s})
$$

Es decir, se considera que el objeto está en caída si la aceleración total es significativamente menor que la gravedad (indicando pérdida de soporte) y la velocidad angular es alta (indicando movimiento brusco o rotación).

### 4. Implementación en Código

En el código, la lógica se expresa como:

```cpp
if (aTotal < 2.0 && gTotal > 200.0) {
  cayo = 1;
  // ...acciones de notificación...
} else {
  cayo = 0;
}
```

Donde:
- `aTotal` corresponde a $a_{\text{total}}$
- `gTotal` corresponde a $g_{\text{total}}$
- `cayo` indica el estado de caída (1 = caída detectada, 0 = no caída)

---

## Resultados

La solución propuesta fue validada mediante pruebas controladas, donde el dispositivo IoT equipado con acelerómetro y giroscopio fue sometido a eventos de caída y reposo. El sistema demostró una **detección precisa y en tiempo real** de la caída, así como la correcta notificación y registro de los estados en el servidor desplegado en Google Cloud.

Durante la prueba, se observaron los siguientes comportamientos:

1. **Detección de caída y activación visual**

   Al producirse una caída, el algoritmo detectó el evento mediante los umbrales definidos en las magnitudes de aceleración y velocidad angular. Inmediatamente, el dispositivo encendió los LEDs en color rojo como señal visual de la detección. Este cambio de estado fue registrado y transmitido al servidor en la nube, quedando reflejado en el dashboard de telemetría.

   ![](images/fall.png)

2. **Retorno al estado original**

   Aproximadamente un segundo después de la caída, el dispositivo apagó los LEDs y volvió a su estado de reposo. Este cambio también fue registrado y notificado al servidor, permitiendo el monitoreo continuo y la trazabilidad de los eventos.

   ![](images/off.png)

3. **Registro en la instancia de Google Cloud**

   Cada transición de estado (caída detectada y retorno a reposo) fue publicada vía MQTT y almacenada en la instancia de máquina virtual de Google Cloud, asegurando la persistencia y disponibilidad de los datos para análisis posterior.

4. **Visualización en el dashboard**

   El dashboard web mostró en tiempo real las métricas de velocidad, aceleración y estado del dispositivo, permitiendo observar claramente los picos de aceleración y velocidad angular durante la caída, así como la activación y desactivación del indicador visual.

   ![](images/dashboard.png)

## Conclusión

El proyecto desarrollado integra de manera efectiva hardware IoT, algoritmos matemáticos y servicios en la nube para la **detección, registro y visualización en tiempo real de eventos de caída**. Utilizando acelerómetros y giroscopios, se logra identificar caídas mediante criterios físicos precisos, calcular la altura de caída aplicando integración numérica y corregir la orientación del objeto con datos del giroscopio.
