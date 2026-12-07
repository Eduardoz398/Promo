# PROMO — estudo offline no ESP32

Aplicativo ESP-IDF nativo para ESP32-WROOM, flash de 4 MB, display SPI ST7796S em **retrato (320 × 480)** e seis botões momentâneos, com pull-ups internos contínuos.

## Funcionalidades implementadas

- **RF01:** cadastrar, editar e excluir disciplinas pelo teclado virtual; letras maiúsculas/minúsculas, números e acentos. Exclusão preserva o histórico e permite restauração na engrenagem.
- **RF02:** cronômetro por disciplina com início, pausa, retomada e encerramento imediato pelo ícone de parar.
- **RF03:** sessões persistidas com disciplina, data/hora inicial e duração efetiva de foco. Lista mostra as oito sessões mais recentes do período/filtro selecionado; todas permanecem armazenadas e participam dos totais.
- **RF04:** totais e gráficos por dia (horas), semana (segunda a domingo) e mês (dias), com filtro por disciplina e consulta a períodos anteriores. Intervalos que atravessam meia-noite são distribuídos entre os dias.
- **RF05:** todas as funções do aplicativo acessíveis pelos seis botões.
- **RF08:** Pomodoro com foco, pausa curta, pausa longa e número de focos configuráveis. Somente foco é contado; cada nova etapa aguarda confirmação.

A interface 0.5 usa estética de console retrô: fontes monoespaçadas com números pixelados, molduras retas, marcador vertical e seleção em alto contraste. Mantém fundo escuro, destaque laranja, cores por disciplina e mostradores analógicos. Não usa touchscreen. O rodapé desenha as quatro setas e mostra suas funções, além de OK e Voltar, conforme a tela. Listas avançam por itens com indicador de posição, sem rolagem animada.

## Primeiro uso

1. Em **Estudar → Nova disciplina**, digite o nome pelo teclado virtual.
2. Abra uma disciplina e confirme o ícone ▶ para iniciar. O nome mantém sua cor.
3. Durante a sessão, escolha ⏸/▶ para pausar e retomar, ou ■ para encerrar. Pausar salva imediatamente; parar encerra e salva sem pergunta. Voltar permite navegar mantendo a sessão.
4. Esquerda/direita alternam Estudar, Histórico e a engrenagem. Cima/baixo selecionam; OK executa.
5. Na **engrenagem**, escolha o modo de estudo e configure Pomodoro: presets de foco 25/50 minutos, foco personalizado, pausas e ciclos. No Pomodoro e no relógio, cima/baixo escolhem o campo; OK entra na edição, cima/baixo alteram o valor e OK conclui a edição. Ao final, selecione Salvar. Controles internos ficam em coluna; esquerda/direita continuam nas abas inferiores e no teclado.
6. Em **engrenagem → Wi-Fi**, digite SSID e senha e escolha Salvar e conectar. A senha fica mascarada; o teclado tem maiúsculas, minúsculas, acentos e símbolos. Rede de 2,4 GHz, aberta ou WPA/WPA2 pessoal; sem portal cativo ou autenticação empresarial.
7. O dispositivo reconecta à rede salva e busca a hora via SNTP em segundo plano. O status aparece em Wi-Fi; data/hora manual continuam disponíveis na engrenagem.
8. No Histórico, consulte dia/semana/mês, períodos anteriores, disciplinas e sessões.

O relógio usa Fortaleza/UTC-3. Sem RTC com bateria, a hora deixa de ser válida após desligar até sincronizar ou ajustar manualmente. Isso **não bloqueia o estudo**: sessões iniciadas sem hora ficam identificadas como “sem data”, com duração preservada e total separado dos gráficos por período. Elas não recebem uma data presumida posteriormente. Uma sincronização durante sessão ativa só passa a valer depois de encerrá-la.

## Hardware validado pelo usuário

Display: VCC → 3V3, GND → GND, CS → GPIO5, RST → GPIO22, DC/RS → GPIO21, SDI/MOSI → GPIO23, SCK → GPIO18.

BL precisa estar ligado. Para o primeiro teste foi orientado BL → resistor de 330 Ω → 3V3; a montagem exata não foi medida. A imagem apareceu após a ligação. Cores foram corrigidas com INVOFF (0x20). A ocorrência de tela branca após montar os botões foi resolvida pelo usuário ao reconectar o **SCK solto**.

| Botão | GPIO | Outro contato |
|---|---:|---|
| Cima | 32 | GND |
| Baixo | 33 | GND |
| Esquerda | 25 | GND |
| Direita | 26 | GND |
| Confirmar | 27 | GND |
| Voltar | 19 | GND |

