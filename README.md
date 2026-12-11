# PROMO

Trabalho final da disciplina de Projeto Integrado II da UFC: um sistema embarcado de estudos offline com ESP32, display TFT e seis botões.

> ## 📄 [Leia o relatório técnico completo (PDF)](relatorio.pdf)
>
> Descrição do sistema e requisitos, plano de testes, testes executados por outro grupo, avaliação de IHC, correções, normas aplicáveis e resultado final.
>
> Vídeos: [stakeholder 1](stakeholders/PROMO_video_editado.mp4) · [stakeholder 2](stakeholders/PROMO_Diana_editado.mp4)
>
> 🧪 Evidências dos testes: [CT01 a CT18](Evidencias/)

## Objetivo

Ajudar estudantes a registrar e acompanhar o tempo de estudo sem depender de celular ou computador. O usuário cadastra disciplinas, mede sessões com cronômetro ou Pomodoro e consulta o histórico em estatísticas diárias, semanais e mensais.

## Integrantes

- Eduardo Lobo (Eduardoz398)
- Weryck Lemos (Weryck-Lemos)
- Julio Borges

## Funcionalidades

- Cadastro, edição e exclusão de disciplinas pelo teclado virtual na tela.
- Cronômetro com pausa, retomada e encerramento, salvando cada sessão.
- Pomodoro com foco, pausa curta, pausa longa e número de focos configuráveis.
- Histórico persistente em flash (NVS) e gráficos por dia, semana e mês, com filtro por disciplina.
- Wi-Fi opcional (2,4 GHz) para acertar data e hora via SNTP. Também é possível ajustar manualmente.
- Todas as telas acessíveis pelos seis botões, sem touchscreen.

## Componentes

- ESP32-WROOM com flash de 4 MB
- Display TFT ST7796S 3,5" SPI, 320 x 480 (retrato)
- 6 botões momentâneos (push button)
- Resistor de 330 ohms para o backlight do display
- Protoboard e jumpers, cabo USB para alimentação e gravação

## Esquema de conexões

Display (SPI, sem MISO):

| Display | ESP32 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| CS | GPIO5 |
| RST | GPIO22 |
| DC/RS | GPIO21 |
| SDI/MOSI | GPIO23 |
| SCK | GPIO18 |
| BL | 3V3 (via resistor de 330 ohms) |

Botões (um contato no GPIO, o outro no GND; pull-up interno do ESP32):

| Botão | GPIO |
|---|---|
| Cima | 32 |
| Baixo | 33 |
| Esquerda | 25 |
| Direita | 26 |
| Confirmar | 27 |
| Voltar | 19 |

O mapeamento está em [components/board/include/board.h](components/board/include/board.h).

## Dependências

- ESP-IDF (desenvolvido com v6.1-dev-7651-gc712a0dde38), alvo ESP32
- Python 3 e CMake, instalados junto com o ESP-IDF
- Compilador C do sistema (gcc ou clang) para os testes no computador


## Estrutura do repositório

- `components/`: display, gráficos, botões, estudo, armazenamento, interface, conectividade e bateria
- `main/`: inicialização e ciclo principal
- `tests/`: testes automatizados
- `tools/`: geração de fontes e prévias das telas
- `docs/`: manual, esquemático arquitetura, validação e atribuições
- `Evidencias/`: vídeos e imagens dos casos de teste
- `stakeholders/`: vídeos com os stakeholders
- `partitions.csv`, `sdkconfig.defaults`: configuração de partições e do projeto

## Licenças

Atribuições de fonte e do driver ST7796 em [docs/font-license.txt](docs/font-license.txt) e [docs/st7796-attribution.txt](docs/st7796-attribution.txt).
