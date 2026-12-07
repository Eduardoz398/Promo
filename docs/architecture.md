# Arquitetura implementada

A UI recebe índices dos seis botões e o relógio monotônico em milissegundos. A máquina de estados `study` calcula os intervalos de foco sem dependência do hardware. O calendário usa dias civis locais, com semana começando segunda-feira e divisão dos intervalos em fronteiras de hora/dia/mês. Alterações no relógio são permitidas somente fora de uma sessão.

## Fluxo de gravação

1. Copiar o estado atual e aplicar uma ação pura da máquina de estados.
2. Persistir em NVS uma intenção com o novo estado e até dois registros (trecho de foco e resumo de sessão).
3. Gravar registros de 64 bytes em slots novos da partição `history`, com número de sequência e CRC32; reler para verificar.
4. Limpar a intenção em NVS.
5. Publicar o novo estado para a UI.

Na inicialização, a varredura encontra o último slot utilizado e a sequência válida mais alta. Registros incompletos são contados e ignorados. Uma intenção pendente é repetida; registros já presentes são comparados integralmente e não duplicados. Se o checkpoint indicava sessão ativa, ela é finalizada como interrompida, usando somente o tempo confirmado. Não se tenta estimar a duração do período desligado.

Configurações NVS usam magic/version. Uma versão desconhecida falha explicitamente; migrações futuras devem ser implementadas antes de mudar o schema. IDs de disciplinas não são reutilizados: exclusão lógica permite manter atribuição e nome do histórico. A renomeação atualiza o nome exibido para as sessões antigas do mesmo ID.

## Interface e memória

Um buffer indexado de 4 bits por pixel representa toda a tela e ocupa 76.800 bytes. O renderizador faz a composição em RAM; o driver converte para RGB565 e transmite somente linhas cujo hash mudou. Nenhuma alocação grande é feita por quadro. Uma colisão de hash de linha é teoricamente possível; a tela é toda redesenhada no primeiro frame após boot.

As consultas mantêm um cache por intervalo, filtro e quantidade de slots persistidos. A cada segundo, apenas o trecho de foco ainda aberto é acrescido ao resultado; os registros não são relidos a cada segundo quando o cache é válido.

O aplicativo usa uma única tarefa de UI. O polling dos botões ocorre entre frames, com debounce temporal de 30 ms. Uma gravação/consulta longa pode atrasar o processamento de uma pressão muito breve; testes físicos de responsividade ainda são necessários. A principal tarefa tem 16 KiB de stack para consultas e snapshots, com margem registrada na serial.

## Extensões

- RTC externo pode substituir a origem de horário sem mudar o cálculo monotônico.
- `connectivity` fornece status e amostras de hora via uma cópia protegida por lock. `ui_time` aplica a amostra somente fora de sessões. Credenciais são editadas em `ui_keyboard`, persistidas em chaves NVS separadas e aplicadas pelo laço principal; callbacks de rede não acessam UI nem armazenamento.
- `battery` publica uma cópia do estado para a UI; ADC e estimativa de carga permanecem fora de `study`.
- Exportação e retenção gerenciada exigem um fluxo explícito; não apagar registros automaticamente ao lotar.
- Novas versões precisam de migração de NVS e formato da partição e testes de recuperação.

Veja README.md para limites, operação e testes.

## Interface analógica (0.3)

`ui.c` coordena navegação e estudo; `ui_settings.c` concentra preferências, Wi-Fi e relógio; `ui_keyboard.c` reutiliza o teclado para nomes/SSID/senhas. `ui_widgets.c` desenha ícones e mostradores, e as telas de estudo e preferências têm renderizadores próprios. O quadro permanece em 4 bits; o mostrador é atualizado a cada 100 ms e apenas as linhas alteradas são transmitidas.

Sessões sem data civil recebem o bit `RECORD_UNDATED` no campo existente de flags. Durações continuam baseadas no relógio monotônico. Totais sem data são separados dos intervalos de calendário e as sessões são identificadas na lista. O formato de registros, partições e configurações anteriores permanece compatível. Pausar confirma imediatamente os trechos; retomar não duplica o tempo salvo; parar grava o resumo sem diálogo.

## Direcionais com retenção (12/11/2026)

`buttons` normaliza contatos de tipos diferentes no mesmo contrato de eventos: qualquer transição estável dos quatro direcionais, somente borda de pressão dos dois momentâneos. O restante da navegação não depende do estado elétrico. Pull-ups direcionais são ligados somente na janela de leitura, com 200 µs de acomodação; ficam desligados antes de retornar, inclusive quando há eventos simultâneos. Eventos simultâneos pendentes são consumidos antes da próxima amostragem. Não há ISR em entrada flutuante nem promessa de corrente total zero.

## Visual retrô (0.4)

`ui_widgets` centraliza molduras, itens selecionáveis, ícones pixelados, cabeçalhos e rodapé contextual. As setas são desenhadas diretamente, sem depender de glifos Unicode ausentes nas fontes. Cada tela informa sua ação ao rodapé através de seu estado atual; o renderizador não altera o contrato de navegação. A seleção usa inversão de cores ou moldura branca com cursor, preservando a cor do nome das disciplinas.

As fontes são rasterizações Latin-1 de DejaVu Sans Mono: textos pequenos em resolução nativa e títulos/números ampliados em múltiplos inteiros, sem suavização. `tools/generate_ui_fonts.py` reproduz os dados e `tools/render_previews.sh` renderiza estados de estudo, menus, campos, erros e listas com dados fictícios apenas no host. O framebuffer continua com 76.800 bytes e os mostradores permanecem atualizados a cada 100 ms quando em execução.

## Retorno aos botões momentâneos (19/11/2026)

Substitui a configuração com retenção descrita historicamente acima: os seis GPIOs usam pull-up contínuo e eventos somente na pressão estável por 30 ms. Soltura é filtrada para rearmar o próximo aperto, sem gerar comando. Mantida a entrega de eventos simultâneos pendentes. UI e pinagem permanecem iguais.

## Bateria e controles verticais (0.5)

`battery_model` contém conversão tensão/porcentagem e filtro, sem ESP-IDF. `battery` contém o driver ADC1, calibração e preferência versionada em um blob no namespace NVS `battery`. O laço principal aplica solicitações da UI e consulta o serviço a cada iteração; o serviço amostra no máximo a cada 2 segundos, sem tarefas adicionais. Uma falha invalida a leitura; nenhuma falha de bateria bloqueia o estudo. A configuração só muda em RAM após salvar com sucesso. Não há alteração do formato de disciplinas, sessões ou partições.

O ícone usa o estado publicado, sem ler o ADC no renderizador. Porcentagem/enabled/valid/error disparam atualização; detalhes de tensão atualizam também na tela Bateria. O monitor vem desligado até a montagem do divisor. O piso de 3000 mV é definido em `board.h`; ele descreve o indicador, não proteção elétrica.

Controles de estudo e de confirmação usam somente cima/baixo. Relógio e Pomodoro distinguem seleção de campo e edição com `editing_value`, alternada por OK. Abas inferiores e teclado mantêm esquerda/direita. A paleta, fontes, mostradores, seis botões e rodapé existentes continuam em uso.
