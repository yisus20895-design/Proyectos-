#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_FT6206.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <WiFiClientSecure.h>
#include <TJpg_Decoder.h>
#include <SPIFFS.h>
#include <FS.h>

#include <mbedtls/base64.h>
#include <mbedtls/sha256.h>
#include <esp_system.h>

// ==========================================
// OBJETOS
// ==========================================

Adafruit_FT6206 ts = Adafruit_FT6206();
Adafruit_ILI9341 tft(5, 2, 4);

// ==========================================
// PINES
// ==========================================

#define TFT_CS 5
#define TFT_DC 2
#define TFT_RST 4

#define TFT_MOSI 23
#define TFT_MISO 19
#define TFT_SCK 18

#define TOUCH_SDA 21
#define TOUCH_SCL 22

// ==========================================
// COLORES
// ==========================================

uint16_t fondo;
uint16_t verde;

// ==========================================
// SPOTIFY - PKCE
// ==========================================

const char* CLIENT_ID =
    "cb1dc2b992a1412e8b99651ce4da62fd";

const char* REDIRECT_URI =
    "http://127.0.0.1:8888/callback";

String codigoVerificador;
String estadoOAuth;
String codigoAutorizacion;
String accessToken;
String refreshToken;

bool tokenObtenido = false;

// ==========================================
// CONSULTA AUTOMATICA
// ==========================================

unsigned long ultimaConsultaSpotify = 0;
const unsigned long intervaloSpotify = 5000;

unsigned long ultimoTickProgreso = 0;

// ==========================================
// PORTADAS
// ==========================================

String urlPortadaActual = "";

const char* ARCHIVO_PORTADA = "/portada.jpg";
const char* ARCHIVO_TEMPORAL = "/portada.tmp";

const int PORTADA_X = 15;
const int PORTADA_Y = 55;
const int PORTADA_ANCHO = 120;
const int PORTADA_ALTO = 120;

bool dibujarBloqueJPEG(
    int16_t x,
    int16_t y,
    uint16_t ancho,
    uint16_t alto,
    uint16_t* bitmap
);

// ==========================================
// CANCIONES DE PRUEBA
// ==========================================

struct Cancion {
    String titulo;
    String artista;
    int duracion;
};

Cancion cancionActual;

String nombreCancion = "Otherside";
String nombreArtista = "Red Hot Chili Peppers";

String canciones[] = {
    "Another Brick in the Wall Part 2",
    "Otherside",
    "Paranoid"
};

String artistas[] = {
    "Pink Floyd",
    "Red Hot Chili Peppers",
    "Black Sabbath"
};

int duraciones[] = {238, 222, 168};

int totalCanciones = 3;
int indiceCancion = 1;

int duracion = 222;
int tiempoActual = 0;
int progresoAnterior = 0;

bool reproduciendo = true;
bool toqueAnterior = false;

unsigned long ultimaActualizacion = 0;

// ==========================================
// PROTOTIPOS
// ==========================================

void actualizarCancion(String cancion, String artista, int duracionNueva);
void mostrarTiempo(int segundos);
void mostrarDuracion(int segundos);
int textoLargo(String texto, int x, int y, int anchoMax);

void controles();
void actualizarIcono();
void actualizarBarra();
void mostrarPortada(int indice);
void cambiarCancion(int direccion);
void detectarToque();
void cargarCancionPrueba(int indice);
void actualizarProgreso(int segundos);

void conectarWiFi();
void probarHTTP();
void probarJSON();

String base64UrlEncode(const uint8_t* datos, size_t longitud);
String codificarURL(const String& texto);
void iniciarAutorizacionSpotify();

void recibirAutorizacionSpotify();
void intercambiarCodigoPorToken();
void obtenerCancionSpotify();

bool ejecutarComandoSpotify(String endpoint, const char* metodo);
void controlarPlayPauseSpotify();

bool descargarPortada(String url);
void dibujarPortadaGuardada();

// ==========================================
// DIBUJAR BLOQUES JPEG
// ==========================================

bool dibujarBloqueJPEG(
    int16_t x,
    int16_t y,
    uint16_t ancho,
    uint16_t alto,
    uint16_t* bitmap
) {

    int izquierda = max((int)x, PORTADA_X);
    int arriba = max((int)y, PORTADA_Y);

    int derecha = min(
        (int)x + (int)ancho,
        PORTADA_X + PORTADA_ANCHO
    );

    int abajo = min(
        (int)y + (int)alto,
        PORTADA_Y + PORTADA_ALTO
    );

    if (izquierda >= derecha || arriba >= abajo) {
        return true;
    }

    for (int fila = arriba; fila < abajo; fila++) {

        int desplazamientoY = fila - y;
        int desplazamientoX = izquierda - x;

        uint16_t* inicio =
            bitmap + desplazamientoY * ancho + desplazamientoX;

        tft.drawRGBBitmap(
            izquierda,
            fila,
            inicio,
            derecha - izquierda,
            1
        );
    }

    return true;
}

