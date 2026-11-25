# Guia de apresentação — Monitor Ar

**Duração sugerida de 6 minutos, com demonstração.** Use a tabela como roteiro de fala. Se houver mais de uma pessoa, uma pode explicar montagem e sensores enquanto outra opera o painel.

## Antes de apresentar

- Ligue o ESP32 cedo para o PMS5003 estabilizar e o microSD gravar algumas linhas. Confira o horário no painel.
- Conecte o computador de apresentação ao Wi-Fi **`MonitorAr-ESP32`**, senha **`monitorar32`**. Abra **[http://192.168.4.1/](http://192.168.4.1/)** e confirme que os números chegam.
- Se a projeção depender da internet, teste a troca de rede antes ou deixe o painel no celular. A rede direta do ESP32 funciona localmente.
- Tenha o [modo simulado](#plano-b) pronto no computador. Confira antes se o Python 3 está instalado.

## Roteiro de fala

| Tempo | O que mostrar | Uma forma de explicar |
| --- | --- | --- |
| 0:00–0:45 | Protótipo e objetivo | “O Monitor Ar acompanha partículas suspensas no ar, temperatura e umidade. A ideia é observar como essas medidas variam em um ambiente e acessar os dados no celular.” |
| 0:45–1:45 | Sensores, relógio e cartão | “O PMS5003 usa um laser e um ventilador interno. A luz espalhada pelas partículas ajuda o sensor a estimar as concentrações. O AM2302 mede temperatura e umidade. O relógio DS3231 fornece a hora, e o cartão guarda os registros.” |
| 1:45–2:35 | Caminho dos dados | “O ESP32 recebe os dados do PMS5003 pela serial. Ele verifica o tamanho e a soma de verificação do pacote antes de usar os valores. Depois atualiza o display e envia a última leitura quando o navegador pede.” |
| 2:35–4:20 | Painel ao vivo, LEDs e botão | “O painel consulta a placa a cada três segundos. Ele mostra três medidas de partículas em microgramas por metro cúbico, além da temperatura e umidade. PM2,5 determina a faixa, e o botão altera o estado do som.” |
| 4:20–5:15 | Download do CSV | “A cada 15 segundos o monitor grava uma linha no cartão. Podemos baixar o arquivo enquanto o monitor está ligado e abrir as medições em uma planilha.” |
| 5:15–6:00 | Limites e encerramento | “As faixas são didáticas e reagem à leitura do momento. Para avaliar a qualidade do ar segundo um padrão oficial, é preciso aplicar os critérios e tempos de média apropriados e validar a medição.” |

Se precisar desenhar a arquitetura no quadro, use o esquema abaixo.

```text
PMS5003 ───────────┐
AM2302 ────────────┼──► ESP32 ─┬──► TFT, LEDs e buzzer
RTC DS3231 ────────┘           ├──► microSD (CSV)
                               └──► Wi-Fi local ──► painel do navegador
```

## Demonstração ao vivo

1. Mostre no display da bancada a temperatura, a umidade e as partículas. Confira os mesmos campos no navegador. As atualizações podem aparecer em instantes diferentes.
2. Aponte PM2,5 e a faixa atual. Mostre a unidade **µg/m³**, que indica microgramas de partículas por metro cúbico de ar. Explique os limiares do protótipo em 15 e 35 µg/m³.
3. Mostre o gráfico sendo preenchido. Use a série de partículas como exemplo de como acompanhar a variação ao longo de alguns minutos. Se a concentração estiver estável, use a própria estabilidade como resultado observado.
4. Pressione o botão e aponte no painel a mudança entre som habilitado e silenciado. Se houver faixa alta durante a apresentação, mostre também o efeito no buzzer. Se o sensor estiver em faixa baixa ou de atenção, explique a regra enquanto mostra o estado do botão. Use a simulação para ilustrar mudanças de faixa sem gerar fumaça ou poeira.
5. Baixe o CSV e abra o arquivo. Localize a hora de uma amostra e o respectivo PM2,5. Mostre que o gráfico acompanha a sessão, enquanto o cartão guarda registros para consultar depois.

## Plano B

Se faltar hardware ou a conexão cair, inicie a demonstração na pasta principal do projeto.

```bash
python3 ferramentas/demo.py
```

Abra [127.0.0.1:8000/?demo=1](http://127.0.0.1:8000/?demo=1). Diga à turma que o painel está recebendo dados simulados do computador e aponte a identificação no topo da página. O exemplo percorre as três faixas em um ciclo de cerca de um minuto. Use as curvas e o CSV para explicar o fluxo do software. Mostre na bancada as peças já montadas e indique quais etapas ainda dependem do sensor ou de outros componentes.

Se apenas o PMS5003 estiver ausente, também é possível mostrar ao vivo a temperatura e a umidade do AM2302 em uma aba. Na outra, use o simulado para exemplificar as leituras de partículas. Identifique a origem dos valores ao trocar de aba.

## Perguntas que podem aparecer

**O que significam PM1,0, PM2,5 e PM10?**  
São medidas de concentração em massa para faixas associadas a diâmetros de até aproximadamente 1, 2,5 e 10 micrômetros. As partículas menores também se enquadram nas faixas maiores. Somar as três leituras duplicaria parte da contagem em massa. [Manual PMS5003 da Plantower](https://www.aqmd.gov/docs/default-source/aq-spec/resources-page/plantower-pms5003-manual_v2-3.pdf)

**Por que usar PM2,5 no alerta?**  
É a medida de partículas finas escolhida para acionar o aviso do protótipo. O painel mantém as três medidas para comparação.

**Como o sensor mede poeira?**  
O ventilador movimenta o ar pela câmara do sensor. O laser ilumina as partículas e o sensor estima tamanho e concentração a partir da luz espalhada. [Manual PMS5003 da Plantower](https://www.aqmd.gov/docs/default-source/aq-spec/resources-page/plantower-pms5003-manual_v2-3.pdf)

**Precisa de internet?**  
Basta conectar o aparelho ao Wi-Fi local do ESP32. A placa serve o painel e as leituras na mesma rede.

**O que acontece se o cartão, o relógio ou o sensor falhar?**  
O painel mantém os serviços e medições disponíveis. Se faltar o cartão, o download pode ficar indisponível. Se o relógio perder a hora, um registro pode ter o horário vazio e ainda guardar o tempo de funcionamento. Se o sensor de partículas perder comunicação, o painel indica indisponibilidade até voltar a ter leituras válidas.

**Por que o número do monitor pode diferir de outro equipamento?**  
Sensores ópticos estimam massa e suas leituras variam conforme as partículas e as condições do ambiente, como umidade. Para um estudo quantitativo, seria preciso comparar o protótipo lado a lado com um equipamento de referência. [Perguntas sobre sensores de ar da EPA](https://www.epa.gov/air-sensor-toolbox/frequent-questions-about-air-sensors)

**Ele mede CO₂ ou gases?**  
O PMS5003 mede partículas. O AM2302 complementa com temperatura e umidade. Uma medida de CO₂ exigiria um sensor específico.

## Se for usar slides

1. **Objetivo.** Foto do protótipo, título e uma frase sobre o que ele acompanha.
2. **Montagem.** Sensores, ESP32, display, LEDs, RTC e cartão.
3. **Fluxo de dados.** O caminho do sensor até o painel e o CSV.
4. **Demonstração.** Abra o painel e mostre a leitura, o botão e o arquivo.
5. **Resultados e limites.** Cite o que foi efetivamente testado no protótipo e indique o que ainda depende de montagem ou validação.
