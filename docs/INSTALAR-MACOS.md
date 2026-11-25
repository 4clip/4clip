# Instalar o 4clip no Mac

Texto curto para a página de download do site (macOS, Apple Silicon). O pacote é
`4clip-macOS-arm64.dmg` e precisa do macOS 14.4 ou mais novo num Mac com chip Apple (M1 ou
posterior).

---

**Instalar**

1. Abra o arquivo `4clip-macOS-arm64.dmg`.
2. Arraste o **4clip** para a pasta **Aplicativos**.

**Primeira abertura**

O 4clip ainda não é notarizado pela Apple, então na primeira vez o macOS avisa que não pode
verificar o app. É só liberar uma vez:

- **macOS 15 (Sequoia) ou mais novo:** tente abrir o 4clip, feche o aviso e vá em
  **Ajustes do Sistema › Privacidade e Segurança**. Lá embaixo aparece "O 4clip foi bloqueado";
  clique em **Abrir Mesmo Assim** e confirme com a sua senha.
- **macOS 14 (Sonoma):** na pasta Aplicativos, clique no 4clip com o **botão direito** (ou
  Control + clique), escolha **Abrir** e confirme em **Abrir**.
- **Pelo Terminal (qualquer versão):** depois de copiar para Aplicativos, rode
  `xattr -dr com.apple.quarantine /Applications/4clip.app` e abra normalmente.

Depois disso o 4clip abre direto, com dois cliques, como qualquer app. Na primeira vez em que
usar câmera, microfone ou a rede local, o macOS também pergunta se o 4clip pode usar: responda
**Permitir**.