// ==========================================
// DIBUJAR PORTADA GUARDADA EN SPIFFS
// ==========================================

void dibujarPortadaGuardada() {

    if (!SPIFFS.exists(ARCHIVO_PORTADA)) {
        Serial.println("No hay portada guardada.");
        return;
    }

    tft.fillRect(
        PORTADA_X,
        PORTADA_Y,
        PORTADA_ANCHO,
        PORTADA_ALTO,
        ILI9341_BLACK
    );

    TJpgDec.setJpgScale(2);
    TJpgDec.setCallback(dibujarBloqueJPEG);

    Serial.println("Dibujando portada desde SPIFFS...");

    bool resultado = TJpgDec.drawFsJpg(
        PORTADA_X,
        PORTADA_Y,
        ARCHIVO_PORTADA
    );

    if (resultado) {
        Serial.println("Portada dibujada correctamente.");
    } else {
        Serial.println("Error al dibujar JPEG.");
    }
}

// ==========================================
// DESCARGAR PORTADA A SPIFFS
// ==========================================

bool descargarPortada(String url) {

    if (url.length() == 0) {
        Serial.println("No hay URL de portada.");
        return false;
    }

    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("No hay WiFi.");
        return false;
    }

    if (url == urlPortadaActual &&
        SPIFFS.exists(ARCHIVO_PORTADA)) {

        Serial.println("Esta portada ya esta guardada.");
        return true;
    }

    Serial.println();
    Serial.println("================================");
    Serial.println("DESCARGANDO PORTADA...");
    Serial.println("================================");

    WiFiClientSecure cliente;
    cliente.setInsecure();

    HTTPClient http;
    http.setTimeout(20000);

    if (!http.begin(cliente, url)) {
        Serial.println("No se pudo iniciar la descarga.");
        return false;
    }

    int respuestaHTTP = http.GET();

    Serial.print("Respuesta HTTP: ");
    Serial.println(respuestaHTTP);

    if (respuestaHTTP != HTTP_CODE_OK) {
        http.end();
        return false;
    }

    int tamanio = http.getSize();

    Serial.print("Tamanio JPEG: ");
    Serial.println(tamanio);

    if (tamanio > 180000) {
        Serial.println("La imagen supera el limite permitido.");
        http.end();
        return false;
    }

    if (SPIFFS.exists(ARCHIVO_TEMPORAL)) {
        SPIFFS.remove(ARCHIVO_TEMPORAL);
    }

    File archivo = SPIFFS.open(ARCHIVO_TEMPORAL, FILE_WRITE);

    if (!archivo) {
        Serial.println("No se pudo crear el archivo temporal.");
        http.end();
        return false;
    }

    WiFiClient* flujo = http.getStreamPtr();

    uint8_t buffer[1024];

    size_t recibidos = 0;

    unsigned long inicio = millis();

    while (
        (http.connected() || flujo->available()) &&
        (tamanio <= 0 || recibidos < (size_t)tamanio) &&
        millis() - inicio < 20000
    ) {

        size_t disponibles = flujo->available();

        if (disponibles > 0) {

            size_t cantidad = min(
                disponibles,
                sizeof(buffer)
            );

            if (tamanio > 0) {
                cantidad = min(
                    cantidad,
                    (size_t)tamanio - recibidos
                );
            }

            int leidos = flujo->readBytes(buffer, cantidad);

            if (leidos > 0) {

                size_t escritos = archivo.write(
                    buffer,
                    leidos
                );

                recibidos += escritos;

                if (escritos != (size_t)leidos) {
                    Serial.println("Error escribiendo en SPIFFS.");
                    break;
                }
            }

        } else {

            delay(2);
        }

        yield();
    }

    archivo.close();
    http.end();

    Serial.print("Bytes guardados: ");
    Serial.println(recibidos);

    if (recibidos == 0 ||
        (tamanio > 0 && recibidos != (size_t)tamanio)) {

        Serial.println("Descarga incompleta.");

        SPIFFS.remove(ARCHIVO_TEMPORAL);

        return false;
    }

    if (SPIFFS.exists(ARCHIVO_PORTADA)) {
        SPIFFS.remove(ARCHIVO_PORTADA);
    }

    if (!SPIFFS.rename(
        ARCHIVO_TEMPORAL,
        ARCHIVO_PORTADA
    )) {

        Serial.println("Error reemplazando la portada.");

        SPIFFS.remove(ARCHIVO_TEMPORAL);

        return false;
    }

    urlPortadaActual = url;

    dibujarPortadaGuardada();

    Serial.println("PORTADA GUARDADA CORRECTAMENTE.");
    Serial.println("================================");

    return true;
}

