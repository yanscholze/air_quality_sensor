# Monitor Ar

Protótipo acadêmico de um monitor de poeira com ESP32. O PMS5003 mede a concentração de partículas (PM1.0, PM2.5 e PM10). O AM2302 mede temperatura e umidade. O equipamento mostra as leituras na tela, sinaliza a faixa de PM2.5 com LEDs e buzzer e grava um histórico no cartão microSD.

## Experimente enquanto monta o circuito

Na pasta do projeto, rode o comando abaixo e abra [a demonstração no navegador](http://127.0.0.1:8000/?demo=1). Basta ter Python 3. A demonstração usa leituras simuladas.

```bash
python3 ferramentas/demo.py
```

Com o firmware gravado, conecte o celular ou computador à rede **MonitorAr-ESP32**, use a senha **`monitorar32`** e abra [o painel do equipamento](http://192.168.4.1/). O ESP32 hospeda o painel e atualiza os dados a cada 3 segundos. A rede do equipamento funciona sem internet.

## Arquivos

| Arquivo ou pasta | Conteúdo |
| --- | --- |
| [Manual de uso](guias/01-manual-de-uso.md) | Montagem, alimentação, instalação, ajuste do relógio e roteiro de testes |
| [Guia de apresentação](guias/02-guia-de-apresentacao.md) | Roteiro de fala, demonstração e perguntas possíveis |
| [Firmware](firmware/MonitorAr/MonitorAr.ino) | Sketch para abrir no Arduino IDE. A leitura dos sensores, a sinalização e o servidor ficam em [Monitor.cpp](firmware/MonitorAr/Monitor.cpp). Mantenha os arquivos da pasta juntos. |
| [Configuração](firmware/MonitorAr/Config.h) | Pinos, rede e parâmetros ajustáveis |
| [Dashboard](dashboard/index.html) | Código-fonte do painel em HTML, CSS e JavaScript |

Se você editar o HTML, CSS ou JavaScript, rode `python3 ferramentas/gerar_dashboard.py` antes de gravar o firmware novamente. O arquivo `DashboardPage.h` já acompanha o projeto.

A montagem de referência considera um **ESP32 DevKit com ESP32-WROOM**, um **TFT ILI9341 SPI de 2,4″** e um **RTC DS3231**. Confira os modelos e as tensões dos seus módulos no manual antes de ligar. As faixas exibidas usam a leitura instantânea de PM2.5 e servem à demonstração do trabalho.
