# Monitor Ar

Monitor ambiental com **Arduino UNO R4 WiFi**, um módulo **BME280 ou BMP280** e dois LEDs. A placa identifica o sensor pelo barramento I²C e serve um painel web local com temperatura e pressão. Quando o sensor é um BME280, o painel também mostra umidade relativa.

## Monte e conecte

1. Use **A4 para SDA** e **A5 para SCL** no barramento principal da UNO R4 WiFi. Para um módulo de 3,3 V ou sem compatibilidade de 5 V confirmada, use um conversor de nível bidirecional I²C. Ligue o LED verde em **D4** e o vermelho em **D5**, cada um com resistor de **560 Ω**. [Manual de montagem](guias/01-manual-de-uso.md#2-monte-o-circuito) · [Guia visual](guias/03-guia-visual-de-montagem.pdf)
2. No Arduino IDE, instale **Arduino UNO R4 Boards** e as bibliotecas **Adafruit BME280 Library** e **Adafruit BMP280 Library** com suas dependências. Abra [MonitorAr.ino](firmware/MonitorAr/MonitorAr.ino) e grave por USB-C. [Passo a passo da gravação](guias/01-manual-de-uso.md#3-grave-o-firmware)
3. Conecte o celular ou computador à rede **`MonitorAr-UNO-R4`**, com a senha **`monitorar123`**. O painel funciona nessa rede local e atualiza as leituras aproximadamente a cada 3 segundos. [Abrir o painel](http://192.168.4.1/)

O LED verde indica temperatura entre **18 e 28 °C**, incluindo os dois limites. O vermelho indica temperatura fora dessa faixa. Essa regra é didática. A matriz da placa mostra a umidade arredondada com BME280 ou a temperatura arredondada com BMP280.

## Experimente no computador

Com Python 3, rode o comando abaixo na pasta do projeto. O painel identifica os dados simulados. [Abrir a demonstração](http://127.0.0.1:8000/?demo=1)

```bash
python3 ferramentas/demo.py
```

Para simular um BMP280, acrescente `--sensor bmp280` ao comando.

## Arquivos

| Arquivo | Conteúdo |
| --- | --- |
| [Manual de uso](guias/01-manual-de-uso.md) | Ligações, bibliotecas, gravação e teste |
| [Guia visual](guias/03-guia-visual-de-montagem.pdf) | Ligações na bancada |
| [Guia de apresentação](guias/02-guia-de-apresentacao.md) | Roteiro de demonstração |
| [Firmware](firmware/MonitorAr/MonitorAr.ino) | Sketch da UNO R4 WiFi e arquivos relacionados |
| [Configuração](firmware/MonitorAr/Config.h) | Pinos, Wi-Fi e faixa de temperatura |
| [Dashboard](dashboard/index.html) | Código-fonte do painel |

Depois de editar o painel, rode `python3 ferramentas/gerar_dashboard.py` na pasta do projeto e grave o sketch novamente. O arquivo gerado `DashboardPage.h` já acompanha o firmware.