// ==========================================
// CONECTAR A WIFI
// ==========================================

void conectarWiFi() {

    const char* ssid = "Wokwi-GUEST";
    const char* password = "";

    Serial.println();
    Serial.println("Conectando a WiFi...");

    WiFi.begin(ssid, password);

    unsigned long inicioConexion = millis();

    while (
        WiFi.status() != WL_CONNECTED &&
        millis() - inicioConexion < 15000
    ) {

        delay(500);
        Serial.print(".");
    }

    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {

        Serial.println("WiFi conectado.");

        Serial.print("Direccion IP: ");
        Serial.println(WiFi.localIP());

    } else {

        Serial.println("No se pudo conectar a WiFi.");
    }
}

// ==========================================
// PROBAR HTTP
// ==========================================

void probarHTTP() {

    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("No hay conexion WiFi.");
        return;
    }

    HTTPClient http;

    Serial.println("Realizando solicitud HTTP...");

    http.setTimeout(10000);
    http.begin("https://example.com");

    int codigoRespuesta = http.GET();

    if (codigoRespuesta > 0) {

        Serial.print("Codigo HTTP: ");
        Serial.println(codigoRespuesta);

    } else {

        Serial.print("Error HTTP: ");
        Serial.println(http.errorToString(codigoRespuesta));
    }

    http.end();
}

// ==========================================
// PROBAR JSON
// ==========================================

void probarJSON() {

    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("No hay conexion WiFi.");
        return;
    }

    HTTPClient http;

    Serial.println("RECIBIENDO JSON...");

    http.setTimeout(10000);

    http.begin("https://jsonplaceholder.typicode.com/users");

    int codigoRespuesta = http.GET();

    if (codigoRespuesta == 200) {

        String respuesta = http.getString();

        JsonDocument documento;

        DeserializationError error =
            deserializeJson(documento, respuesta);

        if (!error) {

            JsonArray usuarios = documento.as<JsonArray>();

            for (int i = 0; i < usuarios.size(); i++) {

                Serial.print("Nombre: ");
                Serial.println(usuarios[i]["name"].as<String>());

                Serial.print("Empresa: ");
                Serial.println(
                    usuarios[i]["company"]["name"].as<String>()
                );

                Serial.println("------------------");
            }

        } else {

            Serial.println(error.c_str());
        }

    } else {

        Serial.println(http.errorToString(codigoRespuesta));
    }

    http.end();
}

// ==========================================
// BASE64URL
// ==========================================

String base64UrlEncode(
    const uint8_t* datos,
    size_t longitud
) {

    unsigned char salida[128];
    size_t longitudSalida = 0;

    int resultado = mbedtls_base64_encode(
        salida,
        sizeof(salida) - 1,
        &longitudSalida,
        datos,
        longitud
    );

    if (resultado != 0) {
        Serial.println("Error Base64.");
        return "";
    }

    salida[longitudSalida] = '\0';

    String texto = String((char*)salida);

    texto.replace("+", "-");
    texto.replace("/", "_");
    texto.replace("=", "");

    return texto;
}

// ==========================================
// CODIFICAR URL
// ==========================================

String codificarURL(const String& texto) {

    String resultado = "";

    const char hex[] = "0123456789ABCDEF";

    for (int i = 0; i < texto.length(); i++) {

        uint8_t caracter = (uint8_t)texto[i];

        if (
            (caracter >= 'A' && caracter <= 'Z') ||
            (caracter >= 'a' && caracter <= 'z') ||
            (caracter >= '0' && caracter <= '9') ||
            caracter == '-' ||
            caracter == '_' ||
            caracter == '.' ||
            caracter == '~'
        ) {

            resultado += (char)caracter;

        } else {

            resultado += '%';
            resultado += hex[caracter >> 4];
            resultado += hex[caracter & 0x0F];
        }
    }

    return resultado;
}

// ==========================================
// AUTORIZACION SPOTIFY
// ==========================================

