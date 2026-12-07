# PROMO

Dispositivo de estudos com **ESP32-WROOM (4 MB)**, display **TFT ST7796S de 3,5 polegadas** e seis botões físicos. Desenvolvido em C com **ESP-IDF**, com interface retrô em retrato (320 × 480).

## Funcionalidades

- Cadastro, edição e exclusão de disciplinas pelo teclado na tela.
- Cronômetro com pausa, retomada e salvamento das sessões.
- Pomodoro com tempos de foco e pausas configuráveis.
- Histórico persistente e estatísticas diárias, semanais e mensais.
- Wi-Fi opcional para sincronizar data e hora.
- Indicador de bateria por ADC, com divisor de tensão 1:2.

O estudo funciona offline. Sessões sem horário sincronizado são preservadas como “sem data”. A navegação usa cima/baixo nos controles internos, esquerda/direita nas abas e no teclado, além de Confirmar e Voltar.

## Hardware

| Display | ESP32 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| CS | GPIO5 |
| RST | GPIO22 |
| DC/RS | GPIO21 |
| SDI/MOSI | GPIO23 |
| SCK | GPIO18 |

O BL deve ser conectado conforme o circuito de iluminação do módulo; o resistor depende da placa do display.

| Botão | GPIO |
|---|---|
| Cima | 32 |
| Baixo | 33 |
| Esquerda | 25 |
| Direita | 26 |
| Confirmar | 27 |
| Voltar | 19 |


## Compilar e gravar

Com o ESP-IDF instalado e seu `export.sh` carregado:

```bash
git clone https://github.com/Eduardoz398/Promo.git
cd Promo
idf.py build
idf.py -p /dev/ttyACM0 flash monitor
```

Ajuste a porta serial conforme seu computador. Ambiente utilizado: ESP-IDF `v6.1-dev-7651-gc712a0dde38`, alvo ESP32. Atualizações normais preservam o histórico; **não use `erase-flash`** para atualizar.

## Testes

Em Linux, com compilador C e Bash:

```bash
bash tests/run_host.sh
```

## Organização

- `components/`: display, gráficos, botões, estudo, armazenamento, interface, conectividade e bateria.
- `main/`: inicialização e ciclo principal.
- `tests/`: testes automatizados.
- `tools/`: geração de fontes e prévias.
- `docs/`: manual, arquitetura, validação e atribuições.

