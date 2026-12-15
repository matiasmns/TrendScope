// Copiá este archivo como secrets.h (en esta misma carpeta) y poné tus valores.
// secrets.h no se sube al repo. Sin secrets.h, el firmware usa valores de ejemplo.
#pragma once
#define TS_AP_PASSWORD "tu-clave-wifi-8-o-mas"   // clave de la red TrendScope-Station
#define TS_ADMIN_PIN   "1234"                    // PIN del panel (calibrar, reiniciar, Wi-Fi)

// Nube (opcional). Sin esto, la estación funciona igual pero no manda datos.
// Generá el token con:  cd web && npm run token -- filomena-01
// (el TOKEN va acá; la línea DEVICE_TOKENS va en web/.env.local y en Vercel)
#define TS_CLOUD_URL    "https://tu-app.vercel.app"   // o http://IP-de-la-MSI:3000 para probar local
#define TS_DEVICE_ID    "filomena-01"
#define TS_DEVICE_TOKEN "pegá-acá-el-token"
