# Atividade ESP-IDF + Wokwi com DHT11

Aplicação embarcada em C para `ESP32-S3` usando `ESP-IDF`, com leitura periódica de temperatura e umidade e exibição no monitor serial.

Nesta entrega, o firmware foi configurado especificamente para `DHT11`, conforme a solicitação da atividade.

## Estrutura

- `main/main.c`: inicializa o DHT11 e imprime as leituras no serial.
- `components/dht/`: componente local com o driver do DHT11/DHT22.
- `diagram.json`: circuito Wokwi com `ESP32-S3 + sensor DHT no simulador`.
- `wokwi.toml`: configuração da simulação integrada ao VS Code.

## Observação sobre o sensor no Wokwi

A atividade solicita o uso do DHT11. No entanto, durante a montagem no Wokwi, foi identificado que a documentação oficial pública do simulador disponibiliza o componente `wokwi-dht22`, não tendo sido localizado um componente oficial equivalente chamado `wokwi-dht11`.

Por esse motivo, o circuito no `diagram.json` utiliza o componente oficial `wokwi-dht22`, enquanto o firmware foi mantido configurado como `DHT11`, conforme solicitado na atividade.

Como os sensores da família DHT utilizam comunicação digital por um único pino de dados, a montagem permanece equivalente para fins didáticos da atividade: VCC, GND e DATA conectado ao GPIO4.

Fontes consultadas em `2026-05-05`:

- https://docs.wokwi.com/parts/wokwi-dht22
- https://docs.wokwi.com/getting-started/supported-hardware
- https://github.com/wokwi/wokwi-part-tests

## Pino utilizado

- DHT11 `DATA` -> `GPIO4`
- DHT11 `VCC` -> `3V3`
- DHT11 `GND` -> `GND`

## Build no terminal

No shell comum do Windows, exporte primeiro o ambiente do ESP-IDF:

```powershell
$env:IDF_PATH='C:\esp\v6.0.1\esp-idf'
$env:IDF_TOOLS_PATH='C:\Espressif\tools'
$env:IDF_PYTHON_ENV_PATH='C:\Espressif\tools\python\v6.0.1\venv'
$env:ESP_IDF_VERSION='6.0.1'
$env:PATH='C:\Espressif\tools\cmake\4.0.3\bin;C:\Espressif\tools\ninja\1.12.1;C:\Espressif\tools\idf-exe\1.0.3;C:\Espressif\tools\ccache\4.12.1\ccache-4.12.1-windows-x86_64;C:\Espressif\tools\riscv32-esp-elf\esp-15.2.0_20251204\riscv32-esp-elf\bin;C:\Espressif\tools\xtensa-esp-elf\esp-15.2.0_20251204\xtensa-esp-elf\bin;C:\Espressif\tools\python\v6.0.1\venv\Scripts;' + $env:PATH
python $env:IDF_PATH\tools\idf.py set-target esp32s3
python $env:IDF_PATH\tools\idf.py build
```

## Simulação no VS Code

1. Abra esta pasta no VS Code.
2. Compile o projeto com a extensão ESP-IDF.
3. Abra o arquivo `diagram.json`.
4. Inicie a simulação do Wokwi.
5. Verifique o terminal serial com linhas no formato:

```text
I (...) dht11_app: Temperature: 24.0 C | Humidity: 8.8 %
```
