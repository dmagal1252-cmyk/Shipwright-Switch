# Cross-play Android ↔ Switch (Anchor) — Ship of Harkinian

Estas builds foram alteradas só em uma coisa: a **versão do cliente Anchor**.

## Por quê

O Anchor descarta pacotes de jogo (itens, flags, saves) vindos de clientes cuja `clientVersion` seja diferente da sua
(`soh/soh/Network/Anchor/Anchor.cpp`, `OnIncomingJson`). Por padrão a versão é o hash do commit do build, então dois
forks diferentes se enxergam na sala mas não sincronizam nada. O servidor só repassa pacotes; o filtro é do cliente.

## O que mudou

| Fork | Base | Arquivos | Branch |
|---|---|---|---|
| Android | RaynnCH/Shipwright-Android (9.3.1-android.4) | `soh/CMakeLists.txt`, `soh/soh/Network/Anchor/Anchor.h` | `anchor-crossplay` |
| Switch | timschneeb/Shipwright-Switch (9.3.1-nx3) | `soh/CMakeLists.txt` | `anchor-crossplay` |

O código dos pacotes do Anchor é idêntico entre os dois e o upstream 9.3.1 (conferido com `diff`).

## Flag de build

```
-DANCHOR_CLIENT_VERSION=soh-anchor-mix-1     # padrão; ambos os forks já vêm com ele
-DANCHOR_CLIENT_VERSION=                      # vazio: volta ao comportamento original
```

**Android e Switch precisam usar exatamente a mesma string.** Em Anchor → lista de jogadores, "Yours/Theirs" deve mostrar o mesmo valor.

## Como usar

1. Rodar o servidor ([garrettjoecox/anchor](https://github.com/garrettjoecox/anchor)), porta TCP `43383`. Liberar a porta no firewall.
2. Em cada console/aparelho: menu Anchor → Host = IP do servidor, Port = `43383`, mesma sala.
3. Ambos precisam do seu próprio `oot.o2r` (gerado com a sua ROM). No modo randomizer, mesmo seed e mesmas configurações.
4. Texturas opcionais: colocar `OoT_Reloaded_v11.0.0_HD.o2r` na pasta `mods` e ativar "Use Alternate Assets" (ver abaixo).

## Limitações conhecidas

- **Não foi testado em aparelho.** Verificado: build de CI passa nos dois, e a string de versão está dentro de `libsoh.so` e `soh.nro`.
- Não é compatível com PC/outros builds que usem o hash do commit como versão (a menos que compilem com a mesma string).
- Servidor público padrão (`anchor.hm64.org`) funciona, mas só entre clientes com a mesma versão.
- Desempenho do Switch com muitos jogadores não foi medido.
- Pack de texturas Full HD: o `.o2r` tem ~3,9 GB descompactado; exige cartão SD grande e pode causar travadas no Switch.
- Build do Switch fica em 9.3.0/9.3.1-nx; o Android em 9.3.1. Se o código do Anchor mudar num dos lados, o alinhamento por string deixa de bastar.
