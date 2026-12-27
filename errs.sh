f=build-$1.log
(iconv -f utf-16 -t utf-8 $f 2>/dev/null || cat $f) | sed 's/\x1b\[[0-9;]*m//g' | grep -aE "error C|error:|EXIT|build ok" | sed 's#.*/fw/src/##; s#.*\\fw\\src\\##' | sort -u | head -${2:-60}
