#!/usr/bin/env bash
# Lista arquivos e funções C++ acima dos limites de referência da skill fourclip-clean-code.
# Conta só linhas de código (sem linhas em branco e sem comentários de linha inteira).
# Uso: tools/size-report.sh            (a partir da raiz do projeto)
set -euo pipefail

cd "$(dirname "$0")/.."

CPP_FILE_WARN=300
CPP_FILE_SPLIT=450
QML_FILE_WARN=150
QML_FILE_SPLIT=250
FUNC_WARN=20
FUNC_SPLIT=40

code_lines() {
    grep -vE '^\s*$|^\s*//|^\s*/?\*' "$1" | wc -l | tr -d ' '
}

report_files() {
    local pattern=$1 warn=$2 split=$3
    find src qml tests -name "$pattern" 2>/dev/null | sort | while read -r file; do
        local lines
        lines=$(code_lines "$file")
        if (( lines > split )); then
            printf '  QUEBRAR  %4d  %s\n' "$lines" "$file"
        elif (( lines > warn )); then
            printf '  atenção  %4d  %s\n' "$lines" "$file"
        fi
    done
}

# Funções C++: do cabeçalho com "(" e chave na linha seguinte até a chave de fechamento
# na coluna 0 (estilo do .clang-format do projeto). Heurística, não parser.
report_functions() {
    find src -name '*.cpp' | sort | while read -r file; do
        awk -v file="$file" -v warnLimit="$FUNC_WARN" -v splitLimit="$FUNC_SPLIT" '
            /^[A-Za-z].*\(.*$/ && !/;\s*$/ { signature = $0; next_is_body = 1; next }
            next_is_body && /^\{/ { inside = 1; count = 0; next_is_body = 0; next }
            { next_is_body = 0 }
            inside && /^\}/ {
                inside = 0
                if (count > splitLimit) printf "  QUEBRAR  %4d  %s: %s\n", count, file, signature
                else if (count > warnLimit) printf "  atenção  %4d  %s: %s\n", count, file, signature
                next
            }
            inside && !/^\s*$/ && !/^\s*\/\// { count++ }
        ' "$file"
    done
}

echo "Arquivos C++ (atenção > $CPP_FILE_WARN, quebrar > $CPP_FILE_SPLIT linhas de código):"
report_files '*.cpp' $CPP_FILE_WARN $CPP_FILE_SPLIT
report_files '*.h' $CPP_FILE_WARN $CPP_FILE_SPLIT
echo
echo "Componentes QML (atenção > $QML_FILE_WARN, quebrar > $QML_FILE_SPLIT):"
report_files '*.qml' $QML_FILE_WARN $QML_FILE_SPLIT
echo
echo "Funções C++ (atenção > $FUNC_WARN, quebrar > $FUNC_SPLIT):"
report_functions
echo
echo "Limites são referência (veja .claude/skills/fourclip-clean-code). Dados e testes podem passar."