void iniciarAutorizacionSpotify() {

    Serial.println();
    Serial.println("================================");
    Serial.println("     AUTORIZACION SPOTIFY");
    Serial.println("================================");

    uint8_t datosAleatorios[32];

    esp_fill_random(
        datosAleatorios,
        sizeof(datosAleatorios)
    );

    codigoVerificador = base64UrlEncode(
        datosAleatorios,
        sizeof(datosAleatorios)
    );

    if (codigoVerificador.length() == 0) {
        return;
    }

    uint8_t hash[32];

    int resultado = mbedtls_sha256(
        (const unsigned char*)codigoVerificador.c_str(),
        codigoVerificador.length(),
        hash,
        0
    );

    if (resultado != 0) {
        Serial.println("Error SHA-256.");
        return;
    }

    String desafio = base64UrlEncode(
        hash,
        sizeof(hash)
    );

    uint8_t datosEstado[16];

    esp_fill_random(
        datosEstado,
        sizeof(datosEstado)
    );

    estadoOAuth = base64UrlEncode(
        datosEstado,
        sizeof(datosEstado)
    );

    if (desafio.length() == 0 ||
        estadoOAuth.length() == 0) {
        return;
    }

    String url = "https://accounts.spotify.com/authorize?";

    url += "client_id=";
    url += CLIENT_ID;

    url += "&response_type=code";

    url += "&redirect_uri=";
    url += codificarURL(String(REDIRECT_URI));

    url += "&scope=";
    url += "user-read-playback-state%20";
    url += "user-read-currently-playing%20";
    url += "user-modify-playback-state";

    url += "&code_challenge_method=S256";

    url += "&code_challenge=";
    url += desafio;

    url += "&state=";
    url += estadoOAuth;

    Serial.println();
    Serial.println("Enlace para autorizar Spotify:");
    Serial.println(url);

    Serial.println();
    Serial.println("PKCE generado correctamente.");
    Serial.println("================================");
}

// ==========================================
// MOSTRAR TIEMPO
// ==========================================

void mostrarTiempo(int segundos) {

    int minutos = segundos / 60;
    int resto = segundos % 60;

    tft.fillRect(10, 203, 65, 24, fondo);

    tft.setCursor(15, 210);
    tft.setTextColor(ILI9341_WHITE);
    tft.setTextSize(1);

    if (minutos < 10) tft.print("0");

    tft.print(minutos);
    tft.print(":");

    if (resto < 10) tft.print("0");

    tft.print(resto);
}

// ==========================================
// MOSTRAR DURACION
// ==========================================

void mostrarDuracion(int segundos) {

    int minutos = segundos / 60;
    int resto = segundos % 60;

    tft.fillRect(265, 205, 55, 20, fondo);

    tft.setCursor(270, 210);
    tft.setTextColor(ILI9341_WHITE);
    tft.setTextSize(1);

    if (minutos < 10) tft.print("0");

    tft.print(minutos);
    tft.print(":");

    if (resto < 10) tft.print("0");

    tft.print(resto);
}

// ==========================================
// SETUP
// ==========================================

void setup() {

    Serial.begin(115200);

    SPI.begin(
        TFT_SCK,
        TFT_MISO,
        TFT_MOSI,
        TFT_CS
    );

    Wire.begin(TOUCH_SDA, TOUCH_SCL);

    tft.begin();

    if (!ts.begin(40)) {

        Serial.println("Error al iniciar el tactil.");

        while (1) {
            delay(10);
        }
    }

    tft.setRotation(1);

    fondo = tft.color565(16, 24, 16);
    verde = tft.color565(30, 215, 96);

    tft.fillScreen(fondo);

    // Iniciar memoria flash SPIFFS.

    Serial.println("Iniciando SPIFFS...");

    if (!SPIFFS.begin(true)) {

        Serial.println("ERROR: no se pudo iniciar SPIFFS.");

        while (1) {
            delay(100);
        }
    }

    Serial.println("SPIFFS iniciado correctamente.");

    Serial.print("Espacio total SPIFFS: ");
    Serial.println(SPIFFS.totalBytes());

    Serial.print("Espacio usado SPIFFS: ");
    Serial.println(SPIFFS.usedBytes());

    TJpgDec.setJpgScale(2);
    TJpgDec.setCallback(dibujarBloqueJPEG);

    tft.setTextColor(verde);
    tft.setTextSize(2);
    tft.setCursor(15, 15);

    tft.println("NOW PLAYING");

    tft.fillRoundRect(
        15, 195, 290, 6, 3, 0x555555
    );

    cargarCancionPrueba(indiceCancion);

    controles();

    Serial.println("Reproductor iniciado.");

    conectarWiFi();

    if (WiFi.status() == WL_CONNECTED) {
        iniciarAutorizacionSpotify();
    }
}

// ==========================================
// LOOP
// ==========================================