Desde 19/11/2026, os seis comandos voltaram a usar botões momentâneos ligados ao GND, mantendo os GPIOs da tabela. O firmware usa pull-up interno contínuo e gera um evento apenas ao pressionar, após 30 ms de debounce. Soltar ou manter pressionado não gera novos eventos. Um botão pressionado durante o boot deve ser solto antes do próximo acionamento. A leitura por duas bordas e a polarização temporária dos interruptores foram retiradas.

O diagnóstico segue disponível na engrenagem. Cada aperto soma 1; soltar não soma. O visual retrô permanece.

O display não usa MISO: não é possível ler seu identificador ou confirmar eletricamente as conexões pelo firmware. GPIO19 foi reservado para Voltar; revisar esse mapa antes de introduzir um periférico SPI que precise de MISO.

## Indicador de bateria

**Montagem informada pelo usuário:** dois resistores de 1 MΩ, mantendo a divisão 1:2. Nesse caso o consumo do divisor é aproximadamente 2,1 µA a 4,2 V; recomenda-se fortemente o capacitor de 100 nF na entrada do ADC. O exemplo de 100 kΩ abaixo é a proposta inicial.

Para uma célula de lítio de 3,7 V nominal / 4,2 V carregada, use **GPIO34 (ADC1, canal 6)**. Este pino está livre no mapa atual e o ADC1 permite continuar usando Wi-Fi.

Com a montagem desligada, conecte:

```text
Bateria (+) ── R1: 100 kΩ ──┬── GPIO34
                           │
                      R2: 100 kΩ
                           │
Bateria (−) ────────────────┴── GND da ESP32
```

Adicione um capacitor cerâmico de **100 nF entre GPIO34 e GND**, perto da placa. Os dois resistores devem ter o mesmo valor; preferencialmente tolerância de 1%. Assim, 4,2 V na bateria produzem 2,1 V no ADC. O consumo contínuo do divisor é aproximadamente 21 µA a 4,2 V, inclusive com a medição desativada. Esse divisor é apenas para medir: não alimente o GPIO34 diretamente com a bateria.

Depois de montar, entre em **engrenagem → Bateria → Ativar medição**. A preferência permanece salva após reiniciar. Na primeira instalação a leitura fica desligada e o ícone superior mostra `--`, evitando apresentar uma leitura de entrada desconectada como carga real. Desative a medição antes de retirar o divisor. Uma entrada flutuante não pode ser identificada de forma confiável pelo firmware.

A faixa escolhida para o indicador é **3,0 V = 0% e 4,2 V = 100%**; no ADC isso equivale a 1,5–2,1 V. A fórmula é `limitar(arredondar((V_bateria − 3,0) / 1,2 × 100), 0, 100)`. Exemplo: 3,7 V indica aproximadamente 58%. É uma estimativa linear por tensão; carga, temperatura, envelhecimento e a curva da célula alteram a relação entre tensão e capacidade. O limite de 3,0 V não substitui a proteção da célula nem desliga a alimentação. Consulte a especificação da bateria antes da montagem final.

O componente separado `battery` usa leitura de 12 bits, atenuação de 12 dB, calibração eFuse quando disponível (referência nominal de 1100 mV como alternativa), 16 amostras a cada 2 segundos, média das 8 centrais e filtro exponencial. Falhas de leitura/calibração e saturação invalidam a porcentagem. A tela Bateria exibe as duas tensões para comparação com multímetro. O ícone fica vermelho em até 15%.

