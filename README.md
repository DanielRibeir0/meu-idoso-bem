# Meu Idoso Bem

Projeto acadêmico em C para organizar a rotina de cuidados de idosos. A ideia é reunir os cadastros e as tarefas do dia a dia em um programa simples que roda no terminal.

## O que o programa faz

- **Responsável** — cadastra idosos e cuidadores, vincula um cuidador a um idoso, organiza tarefas com horário e periodicidade e consulta os indicadores de execução.
- **Cuidador** — consulta as tarefas dos idosos vinculados ao seu cadastro e registra as atividades realizadas.

## Como compilar e executar

Com o GCC instalado, abra o terminal na pasta do projeto. No Windows com PowerShell, execute:

```powershell
gcc -std=c11 -Wall -Wextra main.c -o meu_idoso_bem.exe
.\meu_idoso_bem.exe
```

No Linux ou macOS, execute:

```sh
gcc -std=c11 -Wall -Wextra main.c -o meu_idoso_bem
./meu_idoso_bem
```

## Roteiro para testar

1. No menu inicial, escolha **Cadastrar Responsavel**. Use dados fictícios para os testes.
2. Entre como responsável, cadastre um idoso e um cuidador e faça o vínculo entre eles.
3. Cadastre uma tarefa para esse idoso, por exemplo, uma caminhada às 09:00.
4. Entre como cuidador e registre a execução da tarefa.
5. Volte ao perfil de responsável para conferir o registro nos indicadores.

## Conceitos de C praticados

O código usa estruturas (`struct`) e vetores para organizar os cadastros, funções para separar os menus e as validações, e uma matriz para contar as tarefas realizadas por dia e período.

O programa grava os cadastros e tarefas em `meu_idoso_bem.txt` na pasta de execução. O arquivo fica fora do repositório. Como os dados e as senhas são gravados em texto simples, use somente dados fictícios na demonstração.
