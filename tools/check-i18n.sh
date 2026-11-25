#!/usr/bin/env bash
# Confere a interface antes de entregar:
#   1. textos visíveis no QML que não passam por qsTr();
#   2. qmllint (tipos, acessos não qualificados, propriedades inexistentes);
#   3. atualiza i18n/*.ts com os textos atuais (modelo para os tradutores).
# Uso: tools/check-i18n.sh [preset]      (padrão: macos)
set -euo pipefail

cd "$(dirname "$0")/.."
PRESET="${1:-macos}"
status=0

echo "1) Textos do QML sem qsTr():"
# Propriedades que mostram texto ao operador. Literais permitidos sem tradução:
# a marca e símbolos (T, 4clip, +, ×, ▾, —).
missing=$(perl -CSD -Mutf8 -ne '
    # Texto exibido: tem letra e (espaço, maiúscula inicial ou letra acentuada). Assim chaves
    # internas ("name", "slideTitle") e formatos ("f") não contam.
    if (/^\s*(text|label|subtitle|placeholderText|title|caption|badge|hint|Accessible\.name)\s*:/) {
        my $line = $_;
        while ($line =~ /(qsTr\()?"([^"]*)"/g) {
            my ($wrapped, $literal) = ($1, $2);
            next if $wrapped;
            next unless $literal =~ /\p{L}/;
            next unless $literal =~ /\s|^\p{Lu}|[^\x00-\x7F]/;
            next if $literal =~ /^\s*(T|4clip)\s*$/;
            print "   $ARGV:$.: \"$literal\"\n";
        }
    }
    close ARGV if eof;
' qml/*.qml plugins/*/qml/*.qml)
if [[ -n "$missing" ]]; then
    echo "$missing"
    status=1
else
    echo "   nenhum"
fi

echo
echo "2) qmllint:"
lint=$(cmake --build --preset "$PRESET" --target all_qmllint 2>&1 | grep -E "^(Warning|Error)" || true)
if [[ -n "$lint" ]]; then
    echo "$lint" | sed "s|$PWD/||; s/^/   /"
    status=1
else
    echo "   sem avisos"
fi

echo
echo "3) Arquivos de tradução:"
cmake --build --preset "$PRESET" --target update_translations 2>&1 | grep -E "Found|source text" | sed 's/^ */   /' || true

exit $status
