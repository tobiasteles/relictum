# Contexto para a IA (cole no início de cada chat novo)

## Projeto
Relictum: Action MMORPG 3D low-poly pós-apocalíptico, feito por um dev solo. Alpha para 2 a 10 amigos em 11/12/2027.
Alvo: Windows, Core i5 sem GPU dedicada, pouca RAM. 1280x720, 60 FPS (nunca abaixo de 30), cliente abaixo de 600 MB.

## Stack
- Cliente: C++17, Win32, Direct3D 9 puro (sem D3DX), HLSL SM 3.0, CMake + MSVC.
- Servidor (a partir de outubro): C++17 no Linux/WSL2, epoll, TCP binário; LoginSvr, WorldSvr, DBAgent; SQL Server Express em Docker.

## Regras de código
- `comum/regras/` nunca inclui windows.h nem d3d9.h (precisa compilar no Linux).
- Tratar Device Lost; liberar todo objeto COM.
- Uma tarefa pequena por vez.

## Como responder
- Só ferramentas gratuitas.
- Antes do código, um plano de no máximo 5 linhas, e esperar meu "ok".
- Só os trechos alterados (ou um .patch), nunca o projeto inteiro.
- Sempre terminar com o passo a passo do que fazer e como testar.
- No máximo 1 pergunta por vez.
