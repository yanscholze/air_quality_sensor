#!/usr/bin/env python3
"""Abre uma demonstração do painel com leituras simuladas, sem o Arduino UNO R4 WiFi."""

import argparse
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
from math import sin
from pathlib import Path
from time import monotonic
from urllib.parse import urlsplit


DASHBOARD = Path(__file__).resolve().parent.parent / "dashboard"
PERIODO_LEITURA = 3
CICLO_TEMPERATURA = (23.4, 24.1, 26.1, 27.8, 28.0, 28.4, 29.1, 27.7, 24.2, 21.7, 18.0, 17.8, 20.3)
ARQUIVOS = {
    "/": ("index.html", "text/html; charset=utf-8"),
    "/styles.css": ("styles.css", "text/css; charset=utf-8"),
    "/app.js": ("app.js", "text/javascript; charset=utf-8"),
}


class Demonstracao:
    def __init__(self, sensor):
        self.inicio = monotonic()
        self.sensor = sensor

    def tempo_ligado(self):
        return int(monotonic() - self.inicio)

    def leitura(self, segundo):
        indice = segundo // PERIODO_LEITURA
        temperatura = CICLO_TEMPERATURA[indice % len(CICLO_TEMPERATURA)]
        mede_umidade = self.sensor == "bme280"

        return {
            "sequencia": indice + 1,
            "sensor": self.sensor,
            "endereco": "0x76" if mede_umidade else "0x77",
            "temperatura": temperatura,
            "pressao": round(1008.5 + sin(indice / 8) * 1.8, 1),
            "umidade": round(54.5 + sin(indice / 9) * 4.0, 1) if mede_umidade else None,
            "faixa": "dentro" if 18 <= temperatura <= 28 else "fora",
        }


class ServidorDemo(ThreadingHTTPServer):
    def __init__(self, endereco, sensor):
        self.demo = Demonstracao(sensor)
        super().__init__(endereco, RotaDemo)


class RotaDemo(BaseHTTPRequestHandler):
    def do_GET(self):
        url = urlsplit(self.path)
        if url.path == "/" and url.query != "demo=1":
            self.send_response(302)
            self.send_header("Location", "/?demo=1")
            self.end_headers()
            return
        if url.path == "/api/leitura":
            demo = self.server.demo
            payload = json.dumps(demo.leitura(demo.tempo_ligado())).encode("utf-8")
            self.responder(payload, "application/json; charset=utf-8")
            return
        if url.path == "/favicon.ico":
            self.send_response(204)
            self.end_headers()
            return
        if url.path not in ARQUIVOS:
            self.send_error(404)
            return

        arquivo, tipo = ARQUIVOS[url.path]
        try:
            conteudo = (DASHBOARD / arquivo).read_bytes()
        except OSError:
            self.send_error(404, "Arquivo do painel indisponivel")
            return
        self.responder(conteudo, tipo)

    def responder(self, conteudo, tipo):
        self.send_response(200)
        self.send_header("Content-Type", tipo)
        self.send_header("Content-Length", str(len(conteudo)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(conteudo)

    def log_message(self, format, *args):
        if self.path != "/api/leitura":
            super().log_message(format, *args)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--porta", type=int, default=8000, help="porta HTTP local (padrão: 8000)")
    parser.add_argument("--sensor", choices=("bme280", "bmp280"), default="bme280", help="modelo simulado (padrão: bme280)")
    args = parser.parse_args()
    if not 0 <= args.porta <= 65535:
        parser.error("use uma porta entre 0 e 65535")

    try:
        with ServidorDemo(("127.0.0.1", args.porta), args.sensor) as servidor:
            porta = servidor.server_address[1]
            print(f"Painel com dados simulados em http://127.0.0.1:{porta}/?demo=1", flush=True)
            print("Pressione Ctrl+C para encerrar.", flush=True)
            servidor.serve_forever()
    except KeyboardInterrupt:
        pass
    except OSError as error:
        parser.exit(1, f"Falha ao iniciar a demonstração: {error}\n")


if __name__ == "__main__":
    main()
