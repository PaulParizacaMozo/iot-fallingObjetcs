# Informe de Configuracion del Acelerómetro y Giroscopio y Platforma IoT

## 1. Introducción
El objetivo de este informe es documentar el proceso seguido para instalar **Docker Engine** y **Docker Compose** en una máquina virtual con **Debian 12** (Bookworm), utilizando el repositorio oficial de Docker para garantizar la obtención de la versión más reciente y estable.

---

## 2. Preparación del sistema
Antes de la instalación se actualizó la lista de paquetes e instalaron las dependencias necesarias:

```bash
sudo apt-get update
sudo apt-get install ca-certificates curl
sudo install -m 0755 -d /etc/apt/keyrings
````

---

## 3. Configuración del repositorio de Docker

### 3.1 Agregar la clave GPG oficial

Se descargó y configuró la clave GPG utilizada para verificar los paquetes:

```bash
sudo curl -fsSL https://download.docker.com/linux/debian/gpg -o /etc/apt/keyrings/docker.asc
sudo chmod a+r /etc/apt/keyrings/docker.asc
```

### 3.2 Agregar el repositorio APT de Docker

Se añadió el repositorio estable de Docker para Debian 12:

```bash
echo \
  "deb [arch=$(dpkg --print-architecture) signed-by=/etc/apt/keyrings/docker.asc] \
  https://download.docker.com/linux/debian \
  $(. /etc/os-release && echo "$VERSION_CODENAME") stable" \
  | sudo tee /etc/apt/sources.list.d/docker.list > /dev/null

sudo apt-get update
```

> **Nota:** En distribuciones derivadas de Debian (por ejemplo, Kali Linux) es posible que sea necesario reemplazar
> `$(. /etc/os-release && echo "$VERSION_CODENAME")` por el *codename* de la versión de Debian correspondiente, como `bookworm`.

---

## 4. Instalación de Docker Engine y Docker Compose

Se instalaron los paquetes principales de Docker y sus complementos:

```bash
sudo apt-get install docker-ce docker-ce-cli containerd.io docker-buildx-plugin docker-compose-plugin
```

El servicio de Docker se inicia automáticamente al finalizar la instalación.
Para verificar su estado se puede usar:

```bash
sudo systemctl status docker
```

En caso de que el servicio no se inicie, se puede arrancar manualmente:

```bash
sudo systemctl start docker
```

---

## 5. Verificación de la instalación

Se ejecutó el contenedor de prueba **hello-world** para confirmar que Docker funciona correctamente:

```bash
sudo docker run hello-world
```

El comando descarga una imagen de prueba, crea un contenedor, imprime un mensaje de confirmación y se detiene.

---

## 6. Ejecución de Docker sin privilegios de superusuario

Inicialmente, al ejecutar comandos de Docker sin `sudo` se obtuvo el error:

```
permission denied while trying to connect to the Docker daemon socket ...
```

Esto se debe a que el grupo `docker` existe pero no incluye al usuario actual.
Para resolverlo:

```bash
sudo usermod -aG docker $USER
```

Luego se cerró la sesión (o se ejecutó `newgrp docker`) para aplicar los cambios.
Finalmente se probó de nuevo:

```bash
docker run hello-world
```

confirmando que ya no es necesario usar `sudo`.

## 7. Configuracion de Dispositivo IoT





## Aplicacion de Monitoreo

<img width="1365" height="695" alt="image" src="https://github.com/user-attachments/assets/179b3708-83cd-4ee1-9e2f-ced3427bf7c0" />

## 8. Conclusión

Con estos pasos se instaló correctamente **Docker Engine** y **Docker Compose** en Debian 12, configurando además los permisos para ejecutar comandos de Docker sin privilegios de superusuario.