Referências: [ADC1 e ADC2 no ESP32](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/peripherals/adc.html), [multiamostragem e capacitor de 100 nF](https://docs.espressif.com/projects/esp-idf/en/v4.4.8/esp32/api-reference/peripherals/adc.html), [limitações da estimativa de carga por tensão — TI](https://www.ti.com/content/dam/videos/external-videos/en-us/7/3816841626001/6202855669001.mp4/subassets/fundamentals_of_battery_gauging_algorithms_final.pdf).

## Compilar e gravar

```bash
source /home/eduardo/Desktop/EC/6-semestre/projeto-integrado/esp/esp-idf/export.sh
idf.py build
idf.py -p /dev/ttyACM0 flash
idf.py -p /dev/ttyACM0 monitor
```

Ambiente instalado: ESP-IDF commit `c712a0dde38` (o export.sh anuncia 6.2; o checkout se identifica como `v6.1-dev-7651-gc712a0dde38`). Nenhuma migração de SDK foi feita.

Atualizações normais com `idf.py flash` preservam NVS e histórico. **Não usar `erase-flash` para atualizar**, pois remove dados. A primeira inicialização prepara a partição `history` exclusiva do PROMO. O firmware anterior completo está salvo localmente em `backups/original-4mb.bin`, com SHA256; diagnóstico validado em `backups/diagnostic-tested.bin`.

## Organização

| Componente | Responsabilidade |
|---|---|
| `board` | Pinagem, resolução e velocidade SPI |
| `display` | Inicialização ST7796S e envio das linhas alteradas |
| `graphics` | Buffer de 4 bits por pixel, primitivas, paleta e fontes UTF-8/Latin-1 |
| `buttons` | Debounce e eventos físicos |
| `study` | Disciplinas, máquina de estados, calendário, sobreposição temporal e CRC; C independente do ESP-IDF |
| `storage` | Configuração/checkpoints NVS, transações recuperáveis e registros append-only na flash |
| `ui` | Navegação, coordenação das ações, consultas e renderização em arquivos separados |
| `connectivity` | Conexão Wi-Fi e SNTP assíncronos, com status protegido entre tarefas |
| `battery` | ADC1 calibrado, filtragem, estimativa percentual e preferência em NVS própria |
| `main` | Inicialização e ciclo de eventos |

Wi-Fi/SNTP e medição de bateria são serviços opcionais separados. Novos serviços podem consumir o modelo de estudo e os eventos sem alterar a lógica dos botões ou do calendário. O desenho atual é de tarefa única; chamadas de UI/graphics/storage devem continuar serializadas.

## Persistência, capacidade e limites

- Até **32 disciplinas**, contando ativas e excluídas, com nomes de até 24 caracteres e 48 bytes UTF-8. É possível restaurar e renomear disciplinas excluídas.
- Partição de histórico: `0x190000`, tamanho `0x270000`; cabeçalho de 4 KiB e **39.872 registros de 64 bytes**. O subtipo `0x40` é um formato próprio; não é SPIFFS.
- Cada trecho contínuo de foco gera um registro, e cada sessão concluída gera um resumo. Pausas e ciclos consomem registros adicionais. Uma sessão simples, sem pausas, usa dois registros; capacidade não deve ser anunciada como número fixo de dias/anos.
- Checkpoint NVS a cada 60 segundos durante sessão ativa e nas mudanças de estado. Após perda de energia, recupera até o último checkpoint confirmado e encerra a sessão como interrompida. Pode perder o foco ainda não confirmado, até aproximadamente 60 segundos em execução normal. Tempo desligado não é contado.
- Registro com versão e CRC, intenção transacional persistida antes da gravação, deduplicação após reinício, descarte de slots parcialmente escritos e verificação por releitura.
- Quando o espaço acaba, novas gravações são bloqueadas. O histórico existente não é sobrescrito automaticamente. Exportação e limpeza gerenciada são extensões futuras.
- Falhas de armazenamento bloqueiam o registro de estudo e mostram o erro; uma partição inicializada com cabeçalho corrompido não é formatada automaticamente.
- Não há bateria de relógio. Ajuste manual de relógio e alteração de Pomodoro são bloqueados durante uma sessão; SNTP é aplicado após encerrá-la.
- Credenciais e preferências usam chaves NVS separadas, sem mudar o formato do histórico existente. Senhas não aparecem nos logs; a NVS atual não é criptografada.
- Fontes incorporadas cobrem Latin-1 (incluindo acentos portugueses). Renderização com paleta de 16 cores; framebuffer ocupa **76.800 bytes**. A primeira tentativa com 8 bits excedeu a memória disponível no início do RTOS; foi corrigida antes da validação final.

## Testes e evidências

```bash
bash tests/run_host.sh
```

Testes executam o código real com hardware simulado e UBSan:

- debounce, oscilações, pressão longa, nova pressão e eventos simultâneos;
- limites de bateria, filtragem, ADC desativado, erros/saturação, persistência e falha de commit;
- cadastro/edição/exclusão, IDs estáveis, cronômetro sem pausas, divisão na meia-noite, fases de Pomodoro;
- calendário completo de 2020 a 2099, incluindo anos bissextos;
- escrita parcial, falha de commit, recuperação/deduplicação, lotação e proteção contra formatação indevida;
- navegação pelos seis eventos, teclado com acentos, ajuste manual de data, estatísticas e recuperação após reinício.

`tools/render_preview.c` usa a mesma renderização da placa. Imagens em `tools/previews/` contêm **dados ilustrativos apenas no simulador**, nunca inseridos no histórico da placa. A conversão do framebuffer de 8 para 4 bits foi comparada pixel a pixel em sete telas.

Na versão 0.3, o usuário confirmou os controles e o visual na placa. Conexão Wi-Fi/SNTP real e reconexão após reinício aguardam o teste do usuário; os testes automatizados de rede usam status simulados. Resultados de compilação, gravação e serial são preservados em `docs/validation.md`.

Fontes: DejaVu Sans/Mono, licença em `docs/font-license.txt`. Inicialização do controlador baseada na referência Adafruit, atribuição em `docs/st7796-attribution.txt`.

Referências técnicas:
- https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/peripherals/gpio.html
- https://github.com/adafruit/Adafruit-ST7735-Library/blob/master/Adafruit_ST7796S.cpp
