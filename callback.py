
from http.server import HTTPServer, BaseHTTPRequestHandler
from urllib.parse import urlparse, parse_qs

class Receptor(BaseHTTPRequestHandler):
    def do_GET(self):
        datos = parse_qs(urlparse(self.path).query)

        codigo = datos.get("code", [""])[0]
        estado = datos.get("state", [""])[0]

        if codigo and estado:
            print("\n¡AUTORIZACION RECIBIDA!")
            print("Codigo:", codigo)
            print("Estado:", estado)

            mensaje = "Autorizacion recibida. Ya puedes cerrar esta pagina."
        else:
            mensaje = "No se recibieron los datos de autorizacion."

        self.send_response(200)
        self.send_header("Content-type", "text/html; charset=utf-8")
        self.end_headers()
        self.wfile.write(mensaje.encode("utf-8"))

servidor = HTTPServer(("127.0.0.1", 8888), Receptor)

print("Esperando respuesta de Spotify...")
print("No cierres esta ventana.")

servidor.serve_forever()
