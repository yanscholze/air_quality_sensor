#!/usr/bin/env python3
"""Empacota HTML, CSS e JavaScript no cabeçalho usado pelo ESP32."""

import argparse
import gzip
import io
from pathlib import Path


ROOT = Path(__file__).resolve().parent.parent
DASHBOARD = ROOT / "dashboard"
OUTPUT = ROOT / "firmware" / "MonitorAr" / "DashboardPage.h"


def inline_asset(filename, element):
    content = (DASHBOARD / filename).read_text(encoding="utf-8")
    if f"</{element}" in content.lower():
        raise ValueError(f"{filename} contém um fechamento literal de <{element}>.")
    return f"<{element}>\n{content}\n</{element}>"


def replace_once(html, old, new):
    if html.count(old) != 1:
        raise ValueError(f"Esperava encontrar uma ocorrência de {old} em index.html.")
    return html.replace(old, new)


def make_header():
    html = (DASHBOARD / "index.html").read_text(encoding="utf-8")
    html = replace_once(
        html, '<link rel="stylesheet" href="./styles.css">', inline_asset("styles.css", "style"),
    )
    html = replace_once(html, '<script src="./app.js" defer></script>', "")
    # Scripts inline não aceitam defer. Execute depois que os elementos estiverem disponíveis.
    html = replace_once(html, "</body>", f'{inline_asset("app.js", "script")}\n</body>')

    target = io.BytesIO()
    with gzip.GzipFile(fileobj=target, mode="wb", mtime=0) as compressed:
        compressed.write(html.encode("utf-8"))
    payload = target.getvalue()
    lines = [
        "  " + ", ".join(f"0x{byte:02x}" for byte in payload[start : start + 16]) + ","
        for start in range(0, len(payload), 16)
    ]
    header = "\n".join([
        "// Arquivo gerado por ferramentas/gerar_dashboard.py a partir de dashboard/.",
        "#pragma once",
        "",
        "#include <Arduino.h>",
        "",
        "static const uint8_t DASHBOARD_GZIP[] PROGMEM = {",
        *lines,
        "};",
        "",
        "static const size_t DASHBOARD_GZIP_SIZE = sizeof(DASHBOARD_GZIP);",
        "",
    ])
    return header, len(payload)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="verifica o cabeçalho sem reescrever")
    args = parser.parse_args()
    try:
        header, payload_size = make_header()
        if args.check:
            if not OUTPUT.is_file() or OUTPUT.read_bytes() != header.encode("ascii"):
                parser.exit(1, "Cabeçalho ausente ou desatualizado. Rode gerar_dashboard.py.\n")
            print("Cabeçalho do dashboard atualizado.")
            return
        OUTPUT.parent.mkdir(parents=True, exist_ok=True)
        OUTPUT.write_bytes(header.encode("ascii"))
        print(f"{OUTPUT.relative_to(ROOT)} gerado ({payload_size} bytes de página gzip).")
    except (OSError, ValueError) as error:
        parser.exit(1, f"Falha ao gerar o dashboard: {error}\n")


if __name__ == "__main__":
    main()
