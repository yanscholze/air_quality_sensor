# Guia de apresentação do Monitor Ar

**Duração sugerida de 5 minutos.** A montagem usa uma Arduino UNO R4 WiFi, um sensor BME280 ou BMP280 e dois LEDs. Mostre qual sensor a placa detectou e o que cada leitura significa.

## Prepare a bancada

- Confira o sensor e o conversor de nível, quando necessário, com a placa desligada. Depois, ligue a Arduino por USB-C e confira a detecção no Monitor Serial a 115200 baud. [Guia visual](03-guia-visual-de-montagem.pdf) · [Manual de montagem](01-manual-de-uso.md#2-monte-o-circuito)
- Conecte o aparelho de apresentação ao Wi-Fi **`MonitorAr-UNO-R4`**, com a senha **`monitorar123`**. Aguarde algumas leituras para preencher o gráfico. [Abrir o painel](http://192.168.4.1/)
- Confira a temperatura do painel e o LED aceso. Com BME280, compare também a umidade no navegador com a leitura arredondada na matriz.

## Roteiro

| Tempo | O que mostrar |
| --- | --- |
| 0:00–0:45 | Apresente o objetivo. A placa acompanha temperatura e pressão. Com BME280, acompanha também a umidade relativa. |
| 0:45–1:30 | Aponte A4/SDA e A5/SCL. Explique que SDA leva os dados, SCL marca o ritmo e o firmware identifica o sensor ao consultar o barramento I²C. |
| 1:30–3:00 | Abra o painel e mostre modelo, grandezas e gráfico. Aponte a matriz integrada e diga se está exibindo umidade ou temperatura. |
| 3:00–4:20 | Compare a temperatura com o LED. O verde acende entre 18 e 28 °C. Fora dessa faixa, acende o vermelho. Use o modo simulado para ilustrar o outro estado se a temperatura da sala permanecer estável. |
| 4:20–5:00 | Resuma o caminho da leitura do sensor até o navegador e a diferença entre os dois modelos. |

```text
BME280 ou BMP280 ── I²C ──► UNO R4 WiFi ── Wi-Fi local ──► painel
                                  ├──► matriz de LEDs
                                  └──► LEDs verde e vermelho
```

## Plano B

Se o sensor ainda estiver fora da montagem ou a conexão cair, rode `python3 ferramentas/demo.py` na pasta do projeto. Abra a demonstração no mesmo computador e aponte o aviso de dados simulados antes de mostrar os gráficos. [Abrir a demonstração](http://127.0.0.1:8000/?demo=1)

## Perguntas frequentes

**Por que a umidade pode estar vazia?** O BMP280 fornece temperatura e pressão. A umidade relativa é uma grandeza adicional do BME280. Com um BME280 detectado e umidade indisponível, confira a leitura do sensor. [Ficha do BME280](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bme280-ds002.pdf) · [Ficha do BMP280](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bmp280-ds001.pdf)

**O que significam os LEDs?** Eles comparam a leitura de temperatura com a faixa de 18 a 28 °C escolhida para o projeto. Com a temperatura indisponível, ambos ficam apagados.

**O protótipo mede poeira?** As grandezas medidas são temperatura, pressão barométrica e, com o BME280, umidade relativa. A medição de partículas exigiria outro sensor.

**Precisa de internet?** Basta conectar o celular ou o computador à rede local da Arduino. Ela serve o painel e as leituras pelo Wi-Fi.
