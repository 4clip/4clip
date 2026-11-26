const ConnectionRoute = '/connection';

/** É um link de pareamento (fourclip://pair?…), com duas ou três barras depois do esquema. */
export function isPairLink(url: string): boolean {
  return /^fourclip:\/\/\/?pair(?:[/?#]|$)/i.test(url);
}

/**
 * Para onde o Expo Router deve ir ao abrir um link do sistema. O link de pareamento não é uma
 * tela: o layout raiz faz o pareamento e mostra a aba Conexão; sem este desvio, o roteador
 * procuraria uma rota "/pair" e mostraria "Unmatched Route" quando o app abre pelo link.
 */
export function systemPathFor(path: string): string {
  return isPairLink(path) ? ConnectionRoute : path;
}