void loop() {

    recibirAutorizacionSpotify();

    detectarToque();

    // Avanzar el tiempo cada segundo.

    if (
        reproduciendo &&
        millis() - ultimoTickProgreso >= 1000
    ) {

        ultimoTickProgreso += 1000;

        if (tiempoActual < duracion) {
            actualizarProgreso(tiempoActual + 1);
        }
    }

    // Consultar Spotify cada cinco segundos.

    if (
        tokenObtenido &&
        millis() - ultimaConsultaSpotify >= intervaloSpotify
    ) {

        ultimaConsultaSpotify = millis();

        obtenerCancionSpotify();
    }
}

// ==========================================
// DETECTAR TOQUES
// ==========================================

void detectarToque() {

    bool toqueActual = ts.touched();

    if (toqueActual && !toqueAnterior) {

        TS_Point p = ts.getPoint();

        int x = p.y;
        int y = 240 - p.x;

        if (
            x >= 75 && x <= 125 &&
            y >= 195 && y <= 240
        ) {

            cambiarCancion(-1);
        }

        else if (
            x >= 135 && x <= 185 &&
            y >= 195 && y <= 240
        ) {

            controlarPlayPauseSpotify();
        }

        else if (
            x >= 195 && x <= 245 &&
            y >= 195 && y <= 240
        ) {

            cambiarCancion(1);
        }
    }

    toqueAnterior = toqueActual;
}

// ==========================================
// ACTUALIZAR CANCION
// ==========================================

void actualizarCancion(
    String cancion,
    String artista,
    int duracionNueva
) {

    cancionActual.titulo = cancion;
    cancionActual.artista = artista;
    cancionActual.duracion = duracionNueva;

    nombreCancion = cancionActual.titulo;
    nombreArtista = cancionActual.artista;

    duracion = cancionActual.duracion;

    mostrarPortada(indiceCancion);

    tft.fillRect(145, 55, 175, 100, fondo);

    tft.setTextColor(ILI9341_WHITE);
    tft.setTextSize(2);

    int posicionArtista = textoLargo(
        cancionActual.titulo,
        150,
        75,
        165
    );

    tft.setTextColor(0xAAAAAA);
    tft.setTextSize(1);

    tft.setCursor(150, posicionArtista + 5);

    tft.println(cancionActual.artista);

    tiempoActual = 0;
    progresoAnterior = 0;

    reproduciendo = true;

    ultimaActualizacion = millis();

    tft.fillRoundRect(
        15, 195, 290, 6, 3, 0x555555
    );

    mostrarTiempo(0);

    mostrarDuracion(cancionActual.duracion);

    actualizarIcono();
}

// ==========================================
// COMANDOS SPOTIFY
// ==========================================

bool ejecutarComandoSpotify(
    String endpoint,
    const char* metodo
) {

    if (!tokenObtenido || accessToken.length() == 0) {

        Serial.println("Primero debes autorizar Spotify.");
        return false;
    }

    if (WiFi.status() != WL_CONNECTED) {

        Serial.println("No hay WiFi.");
        return false;
    }

    WiFiClientSecure cliente;
    cliente.setInsecure();

    HTTPClient http;

    String url = "https://api.spotify.com/v1/me/player/";
    url += endpoint;

    Serial.println();
    Serial.println("ENVIANDO COMANDO A SPOTIFY");
    Serial.println(endpoint);

    if (!http.begin(cliente, url)) {
        return false;
    }

    http.addHeader(
        "Authorization",
        "Bearer " + accessToken
    );

    http.addHeader(
        "Content-Type",
        "application/json"
    );

    http.setTimeout(10000);

    String cuerpo = "{}";

    int respuestaHTTP;

    if (strcmp(metodo, "POST") == 0) {

        respuestaHTTP = http.POST(cuerpo);

    } else if (strcmp(metodo, "PUT") == 0) {

        respuestaHTTP = http.PUT(cuerpo);

    } else {

        http.end();
        return false;
    }

    Serial.print("Respuesta HTTP: ");
    Serial.println(respuestaHTTP);

    bool correcto =
        respuestaHTTP >= 200 &&
        respuestaHTTP < 300;

    if (!correcto && respuestaHTTP > 0) {

        String respuesta = http.getString();

        Serial.println(respuesta);

        if (respuestaHTTP == 401) {
            Serial.println("El token puede haber caducado.");
        }

        if (respuestaHTTP == 403) {
            Serial.println("Spotify no permite esta accion.");
        }

        if (respuestaHTTP == 404) {
            Serial.println("No hay dispositivo activo.");
        }
    }

    http.end();

    return correcto;
}

// ==========================================
// PLAY / PAUSE
// ==========================================

