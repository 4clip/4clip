# Lista os terceiros de um SBOM do Qt (SPDX em texto): um item por pacote "*_Attribution_*",
# com o nome, a licença e o aviso de copyright. Usado por make-third-party-notices.sh.
function flush() {
    if (name != "") {
        printf "- %s (%s)\n", name, license
        if (copyright != "" && copyright != "  NOASSERTION")
            printf "%s\n", copyright
    }
    attribution = 0; name = ""; license = ""; copyright = ""; incopy = 0
}
/^PackageName: / { flush(); attribution = ($2 ~ /_Attribution_/); next }
!attribution { next }
incopy {
    line = $0
    if (sub(/<\/text>.*$/, "", line)) incopy = 0
    copyright = copyright "\n  " line
    next
}
/^PackageLicenseConcluded: / { license = substr($0, 26); next }
/^PackageCopyrightText: / {
    line = substr($0, 23)
    sub(/^<text>/, "", line)
    incopy = !sub(/<\/text>.*$/, "", line)
    copyright = "  " line
    next
}
/^    Name: / { name = substr($0, 11); next }
END { flush() }
