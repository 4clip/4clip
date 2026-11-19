import type { ptBR } from './pt-BR';

type Widen<T> = T extends (...args: infer Arguments) => infer Result
  ? (...args: Arguments) => Result
  : T extends string
    ? string
    : T extends object
      ? { [Key in keyof T]: Widen<T[Key]> }
      : T;

export type TranslationShape = Widen<typeof ptBR>;
export type AppErrorCode = keyof typeof ptBR.errors;
