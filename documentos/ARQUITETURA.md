# Arquitetura

Cliente -> LoginSvr (confere a conta) -> WorldSvr (mundo, combate, chat) -> DBAgent -> SQL Server.

- O servidor decide dano, loot e upgrade. O cliente só mostra.
- Só o DBAgent fala com o banco.
- `comum/regras/` é usado pelo cliente e pelo servidor.
- Balanceamento fica em `tabelas/`, fora do código.

## Decisões
(anote aqui: data, decisão e motivo)