void controlarPlayPauseSpotify() {

    if (!tokenObtenido) {

        Serial.println("Debes autorizar Spotify primero.");
        return;
    }

    if (reproduciendo) {

        Serial.println("Solicitando pausa...");

        if (ejecutarComandoSpotify("pause", "PUT")) {

            reproduciendo = false;

            actualizarIcono();

            Serial.println("Spotify pausado.");
        }

    } else {

        Serial.println("Solicitando reproduccion...");

        if (ejecutarComandoSpotify("play", "PUT")) {

            reproduciendo = true;

            actualizarIcono();

            ultimoTickProgreso = millis();

            Serial.println("Spotify reanudado.");
        }
    }
}

// ==========================================
// CAMBIAR CANCION
// ==========================================

void cambiarCancion(int direccion) {

    if (!tokenObtenido) {

        Serial.println("Debes autorizar Spotify primero.");
        return;
    }

    bool comandoCorrecto = false;

    if (direccion > 0) {

        Serial.println("Siguiente cancion...");

        comandoCorrecto = ejecutarComandoSpotify(
            "next",
            "POST"
        );

    } else {

        Serial.println("Cancion anterior...");

        comandoCorrecto = ejecutarComandoSpotify(
            "previous",
            "POST"
        );
    }

    if (comandoCorrecto) {

        delay(500);

        obtenerCancionSpotify();

        ultimaConsultaSpotify = millis();
    }
}

// ==========================================
// PORTADAS DE PRUEBA
// ==========================================

void mostrarPortada(int indice) {

    tft.fillRect(
        PORTADA_X,
        PORTADA_Y,
        PORTADA_ANCHO,
        PORTADA_ALTO,
        fondo
    );

    if (indice == 0) {

        uint16_t gris = tft.color565(190, 190, 180);
        uint16_t grisOscuro = tft.color565(90, 90, 85);

        tft.fillRect(15, 55, 120, 120, gris);

        for (int y = 55; y < 175; y += 24) {
            tft.drawLine(15, y, 135, y, grisOscuro);
        }

        for (int x = 15; x < 135; x += 30) {
            tft.drawLine(x, 55, x, 175, grisOscuro);
        }

        tft.setTextColor(ILI9341_BLACK);
        tft.setTextSize(2);

        tft.setCursor(28, 100);
        tft.print("PINK");

        tft.setCursor(28, 120);
        tft.print("FLOYD");
    }

    else if (indice == 1) {

        uint16_t rojo = tft.color565(190, 25, 35);
        uint16_t naranja = tft.color565(245, 110, 35);

        tft.fillRect(15, 55, 120, 120, rojo);

        tft.fillCircle(75, 115, 48, ILI9341_WHITE);
        tft.fillCircle(75, 115, 39, rojo);
        tft.fillCircle(75, 115, 25, naranja);
        tft.fillCircle(75, 115, 12, ILI9341_WHITE);

        tft.setTextColor(ILI9341_BLACK);
        tft.setTextSize(1);

        tft.setCursor(54, 155);
        tft.print("RED HOT");

        tft.setCursor(36, 165);
        tft.print("CHILI PEPPERS");
    }

    else if (indice == 2) {

        uint16_t morado = tft.color565(90, 35, 120);
        uint16_t gris = tft.color565(160, 160, 170);

        tft.fillRect(15, 55, 120, 120, ILI9341_BLACK);

        tft.fillCircle(75, 105, 42, morado);
        tft.fillCircle(75, 105, 30, ILI9341_BLACK);

        tft.drawLine(40, 145, 110, 145, gris);
        tft.drawLine(50, 153, 100, 153, gris);

        tft.setTextColor(ILI9341_WHITE);
        tft.setTextSize(2);

        tft.setCursor(25, 85);
        tft.print("BLACK");

        tft.setCursor(25, 125);
        tft.print("SABBATH");
    }
}

// ==========================================
// TEXTO LARGO
// ==========================================

int textoLargo(
    String texto,
    int x,
    int y,
    int anchoMax
) {

    tft.setTextSize(2);

    int espacioCaracter = 12;
    int caracterMax = anchoMax / espacioCaracter;

    int inicio = 0;

    while (inicio < texto.length()) {

        int fin = inicio + caracterMax;

        if (fin >= texto.length()) {

            fin = texto.length();

        } else {

            int espacio = texto.lastIndexOf(' ', fin);

            if (espacio >= inicio) {
                fin = espacio;
            }
        }

        String linea = texto.substring(inicio, fin);

        tft.setCursor(x, y);
        tft.println(linea);

        y += 20;

        inicio = fin;

        while (
            inicio < texto.length() &&
            texto.charAt(inicio) == ' '
        ) {
            inicio++;
        }
    }

    return y;
}

