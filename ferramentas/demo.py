#!/usr/bin/env python3
"""Abre uma demonstração do painel com leituras simuladas, sem o ESP32."""

import argparse
import csv
from datetime import datetime, timedelta
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import io
import json
from math import sin
from pathlib import Path
from time import monotonic
from urllib.parse import urlsplit


DASHBOARD = Path(__file__).resolve().parent.parent / "dashboard"
PERIODO_LEITURA = 3
PERIODO_CSV = 15
CICLO_DEMO = (8, 11, 9, 13, 15, 17, 20, 25, 29, 35, 43, 47, 42, 37, 31, 26, 20, 16, 13, 10)
ARQUIVOS = {
    "/": ("index.html", "text/html; charset=utf-8"),
    "/styles.css": ("styles.css", "text/css; charset=utf-8"),
    "/app.js": ("app.js", "text/javascript; charset=utf-8"),
}
CABECALHO_CSV = (
    "hora", "tempo_ligado_s", "pm1_ug_m3", "pm25_ug_m3", "pm10_ug_m3",
    "temperatura_c", "umidade_pct", "faixa",
)


class Demonstracao:
    def __init__(self):
        self.inicio = monotonic()
        self.hora_inicial = datetime.now().replace(microsecond=0)

    def tempo_ligado(self):
        return int(monotonic() - self.inicio)

    def leitura(self, segundo):
        indice = segundo // PERIODO_LEITURA
        pm25 = CICLO_DEMO[indice % len(CICLO_DEMO)]
        if pm25 < 15:
            faixa = "baixa"
        elif pm25 < 35:
            faixa = "atencao"
        else:
            faixa = "alta"

        return {
            "sequencia": indice + 1,
            "hora": (self.hora_inicial + timedelta(seconds=indice * PERIODO_LEITURA)).isoformat(),
            "pm1": round(pm25 * 0.62),
            "pm25": pm25,
            "pm10": pm25 + 3 + round(pm25 * 0.25),
            "temperatura": round(24.3 + sin(indice / 7) * 0.7, 1),
            "umidade": round(54.5 + sin(indice / 9) * 4.0, 1),
            "faixa": faixa,
            "pms": "ok",
            "rtc": True,
            "sd": True,
            "silenciado": False,
        }

    def csv(self):
        saida = io.StringIO(newline="")
        writer = csv.writer(saida, lineterminator="\n")
        writer.writerow(CABECALHO_CSV)
        for segundo in range(0, self.tempo_ligado() + 1, PERIODO_CSV):
            leitura = self.leitura(segundo)
            writer.writerow((
                leitura["hora"], segundo, leitura["pm1"], leitura["pm25"], leitura["pm10"],
                leitura["temperatura"], leitura["umidade"], leitura["faixa"],
            ))
        return saida.getvalue().encode("utf-8")


class ServidorDemo(ThreadingHTTPServer):
    def __init__(self, endereco):
        self.demo = Demonstracao()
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
        if url.path == "/historico.csv":
            self.responder(
                self.server.demo.csv(), "text/csv; charset=utf-8", "historico-demo.csv",
            )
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

    def responder(self, conteudo, tipo, download=None):
        self.send_response(200)
        self.send_header("Content-Type", tipo)
        self.send_header("Content-Length", str(len(conteudo)))
        self.send_header("Cache-Control", "no-store")
        if download:
            self.send_header("Content-Disposition", f'attachment; filename="{download}"')
        self.end_headers()
        self.wfile.write(conteudo)

    def log_message(self, format, *args):
        if self.path != "/api/leitura":
            super().log_message(format, *args)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--porta", type=int, default=8000, help="porta HTTP local (padrão: 8000)")
    args = parser.parse_args()
    if not 0 <= args.porta <= 65535:
        parser.error("use uma porta entre 0 e 65535")

    try:
        with ServidorDemo(("127.0.0.1", args.porta)) as servidor:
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
