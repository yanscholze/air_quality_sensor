# Manual de uso do Monitor Ar

A Arduino UNO R4 WiFi lê o módulo **BME280 ou BMP280** e apresenta os dados no navegador pelo Wi-Fi local. Os dois sensores fornecem **temperatura** e **pressão barométrica**. O **BME280** também fornece **umidade relativa**. O firmware identifica qual deles está conectado. [Ficha do BME280](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bme280-ds002.pdf) · [Ficha do BMP280](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bmp280-ds001.pdf)

## 1. Separe as peças

- Arduino **UNO R4 WiFi** e cabo USB-C de dados.
- Módulo **BME280 ou BMP280**. A descrição “BME/P280” pode aparecer em placas vendidas para os dois modelos. Confira os nomes e a ordem dos terminais na placa.
- Conversor de nível lógico **bidirecional para I²C** se o módulo só aceitar 3,3 V ou se a compatibilidade com 5 V não estiver confirmada.
- LED verde, LED vermelho e dois resistores de **560 Ω**, um para cada LED.
- Protoboard e jumpers.

## 2. Monte o circuito

Desconecte o USB antes de mudar os fios. Faça um **GND comum** entre Arduino, módulo e conversor. O barramento principal da Arduino usa **A4 para SDA** e **A5 para SCL**. A interface do chip Bosch trabalha até **3,6 V**, e a UNO R4 trabalha com lógica de **5 V**. Escolha a ligação conforme a tensão admitida pela placa do sensor. [Pinagem da Arduino UNO R4 WiFi](https://docs.arduino.cc/resources/pinouts/ABX00087-full-pinout.pdf) · [Tensões da UNO R4 WiFi](https://docs.arduino.cc/hardware/uno-r4-wifi/) · [Especificações elétricas Bosch](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bme280-ds002.pdf#page=8)

### Módulo de 3,3 V ou genérico

Use um conversor I²C de dois canais ou mais. A tabela supõe um modelo com terminais HV/LV separados e canais `1` e `2`. [Guia de um conversor bidirecional I²C](https://learn.sparkfun.com/tutorials/bi-directional-logic-level-converter-hookup-guide/all)

| Ligação | Lado Arduino | Conversor | Lado do sensor |
| --- | --- | --- | --- |
| Alimentação do módulo | Saída 3V3 | — | VCC ou 3V3, conforme a etiqueta |
| Referências do conversor | 5V e 3V3 | 5V em HV, 3V3 em LV | — |
| Terra | GND | GND | GND |
| Dados I²C | A4 | A4 em HV1, LV1 ao sensor | SDA, SDI ou SDI/SDA |
| Relógio I²C | A5 | A5 em HV2, LV2 ao sensor | SCL, SCK ou SCK/SCL |

Se o módulo tiver seis terminais e precisar selecionar o modo I²C, siga a pinagem do fabricante. No lado de 3,3 V, ligue **CSB** a 3,3 V. O **SDO** em GND seleciona o endereço `0x76` e em 3,3 V seleciona `0x77`. Módulos com quatro pinos já trazem essa configuração. O firmware busca nos dois endereços. [Ligação I²C do BMP280](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bmp280-ds001.pdf#page=37) · [Ligação I²C do BME280](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bme280-ds002.pdf)

### Módulo com entradas I²C compatíveis com 5 V

Use ligação direta só quando a documentação do **módulo completo** confirmar compatibilidade de **alimentação e sinais** com 5 V. Ligue SDA em **A4**, SCL em **A5**, GND no GND e o pino de alimentação conforme a ficha da placa. Alguns módulos têm um regulador de tensão, mas o regulador sozinho resolve apenas a alimentação. [Exemplo de módulo com regulador e conversão de sinais](https://learn.adafruit.com/adafruit-bme280-humidity-barometric-pressure-temperature-sensor-breakout/pinouts)

### LEDs

| LED | Ânodo, normalmente a perna longa | Cátodo, normalmente a perna curta |
| --- | --- | --- |
| Verde | D4 por um resistor de 560 Ω | GND |
| Vermelho | D5 por um resistor de 560 Ω | GND |

Use um resistor separado para cada LED. Deixe o sensor em local ventilado, longe de partes da placa que aquecem, para reduzir a influência do calor da eletrônica na leitura. [Guia visual de montagem](03-guia-visual-de-montagem.pdf)

## 3. Grave o firmware

1. No **Arduino IDE 2**, abra o **Gerenciador de Placas** e instale **Arduino UNO R4 Boards**, versão **1.6.0**. O pacote já inclui `WiFiS3`, `Wire` e `Arduino_LED_Matrix`. [Instalação da UNO R4 WiFi](https://docs.arduino.cc/tutorials/uno-r4-wifi/r4-wifi-getting-started/)
2. No **Gerenciador de Bibliotecas**, instale **Adafruit BME280 Library 2.3.0** e **Adafruit BMP280 Library 3.0.0**, ambas de **Adafruit**. Escolha **Instalar todas** para incluir **Adafruit BusIO 1.17.4** e **Adafruit Unified Sensor 1.1.15**. Se o IDE não oferecer as dependências, procure e instale as quatro bibliotecas pelo nome. [Bibliotecas no Arduino IDE](https://support.arduino.cc/hc/en-us/articles/5145457742236-Install-libraries-in-the-Arduino-IDE) · [Biblioteca BME280](https://github.com/adafruit/Adafruit_BME280_Library) · [Biblioteca BMP280](https://github.com/adafruit/Adafruit_BMP280_Library)
3. Abra [MonitorAr.ino](../firmware/MonitorAr/MonitorAr.ino). Mantenha todos os arquivos da pasta `firmware/MonitorAr/` juntos.
4. Conecte por USB-C. Escolha **Arduino UNO R4 WiFi** em **Ferramentas → Placa** e a porta correspondente em **Ferramentas → Porta**. Clique em **Verificar** e depois em **Carregar**.
5. Abra o **Monitor Serial** em **115200 baud**. Confira o modelo e o endereço I²C detectados, além do endereço do painel. Uma mensagem possível é `Sensor BME280 detectado em 0x76.`. Para rever as mensagens de início, pressione **RESET** com o Monitor Serial aberto.

## 4. Acompanhe as leituras

1. Conecte o celular ou computador à rede **`MonitorAr-UNO-R4`**, senha **`monitorar123`**. Se o aparelho avisar que a rede está sem internet, mantenha a conexão.
2. Abra [o painel em `http://192.168.4.1/`](http://192.168.4.1/). Veja o modelo detectado, a temperatura em **°C**, a pressão em **hPa** e, no BME280, a umidade relativa em **%**. O gráfico acompanha as amostras recebidas durante a sessão.
3. Compare a faixa no painel com o LED aceso. A regra usa a temperatura exibida no painel, arredondada a uma casa decimal.

| Leitura de temperatura | Sinalização |
| --- | --- |
| De 18 °C a 28 °C, incluindo os limites | LED verde |
| Abaixo de 18 °C ou acima de 28 °C | LED vermelho |
| Temperatura indisponível | Ambos apagados |

A matriz mostra a umidade arredondada no BME280 ou a temperatura arredondada no BMP280. Quando a leitura indicada pela matriz estiver indisponível, ela mostra `--`. Os limites são definidos para a demonstração. Para medir partículas de poeira, seria necessário um sensor próprio.

Para conferir a leitura em formato JSON, abra [a API local](http://192.168.4.1/api/leitura). Os campos incluem `sensor`, `endereco`, `temperatura`, `umidade`, `pressao` e `faixa`. O valor de uma medição indisponível aparece como `null`.

### Resolva problemas comuns

| Sintoma | O que conferir |
| --- | --- |
| Porta USB ausente | Cabo USB-C de dados, porta USB e placa escolhida no IDE |
| Falta um arquivo como `Adafruit_BME280.h` ou `Adafruit_BMP280.h` | Instale as duas bibliotecas Adafruit e suas dependências pelo Gerenciador de Bibliotecas |
| Sensor indisponível | Desligue o USB e confira GND, alimentação, A4/SDA, A5/SCL e os dois lados do conversor. Confira CSB e SDO se forem expostos e ainda precisarem ser configurados |
| O painel mostra BMP280 e a umidade está vazia | O BMP280 fornece temperatura e pressão. Consulte o modelo detectado no Monitor Serial |
| LED não acende com temperatura válida | Confira a polaridade, o resistor em série e a ligação em D4 ou D5 |
| O painel não abre | Confira a rede Wi-Fi, digite o endereço com `http://` e veja qual IP foi mostrado no Monitor Serial |

### Acesse pelo roteador

Para usar uma rede de **2,4 GHz**, preencha `WIFI_STA_SSID` e `WIFI_STA_PASSWORD` em [Config.h](../firmware/MonitorAr/Config.h) e grave novamente. Conecte o navegador ao mesmo roteador e abra com `http://` o IP mostrado no Monitor Serial. Se a conexão com o roteador falhar, procure a rede direta **`MonitorAr-UNO-R4`**. Para usar sempre a rede direta, deixe os dois campos vazios.

## 5. Use a demonstração

Na pasta principal do projeto, execute `python3 ferramentas/demo.py` para simular um BME280, ou `python3 ferramentas/demo.py --sensor bmp280` para simular o BMP280. O painel identifica os dados simulados. Use **Ctrl+C** no terminal para encerrar. [Abrir o painel simulado](http://127.0.0.1:8000/?demo=1)

Depois de editar o HTML, CSS ou JavaScript de `dashboard/`, rode `python3 ferramentas/gerar_dashboard.py` na mesma pasta para atualizar a página incorporada. Grave o firmware novamente para mostrar a mudança pelo Wi-Fi da placa.