// ==========================================
// CONTROLES
// ==========================================

void controles() {

    tft.fillRect(88, 212, 4, 16, ILI9341_WHITE);

    tft.fillTriangle(
        107, 212, 107, 228, 95, 220,
        ILI9341_WHITE
    );

    tft.fillCircle(160, 220, 14, verde);

    tft.fillTriangle(
        155, 213, 155, 227, 165, 220,
        fondo
    );

    tft.fillTriangle(
        213, 212, 213, 228, 225, 220,
        ILI9341_WHITE
    );

    tft.fillRect(228, 212, 4, 16, ILI9341_WHITE);
}

// ==========================================
// ICONO PLAY / PAUSE
// ==========================================

void actualizarIcono() {

    tft.fillCircle(160, 220, 14, verde);

    if (reproduciendo) {

        tft.fillTriangle(
            155, 213, 155, 227, 165, 220,
            fondo
        );

    } else {

        tft.fillRect(154, 213, 5, 14, fondo);
        tft.fillRect(162, 213, 5, 14, fondo);
    }
}

// ==========================================
// BARRA DE PROGRESO
// ==========================================

void actualizarBarra() {

    if (duracion <= 0) {
        return;
    }

    int progreso = map(
        tiempoActual,
        0,
        duracion,
        0,
        290
    );

    if (progreso > progresoAnterior) {

        tft.fillRect(
            15 + progresoAnterior,
            195,
            progreso - progresoAnterior,
            6,
            verde
        );
    }

    progresoAnterior = progreso;
}

// ==========================================
// ACTUALIZAR PROGRESO
// ==========================================

void actualizarProgreso(int segundos) {

    if (segundos < 0) {
        segundos = 0;
    }

    if (segundos > duracion) {
        segundos = duracion;
    }

    tiempoActual = segundos;

    tft.fillRoundRect(
        15, 195, 290, 6, 3, 0x555555
    );

    progresoAnterior = 0;

    actualizarBarra();

    mostrarTiempo(tiempoActual);
}

// ==========================================
// CANCION DE PRUEBA
// ==========================================

void cargarCancionPrueba(int indice) {

    actualizarCancion(
        canciones[indice],
        artistas[indice],
        duraciones[indice]
    );
}

// ==========================================
// RECIBIR AUTORIZACION
// ==========================================

void recibirAutorizacionSpotify() {

    if (Serial.available()) {

        String entrada = Serial.readStringUntil('\n');
        entrada.trim();

        int separador = entrada.indexOf('|');

        if (separador == -1) {

            Serial.println("Formato incorrecto.");
            Serial.println("Usa: codigo|estado");

            return;
        }

        String codigo = entrada.substring(0, separador);
        String estado = entrada.substring(separador + 1);

        if (estado != estadoOAuth) {

            Serial.println("El estado OAuth no coincide.");

            return;
        }

        codigoAutorizacion = codigo;

        Serial.println("Autorizacion verificada.");

        intercambiarCodigoPorToken();

        if (tokenObtenido) {

            delay(500);

            obtenerCancionSpotify();

            ultimaConsultaSpotify = millis();
        }
    }
}

// ==========================================
// INTERCAMBIAR CODIGO POR TOKEN
// ==========================================

void intercambiarCodigoPorToken() {

    if (WiFi.status() != WL_CONNECTED) {

        Serial.println("No hay conexion WiFi.");

        return;
    }

    Serial.println();
    Serial.println("CONECTANDO CON SPOTIFY...");

    WiFiClientSecure cliente;
    cliente.setInsecure();

    HTTPClient http;

    if (!http.begin(
        cliente,
        "https://accounts.spotify.com/api/token"
    )) {

        Serial.println("Error iniciando HTTPS.");

        return;
    }

    http.addHeader(
        "Content-Type",
        "application/x-www-form-urlencoded"
    );

    String datos = "grant_type=authorization_code";

    datos += "&code=";
    datos += codificarURL(codigoAutorizacion);

    datos += "&redirect_uri=";
    datos += codificarURL(String(REDIRECT_URI));

    datos += "&client_id=";
    datos += codificarURL(String(CLIENT_ID));

    datos += "&code_verifier=";
    datos += codificarURL(codigoVerificador);

    Serial.println("Enviando codigo y verificador PKCE...");

    int respuestaHTTP = http.POST(datos);

    Serial.print("Respuesta HTTP: ");
    Serial.println(respuestaHTTP);

    if (respuestaHTTP == 200) {

        String respuesta = http.getString();

        JsonDocument documento;

        DeserializationError error =
            deserializeJson(documento, respuesta);

        if (!error) {

            accessToken =
                documento["access_token"].as<String>();

            refreshToken =
                documento["refresh_token"].as<String>();

            int duracionToken =
                documento["expires_in"] | 0;

            if (accessToken.length() > 0) {

                tokenObtenido = true;

                Serial.println("TOKENS RECIBIDOS CORRECTAMENTE.");
                Serial.print("Duracion: ");
                Serial.print(duracionToken);
                Serial.println(" segundos.");

            } else {

                Serial.println("No se recibio Access Token.");
            }

        } else {

            Serial.println(error.c_str());
        }

    } else {

        Serial.println("Spotify rechazo la solicitud.");

        Serial.println(http.getString());
    }

    http.end();
}

