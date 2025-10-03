# Paso 1: Elegir una imagen base.
# Usaremos una imagen oficial de Node.js, versión 18 (LTS - Long Term Support).
# Es una base ligera y optimizada para ejecutar aplicaciones Node.
FROM node:18-alpine

# Paso 2: Establecer el directorio de trabajo dentro del contenedor.
# Todas las acciones posteriores se ejecutarán desde esta ruta.
WORKDIR /usr/src/app

# Paso 3: Copiar los archivos de definición de dependencias.
# Copiamos package.json Y package-lock.json. El asterisco (*) se encarga de ambos.
# Hacemos esto PRIMERO para aprovechar la caché de capas de Docker.
# Si estos archivos no cambian, Docker no volverá a instalar las dependencias.
COPY package*.json ./

# Paso 4: Instalar las dependencias del proyecto.
# npm ci es a menudo preferido en entornos de producción porque usa
# package-lock.json para instalaciones exactas y es más rápido.
# Pero npm install también funciona perfectamente.
RUN npm install

# Paso 5: Copiar el resto del código fuente de la aplicación.
# El "." significa "copia todo desde el directorio actual (dashboard-app)
# al directorio de trabajo actual dentro del contenedor (/usr/src/app)".
COPY . .

# Paso 6: Exponer el puerto que nuestra aplicación usará.
# Esto es más bien una documentación para quien use la imagen.
# El mapeo real de puertos se hace en docker-compose.yml.
EXPOSE 3000

# Paso 7: Definir el comando por defecto para ejecutar cuando el contenedor se inicie.
# Esto ejecutará el script "start" que definimos en nuestro package.json.
CMD ["npm", "run", "start"]
