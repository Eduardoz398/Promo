# Validação da versão 0.5 — 26/11/2026

- Sete suítes host passaram com UBSan: botões, bateria, domínio, armazenamento, UI, controles/Pomodoro e rede. Evidência: `battery-host-tests.log`.
- O teste de bateria executa o driver e modelo reais com ADC/NVS simulados: limites, média aparada, filtro sem rampa inicial, intervalo de amostragem, calibração, falhas de leitura/conversão, saturação, ativação/desativação, reinicialização, configuração inválida e falha de commit. Não equivale a medir a montagem real.
- Testes de UI verificam navegação vertical, edição do relógio/Pomodoro, acesso à nova tela Bateria, pedidos de ativação/desativação e Voltar. Abas e teclado continuam usando esquerda/direita.
- Compilação ESP-IDF concluída sem erros; imagem de 0xee710 bytes, 38% livres na partição do aplicativo. Gravação concluída com hash verificado: `battery-build.log`, `battery-flash.log`. Sem apagar NVS ou partição de histórico.
- Telas geradas pelo renderizador real e inspecionadas: estudo, cronômetro/Pomodoro, estatísticas, Bateria e ícone 100%. Valores nas prévias são exclusivamente fictícios, em `tools/previews/`.
- Boot real observado por 24 segundos: versão 0.5, **28/39.872 registros e zero danificados**, sem erros ou reinicialização espontânea durante a captura. Heap livre 172.052 bytes, mínimo 171.696; margem de stack 9.200 bytes, com medição e Wi-Fi desligados. Evidência: `battery-serial.log`.
- Backup do firmware anterior: `backups/pre-battery-20261126/firmware.bin`.
- **Pendente:** montagem do divisor e comparação das tensões com multímetro. A primeira configuração mantém a medição desativada; `--` no ícone é esperado. Validação do usuário sobre controles/visual nesta versão também pendente.
- Wi-Fi/SNTP real continua aguardando ensaio do usuário; testes de status de rede são simulados.

---

# Retorno aos seis botões momentâneos — 19/11/2026

- Pull-ups internos contínuos restaurados nos seis GPIOs. Evento somente na pressão estável por 30 ms; sem evento na soltura ou repetição ao segurar. Pinagem e visual retrô preservados.
- Testes passaram para 64 combinações de boot, ciclos de pressão/soltura dos seis botões, repiques, acionamentos simultâneos e pull-ups continuamente ativos. Demais suítes também passaram: `momentary-host-tests.log`.
- Compilação ESP-IDF e gravação concluídas, com hash verificado: `momentary-build.log`, `momentary-flash.log`. Boot observado por 14 s sem erro; reconhecidos 20 registros, zero danificados: `momentary-serial.log`.
- Diagnóstico atualizado para informar que soltar não conta. Avaliação física dos novos botões permanece a confirmar pelo usuário.

---

# Validação visual retrô 0.4 — 12/11/2026

- Redesign aplicado a início, histórico, sessões, disciplinas excluídas, teclado, relógio, preferências, Wi-Fi, Pomodoro, estudo, confirmação e armazenamento. Controles com molduras retas, cursor/inversão de cores, fontes monoespaçadas e números com escala inteira de pixels.
- Rodapé único mostra setas para cima/baixo/esquerda/direita e ações contextuais de OK/Voltar. O diagnóstico segue acessível na engrenagem; boot voltou para Estudar.
- Revisão visual de vinte estados com o renderizador real: `tools/previews/contact-sheet.png`. Nomes longos quebram por palavras; teclado preserva acentos e mascara senhas; totais longos usam fonte menor quando necessário. Prévia usa apenas dados fictícios do host.
- Todas as seis suítes host passaram com UBSan: `retro-host-tests.log`. Driver do D-pad com retenção permanece o validado pelo usuário.
- Compilação e gravação concluídas, hashes verificados: `retro-build-final.log`, `retro-flash.log`. App ocupa 0xec140 bytes da partição de 0x180000 bytes (39% livres).
- Boot físico observado por 24 s sem erro ou reinício espontâneo: `retro-serial.log`. Reconhecidos 20 registros, zero danificados. Heap livre 172.376 bytes, mínimo 172.204; margem de stack 9.216 bytes, sem Wi-Fi ativo.
- Backup anterior: `backups/pre-retro-20261112/firmware.bin`. Histórico e NVS preservados.
- Avaliação das fontes e seleção no display físico: aguardando opinião do usuário. Sincronização real Wi-Fi/SNTP permanece pendente do teste anteriormente adiado.

---

# Validação do D-pad com retenção — 12/11/2026

