# Manual de uso — Monitor Ar

O Monitor Ar acompanha partículas suspensas no ar, temperatura e umidade. O ESP32 mostra as últimas leituras no display, sinaliza a faixa de PM2,5 com LEDs e serve o painel no navegador pelo Wi-Fi. Com um cartão microSD, também guarda leituras para consultar depois em uma planilha.

## 1. Abra o painel enquanto reúne as peças

Com Python 3 instalado, abra um terminal na pasta principal do projeto e execute o comando abaixo.

```bash
python3 ferramentas/demo.py
```

Abra [127.0.0.1:8000/?demo=1](http://127.0.0.1:8000/?demo=1) no mesmo computador. O painel identifica as leituras simuladas. Use esse modo para conhecer a interface e ensaiar a apresentação. Para encerrar, pressione **Ctrl+C** no terminal. A seção 6 explica como abrir o painel com medições reais.

Se a porta 8000 estiver ocupada, rode `python3 ferramentas/demo.py --porta 8001` e abra o novo endereço mostrado no terminal.

## 2. Identifique as peças antes de ligar

| Peça | O que conferir |
| --- | --- |
| ESP32 | A montagem de referência usa um **ESP32 DevKit com ESP32-WROOM-32** e os GPIOs da tabela. Em modelos C3, S3 ou WROVER, confira a pinagem e adapte o projeto antes de ligar. |
| Display de 2,4″ | O firmware usa **TFT ILI9341, 320 × 240, com SPI**. Procure a identificação do controlador e pinos como SCK, MOSI, CS, DC e RST. Há displays de mesmo tamanho com outro controlador ou interface paralela. |
| AM2302 | É da família **DHT22**. Confirme VCC, GND e DATA na etiqueta ou no esquema. O sensor avulso pode precisar de um resistor de 10 kΩ entre DATA e 3,3 V. Confira se a versão em módulo ou com cabo já traz esse resistor. |
| RTC | Use um módulo **DS3231** compatível com alimentação e I²C de 3,3 V. Confira o tipo e a polaridade da pilha especificados para o módulo. Em placas com circuito de recarga, use a pilha recarregável indicada ou um módulo sem recarga compatível com pilha comum. |
| Módulo de cartão | Use um leitor microSD **SPI**, com sinais compatíveis com **3,3 V**, inclusive a saída MISO. A tensão de alimentação VCC depende do circuito da placa. Prepare um microSD de 4 a 32 GB em FAT32 e faça uma cópia dos dados antes de formatar. |
| PMS5003 | Separe o sensor e o cabo próprio. Confira a numeração do conector no desenho do fabricante, pois as cores dos fios dependem do cabo. A alimentação é de **5 V** e o TX usa lógica de **3,3 V**. |
| Buzzer | Use **buzzer ativo**, que emite o som com alimentação contínua. Separe um transistor de acionamento ou um módulo com entrada de 3,3 V e acionamento em nível alto. Confira a tensão e a corrente nominais do buzzer. |
| LEDs, botão e montagem | Separe três LEDs, três resistores de 220 a 330 Ω, um resistor de 10 kΩ para o botão, protoboard, cabos e uma fonte regulada de 5 V. Reserve jumpers suficientes para sinais, alimentação e GND. Seis jumpers servem para etapas isoladas. |

Os fabricantes ilustram módulos e sinais nos manuais do [ESP32 DevKitC](https://documentation.espressif.com/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html), do [TFT ILI9341 SPI da Adafruit](https://learn.adafruit.com/adafruit-2-4-color-tft-touchscreen-breakout/pinouts), do [AM2302/DHT22](https://learn.adafruit.com/dht/connecting-to-a-dhtxx-sensor), do [DS3231](https://www.analog.com/en/products/ds3231.html), dos [cartões SDHC](https://www.sdcard.org/developers/sd-standard-overview/capacity-sd-sdhc-sdxc-sduc/) e do [PMS5003](https://www.aqmd.gov/docs/default-source/aq-spec/resources-page/plantower-pms5003-manual_v2-3.pdf).

## 3. Monte e confira o circuito

### Alimentação

1. Tire o USB e desligue a fonte antes de mexer na protoboard. Com a placa sozinha, use o USB para gravar e conferir o firmware.
2. Faça um barramento de **GND comum** entre ESP32, fonte e módulos. Separe os barramentos de **3,3 V** e **5 V**. Algumas protoboards interrompem os barramentos no meio. Confira a continuidade com um multímetro.
3. Para a montagem completa, use uma fonte regulada de **5 V com capacidade de pelo menos 1 A**, conferindo a soma das correntes dos módulos. Alimente o PMS5003 com 5 V. Use o pino de entrada `5V/VIN` do ESP32 apenas se a documentação da placa confirmar que ele aceita 5 V. Ao usar essa entrada, retire o USB que fornece alimentação. Para depurar via USB com uma fonte separada para os periféricos de 5 V, una os GNDs e mantenha os positivos das fontes separados. [Opções de alimentação do ESP32 DevKitC](https://documentation.espressif.com/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html)
4. O AM2302 e o RTC da montagem de referência usam 3,3 V. Alimente TFT e leitor microSD conforme a documentação dos módulos. Confira a corrente disponível na saída `3V3` antes de concentrar vários módulos nela. Mantenha os sinais ligados aos GPIOs em 3,3 V.
5. Se tiver um capacitor eletrolítico de **100 µF com tensão nominal de pelo menos 10 V**, pode instalá-lo perto do PMS5003, entre 5 V e GND, com o polo negativo no GND. Ele ajuda nas variações rápidas de alimentação. Se a placa reiniciar, confira primeiro a fonte, a tensão nos módulos e os cabos.

### Pinagem

Use o número do **GPIO** serigrafado na placa. A tabela indica as ligações de sinal. Ligue também todos os GNDs e os respectivos pinos de alimentação.

| Componente | Terminal | Ligação |
| --- | --- | --- |
| TFT ILI9341 | SCK / CLK | GPIO18 |
| TFT ILI9341 | MOSI / SDI / SDA, quando marcado assim na interface SPI | GPIO23 |
| TFT ILI9341 | CS / TFT_CS | GPIO27 |
| TFT ILI9341 | DC / D-C / RS | GPIO26 |
| TFT ILI9341 | RST / RESET | GPIO25 |
| microSD | SCK / CLK | GPIO18 |
| microSD | MOSI / DI | GPIO23 |
| microSD | MISO / DO | GPIO19 |
| microSD | CS / SD_CS | GPIO13 |
| DS3231 | SDA | GPIO21 |
| DS3231 | SCL | GPIO22 |
| AM2302 | DATA / OUT | GPIO32 |
| PMS5003 | VCC, pino 1 | 5 V |
| PMS5003 | GND, pino 2 | GND comum |
| PMS5003 | TX, pino 5 | GPIO16, entrada RX do ESP32 |
| LED verde | Ânodo via resistor de 220 a 330 Ω | GPIO33 |
| LED amarelo | Ânodo via resistor de 220 a 330 Ω | GPIO14 |
| LED vermelho | Ânodo via resistor de 220 a 330 Ω | GPIO4 |
| Buzzer ativo | Entrada do acionador | GPIO17 |
| Botão | Um terminal de contato | GPIO34, com resistor de 10 kΩ até 3,3 V |
| Botão | Outro terminal de contato | GND |

- **Display e cartão.** GPIO18 e GPIO23 são compartilhados. Cada módulo tem seu próprio CS. Use GPIO19 para o MISO do leitor microSD e deixe o MISO do TFT sem ligação. Para a iluminação, confira se o pino `LED` ou `BL` do seu TFT é alimentação da luz ou entrada de controle, e se o módulo já limita a corrente. Os pinos de toque ficam livres. Se o display vier com slot microSD separado no mesmo módulo, use apenas um leitor e confira a pinagem desse slot antes de adotá-lo. [Exemplo de pinagem SPI de um TFT ILI9341](https://learn.adafruit.com/adafruit-2-4-color-tft-touchscreen-breakout/pinouts)
- **PMS5003.** Ligue somente VCC, GND e TX. O sensor envia os dados sozinho no modo ativo. RX, SET, RESET e os demais pinos ficam sem ligação. [Manual da Plantower](https://www.aqmd.gov/docs/default-source/aq-spec/resources-page/plantower-pms5003-manual_v2-3.pdf)
- **Relógio.** Confira se o módulo já tem resistores de pull-up para SDA e SCL. Se não tiver, use um resistor de 4,7 kΩ de cada sinal até 3,3 V.
- **LEDs.** Use um resistor em série para cada LED. O cátodo, normalmente a perna curta e o lado chato do encapsulamento, vai ao GND.
- **Botão.** O resistor mantém GPIO34 em nível alto enquanto o botão está solto. Pressionar o botão liga GPIO34 ao GND. Em um botão de quatro pernas, use um par que fecha contato apenas ao pressionar. Um multímetro em modo continuidade ajuda a identificar esse par. [Limites do GPIO34](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/peripherals/gpio.html)
- **Buzzer.** Em um módulo com acionador, ligue GPIO17 ao pino IN compatível com 3,3 V e alimente o módulo conforme a etiqueta. Para um buzzer avulso de baixa corrente, pode-se usar um NPN como BC337. Ligue GPIO17 à base por um resistor de 680 Ω, emissor ao GND, coletor ao negativo do buzzer e positivo do buzzer à sua fonte nominal. Confira a ordem dos terminais e a corrente de acionamento no datasheet do transistor. Se o buzzer for eletromagnético, use um diodo de proteção em paralelo com o buzzer, com a faixa do diodo no positivo.

Na caixa, deixe entrada e saída do PMS5003 livres e separadas para o ar circular. Posicione o AM2302 perto de uma abertura, longe do calor do ESP32 e do display. Na protoboard, mantenha os módulos separados para a carcaça metálica do PMS5003 ficar longe dos terminais. [Orientações de instalação do PMS5003](https://www.aqmd.gov/docs/default-source/aq-spec/resources-page/plantower-pms5003-manual_v2-3.pdf)

## 4. Grave o firmware

1. Instale o **Arduino IDE 2** no computador. Abra **Arquivo → Preferências** e acrescente o endereço abaixo ao campo de URLs adicionais do Gerenciador de Placas. [Guia de instalação da Espressif](https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html)

   ```text
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```

2. No **Gerenciador de Placas**, instale **esp32 by Espressif Systems**. Use a versão **3.3.13**, alvo de compilação do projeto.
3. No **Gerenciador de Bibliotecas**, instale os seguintes pacotes da Adafruit. Aceite as dependências oferecidas pelo IDE. [Instalação de bibliotecas no Arduino IDE](https://support.arduino.cc/hc/en-us/articles/5145457742236-Install-libraries-in-the-Arduino-IDE)

   - `Adafruit GFX Library`
   - `Adafruit ILI9341`
   - `DHT sensor library`
   - `RTClib`
   - `Adafruit BusIO`
   - `Adafruit Unified Sensor`

4. Abra [MonitorAr.ino](../firmware/MonitorAr/MonitorAr.ino) e mantenha todos os arquivos da pasta `firmware/MonitorAr/` juntos. O painel já vai junto no firmware.
5. Conecte a placa com um cabo USB **de dados**. Em **Ferramentas → Placa**, selecione o modelo da sua placa. Use **ESP32 Dev Module** para o DevKit clássico compatível. Em **Ferramentas → Porta**, selecione a porta que apareceu ao ligar a placa.
6. Clique em **Verificar** e depois em **Carregar**. Abra o **Monitor Serial** em **115200 baud**. Pressione **EN** se precisar reiniciar a placa e acompanhar as mensagens iniciais.

## 5. Teste por etapas

Desligue a alimentação antes de adicionar cada grupo. Assim fica mais fácil localizar um fio invertido ou uma peça incompatível.

| Etapa | O que esperar |
| --- | --- |
| ESP32 sozinho | A rede `MonitorAr-ESP32` aparece e o painel abre com as medições ainda indisponíveis. |
| TFT e AM2302 | A tela liga. Depois de alguns segundos aparecem temperatura em °C e umidade em %. |
| RTC | Após ajustar o relógio, confira a hora no painel. Desligue e religue para verificar se a pilha mantém a hora. |
| microSD formatado | Após 15 segundos, baixe o CSV. Após mais 15 segundos, baixe de novo e confira se surgiu outra linha. Campos de sensores ausentes ficam vazios. |
| PMS5003 | O painel passa pelo aquecimento. Aguarde cerca de 30 segundos a partir dos primeiros dados válidos antes de verificar PM1,0, PM2,5 e PM10. Se o sensor parar de enviar dados por 12 segundos, as medições de partículas ficam indisponíveis. Ao voltar a enviar, ele passa pelo aquecimento novamente. |
| LEDs, botão e buzzer | Com PM2,5 disponível, o LED da faixa acende. Pressione o botão uma vez e confirme a troca do estado sonoro no painel. O buzzer emite pulsos quando a faixa é alta e o som está habilitado. |

Se o seu display de 2,4″ tiver outro controlador ou ainda estiver fora da montagem, defina `TFT_ENABLED = false` em [Config.h](../firmware/MonitorAr/Config.h) e grave novamente para testar só pelo navegador. Volte a definir como `true` quando instalar um display compatível.

### Ajuste do relógio

Com o DS3231 ligado, abra o **Monitor Serial** em **115200 baud**, selecione **Nova linha** no campo de final de linha e envie um comando no formato abaixo.

```text
RTC 2026-11-25 14:30:00
```

Troque o exemplo pela data e hora local do momento. Verifique a confirmação no monitor e confira o horário no painel. Se a hora se perder ao desligar, confira a pilha, a polaridade e o contato do suporte. O firmware registra a hora do RTC ajustado manualmente.

## 6. Use o painel real

1. Ligue o monitor e conecte o celular ou computador ao Wi-Fi **`MonitorAr-ESP32`** com a senha **`monitorar32`**.
2. Caso o aparelho indique que essa rede está sem internet, escolha **manter a conexão**. No navegador, abra **[http://192.168.4.1/](http://192.168.4.1/)**.
3. Acompanhe as medições e o estado dos sensores. Em **Evolução das leituras**, escolha a métrica e o período do gráfico. O painel consulta o ESP32 aproximadamente a cada **3 segundos**. Se a conexão cair, reconecte ao Wi-Fi e aguarde a próxima atualização.
4. Use o botão físico para silenciar ou reativar o buzzer. O botão altera o som, e os LEDs continuam mostrando a faixa de PM2,5. Ao reiniciar, o som volta a estar habilitado.

| PM2,5 instantâneo | Faixa didática | Indicação local |
| --- | --- | --- |
| Menor que 15 µg/m³ | Baixa | Verde |
| De 15 até menos de 35 µg/m³ | Atenção | Amarelo |
| A partir de 35 µg/m³ | Alta | Vermelho e pulsos sonoros com o som habilitado |
| Medição indisponível | Indisponível | LEDs apagados |

As faixas são convenções do protótipo para indicar mudanças imediatas nas partículas finas. O Índice de Qualidade do Ar (IQAr) segue critérios próprios e usa, por exemplo, médias de 24 horas para PM2,5 e PM10. Este protótipo cobre partículas, temperatura e umidade. Para medir gases como CO₂, seria necessário acrescentar um sensor adequado. [Orientação para o IQAr do Ministério do Meio Ambiente](https://www.gov.br/mma/pt-br/assuntos/meio-ambiente-urbano-recursos-hidricos-qualidade-ambiental/qualidade-do-ar/indice-de-qualidade-do-ar-iqar/orientacao-tecnica-indice-de-qualidade-do-ar-jan-25.pdf)

### Conexão opcional pelo roteador

No [Config.h](../firmware/MonitorAr/Config.h), preencha `WIFI_STA_SSID` e `WIFI_STA_PASSWORD` com os dados de uma rede de 2,4 GHz e grave o firmware novamente. Com o celular ou computador na mesma rede, digite `http://` seguido do IP que aparece no Monitor Serial e no TFT. A rede direta do monitor continua disponível em **[http://192.168.4.1/](http://192.168.4.1/)** quando o aparelho está conectado a ela. Antes de compartilhar o código, remova credenciais pessoais.

## 7. Baixe e abra o histórico

1. Com o cartão presente desde a inicialização, deixe o ESP32 ligado por pelo menos **15 segundos**. Antes do primeiro registro em um cartão recém-formatado, o download pode falhar. Se abrir `/historico.csv` diretamente no navegador, aparece a mensagem **Histórico ainda vazio**.
2. Use o controle de download do painel, ou abra `/historico.csv` no mesmo endereço. O ESP32 acrescenta uma linha a cada **15 segundos**, inclusive quando algum sensor está ausente.
3. Ao importar o CSV em uma planilha, escolha **vírgula** para separar as colunas e **ponto** como separador decimal. O arquivo traz hora local, tempo desde a inicialização, valores dos sensores e faixa de PM2,5. Quando uma medição ou a hora estiver indisponível, a respectiva célula fica vazia.
4. Para remover ou inserir o cartão pelo leitor físico, desligue o monitor primeiro. Para exportar enquanto o monitor funciona, use o download pelo navegador.

O gráfico mostra as leituras recentes coletadas na sessão do navegador. Os registros guardados no cartão podem ser consultados depois pelo CSV.

## 8. Resolva os problemas mais comuns

| Sintoma | O que verificar |
| --- | --- |
| Nenhuma porta aparece no Arduino IDE | Troque por um cabo USB de dados, conecte direto ao computador e reabra a lista de portas. |
| A gravação para em `Connecting...` | Na placa clássica com botões BOOT e EN, segure **BOOT**, toque **EN** e solte BOOT. Tente carregar novamente. Ao terminar, toque **EN** com BOOT solto se o programa não iniciar. [Modo de gravação da Espressif](https://docs.espressif.com/projects/esptool/en/latest/esp32/advanced-topics/boot-mode-selection.html) |
| Erro de biblioteca ausente | Confira o primeiro erro de compilação e instale a biblioteca correspondente pelo gerenciador. Se o erro mencionar `DashboardPage.h`, confira se você está com a pasta completa do projeto. |
| Painel não abre | Confira se está na rede do ESP32 e digite o endereço completo com `http://`. Mantenha a conexão mesmo com o aviso de rede sem internet. |
| Tela branca, apagada ou ilegível | Confira controlador, modo SPI, iluminação, alimentação e pinos CS, DC e RST. Teste o display com o microSD desligado para isolar problemas do barramento. |
| Temperatura ou umidade vazia | Confira DATA em GPIO32, a ordem dos fios, o resistor de pull-up e o GND. Use fios curtos. |
| Partículas indisponíveis | Aguarde a estabilização e confira VCC de 5 V, GND comum e TX do sensor ligado a GPIO16. Confira também se a entrada e a saída de ar estão livres. |
| Hora vazia ou incorreta | Confira SDA e SCL nos GPIOs corretos, depois envie o comando `RTC` novamente. Teste a pilha se a hora voltar a se perder. |
| Sem CSV | Confira FAT32, o CS em GPIO13 e o MISO em GPIO19. Desligue, encaixe o cartão e religue. Aguarde o primeiro registro. |
| ESP32 reinicia com tudo ligado | Meça as tensões nos módulos, teste uma fonte adequada e revise GND, conectores e capacidade do regulador de 3,3 V. Adicione os módulos um por vez. |
| Botão alterna sozinho ou buzzer fica mudo | Confira o pull-up do botão em GPIO34, se o som está habilitado no painel, a polaridade do buzzer, seu acionador e se ele é ativo. O pulso sonoro depende da faixa alta. |

## 9. Atualize o painel no firmware

Depois de editar os arquivos de `dashboard/`, execute o comando abaixo na pasta principal e carregue o sketch novamente pelo Arduino IDE. A ferramenta atualiza `DashboardPage.h`, arquivo usado para incluir o painel na memória do ESP32.

```bash
python3 ferramentas/gerar_dashboard.py
```

Se mudar `LIMIAR_ATENCAO` ou `LIMIAR_ALTA` em `Config.h`, atualize também os números da legenda de faixas em `dashboard/index.html` antes de regerar o arquivo. Assim o painel explica as mesmas faixas calculadas pelo ESP32.
