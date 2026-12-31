# Tarefas dos ajudantes

As IAs não conversam entre si. Você copia o pedido, cola em um chat novo e traz o resultado de volta.

| Quem | Tarefa agora | Onde guardar | Feito |
|---|---|---|---|
| Claude | clique no chão com marcador | código | [ ] |
| ChatGPT | revisar o código atual | documentos/revisoes/ | [ ] |
| Gemini | folha do herói Relicto | documentos/referencias/ | [ ] |

## ChatGPT: revisão do código

Antes, gere o arquivo no PowerShell, dentro da pasta relictum:

    git diff 4b825dc642cb6eb9a060e54bf8d69288fbee4904 HEAD --output="$HOME\Downloads\revisao.txt" -- CMakeLists.txt cliente comum

Anexe o revisao.txt em um chat novo e cole:

> Você é revisor de C++17 e Direct3D 9 e não escreveu este código. O arquivo anexado é o código atual de um jogo (cliente Windows, vídeo integrado). Procure só problemas reais: vazamentos de COM, Device Lost, travamentos, alocação dentro do frame, erros no passo fixo e comum/regras dependendo do Windows. Responda em tabela: gravidade, arquivo, problema, correção. Termine com APROVADO ou BLOQUEADO.

Traga a tabela para o Claude antes de corrigir qualquer coisa.

## Gemini: arte do herói

> Você é o diretor de arte do Relictum: mundo pós-apocalíptico sem eletricidade, ruínas, ferrugem e sucata, low-poly para vídeo integrado. Não é cyberpunk neon nem fantasia medieval. Cores: #171512, #4A3B32, #C1572B, #3ED6B5, #EDE6D6, #C79A3B. Gere uma folha do herói Relicto, de frente, lado e 3/4: capa rasgada, uma ombreira de sucata, lâmina feita de peça industrial e um implante discreto verde. Fundo liso, sem texto.
