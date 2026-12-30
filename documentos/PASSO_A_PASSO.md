# Passo a passo, do zero (tudo gratuito)

## Parte 1: instalar (uns 60 min)
1. Git: abra o PowerShell e rode `winget install --id Git.Git -e`. Feche e abra o PowerShell.
2. Configure seu nome e e-mail:
   `git config --global user.name "Tobias Teles"`
   `git config --global user.email "SEU_EMAIL_DO_GITHUB"`
3. Visual Studio Community (visualstudio.microsoft.com). No instalador marque **Desenvolvimento para desktop com C++** (já traz o CMake).
4. VS Code é opcional. Blender e Krita só em agosto/setembro.
5. Não instale WSL2, Docker nem SQL Server agora. Ficam para setembro/outubro.
6. Teste: abra o "Developer PowerShell" do Visual Studio e rode `git --version` e `cmake --version`. Os dois devem mostrar um número.

## Parte 2: montar o repositório
1. Baixe `relictum-inicio.zip` e `Relictum_Plano_Diretor_2027.pdf` para a pasta Downloads.
2. No PowerShell, um comando por vez:
   `mkdir $HOME\projetos`
   `cd $HOME\projetos`
   `git clone https://github.com/tobiasteles/relictum.git`
   `cd relictum`
3. Se o repositório já tiver um README seu, guarde o texto antes, porque o do kit vai substituir.
   `Expand-Archive "$HOME\Downloads\relictum-inicio.zip" -DestinationPath . -Force`
   `Copy-Item "$HOME\Downloads\Relictum_Plano_Diretor_2027.pdf" documentos\`
4. Envie:
   `git add .`
   `git commit -m "chore: estrutura inicial e documentos"`
   `git push -u origin HEAD`
   (o navegador pode abrir para você entrar no GitHub)
5. Teste: atualize a página do repositório. Devem aparecer as pastas e os arquivos.
6. No GitHub, em Settings, confira se o repositório está como Private e ative a verificação em duas etapas na sua conta.

## Parte 3: organizar as tarefas
1. No GitHub, aba Projects, crie um projeto do tipo Board ligado ao relictum.
2. Colunas: 2028, A fazer, Fazendo (máx. 2), Testar, Pronto.
3. Cadastre em "A fazer" as tarefas de janeiro:
   - Página do que o motor faz e não faz em 2027
   - Ciclo principal com passo fixo
   - Janela Win32
   - Direct3D 9 limpando a tela em #171512
   - Device Lost (alt-tab, minimizar, redimensionar)
   - Registro em arquivo
   - Primeiro triângulo com shader
   - Chão e paredes da Fossa
   - Luz direcional e ambiente
   - Carregar e liberar texturas
   - FPS e memória na tela
   - 20 alt-tabs seguidos
   - Tag v0.1 e vídeo de 15 s
4. Discord (opcional agora): servidor "Acampamento Castrum" com avisos, download, bugs, sugestões, recordes e voz.

## Parte 4: os ajudantes
| Quem | Para quê | Quando |
|---|---|---|
| Claude (grátis) | código e arquitetura | cada tarefa |
| ChatGPT (grátis) | revisar o código | antes de commit grande |
| Gemini (grátis) | arte e interface | nas pausas |
| Copilot Free | completar código no editor | opcional |

Os limites gratuitos acabam. Quando o do Claude acabar, revise, teste ou organize tarefas até renovar.

### Prompt para o Claude (chat novo por tarefa)
Cole o conteúdo de `CONTEXTO.md`, o de `ESTADO_ATUAL.md`, os arquivos que vai mexer e:
> Tarefa de hoje: [uma só]. Mostre o plano em até 5 linhas e espere meu ok.

### Prompt para o ChatGPT (revisor)
> Você é revisor de C++17 e Direct3D 9 e não escreveu este código. Procure erros reais: vazamentos, Device Lost, travamentos, alocação dentro do frame e comum/regras dependendo do Windows. Liste gravidade, arquivo, problema e correção. Termine com APROVADO ou BLOQUEADO.

Depois cole a saída de `git diff HEAD` (rode `git add -N .` antes, para incluir arquivos novos).

### Prompt para o Gemini (arte)
> Você é o diretor de arte do Relictum: mundo pós-apocalíptico sem eletricidade, ruínas, ferrugem e sucata, low-poly para vídeo integrado. Não é cyberpunk neon nem fantasia medieval. Cores: #171512, #4A3B32, #C1572B, #3ED6B5, #EDE6D6, #C79A3B. Primeiro pedido: folha do herói Relicto (frente, lado e 3/4), capa rasgada, ombreira de sucata e lâmina de peça industrial.

## Parte 5: rotina de cada sessão (2 h)
1. Abra o `ESTADO_ATUAL.md` e escolha 1 tarefa.
2. Peça o plano, aprove e aplique.
3. Compile e teste, com alt-tab.
4. Atualize o `ESTADO_ATUAL.md`, faça `git add .`, `git commit -m "o que mudou"`, `git push` e mova o cartão.

## Parte 6: o primeiro código
Com as partes 1 e 2 prontas, abra um chat novo, cole o `CONTEXTO.md` e peça:
> Tarefa: CMakeLists e janela Win32 de 1280x720 com Direct3D 9 limpando a tela em #171512, com Device Lost. Só isso.
