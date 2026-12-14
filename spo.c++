
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_FT6206.h>

Adafruit_FT6206 ts = Adafruit_FT6206();

#define TFT_CS 10
#define TFT_DC 9
#define TFT_RST 8

Adafruit_ILI9341 tft(TFT_CS, TFT_DC, TFT_RST);

uint16_t fondo;
uint16_t verde;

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
int indiceCancion = 0;
int duracion = 222;
int tiempoActual = 0;

bool reproduciendo = true;
bool toqueAnterior = false;

unsigned long tiempoInicio;
unsigned long ultimaActualizacion = 0;

// PROTOTIPOS
void actualizarCancion(String cancion, String artista, int duracionNueva);
void mostrarTiempo(int segundos);
void mostrarDuracion(int segundos);
int textoLargo(String texto, int x, int y, int anchoMax);
void controles();
void actualizarIcono();
void actualizarBarra();
void mostrarPortada(int indice);
void cambiarCancion(int direccion);

// MOSTRAR TIEMPO ACTUAL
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

// MOSTRAR DURACION TOTAL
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

// CONFIGURACION INICIAL
void setup() {
    Serial.begin(9600);

    tft.begin();
    ts.begin(40);

    tft.setRotation(1);

    fondo = tft.color565(16, 24, 16);
    verde = tft.color565(30, 215, 96);

    tft.fillScreen(fondo);

    tft.setTextColor(verde);
    tft.setTextSize(2);
    tft.setCursor(15, 15);
    tft.println("NOW PLAYING");

    tft.fillRoundRect(15, 195, 290, 6, 3, 0x555555);

    actualizarCancion(
        canciones[indiceCancion],
        artistas[indiceCancion],
        duraciones[indiceCancion]
    );

    controles();
}

// BUCLE PRINCIPAL
void loop() {
    bool tocando = ts.touched();

    if (tocando && !toqueAnterior) {
        TS_Point p = ts.getPoint();

        int x = p.y;
        int y = 240 - p.x;

        // PLAY / PAUSE
        if (x >= 140 && x <= 180 && y >= 200 && y <= 240) {

            if (reproduciendo) {
                tiempoActual = (millis() - tiempoInicio) / 1000;

                if (tiempoActual >= duracion) {
                    tiempoActual = duracion;
                }

                reproduciendo = false;

                mostrarTiempo(tiempoActual);
                actualizarBarra();

                ultimaActualizacion = millis();

            } else {
                if (tiempoActual < duracion) {
                    tiempoInicio = millis() - (tiempoActual * 1000UL);
                    reproduciendo = true;
                    ultimaActualizacion = millis() - 1000;
                }
            }

            actualizarIcono();

        }

        // CANCION ANTERIOR
        else if (x >= 75 && x <= 120 && y >= 200 && y <= 240) {
            cambiarCancion(-1);
        }

        // SIGUIENTE CANCION
        else if (x >= 195 && x <= 245 && y >= 200 && y <= 240) {
            cambiarCancion(1);
        }
    }

    toqueAnterior = tocando;

    unsigned long ahora = millis();

    // ACTUALIZAR REPRODUCCION
    if (reproduciendo && ahora - ultimaActualizacion >= 1000) {
        ultimaActualizacion = ahora;

        tiempoActual = (ahora - tiempoInicio) / 1000;

        if (tiempoActual >= duracion) {
            tiempoActual = duracion;
            reproduciendo = false;
            actualizarIcono();
        }

        actualizarBarra();
        mostrarTiempo(tiempoActual);
    }
}

// ACTUALIZAR INFORMACION DE LA CANCION
void actualizarCancion(String cancion, String artista, int duracionNueva) {
    nombreCancion = cancion;
    nombreArtista = artista;
    duracion = duracionNueva;

    mostrarPortada(indiceCancion);

    tft.fillRect(145, 55, 175, 100, fondo);

    tft.setTextColor(ILI9341_WHITE);
    tft.setTextSize(2);

    int posicionArtista = textoLargo(nombreCancion, 150, 75, 165);

    tft.setTextColor(0xAAAAAA);
    tft.setTextSize(1);
    tft.setCursor(150, posicionArtista + 5);
    tft.println(nombreArtista);

    tiempoInicio = millis();
    ultimaActualizacion = 0;
    tiempoActual = 0;
    reproduciendo = true;

    tft.fillRoundRect(15, 195, 290, 6, 3, 0x555555);

    mostrarTiempo(0);
    mostrarDuracion(duracion);
}

// CAMBIAR CANCION
void cambiarCancion(int direccion) {
    indiceCancion += direccion;

    if (indiceCancion < 0) {
        indiceCancion = totalCanciones - 1;
    }

    if (indiceCancion >= totalCanciones) {
        indiceCancion = 0;
    }

    actualizarCancion(
        canciones[indiceCancion],
        artistas[indiceCancion],
        duraciones[indiceCancion]
    );

    actualizarIcono();
}

// MOSTRAR PORTADAS
void mostrarPortada(int indice) {

    tft.fillRect(15, 55, 120, 120, fondo);

    // PORTADA PINK FLOYD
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

    // PORTADA RED HOT CHILI PEPPERS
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

    // PORTADA BLACK SABBATH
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

// DIVIDIR TITULOS LARGOS
int textoLargo(String texto, int x, int y, int anchoMax) {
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

        while (inicio < texto.length() && texto.charAt(inicio) == ' ') {
            inicio++;
        }
    }

    return y;
}

// DIBUJAR CONTROLES
void controles() {
    // ANTERIOR
    tft.fillRect(88, 212, 4, 16, ILI9341_WHITE);
    tft.fillTriangle(107, 212, 107, 228, 95, 220, ILI9341_WHITE);

    // PLAY
    tft.fillCircle(160, 220, 14, verde);
    tft.fillTriangle(155, 213, 155, 227, 165, 220, fondo);

    // SIGUIENTE
    tft.fillTriangle(213, 212, 213, 228, 225, 220, ILI9341_WHITE);
    tft.fillRect(228, 212, 4, 16, ILI9341_WHITE);
}

// ACTUALIZAR ICONO PLAY / PAUSE
void actualizarIcono() {
    tft.fillCircle(160, 220, 14, verde);

    if (reproduciendo) {
        tft.fillTriangle(155, 213, 155, 227, 165, 220, fondo);
    } else {
        tft.fillRect(154, 213, 5, 14, fondo);
        tft.fillRect(162, 213, 5, 14, fondo);
    }
}

// ACTUALIZAR BARRA DE PROGRESO
void actualizarBarra() {
    int progreso = map(tiempoActual, 0, duracion, 0, 290);

    tft.fillRoundRect(15, 195, 290, 6, 3, 0x555555);

    if (progreso > 0) {
        tft.fillRoundRect(15, 195, progreso, 6, 3, verde);
    }
}