// ==========================================
// OBTENER CANCION ACTUAL DE SPOTIFY
// ==========================================

void obtenerCancionSpotify() {

    if (!tokenObtenido) {
        return;
    }

    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("No hay WiFi.");
        return;
    }

    WiFiClientSecure cliente;
    cliente.setInsecure();

    HTTPClient http;

    if (!http.begin(
        cliente,
        "https://api.spotify.com/v1/me/player/currently-playing"
    )) {

        Serial.println("Error iniciando conexion con Spotify.");

        return;
    }

    http.addHeader(
        "Authorization",
        "Bearer " + accessToken
    );

    http.setTimeout(10000);

    Serial.println();
    Serial.println("CONSULTANDO SPOTIFY...");

    int respuestaHTTP = http.GET();

    Serial.print("Respuesta HTTP: ");
    Serial.println(respuestaHTTP);

    if (respuestaHTTP == 200) {

        String respuesta = http.getString();

        JsonDocument documento;

        DeserializationError error =
            deserializeJson(documento, respuesta);

        if (!error) {

            if (documento["item"].isNull()) {

                Serial.println("No hay una cancion actual.");

                http.end();

                return;
            }

            String cancion =
                documento["item"]["name"] | "Desconocida";

            String artista =
                documento["item"]["artists"][0]["name"] | "Desconocido";

            int duracionMs =
                documento["item"]["duration_ms"] | 0;

            int progresoMs =
                documento["progress_ms"] | 0;

            bool estadoReproduccion =
                documento["is_playing"] | false;

            // Elegir una portada de aproximadamente 300 px.

            String urlPortada = "";

            JsonArray imagenes =
                documento["item"]["album"]["images"];

            int mejorAncho = 0;

            for (JsonObject imagen : imagenes) {

                int ancho = imagen["width"] | 0;

                String url = imagen["url"] | "";

                if (url.length() == 0) {
                    continue;
                }

                if (ancho > 0 && ancho <= 350 &&
                    ancho > mejorAncho) {

                    mejorAncho = ancho;
                    urlPortada = url;
                }
            }

            if (urlPortada.length() == 0 &&
                imagenes.size() > 0) {

                urlPortada =
                    imagenes[imagenes.size() - 1]["url"] | "";
            }

            int duracionSegundos = duracionMs / 1000;
            int progresoSegundos = progresoMs / 1000;

            Serial.println();
            Serial.println("================================");
            Serial.println("REPRODUCCION ACTUAL");

            Serial.print("Cancion: ");
            Serial.println(cancion);

            Serial.print("Artista: ");
            Serial.println(artista);

            Serial.print("Duracion: ");
            Serial.println(duracionSegundos);

            Serial.print("Progreso: ");
            Serial.println(progresoSegundos);

            Serial.print("Estado: ");
            Serial.println(
                estadoReproduccion ? "REPRODUCIENDO" : "PAUSADO"
            );

            Serial.println("================================");

            bool cambioCancion =
                cancion != cancionActual.titulo ||
                artista != cancionActual.artista ||
                duracionSegundos != cancionActual.duracion;

            if (cambioCancion) {

                Serial.println("Cambio de cancion detectado.");

                actualizarCancion(
                    cancion,
                    artista,
                    duracionSegundos
                );
            }

            actualizarProgreso(progresoSegundos);

            reproduciendo = estadoReproduccion;

            actualizarIcono();

            ultimoTickProgreso = millis();

            http.end();

            respuesta = "";
            documento.clear();

            if (
                urlPortada.length() > 0 &&
                urlPortada != urlPortadaActual
            ) {

                descargarPortada(urlPortada);
            }

            return;

        } else {

            Serial.print("Error JSON: ");
            Serial.println(error.c_str());
        }

    } else if (respuestaHTTP == 204) {

        Serial.println("No hay reproduccion disponible.");

    } else {

        Serial.println("Error consultando Spotify.");

        if (respuestaHTTP > 0) {
            Serial.println(http.getString());
        }
    }

    http.end();
}