- Usuário confirmou mesmos GPIOs 32/33/25/26 ligados ao GND e alternância de estado a cada aperto. OK/Voltar permanecem momentâneos.
- Driver testa as duas transições com debounce de 30 ms; pull-ups direcionais desligados entre janelas de leitura de 200 µs mais overhead. Sem repetição ao manter estado; nenhuma mudança de pinagem.
- Suíte de botões passou para as 16 combinações iniciais dos quatro interruptores, alternâncias repetidas, repiques em ambas as direções, entradas simultâneas e comportamento de pressão/soltura de OK/Voltar. Mocks verificam polarização antes da leitura e pull-ups desligados ao retornar.
- Teste de UI verifica grade nas quatro direções, contagem única, OK e saída por Voltar. Todas as seis suítes passaram com UBSan: `dpad-host-tests.log`.
- Compilação e gravação concluídas com hash verificado: `dpad-build.log`, `dpad-flash.log`.
- Boot real na tela de teste (screen=10), histórico reconhecido com 20 registros e zero danificados. Heap livre 172.376 bytes, mínimo 172.204; stack livre 9.216 bytes: `dpad-serial.log`.
- Tela de teste revisada pelo renderizador real em `tools/previews/dpad-test.png`. Inversão de cores, cursor e legendas direcionais; redesign completo aguardará este teste de hardware.
- Corrente e tempo de acomodação não medidos com instrumentos. A economia refere-se ao pull-up do contato fechado, não ao consumo total da placa; a tensão de entrada flutuante não é usada para produzir eventos.
- Validação física dos apertos: usuário confirmou “funcionou” em 12/11/2026.
- Backup do firmware anterior: `backups/pre-dpad-20261112/firmware.bin`. NVS/histórico não foram apagados.

Referência GPIO ESP-IDF: https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/peripherals/gpio.html

---

# Validação da versão 0.3 — 29/10/2026

- Usuário confirmou nesta versão: **“Controles e visual bons”**.
- Seis suítes host passaram com UBSan: botões, domínio, persistência, UI, controles/Pomodoro e configuração de rede/hora. Logs em `analog-host-tests.log`.
- Compile e gravação ESP-IDF concluídos; esptool verificou hashes. Evidências: `analog-build.log`, `analog-flash.log`.
- Inicialização real observada por 24 segundos, sem erros, reinicialização espontânea ou watchdog. Serial: `analog-serial.log`.
- Histórico existente reconhecido: **14 / 39.872 registros, zero danificados**. Partições e esquema de dados anteriores preservados.
- Heap livre estável: 172.276 bytes, mínimo 171.840; margem de stack principal 9.216 bytes. Medição com Wi-Fi desligado.
- Telas revisadas usando o renderizador real no host: `bash tools/render_previews.sh`; exemplos em `tools/previews/`.
- Backup completo anterior à atualização: `backups/pre-analog-20261029/flash.bin`, 4.194.304 bytes, SHA256 no mesmo diretório.
- **Pendente:** associação Wi-Fi real, obtenção de hora SNTP e reconexão após reinício. Usuário optou por testar depois. Testes host verificam entrada/persistência de credenciais e aplicação de amostras simuladas de hora, não o rádio/servidor real.
- Corte físico durante gravação continua não ensaiado nesta versão; falhas e recuperação são cobertas nos testes simulados.

---

# Validação da versão 0.2

- Compilação ESP-IDF concluída e gravação verificada por hash.
- Driver em retrato: MADCTL 0x48, 320 × 480, RGB565, INVOFF.
- Firmware iniciou na placa após conversão do framebuffer para 4 bpp.
- Histórico inicializado: 0 / 39.872 slots, zero registros danificados.
- Na primeira medição estável: heap livre 202.120 bytes, mínimo 201.684; margem de stack da tarefa principal 9.252 bytes, conforme API/porta ESP-IDF.
- Eventos dos botões registrados na serial após gravar.
- Suites de testes host aprovadas; ver host-tests.log. Usam UBSan e código real de domínio, UI, botões e armazenamento, com periféricos simulados.
- Layout revisado em imagens renderizadas pelo mesmo código do dispositivo. A conversão de 8 para 4 bits preservou pixels em sete telas de referência.

## Retorno do usuário

O usuário confirmou: "Orientação e leitura boas; botões respondem bem" na versão em retrato.

## Verificação física ainda pendente

Executar com o usuário um ciclo completo: ajustar relógio, cadastrar disciplina, iniciar, pausar, retomar, encerrar e conferir estatísticas. Após isso, reconectar a alimentação e verificar que disciplina/sessão permanecem salvas. O ensaio de reinício com perda de energia foi automatizado em simulação de armazenamento; não equivale a cortar fisicamente a alimentação durante uma escrita real.

## Evidências

app-build.log, app-flash.log, app-serial-final.log e host-tests.log.
app-serial.log registra a falha da primeira tentativa com buffer de 8 bits e é mantido para rastreabilidade.

## Confirmação e início do Pomodoro

O usuário informou que pressionava Confirmar em "Modo: Pomodoro" na tela inicial. Esse controle alterna o modo e não inicia uma sessão. A serial registrou o evento 4 (Confirmar); não foi identificada ausência de implementação do botão. Foram adicionadas instruções contextuais no rodapé, orientação para escolher/cadastrar uma disciplina e botão explícito "Iniciar Pomodoro" na tela da disciplina.

Teste de regressão `tests/core/test_confirm.c`: seleção de modo sem iniciar sessão, requisito de confirmar data/hora, início do Pomodoro na disciplina, contagem, pausa/retomada, confirmação de início de pausa e próximo foco, exclusão das pausas do total. Todos os testes host passaram. Layout inicial renderizado e inspecionado.
