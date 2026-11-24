# Instalar o Airo no Mac

Texto curto para a página de download do site (macOS, Apple Silicon). O pacote é
`Airo-macOS-arm64.dmg` e precisa do macOS 14.4 ou mais novo num Mac com chip Apple (M1 ou
posterior).

---

**Instalar**

1. Abra o arquivo `Airo-macOS-arm64.dmg`.
2. Arraste o **Airo** para a pasta **Aplicativos**.

**Primeira abertura**

O Airo ainda não é notarizado pela Apple, então na primeira vez o macOS avisa que não pode
verificar o app. É só liberar uma vez:

- **macOS 15 (Sequoia) ou mais novo:** tente abrir o Airo, feche o aviso e vá em
  **Ajustes do Sistema › Privacidade e Segurança**. Lá embaixo aparece "O Airo foi bloqueado";
  clique em **Abrir Mesmo Assim** e confirme com a sua senha.
- **macOS 14 (Sonoma):** na pasta Aplicativos, clique no Airo com o **botão direito** (ou
  Control + clique), escolha **Abrir** e confirme em **Abrir**.
- **Pelo Terminal (qualquer versão):** depois de copiar para Aplicativos, rode
  `xattr -dr com.apple.quarantine /Applications/Airo.app` e abra normalmente.

Depois disso o Airo abre direto, com dois cliques, como qualquer app. Na primeira vez em que
usar câmera, microfone ou a rede local, o macOS também pergunta se o Airo pode usar: responda
**Permitir**.
