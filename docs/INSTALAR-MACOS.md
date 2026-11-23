# Instalar o Take no Mac

Texto curto para a página de download do site (macOS, Apple Silicon). O pacote é
`Take-macOS-arm64.dmg` e precisa do macOS 14.4 ou mais novo num Mac com chip Apple (M1 ou
posterior).

---

**Instalar**

1. Abra o arquivo `Take-macOS-arm64.dmg`.
2. Arraste o **Take** para a pasta **Aplicativos**.

**Primeira abertura**

O Take ainda não é notarizado pela Apple, então na primeira vez o macOS avisa que não pode
verificar o app. É só liberar uma vez:

- **macOS 15 (Sequoia) ou mais novo:** tente abrir o Take, feche o aviso e vá em
  **Ajustes do Sistema › Privacidade e Segurança**. Lá embaixo aparece "O Take foi bloqueado";
  clique em **Abrir Mesmo Assim** e confirme com a sua senha.
- **macOS 14 (Sonoma):** na pasta Aplicativos, clique no Take com o **botão direito** (ou
  Control + clique), escolha **Abrir** e confirme em **Abrir**.
- **Pelo Terminal (qualquer versão):** depois de copiar para Aplicativos, rode
  `xattr -dr com.apple.quarantine /Applications/Take.app` e abra normalmente.

Depois disso o Take abre direto, com dois cliques, como qualquer app. Na primeira vez em que
usar câmera, microfone ou a rede local, o macOS também pergunta se o Take pode usar: responda
**Permitir**.
